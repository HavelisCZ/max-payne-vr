// Generated from the stock KF2 vertices and complete node transforms. No meshes/textures copied.
#pragma once
namespace ammo_mesh_bounds {
struct Box{int weaponId;float lo[3],hi[3];};
static const Box boxes[]={
{3,{-0.099999994f,4.99982503e-05f,-0.0881371911f},{0.099999994f,0.296032303f,0.0500000053f}}, // ammo_beretta
{10,{-0.099999994f,4.99981158e-05f,-0.137268759f},{0.099999994f,0.265501344f,0.0805974508f}}, // ammo_coltcommando
{5,{-0.11806982f,4.99970274e-05f,-0.10916561f},{0.120272785f,0.214434958f,0.0779765029f}}, // ammo_deserteagle
{8,{-0.0522429533f,4.99981938e-05f,-0.0930622603f},{0.0515178777f,0.375669771f,0.0512931509f}}, // ammo_ingram
{11,{-0.0977999941f,7.49934058e-05f,-0.0991142088f},{0.0977999941f,0.240638936f,0.0992607573f}}, // ammo_jackhammer
{14,{-0.125f,4.9995409e-05f,-0.124999999f},{0.125f,0.150049996f,0.125000006f}}, // ammo_m79
{7,{-0.11806982f,4.99970274e-05f,-0.109165608f},{0.120272785f,0.250679335f,0.0779765029f}}, // ammo_shotgun
{15,{-0.0654261261f,4.99968929e-05f,-0.0835415347f},{0.0689094737f,0.230648852f,0.0605290797f}}, // ammo_sniper
};
inline const Box* find(int id){for(const auto& b:boxes)if(b.weaponId==id)return &b;return nullptr;}
}
