#pragma once
// MPVR v17.5 - safe calibration angles in degrees, LOCAL controller Z axis.
// Adjust these two values ONLY if default alignment needs another test.
// Default neutral pose: left +90, right -90 (reversed direction after Quest test).
// 0 on both sides restores the exact original v17.1 alignment.
namespace vrhands_calibration {
static constexpr float LEFT_ROLL_DEG = 90.0f;
static constexpr float RIGHT_ROLL_DEG = -90.0f;
}
