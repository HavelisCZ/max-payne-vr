#pragma once
namespace hold_reanchor {
inline bool at_handle(const float position[3],const float from[3][3],const float fromPos[3],const float to[3][3],const float toPos[3],const float gripOffset[3],float reach){
 float d2=0;
 for(int k=0;k<3;k++){
  const float handle=fromPos[k]+position[0]*from[0][k]+position[1]*from[1][k]+position[2]*from[2][k];
  const float hand=toPos[k]+gripOffset[0]*to[0][k]+gripOffset[1]*to[1][k]+gripOffset[2]*to[2][k];
  const float d=handle-hand;d2+=d*d;
 }
 return reach>0&&d2<=reach*reach;
}
// Preserve world pose while changing the tracked hand that carries it.
inline void transfer(float relative[9],float position[3],const float from[3][3],const float fromPos[3],const float to[3][3],const float toPos[3]){
 float world[9],point[3];
 for(int a=0;a<3;a++)for(int k=0;k<3;k++)world[a*3+k]=relative[a*3]*from[0][k]+relative[a*3+1]*from[1][k]+relative[a*3+2]*from[2][k];
 for(int k=0;k<3;k++)point[k]=fromPos[k]+position[0]*from[0][k]+position[1]*from[1][k]+position[2]*from[2][k];
 for(int a=0;a<3;a++)for(int b=0;b<3;b++)relative[a*3+b]=world[a*3]*to[b][0]+world[a*3+1]*to[b][1]+world[a*3+2]*to[b][2];
 for(int b=0;b<3;b++)position[b]=(point[0]-toPos[0])*to[b][0]+(point[1]-toPos[1])*to[b][1]+(point[2]-toPos[2])*to[b][2];
}
}
