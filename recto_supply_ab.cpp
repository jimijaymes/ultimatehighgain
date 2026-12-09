#define UHG_ISOLATION
#include "Amp.h"
#include <iostream>
#include <complex>
#include <array>
#include <chrono>
using namespace uhg;
int main(){
constexpr double fs=48000.,pi=3.141592653589793;
std::cout<<"voice,spongy,tube,gain,master,input_vrms,hz,pre_rms,pre_thd,out_rms,out_thd,main,screen,pi_rail,c,d,e,road_a,road_b,road_c,stage0_i,stage1_i,stage2_i,stage3_i,follower_i,us_sample\n";
for(auto voice:{RectoVoice::EarlyOrange,RectoVoice::EarlyRed,RectoVoice::MultiOrangeVintage,RectoVoice::MultiWattModern,RectoVoice::RoadKing3Vintage,RectoVoice::RoadKing4Modern})
for(bool sp:{false,true})for(bool tr:{false,true})for(double gain:{.25,.5,.85})for(double master:{.25,.75})for(double input:{.05,.2})for(double f:{100.,1000.,4000.}){
 Engine e;e.controls.preamp=PreampModel::DualRectifier;e.controls.rectoVoice=voice;e.controls.spongy=sp;e.controls.tubeRect=tr;e.controls.gain=gain;e.controls.master=master;e.controls.linkPower=true;e.prepare(fs);
 for(int j=0;j<48000;++j)e.step(0.);
 std::array<std::complex<double>,6> h{},p{};double ss=0,ps=0;
 auto start=std::chrono::steady_clock::now();
 for(int j=0;j<9600;++j){double t=2*pi*f*j/fs;double y=e.step(input*std::sqrt(2.)/5.493063*std::sin(t));double v=e.auditPreampVolts;if(j>=4800){ss+=y*y;ps+=v*v;for(int k=1;k<=5;++k){auto z=std::polar(1.,-k*t);h[k]+=y*z;p[k]+=v*z;}}}
 auto us=std::chrono::duration<double,std::micro>(std::chrono::steady_clock::now()-start).count()/9600.;
 auto thd=[](const auto& h){double d=0;for(int k=2;k<=5;++k)d+=std::norm(h[k]);return std::sqrt(d)/std::max(1e-15,std::abs(h[1]));};
 auto &a=e.preamp;
 std::cout<<int(voice)<<','<<sp<<','<<tr<<','<<gain<<','<<master<<','<<input<<','<<f<<','<<std::sqrt(ps/4800)<<','<<thd(p)<<','<<std::sqrt(ss/4800)<<','<<thd(h)<<','<<e.supply<<','<<e.screen<<','<<e.piSupplyNode<<','<<a.rectoHT.c<<','<<a.rectoHT.d<<','<<a.rectoHT.e<<','<<a.roadHT.voltage[1]<<','<<a.roadHT.voltage[2]<<','<<a.roadHT.voltage[3];
 for(int k=0;k<4;++k)std::cout<<','<<a.stages[k].lastCurrent;
 std::cout<<','<<a.rectoFollowerCurrent<<','<<us<<'\n';
}}
