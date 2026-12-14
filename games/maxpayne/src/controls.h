// The controller mapping (see controls.cpp).
#pragma once

bool grip_rule();            // AIM WITH = CONTROLLER (GRIP) is in effect: a gun fires only while its grip is held
int aim_hand();              // the controller that holds the gun: 0 left, 1 right (WEAPON HAND; the sticks keep their jobs either way)
bool grip_held(int hand);    // 0 left, 1 right
float trigger_value(int axis);   // the left (4) or right (5) trigger, 0..1
float fire_value(int axis);      // the trigger as a shot: 0 while its grip is required and not held
void controls_install();     // hooks the game's gamepad queries
