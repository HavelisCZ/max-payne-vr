/* MPVR_POSTER_DEV1598: the two controls posters on the wall over the low bookcase (the two framed pictures are left out of the house in cinemenu_house.h), one language at a time,
   and under them the language button (ray + trigger, as the settings board). Included inside namespace armory, before pr_target1354. */
static const int kVP1598 = 1000001;
static const char* const kPoCode1598[10] = {"en", "de", "es", "cs", "it", "fr", "pt-PT", "pt-BR", "ru", "ja"};   /* 0-7 = the order of the menu's languages (menu_extensions.cpp) */
static const float kPoW1598 = 1.50f, kPoH1598 = 1.50f * 1160.f / 2048.f, kPoBz1598 = 0.515f, kPoBw1598 = 0.56f, kPoBh1598 = 0.105f;
static const float kPoM1598[16] = {0, 0, -1, 0,  1, 0, 0, 0,  0, -1, 0, 0,  -8.290f, 0.06f, -7.25f, 1};   /* x = right along the wall, y = out of it, z = down */
static int s_poLang1598 = -1, s_poShown1598 = -1, s_poFail1598; static GLuint s_poTex1598[3]; static double s_poPress1598 = -9.0;
struct PoJob1598 { int lang = 0; std::vector<uint8_t> d[3]; std::atomic<int> done{0}; }; static std::shared_ptr<PoJob1598> s_poJob1598;
static int po_menu1598() { const int m = (int)(::menu_i18n::requested + 0.5f); return m < 0 || m > 7 ? 0 : m; }
static void po_save1598() { char p[700]; snprintf(p, sizeof p, "%s/mpvr_poster_lang.txt", g_root); if (FILE* f = fopen(p, "w")) { fprintf(f, "%d %d\n", s_poLang1598, po_menu1598()); fclose(f); } }
static int po_lang1598() {   /* the chosen one; a later change of the menu's language brings the poster along */
    static int menu = -1; if (s_poLang1598 < 0) { s_poLang1598 = menu = po_menu1598(); char p[700]; snprintf(p, sizeof p, "%s/mpvr_poster_lang.txt", g_root); if (FILE* f = fopen(p, "r")) { int l = -1, m = -1; if (fscanf(f, "%d %d", &l, &m) == 2 && l >= 0 && l < 10 && m == menu) s_poLang1598 = l; fclose(f); }
        LOG("MPVR_POSTER_DEV1598: the poster's language %s (the menu's %s)", kPoCode1598[s_poLang1598], kPoCode1598[menu]); }
    if (po_menu1598() != menu) { menu = po_menu1598(); s_poLang1598 = menu; po_save1598(); LOG("MPVR_POSTER_DEV1598: the menu's language changed: the poster %s", kPoCode1598[s_poLang1598]); }
    return s_poLang1598; }
static void po_press1598(int tg, int h) { const int l = po_lang1598(); s_poLang1598 = (l + (tg == 0 ? 9 : 1)) % 10; s_poPress1598 = now_s(); po_save1598(); host_haptic(40); holster_menu_sound(2, h); LOG("MPVR_POSTER_DEV1598: hand %d pressed %s: the language %s", h, tg == 0 ? "back" : "next", kPoCode1598[s_poLang1598]); }
static bool po_up1598(const std::vector<uint8_t>& d, GLuint* tex) {   /* ETC1 with its mip levels */
    uint32_t h[3]; if (d.size() < 24 || memcmp(d.data(), "MPVRPOS1", 8)) return false; memcpy(h, &d[8], 12); if (h[0] > 4096 || h[1] > 4096 || h[2] < 1 || h[2] > 13) return false; GLuint t = 0; glGenTextures(1, &t); glBindTexture(GL_TEXTURE_2D, t); size_t q = 20;
    for (uint32_t l = 0; l < h[2]; l++) { uint32_t n = 0; if (q + 4 > d.size()) { glDeleteTextures(1, &t); return false; } memcpy(&n, &d[q], 4); q += 4; if (q + n > d.size()) { glDeleteTextures(1, &t); return false; }
        glCompressedTexImage2D(GL_TEXTURE_2D, (GLint)l, GL_COMPRESSED_RGB8_ETC2, std::max(1, (int)(h[0] >> l)), std::max(1, (int)(h[1] >> l)), 0, (GLsizei)n, &d[q]); q += n; }
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAX_LEVEL, (GLint)h[2] - 1); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE); glTexParameterf(GL_TEXTURE_2D, 0x84FE /* MAX_ANISOTROPY */, 4.f); while (glGetError() != GL_NO_ERROR) {}
    if (*tex) glDeleteTextures(1, tex); *tex = t; return true; }
static bool po_there1598() { return cinemenu_house::s_env == 0 && cinemenu_house::s_state == 1; }
static void po_poll1598() {   /* the files are read on a worker, the pictures go up when ready (the old language stays till then) */
    const int l = po_lang1598();
    if (s_poJob1598) { if (!s_poJob1598->done.load()) return; std::shared_ptr<PoJob1598> j = s_poJob1598; s_poJob1598.reset(); GLint pT = 0, pU = 0, pA = 4; glGetIntegerv(GL_TEXTURE_BINDING_2D, &pT); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &pU); glGetIntegerv(GL_UNPACK_ALIGNMENT, &pA); glBindBuffer(GL_PIXEL_UNPACK_BUFFER, 0); glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        bool ok = true; for (int k = 0; k < 3; k++) if (k < 2 || !s_poTex1598[2]) ok = po_up1598(j->d[k], &s_poTex1598[k]) && ok; glBindBuffer(GL_PIXEL_UNPACK_BUFFER, (GLuint)pU); glPixelStorei(GL_UNPACK_ALIGNMENT, pA); glBindTexture(GL_TEXTURE_2D, (GLuint)pT);
        if (ok) { s_poShown1598 = j->lang; s_poFail1598 = 0; } else s_poFail1598++; LOG("MPVR_POSTER_DEV1598: the posters %s %s (%zu + %zu B, the button %zu B)", kPoCode1598[j->lang], ok ? "on the wall" : "BROKEN OR MISSING", j->d[0].size(), j->d[1].size(), j->d[2].size()); }
    if (l == s_poShown1598 || s_poFail1598 > 2) return;
    std::shared_ptr<PoJob1598> j = std::make_shared<PoJob1598>(); j->lang = l; s_poJob1598 = j; const std::string root = g_root; const bool btn = !s_poTex1598[2];
    std::thread([j, root, btn]() { for (int k = 0; k < (btn ? 3 : 2); k++) { const std::string p = root + (k == 2 ? std::string("/mpvr_poster_btn.bin") : "/mpvr_poster_" + std::to_string(k + 1) + "_" + kPoCode1598[j->lang] + ".bin"); if (FILE* f = fopen(p.c_str(), "rb")) { fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); if (n > 0 && n < 8000000) { j->d[k].resize((size_t)n); if (fread(j->d[k].data(), 1, (size_t)n, f) != (size_t)n) j->d[k].clear(); } fclose(f); } } j->done.store(1); }).detach(); }
