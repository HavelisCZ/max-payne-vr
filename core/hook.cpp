#include "identity.h"
#include "hook.h"

#include <android/log.h>
#include <elf.h>
#include <link.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <sys/mman.h>
#include <unistd.h>
#include <vector>

#define LOG(...) __android_log_print(ANDROID_LOG_INFO, WARVR_LOG_TAG, __VA_ARGS__)

// The protection of the page that holds `addr`, read from /proc/self/maps (so a patched page goes back exactly as it was: a GOT slot in .got is read-only
// under RELRO, but a relocated pointer in .data stays writable). Falls back to read+execute for code.
static int page_prot(uintptr_t addr) {
    FILE* f = fopen("/proc/self/maps", "r");
    if (!f) return PROT_READ | PROT_EXEC;
    int prot = PROT_READ | PROT_EXEC;
    char line[512];
    while (fgets(line, sizeof line, f)) {
        unsigned long lo = 0, hi = 0;
        char perms[8] = {0};
        if (sscanf(line, "%lx-%lx %7s", &lo, &hi, perms) != 3) continue;
        if (addr >= lo && addr < hi) {
            prot = (perms[0] == 'r' ? PROT_READ : 0) | (perms[1] == 'w' ? PROT_WRITE : 0) | (perms[2] == 'x' ? PROT_EXEC : 0);
            break;
        }
    }
    fclose(f);
    return prot;
}

struct SavedProt { uintptr_t page[2]; int prot[2]; int n; };   // a patch of at most 16 bytes spans at most two pages

static bool make_writable(void* addr, size_t len, SavedProt* saved) {
    long page = sysconf(_SC_PAGESIZE);
    uintptr_t start = (uintptr_t)addr & ~(uintptr_t)(page - 1);
    uintptr_t end = ((uintptr_t)addr + len + page - 1) & ~(uintptr_t)(page - 1);
    saved->n = 0;
    for (uintptr_t p = start; p < end && saved->n < 2; p += (uintptr_t)page) { saved->page[saved->n] = p; saved->prot[saved->n++] = page_prot(p); }
    // Try RWX first (needed while patching code that other threads may be executing), then RW.
    if (mprotect((void*)start, end - start, PROT_READ | PROT_WRITE | PROT_EXEC) == 0) return true;
    if (mprotect((void*)start, end - start, PROT_READ | PROT_WRITE) == 0) return true;
    return false;
}

static void restore_prot(const SavedProt& saved) {
    long page = sysconf(_SC_PAGESIZE);
    for (int i = 0; i < saved.n; i++) mprotect((void*)saved.page[i], (size_t)page, saved.prot[i]);
}

bool hook_inline(void* target, void* replacement) {
    if (!target || !replacement) return false;
    // ldr x16, #8 ; br x16 ; .quad replacement
    uint32_t code[4] = {0x58000050u, 0xd61f0200u, 0, 0};
    memcpy(&code[2], &replacement, 8);
    SavedProt prot;
    if (!make_writable(target, sizeof code, &prot)) { LOG("hook_inline: mprotect failed for %p", target); return false; }
    memcpy(target, code, sizeof code);
    restore_prot(prot);
    __builtin___clear_cache((char*)target, (char*)target + sizeof code);
    return true;
}

struct PatchCtx {
    const char* lib;
    const char* sym;
    void* repl;
    int count;
};

static int patch_cb(struct dl_phdr_info* info, size_t, void* data) {
    PatchCtx* c = (PatchCtx*)data;
    if (!info->dlpi_name || !strstr(info->dlpi_name, c->lib)) return 0;

    const ElfW(Dyn)* dyn = nullptr;
    for (int i = 0; i < info->dlpi_phnum; i++)
        if (info->dlpi_phdr[i].p_type == PT_DYNAMIC) dyn = (const ElfW(Dyn)*)(info->dlpi_addr + info->dlpi_phdr[i].p_vaddr);
    if (!dyn) return 1;

    const ElfW(Sym)* symtab = nullptr;
    const char* strtab = nullptr;
    const ElfW(Rela)* rela = nullptr;
    size_t relasz = 0;
    const ElfW(Rela)* jmprel = nullptr;
    size_t pltrelsz = 0;
    for (; dyn->d_tag != DT_NULL; dyn++) {
        switch (dyn->d_tag) {
        case DT_SYMTAB: symtab = (const ElfW(Sym)*)(info->dlpi_addr + dyn->d_un.d_ptr); break;
        case DT_STRTAB: strtab = (const char*)(info->dlpi_addr + dyn->d_un.d_ptr); break;
        case DT_RELA: rela = (const ElfW(Rela)*)(info->dlpi_addr + dyn->d_un.d_ptr); break;
        case DT_RELASZ: relasz = dyn->d_un.d_val; break;
        case DT_JMPREL: jmprel = (const ElfW(Rela)*)(info->dlpi_addr + dyn->d_un.d_ptr); break;
        case DT_PLTRELSZ: pltrelsz = dyn->d_un.d_val; break;
        default: break;
        }
    }
    if (!symtab || !strtab) return 1;

    auto scan = [&](const ElfW(Rela)* r, size_t bytes) {
        for (size_t i = 0; i < bytes / sizeof(ElfW(Rela)); i++) {
            uint32_t type = ELF64_R_TYPE(r[i].r_info);
            if (type != R_AARCH64_JUMP_SLOT && type != R_AARCH64_GLOB_DAT && type != R_AARCH64_ABS64) continue;
            const ElfW(Sym)& s = symtab[ELF64_R_SYM(r[i].r_info)];
            if (strcmp(strtab + s.st_name, c->sym) != 0) continue;
            void** slot = (void**)(info->dlpi_addr + r[i].r_offset);
            SavedProt prot;
            if (!make_writable(slot, sizeof(void*), &prot)) continue;
            *slot = c->repl;
            restore_prot(prot);
            c->count++;
        }
    };
    if (rela) scan(rela, relasz);
    if (jmprel) scan(jmprel, pltrelsz);
    return 1;
}

int got_patch(const char* lib_name, const char* symbol, void* replacement) {
    PatchCtx c{lib_name, symbol, replacement, 0};
    dl_iterate_phdr(patch_cb, &c);
    return c.count;
}

// ---- trampoline hooks -------------------------------------------------------------------------

static uint8_t* g_tramp_page;
static size_t g_tramp_used;
static const size_t kTrampPageSize = 4096;

static uint8_t* tramp_alloc(size_t bytes) {
    if (!g_tramp_page || g_tramp_used + bytes > kTrampPageSize) {
        void* p = mmap(nullptr, kTrampPageSize, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (p == MAP_FAILED) return nullptr;
        g_tramp_page = (uint8_t*)p;
        g_tramp_used = 0;
    }
    uint8_t* r = g_tramp_page + g_tramp_used;
    g_tramp_used += (bytes + 15) & ~(size_t)15;
    return r;
}

static uint32_t enc_ldr_lit_x(int rt, int64_t byte_off) {  // LDR Xt, <label>
    return 0x58000000u | (((uint32_t)(byte_off / 4) & 0x7FFFFu) << 5) | (uint32_t)rt;
}

bool hook_trampoline(void* target, void* replacement, void** orig_out) {
    if (!target || !replacement || !orig_out) return false;
    const uint32_t* src = (const uint32_t*)target;
    uintptr_t pc0 = (uintptr_t)target;

    // Build the relocated code as words, with literal-pool entries resolved afterwards.
    struct Lit { size_t word_idx; uint64_t value; };
    std::vector<uint32_t> code;
    std::vector<Lit> lits;  // word_idx = index of the LDR that needs its offset patched; value stored at the pool
    auto emit_abs_load = [&](int rd, uint64_t value) {
        lits.push_back({code.size(), value});
        code.push_back(enc_ldr_lit_x(rd, 0));  // offset patched below
    };

    for (int i = 0; i < 4; i++) {
        uint32_t ins = src[i];
        uintptr_t pc = pc0 + 4 * i;
        if ((ins & 0x9F000000u) == 0x90000000u) {  // ADRP
            int rd = ins & 31;
            int64_t imm = (int64_t)(((ins >> 5) & 0x7FFFFu) << 2 | ((ins >> 29) & 3u));
            if (imm & (1 << 20)) imm -= (1 << 21);
            emit_abs_load(rd, (uint64_t)(((int64_t)(pc & ~(uintptr_t)0xFFF)) + (imm << 12)));
        } else if ((ins & 0x9F000000u) == 0x10000000u) {  // ADR
            int rd = ins & 31;
            int64_t imm = (int64_t)(((ins >> 5) & 0x7FFFFu) << 2 | ((ins >> 29) & 3u));
            if (imm & (1 << 20)) imm -= (1 << 21);
            emit_abs_load(rd, (uint64_t)((int64_t)pc + imm));
        } else if ((ins >> 26) == 0x05u || (ins >> 26) == 0x25u) {  // B / BL
            int64_t imm = (int64_t)(ins & 0x3FFFFFFu);
            if (imm & (1 << 25)) imm -= (1 << 26);
            emit_abs_load(17, (uint64_t)((int64_t)pc + imm * 4));
            code.push_back((ins >> 26) == 0x25u ? 0xD63F0220u /* blr x17 */ : 0xD61F0220u /* br x17 */);
            if ((ins >> 26) == 0x05u) break;  // unconditional branch ends the function's straight-line code
        } else if ((ins & 0xFF000010u) == 0x54000000u || (ins & 0x7E000000u) == 0x34000000u || (ins & 0x7E000000u) == 0x36000000u) {
            // Conditional branches (B.cond, CBZ/CBNZ, TBZ/TBNZ): emit the inverted branch over an absolute jump to the
            // original target, i.e.  inv-branch +3 instructions ; ldr x17, =target ; br x17 ; (fall through to the next).
            uint64_t target;
            uint32_t inv;
            if ((ins & 0xFF000010u) == 0x54000000u) {  // B.cond: imm19 at bits 5..23, cond in bits 0..3
                int64_t imm = (ins >> 5) & 0x7FFFFu;
                if (imm & (1 << 18)) imm -= (1 << 19);
                target = (uint64_t)((int64_t)pc + imm * 4);
                inv = 0x54000000u | (3u << 5) | ((ins & 0xFu) ^ 1u);
            } else if ((ins & 0x7E000000u) == 0x34000000u) {  // CBZ/CBNZ: imm19 at bits 5..23, op at bit 24
                int64_t imm = (ins >> 5) & 0x7FFFFu;
                if (imm & (1 << 18)) imm -= (1 << 19);
                target = (uint64_t)((int64_t)pc + imm * 4);
                inv = ((ins & ~(0x7FFFFu << 5)) ^ (1u << 24)) | (3u << 5);
            } else {  // TBZ/TBNZ: imm14 at bits 5..18, op at bit 24
                int64_t imm = (ins >> 5) & 0x3FFFu;
                if (imm & (1 << 13)) imm -= (1 << 14);
                target = (uint64_t)((int64_t)pc + imm * 4);
                inv = ((ins & ~(0x3FFFu << 5)) ^ (1u << 24)) | (3u << 5);
            }
            code.push_back(inv);
            emit_abs_load(17, target);
            code.push_back(0xD61F0220u);  // br x17
        } else if ((ins & 0x3B000000u) == 0x18000000u) {  // LDR (literal): the pool is in the original function, so load from its absolute address through x17
            int64_t imm = (ins >> 5) & 0x7FFFFu;
            if (imm & (1 << 18)) imm -= (1 << 19);
            uint32_t rt = ins & 31u, opc = ins >> 30;
            uint32_t ldr;
            if (!(ins & (1u << 26))) ldr = opc == 0 ? 0xB9400000u : opc == 1 ? 0xF9400000u : opc == 2 ? 0xB9800000u : 0u;   // W, X, SW (PRFM is dropped)
            else ldr = opc == 0 ? 0xBD400000u : opc == 1 ? 0xFD400000u : opc == 2 ? 0x3DC00000u : 0u;                       // S, D, Q
            if (!ldr) { code.push_back(0xD503201Fu); continue; }   // nop
            emit_abs_load(17, (uint64_t)((int64_t)pc + imm * 4));
            code.push_back(ldr | (17u << 5) | rt);
        } else {
            code.push_back(ins);
        }
    }
    // Jump back into the original body after the displaced instructions.
    emit_abs_load(17, (uint64_t)(pc0 + 16));
    code.push_back(0xD61F0220u);  // br x17

    size_t code_bytes = code.size() * 4;
    size_t pool_off = (code_bytes + 7) & ~(size_t)7;
    uint8_t* mem = tramp_alloc(pool_off + lits.size() * 8);
    if (!mem) { LOG("hook_trampoline: mmap failed"); return false; }
    for (size_t k = 0; k < lits.size(); k++) {
        uint64_t v = lits[k].value;
        memcpy(mem + pool_off + k * 8, &v, 8);
        int64_t off = (int64_t)(pool_off + k * 8) - (int64_t)(lits[k].word_idx * 4);
        code[lits[k].word_idx] = (code[lits[k].word_idx] & 0xFF00001Fu) | ((((uint32_t)(off / 4)) & 0x7FFFFu) << 5);
    }
    memcpy(mem, code.data(), code_bytes);
    __builtin___clear_cache((char*)mem, (char*)mem + pool_off + lits.size() * 8);

    *orig_out = mem;
    return hook_inline(target, replacement);
}

struct SizeCtx { const char* lib; const char* sym; unsigned long size; };
static int size_cb(struct dl_phdr_info* info, size_t, void* data) {
    SizeCtx* c = (SizeCtx*)data;
    if (!info->dlpi_name || !strstr(info->dlpi_name, c->lib)) return 0;
    const ElfW(Dyn)* dyn = nullptr;
    for (int i = 0; i < info->dlpi_phnum; i++)
        if (info->dlpi_phdr[i].p_type == PT_DYNAMIC) dyn = (const ElfW(Dyn)*)(info->dlpi_addr + info->dlpi_phdr[i].p_vaddr);
    if (!dyn) return 1;
    const ElfW(Sym)* symtab = nullptr;
    const char* strtab = nullptr;
    const uint32_t* hash = nullptr;
    for (; dyn->d_tag != DT_NULL; dyn++) {
        if (dyn->d_tag == DT_SYMTAB) symtab = (const ElfW(Sym)*)(info->dlpi_addr + dyn->d_un.d_ptr);
        if (dyn->d_tag == DT_STRTAB) strtab = (const char*)(info->dlpi_addr + dyn->d_un.d_ptr);
        if (dyn->d_tag == DT_HASH) hash = (const uint32_t*)(info->dlpi_addr + dyn->d_un.d_ptr);
    }
    if (!symtab || !strtab) return 1;
    // The number of symbols: DT_HASH's nchain when the library has one, else assume .dynstr directly follows .dynsym.
    size_t n;
    if (hash) n = hash[1];
    else if ((const void*)strtab > (const void*)symtab) n = ((const char*)strtab - (const char*)symtab) / sizeof(ElfW(Sym));
    else return 1;
    for (size_t i = 0; i < n; i++)
        if (symtab[i].st_name && strcmp(strtab + symtab[i].st_name, c->sym) == 0) { c->size = symtab[i].st_size; break; }
    return 1;
}

unsigned long hook_symbol_size(const char* lib_name, const char* symbol) {
    SizeCtx c{lib_name, symbol, 0};
    dl_iterate_phdr(size_cb, &c);
    return c.size;
}
