// Stand-in: this module is still in development and is not part of the public source. The entry points do nothing, so the rest builds and runs.
/* the rigid body physics of objects and hands: jp1306_ok() says no, the older code runs */
extern "C" {
int jp1306_ok() { return 0; }
void jp1306_palm(int s, const float* sph, int n) {  }
void jp1307_hand(int wi, int s, int vis, const float* palmM, const float* caps, int n, float dt) {  }
void jp1306_hand(int s, int vis, const float* palmM, const float* caps, int n, float dt) {  }
int jp1307_add(int wi, int i, const float* M, const float* boxes, int nb, const float* v, const float* w, float mass, int ign, int mat) { return 0; }
int jp1306_item_add(int i, const float* M, const float* c, const float* ex, const float* ey, const float* h, const float* v, const float* w, float mass, int ign) { return 0; }
void jp1307_remove(int wi, int i) {  }
void jp1306_item_remove(int i) {  }
int jp1307_has(int wi, int i) { return 0; }
int jp1306_item_has(int i) { return 0; }
void jp1307_floor(int wi, int i, float x, float yTop, float z) {  }
void jp1306_floor(int i, float x, float yTop, float z) {  }
void jp1307_step(int wi, float dt) {  }
void jp1306_step(float dt) {  }
int jp1307_get(int wi, int i, float* M, float* v, float* w) { return 0; }
int jp1306_item_get(int i, float* M, float* v, float* w) { return 0; }
float jp1307_hand_dist(int wi, int s, const float* p) { return 1e9f; }
float jp1307_pen(int wi, int i) { return 0; }
float jp1307_gap(int wi, int i) { return 1e9f; }
void jp1308_hand_make(int s, int n, float r) {  }
void jp1308_hand_pose(int s, const float* local, int n) {  }
void jp1308_hand_place(int wi, int s, int vis, const float* F, const float* world, int n, float dt) {  }
float jp1308_hand_dist(int wi, int s, const float* p) { return 1e9f; }
int jp1309_ghosts(int wi, int i) { return 0; }
void jp1309_snap_dir(const char* d) {  }
int jp1309_snap_busy() { return 0; }
void jp1309_hand_set(int wi, int s, const float* pq) {  }
int jp1309_rail_begin(int i, const float* G, const float* Mt, const float* ax, float lo, float hi, float fric) { return 0; }
void jp1309_rail_move(int i, const float* G, float dt) {  }
float jp1309_rail_pos(int i, float* vel) { return 0; }
int jp1309_rail_on(int i) { return 0; }
void jp1309_rail_end(int i) {  }
void jp1309_ign_add(int wi, int i, int bits) {  }
int jp1309_rail_end_fwd(int i) { return 0; }
void jp1309_ghost_on(int on) {  }
void jp1309_item_xform(int wi, int i, const float* D) {  }
void jp1312_item_set(int wi, int i, const float* M, const float* v) {  }
}
