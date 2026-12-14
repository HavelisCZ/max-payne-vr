#pragma once
// MPVR_NO_WATCH_DEV1470: the wristwatch is out of mpvr: only the wrist numbers the sleeve / wrist panel use, no watch model.
namespace vrwatch_model {
struct Vertex { float p[3], n[3]; };
static constexpr float dialRadius=1.993983501e-02f;
static constexpr float dialCenter[3]={-9.661502214e-04f,3.753494329e-02f,8.703638064e-02f};
static constexpr float wristCenter[2]={3.500000000e-04f,1.450000000e-03f};
static constexpr float wristRadii[2]={2.865000000e-02f,2.175000000e-02f};
static constexpr float sleeveStart=1.161727292e-01f;
static const Vertex caseVertices[1]={};
static const unsigned short caseIndices[1]={0};
static constexpr unsigned caseIndexCount=0;
static const Vertex strapVertices[1]={};
static const unsigned short strapIndices[1]={0};
static constexpr unsigned strapIndexCount=0;
static const Vertex glassVertices[1]={};
static const unsigned short glassIndices[1]={0};
static constexpr unsigned glassIndexCount=0;
}
