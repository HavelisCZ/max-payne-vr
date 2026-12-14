#pragma once
#include <cstdint>
// MPVR_NO_LOWPOLY_HANDS_DEV1471: the low-poly UltimateXR hands are out of mpvr (empty arrays; FPS ARMS / MAX BODY draw the hands).
namespace realhand_data {
struct Vertex { int16_t position[4][3]; uint8_t color[3]; };
static constexpr unsigned leftVertexCount=0;
static constexpr unsigned leftIndexCount=0;
static const Vertex leftVertices[1]={};
static const uint16_t leftIndices[1]={0};
static constexpr unsigned rightVertexCount=0;
static constexpr unsigned rightIndexCount=0;
static const Vertex rightVertices[1]={};
static const uint16_t rightIndices[1]={0};
} // namespace realhand_data
