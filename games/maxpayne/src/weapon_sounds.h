#pragma once
// MPVR CZ v0.9.3: WEAPON SOUNDS ORIGINAL / NEW. The panel edits `requested`; the running game uses the choice made at start.
namespace weapon_sounds {
extern float requested;   // 0 = ORIGINAL, 1 = NEW (saved as "weaponsounds", applied at the next start)
void start();             // once, after the settings are loaded and before the game initialises its audio
bool pending();           // the saved choice differs from what this run uses: restart needed
bool unavailable();       // NEW was chosen but could not be applied: the original sounds are playing
}
