// Developer diagnostics (see devtrace.cpp). All of it is off unless developer mode is on.
#pragma once
#include <GLES3/gl3.h>

extern int g_traceFrames;   // frames of draw-call tracing still to log (`debug.mpvr.gltrace`)
extern bool g_eyeShot;      // dump the next eye renders (`debug.mpvr.eyeshot`)

void dump_bmp(const char* name, int step = 1, GLuint fbo = 0);   // the picture (or `fbo`) as a BMP in the game's folder; step 4 = quarter size
void dump_eye_bmp(int eye, GLuint fbo, const char* sfx = "");

// What only the port can say: a line about the game's state for `debug.mpvr.bt`, and one when `debug.mpvr.shot` grabs a frame. Both optional.
struct TraceHooks { void (*log_state)(); void (*on_shot)(); };
void trace_set_hooks(const TraceHooks& h);
void trace_log_matrices(int draws);  // log WorldToView/ObjToWorld for the next `draws` draws of a running draw trace

void trace_install_gl();             // GL shadow state (textures, uniforms, buffers, shaders)
void trace_file_access();            // logs failed file opens (all of them with `debug.mpvr.trace 1`)
void trace_poll();                   // once per presented frame: the `debug.mpvr.*` triggers
void trace_draw(GLenum mode, GLsizei count, GLenum type, const void* idx);   // before a draw while g_traceFrames > 0
void trace_after_draw();
void trace_frame_end();              // at the swap
