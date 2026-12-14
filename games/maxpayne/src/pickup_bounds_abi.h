#pragma once
struct PickupBoundsABI {const char* name;unsigned char bytes[16];};
static const PickupBoundsABI kPickupBoundsABI[]={
{"_ZN12P_BaseObject28calculateObjectToWorldMatrixEv",{255,195,0,209,243,83,0,169,245,91,1,169,247,123,2,169}},
{"_ZN12P_BaseObject17getBoundingBoxMinEv",{255,67,0,209,243,123,0,169,243,3,0,170,1,24,66,121}},
{"_ZN12P_BaseObject17getBoundingBoxMaxEv",{255,67,0,209,243,123,0,169,243,3,0,170,1,24,66,121}},
{"_ZN3KF218KF_ObjectAnimation17getBoundingBoxMinEv",{2,148,72,57,98,0,0,52,0,176,8,145,192,3,95,214}},
{"_ZN3KF218KF_ObjectAnimation17getBoundingBoxMaxEv",{2,148,72,57,98,0,0,52,0,224,8,145,192,3,95,214}},
{"_ZN3KF218KF_VertexAnimation17getBoundingBoxMinEv",{255,67,0,209,243,123,0,169,243,3,0,170,240,238,255,151}},
{"_ZN3KF218KF_VertexAnimation17getBoundingBoxMaxEv",{255,67,0,209,243,123,0,169,243,3,0,170,210,238,255,151}},
{"_ZN3KF222KF_ObjectAnimationLODs17getBoundingBoxMinEv",{255,67,0,209,1,0,128,82,243,123,0,169,243,3,0,170}},
{"_ZN3KF222KF_ObjectAnimationLODs17getBoundingBoxMaxEv",{255,67,0,209,1,0,128,82,243,123,0,169,243,3,0,170}},
{"_ZN3KF222KF_VertexAnimationLODs17getBoundingBoxMinEv",{255,67,0,209,243,123,0,169,243,3,0,170,90,249,255,151}},
{"_ZN3KF222KF_VertexAnimationLODs17getBoundingBoxMaxEv",{255,67,0,209,243,123,0,169,243,3,0,170,72,249,255,151}},
};
