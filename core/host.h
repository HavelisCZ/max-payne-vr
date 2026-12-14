// Interface between the game layer (game.cpp) and the OpenXR host (main.cpp).
#pragma once
#include <GLES3/gl3.h>
#include <stdint.h>

// Quest controllers presented as a gamepad, using the button bits and axis numbering the game expects.
// Buttons: 0x1 cross, 0x2 circle, 0x4 square, 0x8 triangle, 0x10 start, 0x20 select, 0x40 L1, 0x80 R1,
//          0x100 up, 0x200 down, 0x400 left, 0x800 right.
// Axes: 0 lx, 1 ly (down is positive), 2 rx, 3 ry (down is positive), 4 L2 (0..1), 5 R2 (0..1).
struct HostInput {
    bool connected;
    uint32_t buttons;
    float axes[6];
    bool recenter;  // left thumbstick click (the game port acts on a 0.8 s hold): put the virtual screen and the world view back in front of the user
};

// Creates the swapchain the game's picture is presented through (XR session must already exist).
bool host_game_init(int width, int height);

// Starts the next XR frame. Blocks while the headset is not ready (the game is effectively paused).
// Returns false when the app is being closed.
bool host_game_frame_begin();

// Copies `game_texture` (RGBA8, gamma-encoded colours) onto the virtual screen and submits the frame.
// With has_world the frame also carries the stereo world views rendered through host_stereo_*, and the game texture
// becomes a transparent overlay (its alpha channel is used) in front of them.
void host_game_frame_end(GLuint game_texture, bool has_world);

// ---- stereo world rendering -------------------------------------------------------------------------

// One eye's view of the frame, in OpenXR conventions (right-handed, y up, -z forward) in the host's LOCAL space.
// The frustum is symmetric: tan of the half angles, wide enough to cover the eye's real field of view.
struct HostStereoEye {
    float pos[3];
    float quat[4];  // x, y, z, w
    float tanX, tanY;
};
// A hand's aim pose (the direction the controller points: -z forward), OpenXR conventions, LOCAL space.
struct HostHand {
    bool valid;
    float pos[3];
    float quat[4];
};
struct HostStereoFrame {
    bool valid;
    HostStereoEye eye[2];
    HostHand hand[2];  // 0 = left, 1 = right
};

// Creates the per-eye swapchains (RGBA8, sRGB-encoded, the game writes gamma-encoded colours into them) of at least
// width x height pixels. Only the lower-left width x height part of each image is used and submitted.
bool host_stereo_init(int width, int height);

// The views located for the frame opened by the last host_game_frame_begin().
bool host_stereo_frame(HostStereoFrame* out);

// Acquires the eye's swapchain image for rendering (returns its GL texture, 0 on failure); release when done.
GLuint host_stereo_acquire(int eye);
bool host_stereo_array();
// Quest 7.7 APPLICATION SPACEWARP (XR_FB_space_warp): the game renders at half rate, the runtime makes the frames between from the motion vectors + depth.
extern int g_hostSpaceWarp;   // 1 = on (settings)
bool host_sw_begin(GLuint* mvTex, GLuint* depthTex, int* w, int* h);   // the two 2-layer images of this frame (motion vectors RGBA16F, depth 24-bit); false = off / not supported
void host_sw_end(float nearZ, float farZ, const float* deltaPose);   // released; deltaPose = x y z qx qy qz qw: how the app space moved since the last frame (locomotion)   // Quest 7.6: one swapchain with 2 layers (layer = eye): acquire(0) and acquire(1) give the same GL_TEXTURE_2D_ARRAY
extern bool g_hostStereoArray;   // set by the game before the host creates the eye images (game_render_size)
void host_stereo_release(int eye);

// Moves the virtual screen back in front of the user.
void host_recenter_screen();

// Latest controller state, sampled at host_game_frame_begin().
void host_get_input(HostInput* out);

// Controller haptics (both hands): the game's vibration requests, duration in milliseconds.
void host_haptic(int milliseconds);
void host_haptic_tick(int hand, float milliseconds, float amplitude);   // DEV651: one hand, a short high tick, its own strength

// HUD pane over the stereo world: distance (m), width (m) and whether it follows the head heading.
void host_set_hud(float distance, float width, bool follow);

// Floating options panel: RGBA8 pixels (top row first). When `visible` it is shown in front of the user (placed where the head
// points when it opens); `changed` says the pixels differ from the previous call.
void host_panel(bool visible, const uint32_t* pixels, int width, int height, bool changed);
void host_panel_set(float width, float distance, float height);   /* DEV1005 */
bool host_text_layer(void (*draw)(), const float* centre, float yaw, float width, float height, int pw, int ph);   /* MPVR_CREDITS_LAYER_1108: one quad layer over the picture, drawn by the port each frame (straight alpha); null = off */
void host_panel_big(bool big);   /* DEV939: the mode choice panel 2.2 m wide, 1.7 m away */

// True once after the system recentered the view (long press of the Meta button): references to the old origin are stale.
bool host_take_recenter_event();
/* nova783 MPVR_HANDTRACK (XR_EXT_hand_tracking, XR_META_simultaneous_hands_and_controllers; PC host win_handtrack.h, Quest: stubs)
   caps bits: 1 runtime lists hand tracking, 2 the system supports it, 4 lists simultaneous, 8 system supports simultaneous, 16 simultaneous on, 32 live test saw a controller + the other hand tracked */
int host_ht_caps();
bool host_ht_joints(int hand, float* pos78, float* quat104, float* rad26, int* tracked);   // 26 joints (XrHandJointEXT order) in the tracking space
void host_ht_mode(int hand, int mode);   // 0 controller, 1 the tracked hand drives that hand's pose, grip and trigger
void host_ht_want_sim(bool on);
void host_ht_offset(int hand, const float* off7);   // the controller grip in the palm grip frame (pos xyz, quat xyzw)
bool host_ht_emulated(int hand);
bool host_ht_freeze(int hand, bool on);   // keep that hand's controller grip where it is now (the held thing stays, grip held, trigger 0)
bool host_ht_capture(int hand, float* off7);   // the frozen grip in the frame of the tracked palm now
bool host_thumbrest(int hand);   // DEV439: the thumb on the controller's touch rest (0 left, 1 right)
float host_grip_value(int hand);   // DEV400: the grip squeezed 0..1 (0 left, 1 right)

// Makes the host's GL context current on the calling thread (on = true) or releases it from this thread. For a game that renders on its own thread
// and asks for the GL context there: the context can only be current on one thread, so it moves. Additive: nothing calls this unless a port does.
bool host_egl_make_current(bool on);

// Tells the host which eye poses (and fields of view) the next stereo world picture was rendered for, when they are not the frame's located views
// (a game that renders a frame or two behind them): the compositor then corrects for the difference to the latest pose, which removes the turning lag.
// The poses given apply to the picture of this frame only (host_game_frame_end clears them): call it every frame that has a stereo world, or with nullptr; not calling
// it = the located views of the frame, as before. Additive.
void host_set_world_poses(const HostStereoFrame* f);

// Where the right controller points on the virtual screen (u, v in 0..1, v downwards); false when it points elsewhere. For games driven by touch: send a tap
// at (u * width, v * height). Computed once per frame at host_game_frame_begin(). Additive.
bool host_pointer(float* u, float* v);
bool host_panel_pointer(float* u, float* v);   // DEV341: where the right controller ray hits the open options panel (u, v 0..1, v down)

// The eye image size the runtime recommends for this headset (the panel's native density; Quest 3: 2064 x 2208). False when there is no XR session yet
// (headless runs); valid once the host has initialised OpenXR, so a port can ask for it from game_render_size(). Additive.
bool host_recommended_eye_size(int* width, int* height);
