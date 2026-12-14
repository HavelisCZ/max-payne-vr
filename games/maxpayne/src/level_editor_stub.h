// Stand-in: this module is still in development and is not part of the public source. The entry points do nothing, so the rest builds and runs.
float g_edActive, g_edModel, g_edScale = 1.f, g_edHeightMm, g_edSnap = 1.f, g_edAmount = 1.f, g_edPattern, g_edGap = 5.f, g_edRows = 3.f, g_edLiquid = 1.f, g_edFill = 60.f;
bool gun_editor_active() { return false; }
int gun_editor_batch(int, int*, int*, const float**, int*, const float**, int*) { return 0; }
unsigned gun_editor_serial() { return 0; }
float gun_editor_model_height(int) { return 0.f; }
int gun_editor_liquid(int, const float**, int*, float*) { return 0; }
const float* gun_editor_w2t(float*) { return nullptr; }
void gun_editor_button(int) {}
void gun_editor_save() {}
void gun_editor_reset() {}
static void prop_segment(const float*, const float*) {}
static void prop_shot(const float*, const float*) {}
void gun_editor_undo() {}
int gun_editor_model_count() { return 0; }
const float* gun_editor_verts(int, int* count) { *count = 0; return nullptr; }
float gun_editor_model_extent(int) { return 1.f; }
void gun_editor_select(int) {}
int gun_editor_selected() { return 0; }
