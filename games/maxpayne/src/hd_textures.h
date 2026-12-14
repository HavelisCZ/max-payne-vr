#pragma once
// The panel edits the requested setting. The running game uses a startup snapshot.
namespace hd_textures {
extern float requested;
void start();
bool active();
bool pending();
bool unavailable();
}
