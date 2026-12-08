#pragma once
#include <cmath>
#include <algorithm>
namespace uhg {
enum class JoseEra { Open, Zener20, Zener12, Asymmetric };
// Reduced-order AC-coupled shunt clipper. Voltages are physical volts.
struct JoseClip {
 double cap=0;
 double process(double input,double dt,JoseEra mode,double volume=1.){
  constexpr double c=.33e-6, load=1e6, rd=350.;
  volume=std::clamp(volume,0.,1.);const double rs=10000.+load*volume*(1-volume);input*=volume;
  const double a=dt/c, drive=input-cap;
  const double pos=mode==JoseEra::Zener12?12.65:20.65;
  const double neg=mode==JoseEra::Asymmetric?12.65:pos;
  auto current=[&](double v){if(mode==JoseEra::Open)return 0.;return (std::max(0.,v-pos)-std::max(0.,-v-neg))/rd;};
  double lo=std::min(0.,drive), hi=std::max(0.,drive);
  for(int j=0;j<24;++j){double v=(lo+hi)*.5; if(v+(rs+a)*(v/load+current(v))>drive)hi=v;else lo=v;}
  double v=(lo+hi)*.5;cap+=a*(v/load+current(v));return v;
 }
};
// King Kong era network only. 1N4747A pair or reverse-BE 2N5400 pair.
// Transistor knee is a listening estimate, not a measured device curve.
struct KongEraClip {
 double cap=0.; bool loadedReady=false; double loadedCap=0.;
 // Physical order: CF -> 10k / 330nF -> era shunt and master top -> wiper -> EQ.
 // EQ is represented by its current-sample Norton port (including cap history).
 template<class TubeCurrent> double loaded(double grid,double supply,double dt,JoseEra mode,double position,double eqG,double eqHistory,TubeCurrent tube,double& follower,double& followerCurrent){
  constexpr double C=.33e-6, R=10000., pot=1e6;
  const double a=dt/C, t=std::clamp(position,0.,1.);
  const double upper=std::max(1.,pot*(1-t)), lower=std::max(1.,pot*t);
  const double gl=1./lower+std::max(0.,eqG), den=1.+upper*gl;
  const bool modern=mode==JoseEra::Zener12;
  const double pos=modern?5.65:20.65, neg=mode==JoseEra::Asymmetric?12.65:pos;
  const double rd=modern?1000.:350., width=modern?.8:0.;
  auto knee=[&](double x){if(width==0.)return std::max(0.,x);if(x<=-width)return 0.;if(x>=width)return x;return (x+width)*(x+width)/(4*width);};
  auto clip=[&](double v){return mode==JoseEra::Open?0.:(knee(v-pos)-knee(-v-neg))/rd;};
  if(!loadedReady){double lo=0.,hi=supply;for(int j=0;j<28;++j){double k=(lo+hi)*.5;if(tube(supply-k,grid-k)>k/100000.)lo=k;else hi=k;}loadedCap=(lo+hi)*.5;loadedReady=true;}
  auto wiper=[&](double v){return (v-upper*eqHistory)/den;};
  auto branch=[&](double v){return (gl*v+eqHistory)/den+clip(v);};
  auto residual=[&](double v){const double i=branch(v), k=loadedCap+v+(R+a)*i;return tube(std::max(0.,supply-k),grid-k)-k/100000.-i;};
  double lo=-2.*supply-std::abs(loadedCap),hi=2.*supply+std::abs(loadedCap);
  for(int j=0;j<40;++j){double v=(lo+hi)*.5;if(residual(v)>0.)lo=v;else hi=v;}
  const double v=(lo+hi)*.5,i=branch(v);follower=loadedCap+v+(R+a)*i;followerCurrent=tube(std::max(0.,supply-follower),grid-follower);loadedCap+=a*i;
  return t==0.?0.:wiper(v);
 }
 double process(double input,double dt,JoseEra mode,double volume=1.){
  constexpr double c=.33e-6, load=1e6; volume=std::clamp(volume,0.,1.);
  const double rs=10000.+load*volume*(1-volume), a=dt/c, drive=input*volume-cap;
  const bool modern=mode==JoseEra::Zener12;
  const double pos=modern?5.65:20.65, neg=mode==JoseEra::Asymmetric?12.65:pos;
  const double rd=modern?1000.:350., width=modern?.8:0.;
  auto knee=[&](double x){if(width==0.)return std::max(0.,x);if(x<=-width)return 0.;if(x>=width)return x;return (x+width)*(x+width)/(4*width);};
  auto current=[&](double v){return mode==JoseEra::Open?0.:(knee(v-pos)-knee(-v-neg))/rd;};
  double lo=std::min(0.,drive),hi=std::max(0.,drive);
  for(int j=0;j<24;++j){double v=(lo+hi)*.5;if(v+(rs+a)*(v/load+current(v))>drive)hi=v;else lo=v;}
  const double v=(lo+hi)*.5;cap+=a*(v/load+current(v));return v;
 }
};
}
