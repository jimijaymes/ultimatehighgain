#pragma once
#include <algorithm>
#include <array>
#include <cmath>

namespace uhg {
struct CabMixSettings {
 float panA=-100,levelA=0,panB=100,levelB=0;
};

class CabinetMix {
 using Matrix=std::array<float,4>;
 static constexpr Matrix identity{1,0,0,1};
 Matrix current=identity,target=identity,step{};
 CabMixSettings last{};
 int ramp=1,remaining=0;
 bool ready=false;
 static void gains(float pan,float db,float& left,float& right){
  const float g=db<=-60.f?0.f:std::pow(10.f,db*.05f);
  if(pan<=-100.f){left=g;right=0;return;}
  if(pan>=100.f){left=0;right=g;return;}
  const float angle=(pan+100.f)*.007853981633974483f;
  left=g*std::cos(angle);right=g*std::sin(angle);
 }
public:
 void prepare(double rate){ramp=std::max(1,int(std::round(rate*.020)));reset();}
 void reset(){ready=false;remaining=0;}
 void process(float* l,float* r,int n,CabMixSettings s){
  if(!ready||s.panA!=last.panA||s.levelA!=last.levelA||s.panB!=last.panB||s.levelB!=last.levelB){
   last=s;
   gains(s.panA,s.levelA,target[0],target[1]);
   gains(s.panB,s.levelB,target[2],target[3]);
   if(!ready){current=target;ready=true;}
   else{
    remaining=ramp;
    for(int j=0;j<4;j++)step[j]=(target[j]-current[j])/ramp;
   }
  }
  if(!remaining&&current==identity)return;
  for(int i=0;i<n;i++){
   if(remaining){
    if(--remaining==0)current=target;
    else for(int j=0;j<4;j++)current[j]+=step[j];
   }
   const float a=l[i],b=r[i];
   l[i]=current[0]*a+current[2]*b;
   r[i]=current[1]*a+current[3]*b;
  }
 }
};
}
