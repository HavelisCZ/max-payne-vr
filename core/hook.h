// Minimal AArch64 hooking helpers for patching the game library after dlopen().
#pragma once

// Overwrite the first instructions of `target` with an absolute jump to `replacement`.
// The original code is NOT preserved, so the replacement must not call the original.
bool hook_inline(void* target, void* replacement);

// Rewrite the GOT/PLT slots of `lib_name` (substring of the loaded path) that import `symbol`
// so the library calls `replacement` instead. Returns the number of slots patched.
int got_patch(const char* lib_name, const char* symbol, void* replacement);

// Like hook_inline, but keeps the original function callable: `*orig_out` receives a trampoline that runs the
// displaced instructions (PC-relative ones are relocated) and continues into the original body.
// The first four instructions are relocated (PC-relative ADR/ADRP/B/BL/B.cond/CBZ/TBZ/LDR-literal are rewritten with absolute addresses, x17 is the scratch register).
bool hook_trampoline(void* target, void* replacement, void** orig_out);

// Size in bytes of the dynamic symbol `symbol` in the loaded library `lib_name` (0 if unknown). Used to refuse hooks on
// functions shorter than the patch, which would overwrite their neighbours.
unsigned long hook_symbol_size(const char* lib_name, const char* symbol);
