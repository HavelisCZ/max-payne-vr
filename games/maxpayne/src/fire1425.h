/* MPVR_FIRE_DEV1425: the fire in Max's fireplace. "Animated Fire" by Yannick Deharo (Sketchfab, CC BY 4.0), converted by
   patch_dev1425/fire_conv.py to ragnarock/mpvr_fire1425.bin (MPFIREZ1 + zlib): ashes, log grate, glowing logs and a 64 frame flame
   flipbook (30 fps). The house's old fire picture and its low-poly logs are left out of the house when it loads (cinemenu_house.h).
   Read + inflated on a worker thread, one GL upload a frame, drawn at the end of the house's pass (the same eye matrix). Optional
   tuning without a build: <root>/mpvr_fire_place.txt "x y z scale yaw glow". */
namespace fire1425 {
struct Mesh { int tex = -1, etex = -1; float col[4] = {1, 1, 1, 1}; float emis = 0.f; int blend = 0; uint32_t first = 0, count = 0; };
struct Raw { std::vector<uint8_t> d; };
static std::atomic<int> s_state{0};   // 0 nothing, 1 reading, 2 read, 3 uploading, 4 ready, -1 failed
static std::vector<uint8_t> s_raw; static std::vector<Mesh> s_mesh; static std::vector<GLuint> s_tex; static GLuint s_vao, s_vbo, s_ibo, s_prog;
static GLint u_vp = -1, u_m = -1, u_mode = -1, u_b = -1, u_e = -1, u_col = -1, u_k = -1, u_t = -1;
int s_dark1151 = 0; float g_glass1156 = 0.f;   /* MPVR_FIREBOX_SOOT_1156: 0 = no glass doors / dark fill */   /* MPVR_FIRE_DARK_MENU_1151: 1 = only the dark inside (solid pass), 2 = all but it, 0 = all */
static size_t s_upTex; static float s_pl[6] = {1.15f, -1.415f, -8.68f, 0.80f, 0.f, 1.f};
static void read_bg(std::string root) {
    std::vector<uint8_t> z; std::string p = root + "/ragnarock/mpvr_fire1425.bin"; FILE* f = fopen(p.c_str(), "rb");
    if (!f) { LOG("MPVR_FIRE_DEV1425: %s missing: no fire", p.c_str()); s_state = -1; return; }
    fseek(f, 0, SEEK_END); const long n = ftell(f); fseek(f, 0, SEEK_SET); z.resize(n > 0 ? (size_t)n : 0); const size_t got = n > 0 ? fread(z.data(), 1, (size_t)n, f) : 0; fclose(f);
    uint32_t raw = 0; if (got < 12 || memcmp(z.data(), "MPFIREZ1", 8)) { LOG("MPVR_FIRE_DEV1425: %s bad", p.c_str()); s_state = -1; return; } memcpy(&raw, &z[8], 4);
    std::vector<uint8_t> d(raw); uLongf len = raw; if (uncompress(d.data(), &len, z.data() + 12, (uLong)(got - 12)) != Z_OK || len != raw) { LOG("MPVR_FIRE_DEV1425: inflate failed"); s_state = -1; return; }
    s_raw.swap(d); s_state = 2; }
static void place_io(const char* root) {
    char p[640]; snprintf(p, sizeof p, "%s/mpvr_fire_place.txt", root); FILE* f = fopen(p, "r"); if (!f) return; float v[6]; const int n = fscanf(f, "%f %f %f %f %f %f", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]); fclose(f);
    for (int k = 0; k < n && k < 6; k++) s_pl[k] = v[k]; LOG("MPVR_FIRE_DEV1425: place from %s: %.3f %.3f %.3f scale %.2f yaw %.0f glow %.2f", p, s_pl[0], s_pl[1], s_pl[2], s_pl[3], s_pl[4], s_pl[5]); }
static const char* kVs = R"(#version 300 es
layout(location=0) in vec3 aP; layout(location=1) in vec2 aU; layout(location=2) in vec3 aN; uniform mat4 uVP; uniform mat4 uM; out vec2 vU; out vec3 vL; out float vY;
void main(){ vec4 w=uM*vec4(aP,1.0); gl_Position=uVP*w; vU=aU; vL=aP; vY=aP.y; })";
static const char* kFs = R"(#version 300 es
precision mediump float; in vec2 vU; in vec3 vL; in float vY; uniform sampler2D uB; uniform sampler2D uE; uniform int uMode; uniform vec4 uCol; uniform vec4 uK; uniform float uT; out vec4 o;
void main(){
 if(uMode==0){ vec4 b=texture(uB,vU)*uCol; float lit=uK.x*(0.55+0.45*clamp(1.0-vY*2.2,0.0,1.0)); vec3 e=uK.y>0.0?vec3(1.0,0.40,0.10)*dot(texture(uE,vU).rgb,vec3(0.4,0.45,0.15))*uK.y:vec3(0.0); o=vec4(min(b.rgb*vec3(1.0,0.62,0.36)*lit+e,vec3(1.0)),b.a); if(o.a<0.03) discard; }
 else if(uMode==1){ vec4 b=texture(uB,vU); vec3 e=texture(uE,vU).rgb; float a=b.a*uCol.a; float l=clamp(dot(e,vec3(0.40,0.45,0.15))*uK.x,0.0,1.4); vec3 c=(vec3(0.62,0.13,0.02)*l+vec3(0.38,0.30,0.05)*l*l*l*0.55)*a*0.62+b.rgb*vec3(0.10,0.05,0.02)*a; if(a<0.01) discard; o=vec4(c,1.0); }   /* MPVR_FIRE_REAL_1145 */
 else if(uMode==3){ float c=1.0-abs(vU.x*2.0-1.0); o=vec4(vec3(0.030,0.022,0.018)+vec3(0.16,0.05,0.01)*uK.x*c*clamp(1.0-vU.y*1.6,0.0,1.0),uK.y>0.0?uK.y:1.0); }   /* MPVR_FIRE_DARK_1148: soot */
 else { vec2 q=vU*2.0-1.0; float r=dot(q*vec2(1.0,uK.z),q*vec2(1.0,uK.z)); float g=exp(-r*uK.w)*uK.x; o=vec4(vec3(1.0,0.34,0.07)*g,1.0); }
})";
static GLuint sh(GLenum t, const char* s) { GLuint h = glCreateShader(t); glShaderSource(h, 1, &s, nullptr); glCompileShader(h); GLint ok = 0; glGetShaderiv(h, GL_COMPILE_STATUS, &ok); if (!ok) { char lg[512]; glGetShaderInfoLog(h, 512, nullptr, lg); LOG("MPVR_FIRE_DEV1425: shader: %s", lg); } return h; }
static bool upload_step() {   // one piece a frame: the mesh first, then a texture a frame
    const uint8_t* d = s_raw.data(); const size_t n = s_raw.size(); size_t q = 8;
    if (s_state == 2) { if (n < 12 || memcmp(d, "MPFIRE01", 8)) { s_state = -1; return false; } uint32_t nt; memcpy(&nt, d + q, 4); q += 4; std::vector<size_t> toff;
        for (uint32_t t = 0; t < nt; t++) { uint32_t w, h; memcpy(&w, d + q, 4); memcpy(&h, d + q + 4, 4); toff.push_back(q); q += 8 + (size_t)w * h * 4; if (q > n) { s_state = -1; return false; } }
        uint32_t nm; memcpy(&nm, d + q, 4); q += 4; std::vector<float> V; std::vector<uint32_t> I;
        for (uint32_t m = 0; m < nm; m++) { Mesh M; int32_t ti[2]; memcpy(ti, d + q, 8); M.tex = ti[0]; M.etex = ti[1]; memcpy(M.col, d + q + 8, 16); memcpy(&M.emis, d + q + 24, 4); uint32_t u[3]; memcpy(u, d + q + 28, 12); M.blend = (int)u[0]; q += 40;
            const uint32_t nv = u[1], ni = u[2]; if (q + (size_t)nv * 32 + (size_t)ni * 2 > n) { s_state = -1; return false; } const uint32_t base = (uint32_t)(V.size() / 8); const float* fv = (const float*)(d + q); V.insert(V.end(), fv, fv + (size_t)nv * 8); q += (size_t)nv * 32;
            M.first = (uint32_t)I.size(); M.count = ni; for (uint32_t k = 0; k < ni; k++) { uint16_t x; memcpy(&x, d + q + k * 2, 2); I.push_back(base + x); } q += (size_t)ni * 2; s_mesh.push_back(M); }
        GLint pv = 0; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pv); glGenVertexArrays(1, &s_vao); glBindVertexArray(s_vao); glGenBuffers(1, &s_vbo); glBindBuffer(GL_ARRAY_BUFFER, s_vbo); glBufferData(GL_ARRAY_BUFFER, (GLsizeiptr)(V.size() * 4), V.data(), GL_STATIC_DRAW);
        glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 32, (void*)12); glEnableVertexAttribArray(2); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 32, (void*)20);
        glGenBuffers(1, &s_ibo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, s_ibo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, (GLsizeiptr)(I.size() * 4), I.data(), GL_STATIC_DRAW); glBindVertexArray((GLuint)pv);
        s_prog = glCreateProgram(); glAttachShader(s_prog, sh(GL_VERTEX_SHADER, kVs)); glAttachShader(s_prog, sh(GL_FRAGMENT_SHADER, kFs)); glLinkProgram(s_prog); GLint ok = 0; glGetProgramiv(s_prog, GL_LINK_STATUS, &ok); if (!ok) { LOG("MPVR_FIRE_DEV1425: link failed"); s_state = -1; return false; }
        u_vp = glGetUniformLocation(s_prog, "uVP"); u_m = glGetUniformLocation(s_prog, "uM"); u_mode = glGetUniformLocation(s_prog, "uMode"); u_b = glGetUniformLocation(s_prog, "uB"); u_e = glGetUniformLocation(s_prog, "uE"); u_col = glGetUniformLocation(s_prog, "uCol"); u_k = glGetUniformLocation(s_prog, "uK"); u_t = glGetUniformLocation(s_prog, "uT");
        s_tex.assign(nt, 0); s_upTex = 0; s_raw.resize(q > 0 ? q : 0); s_state = 3; LOG("MPVR_FIRE_DEV1425: fire mesh up: %u meshes (%u flame frames), %zu vertices, %zu triangles, %u textures", nm, nm > 3 ? nm - 3 : 0, V.size() / 8, I.size() / 3, nt); return false; }
    if (s_state == 3) { q = 12; for (size_t t = 0; t < s_upTex; t++) { uint32_t w, h; memcpy(&w, d + q, 4); memcpy(&h, d + q + 4, 4); q += 8 + (size_t)w * h * 4; }
        uint32_t w, h; memcpy(&w, d + q, 4); memcpy(&h, d + q + 4, 4); GLint pt = 0; glGetIntegerv(GL_TEXTURE_BINDING_2D, &pt); glGenTextures(1, &s_tex[s_upTex]); glBindTexture(GL_TEXTURE_2D, s_tex[s_upTex]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, (GLsizei)w, (GLsizei)h, 0, GL_RGBA, GL_UNSIGNED_BYTE, d + q + 8); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        const GLint wr = s_upTex >= 4 ? GL_CLAMP_TO_EDGE : GL_REPEAT; glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wr); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wr); glGenerateMipmap(GL_TEXTURE_2D); glBindTexture(GL_TEXTURE_2D, (GLuint)pt);
        if (++s_upTex >= s_tex.size()) { std::vector<uint8_t>().swap(s_raw); s_state = 4; LOG("MPVR_FIRE_DIM_DEV1426 MPVR_FIRE_DEV1425: the fire is ready in the fireplace at %.2f %.2f %.2f (scale %.2f)", s_pl[0], s_pl[1], s_pl[2], s_pl[3]); } return false; }
    return s_state == 4; }
static void draw(const float* vp, double time, const char* root) {
    { const int st = s_state; if (st == 0 && root && root[0]) { s_state = 1; place_io(root); std::thread(read_bg, std::string(root)).detach(); return; } if (st < 0 || st == 1) return; if (st != 4) { upload_step(); return; } }
    const float s = s_pl[3], cy = cosf(s_pl[4] * 0.0174533f), sy = sinf(s_pl[4] * 0.0174533f); const float M[16] = {s * cy, 0, -s * sy, 0, 0, s, 0, 0, s * sy, 0, s * cy, 0, s_pl[0], s_pl[1], s_pl[2], 1};
    const float t = (float)fmod(time, 1000.0); const float fl = fminf(2.2f, 0.35f + 0.65f * ::g_fireBoost1195) * s_pl[5] * (0.86f + 0.07f * sinf(t * 7.9f) * sinf(t * 3.3f + 0.7f) + 0.05f * sinf(t * 17.3f + 1.1f) + 0.03f * sinf(t * 29.f));
    GLint pp = 0, pv = 0, at = 0; glGetIntegerv(GL_CURRENT_PROGRAM, &pp); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &pv); glGetIntegerv(GL_ACTIVE_TEXTURE, &at); const GLboolean cull = glIsEnabled(GL_CULL_FACE), bl = glIsEnabled(GL_BLEND);
    glUseProgram(s_prog); glUniformMatrix4fv(u_vp, 1, GL_FALSE, vp); glUniformMatrix4fv(u_m, 1, GL_FALSE, M); glUniform1i(u_b, 0); glUniform1i(u_e, 1); glUniform1f(u_t, t); glBindVertexArray(s_vao);
    auto bind = [&](int b, int e) { glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, e >= 0 && e < (int)s_tex.size() ? s_tex[e] : 0); glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, b >= 0 && b < (int)s_tex.size() ? s_tex[b] : 0); };
    glDisable(GL_CULL_FACE);
    // the grate and the logs (solid, lit by the fire, the logs' embers glow), then the ashes (alpha)
    glDisable(GL_BLEND); glDepthMask(GL_TRUE); glUniform1i(u_mode, 0);
    for (int m = 1; s_dark1151 != 1 && m <= 2 && m < (int)s_mesh.size(); m++) { const Mesh& x = s_mesh[m]; bind(x.tex, x.etex); glUniform4fv(u_col, 1, x.col); glUniform4f(u_k, 0.80f * fl, x.etex >= 0 ? 1.0f * fl : 0.f, 0.f, 0.f);   /* MPVR_FIRE_DIM_DEV1426 */ glDrawElements(GL_TRIANGLES, (GLsizei)x.count, GL_UNSIGNED_INT, (void*)(size_t)(x.first * 4)); }
    glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE); glDepthMask(GL_FALSE);
    if (s_dark1151 != 1 && !s_mesh.empty()) { const Mesh& x = s_mesh[0]; bind(x.tex, -1); glUniform4fv(u_col, 1, x.col); glUniform4f(u_k, 1.0f * fl, 0.f, 0.f, 0.f); glDrawElements(GL_TRIANGLES, (GLsizei)x.count, GL_UNSIGNED_INT, (void*)(size_t)(x.first * 4)); }
    // the glow: the firebox's back wall and floor, added (the house has no light of its own for it)
    glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE); glUniform1i(u_mode, 2);
    { const float W = 1.36f, H = 0.70f; const float G[16] = {W, 0, 0, 0, 0, H, 0, 0, 0, 0, 1, 0, s_pl[0] - W * 0.5f, -1.56f, -8.955f, 1}; glUniformMatrix4fv(u_m, 1, GL_FALSE, G); glUniform4f(u_k, 0.055f * fl, 0.f, 1.0f, 2.6f); glBindVertexArray(0); }
    static GLuint qv = 0, qb = 0; if (!qv) { static const float Q[] = {0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 1, 0, 0, 0, 1, 1, 1, 0, 1, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 1, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1}; GLint p0 = 0; glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &p0);
        glGenVertexArrays(1, &qv); glBindVertexArray(qv); glGenBuffers(1, &qb); glBindBuffer(GL_ARRAY_BUFFER, qb); glBufferData(GL_ARRAY_BUFFER, sizeof Q, Q, GL_STATIC_DRAW); glEnableVertexAttribArray(0); glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 32, (void*)0); glEnableVertexAttribArray(1); glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 32, (void*)12); glEnableVertexAttribArray(2); glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 32, (void*)20); glBindVertexArray((GLuint)p0); }
    if (s_dark1151 != 2) {   /* MPVR_FIRE_DARK_1148: the firebox's inside dark (opaque, 1 cm in front of the house's bright firebox), then the faint glow */
        GLfloat gk[4]; glGetUniformfv(s_prog, u_k, gk); GLfloat gm[16]; glGetUniformfv(s_prog, u_m, gm);
        glDisable(GL_BLEND); glDepthMask(GL_TRUE); glUniform1i(u_mode, 3); glBindVertexArray(qv); const float W = 1.36f, H = 0.75f, x0 = s_pl[0] - W * 0.5f, zb = -8.945f, zf = s_pl[2] + 0.40f;
        {   /* MPVR_FIRE_GLASS_1152: the glass doors in the opening, then their frame */
            const float gy = -1.4135f, gh = 0.66f, zg = zf + 0.005f; glEnable(GL_BLEND); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ZERO, GL_ONE); glDepthMask(GL_FALSE);
            { const float G[16] = {W, 0, 0, 0, 0, gh, 0, 0, 0, 0, 1, 0, x0, gy, zg, 1}; glUniformMatrix4fv(u_m, 1, GL_FALSE, G); glUniform4f(u_k, 0.25f * fl, 0.70f, 0.f, 0.f); glDrawArrays(GL_TRIANGLES, 0, 6); }
            glDisable(GL_BLEND); glDepthMask(GL_TRUE); const float b = 0.025f, zr = zg + 0.004f;
            const float R[5][4] = {{x0, gy, W, b}, {x0, gy + gh - b, W, b}, {x0, gy, b, gh}, {x0 + W - b, gy, b, gh}, {x0 + W * 0.5f - b * 0.5f, gy, b, gh}};
            for (const auto& r : R) { const float G[16] = {r[2], 0, 0, 0, 0, r[3], 0, 0, 0, 0, 1, 0, r[0], r[1], zr, 1}; glUniformMatrix4fv(u_m, 1, GL_FALSE, G); glUniform4f(u_k, 0.f, 0.f, 0.f, 0.f); glDrawArrays(GL_TRIANGLES, 0, 6); }
            static double lgg; if (time - lgg > 30.0 || time < lgg) { lgg = time; LOG("MPVR_FIRE_GLASS_1152: dark glass doors on the firebox (the inside is not filled)"); } }
        glEnable(GL_BLEND); glBlendFuncSeparate(GL_ONE, GL_ONE, GL_ZERO, GL_ONE); glDepthMask(GL_FALSE); glUniform1i(u_mode, 2); glUniformMatrix4fv(u_m, 1, GL_FALSE, gm); glUniform4f(u_k, gk[0] * 0.5f, gk[1], gk[2], gk[3]);
        static double ld; if (time - ld > 30.0 || time < ld) { ld = time; LOG("MPVR_FIRE_DARK_1148: the firebox's inside dark, the fire burns"); } }
    if (s_dark1151 != 1) { glBindVertexArray(qv); glDrawArrays(GL_TRIANGLES, 0, 6); }   // the back wall (x, y)
    if (s_dark1151 != 1) { const float D = 0.80f, W = 1.40f; const float G[16] = {W, 0, 0, 0, 0, 0, -D, 0, 0, 1, 0, 0, s_pl[0] - W * 0.5f, -1.4135f, s_pl[2] + D * 0.5f, 1}; glUniformMatrix4fv(u_m, 1, GL_FALSE, G); glUniform4f(u_k, 0.02f * fl, 0.f, 1.25f, 3.0f); glDrawArrays(GL_TRIANGLES, 0, 6); }   // the floor (x, z)
    // the flame: this frame's mesh (64 at 30 fps), added on top
    glBindVertexArray(s_vao); glUniformMatrix4fv(u_m, 1, GL_FALSE, M); glUniform1i(u_mode, 1);
    if (s_dark1151 != 1 && s_mesh.size() > 3) { const int nf = (int)s_mesh.size() - 3; const int f = (int)(fmod(time, 1000.0) * 30.0) % nf; const Mesh& x = s_mesh[3 + f]; bind(x.tex, x.etex); glUniform4fv(u_col, 1, x.col); glUniform4f(u_k, fl, 0.f, 0.f, 0.f);
        glDrawElements(GL_TRIANGLES, (GLsizei)x.count, GL_UNSIGNED_INT, (void*)(size_t)(x.first * 4)); }
    { static double lt; if (time - lt > 30.0 || time < lt) { lt = time; LOG("MPVR_FIRE_DEV1425 + MPVR_FIRE_REAL_1145 (fire colours, no white): fire drawn (frame %d of %d, glow %.2f)", (int)(fmod(time, 1000.0) * 30.0) % std::max(1, (int)s_mesh.size() - 3), (int)s_mesh.size() - 3, fl); } }
    glDepthMask(GL_TRUE); glBlendFuncSeparate(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA, GL_ONE, GL_ONE_MINUS_SRC_ALPHA); if (!bl) glDisable(GL_BLEND); if (cull) glEnable(GL_CULL_FACE);
    glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, 0); glActiveTexture((GLenum)at); glBindVertexArray((GLuint)pv); glUseProgram((GLuint)pp); }
}  // namespace fire1425
