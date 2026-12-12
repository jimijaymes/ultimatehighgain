#pragma once
#include "Preamp.h"
namespace uhg {
struct VintageControls {
 bool enabled=false,shared=false,masterBypass=true,fifty=false;
 int coupling=0,bright=9,mixer=2,peaker=3,v2=1,stack=0,boost=0,midPot=0,nfb=3,presence=0;
};
struct VintagePreamp {
 AC50Triode tri[2],driver;ToneStack tone;
 double inputGrid[2]{},sharedCath=0.,coupling[2]{},brightHist=0.,peakHist=0.,mixGrid=0.,followerDC=0.,current=0.,rail1=0.,rail2=0.;
 bool ready=false,sharedActive=false;
 double process(double input,double supply,double dt,double normal,double bright,double bass,double mid,double treble,double master,const VintageControls& c){
 if(!ready||sharedActive!=c.shared){*this=VintagePreamp{};ready=true;sharedActive=c.shared;rail2=std::max(50.,supply-25.);rail1=std::max(50.,rail2-20.);}
 const double g=1./10000.,cap=50e-6/dt,A=cap+2*g,B=cap+g,r1=cap*rail2+g*supply-driver.current-current,r2=cap*rail1-tri[0].current-tri[1].current;
 rail2=std::max(50.,(B*r1+g*r2)/(A*B-g*g));rail1=std::max(50.,(A*r2+g*r1)/(A*B-g*g));
 double plate[2]{};
 for(int j=0;j<2;++j){double rk=j?2700.:820.,ck=j?680e-9:330e-6,tau=68000.*nominalTriodeMiller(100000.,c.shared?1640.:rk,ck);inputGrid[j]+=dt/(dt+tau)*(input-inputGrid[j]);tri[j].useKoren=true;if(!c.shared)plate[j]=tri[j].process(inputGrid[j],rail1,dt,rk,ck);}
 if(c.shared){
 double gc=250e-6/dt,gr=1./820.,lo=0.,hi=rail1;
 if(sharedCath==0.){for(int k=0;k<32;++k){double v=(lo+hi)*.5,i=tri[0].solveCurrent(0.,rail1,v,100000.,0.,.001);if(2*i>v*gr)lo=v;else hi=v;}sharedCath=(lo+hi)*.5;}
 lo=0.;hi=rail1;double v=sharedCath;
 for(int k=0;k<32;++k){v=(lo+hi)*.5;double i=0.;for(int j=0;j<2;++j){tri[j].current=tri[j].solveCurrent(inputGrid[j],rail1,v,100000.,0.,tri[j].current);i+=tri[j].current;}if(i>gr*v+gc*(v-sharedCath))lo=v;else hi=v;}
 sharedCath=v;for(int j=0;j<2;++j)plate[j]=rail1-100000.*tri[j].current;
 }
 constexpr double cc[]={2.2e-9,4.7e-9,10e-9,22e-9},bc[]={0,47e-12,100e-12,220e-12,270e-12,470e-12,680e-12,1e-9,2.2e-9,4.7e-9,5e-9},mr[]={270000.,300000.,470000.},pk[]={0.,270e-12,470e-12,500e-12},ck2[]={0.,680e-9,4.7e-6,330e-6};
 double pos[]={audioPot(normal),audioPot(bright)},gg[2],hh[2],cg[2],source[2],topG[2],topH[2],botG[2],mixG[2],mixH[2],rs[2];
 // Norton reduction of the two coupling capacitors, volume tracks and mixer branches.
 for(int j=0;j<2;++j){cg[j]=(j?cc[std::clamp(c.coupling,0,3)]:22e-9)/dt;if(coupling[j]==0.)coupling[j]=plate[j];source[j]=plate[j]-coupling[j];double cb=j?bc[std::clamp(c.bright,0,10)]/dt:0.;topG[j]=1./std::max(1.,1e6*(1-pos[j]))+cb;topH[j]=cb*brightHist;rs[j]=nominalTriodeSource(100000.,j?2700.:820.,1e-6)+1./cg[j];double a=1./rs[j];gg[j]=a*topG[j]/(a+topG[j]);hh[j]=(a*source[j]+topH[j])*topG[j]/(a+topG[j])-topH[j];botG[j]=1./std::max(1.,1e6*pos[j]);double pg=j?pk[std::clamp(c.peaker,0,3)]/dt:0.;mixG[j]=1./mr[std::clamp(c.mixer,0,2)]+pg;mixH[j]=pg*peakHist;}
 double gs=1e-6+nominalTriodeMiller(100000.,820.,ck2[std::clamp(c.v2,0,3)])/dt,hs=(gs-1e-6)*mixGrid;
 for(int j=0;j<2;++j){double d=gg[j]+botG[j]+mixG[j];gs+=mixG[j]*(gg[j]+botG[j])/d;hs+=mixG[j]*(hh[j]+mixH[j])/d-mixH[j];}
 double node=hs/gs;if(node>driver.cath){double lo=driver.cath,hi=node;for(int k=0;k<16;++k){double x=(lo+hi)*.5,u=x-driver.cath;if(gs*x+.0001*u*std::sqrt(u)>hs)hi=x;else lo=x;}node=(lo+hi)*.5;}
 for(int j=0;j<2;++j){double w=(hh[j]+mixH[j]+mixG[j]*node)/(gg[j]+botG[j]+mixG[j]),a=1./rs[j],top=(a*source[j]+topG[j]*w+topH[j])/(a+topG[j]);coupling[j]+=(source[j]-top)/(rs[j]*cg[j]);if(j){brightHist=top-w;peakHist=w-node;}}
 mixGrid=node;driver.useKoren=true;double grid=driver.process(node,rail2,dt,820.,ck2[std::clamp(c.v2,0,3)]);
 double lo=0.,hi=rail2;for(int k=0;k<24;++k){double x=(lo+hi)*.5;if(triodeCurrent(rail2-x,grid-x)>x/100000.)lo=x;else hi=x;}double cf=(lo+hi)*.5;if(followerDC==0.)followerDC=cf;followerDC+=dt/(.022+dt)*(cf-followerDC);
 double slope=c.stack==0?33000.:56000.,tc=c.stack==0?500e-12:c.stack==1?250e-12:270e-12,midR=c.midPot?50000.:25000.;if(c.boost==1)midR+=68000.;if(c.boost==2)midR+=1000000.;
 double t=audioPot(master),lower=std::max(1.,1e6*t),upper=std::max(1.,1e6*(1-t)),sh=1./(1./lower+1e-6),load=c.masterBypass?1e6:upper+sh;
 auto probe=tone;double i0=0.;probe.process(0.,dt,audioPot(bass),mid,treble,slope,tc,22e-9,22e-9,1.,0.,midR,0.,3e-9,load,false,&i0);double eqG=std::max(0.,1.-probe.inverse[5][5]);lo=0.;hi=rail2;
 for(int k=0;k<28;++k){double x=(lo+hi)*.5;if(triodeCurrent(rail2-x,grid-x)>x/100000.+eqG*(x-followerDC)+i0)lo=x;else hi=x;}cf=(lo+hi)*.5;current=triodeCurrent(rail2-cf,grid-cf);
 return tone.process(cf-followerDC,dt,audioPot(bass),mid,treble,slope,tc,22e-9,22e-9,1.,0.,midR,0.,3e-9,load)*(c.masterBypass?1.:sh/load);
 }
};
}
