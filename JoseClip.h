#pragma once
#include <cmath>
#include <array>
#include <algorithm>
namespace uhg {
enum class JoseEra { Open, Zener20, Zener12, Asymmetric, ReverseAsymmetric, SoftAsymmetric };
// Reduced-order AC-coupled shunt clipper. Voltages are physical volts.
struct JoseClip {
 double cap=0;
 double process(double input,double dt,JoseEra mode,double volume=1.){
  constexpr double c=.33e-6, load=1e6;const double rd=350.+(mode==JoseEra::SoftAsymmetric?16000.:0.);
  volume=std::clamp(volume,0.,1.);const double rs=10000.+load*volume*(1-volume);input*=volume;
  const double a=dt/c, drive=input-cap;
  const double pos=mode==JoseEra::Zener12?12.65:20.65;
  const double neg=(mode==JoseEra::Asymmetric||mode==JoseEra::SoftAsymmetric)?12.65:pos;
  auto current=[&](double v){if(mode==JoseEra::Open)return 0.;return (std::max(0.,v-pos)-std::max(0.,-v-neg))/rd;};
  double lo=std::min(0.,drive), hi=std::max(0.,drive);
  for(int j=0;j<24;++j){double v=(lo+hi)*.5; if(v+(rs+a)*(v/load+current(v))>drive)hi=v;else lo=v;}
  double v=(lo+hi)*.5;cap+=a*(v/load+current(v));return v;
 }
};
// King Kong era network only. 1N4747A pair or reverse-BE 2N5400 pair.
// Transistor knee is a listening estimate, not a measured device curve.
// King Kong Zener fit; bounded monotone current curve, 4096 intervals per polarity.
inline double kongZenerExact(double x,bool low){
 const double vz=low?15.:24.,it=low?.017:.0105,rt=low?14.:25.,rk=low?700.:750.;
 const double a=(rk-rt)/(4000.-1./it),r=rt-a/it,b=a+.052,i0=1e-9;
 const double offset=vz-r*it-a*std::log(it)+.65-.052*std::log(.001);
 if(x<=offset+b*std::log(i0))return 0.;
 double lo=0.,hi=.1;for(int j=0;j<40;++j){double i=(lo+hi)*.5;if(offset+r*i+b*std::log(i+i0)>x)hi=i;else lo=i;}return (lo+hi)*.5;
}
struct KongZenerTable {std::array<std::array<double,4097>,2> data{};KongZenerTable(){for(int d=0;d<2;++d)for(int i=0;i<=4096;++i)data[d][i]=kongZenerExact(40.*i/4096,d!=0);}};
inline const KongZenerTable kongZenerTable{};
inline double kongZenerCurrent(double v,JoseEra mode){
 if(mode==JoseEra::Open)return 0.;
 bool low=mode==JoseEra::Zener12||(mode==JoseEra::Asymmetric&&v<0.)||(mode==JoseEra::ReverseAsymmetric&&v>=0.);
 double x=std::abs(v);if(x>40.)return std::copysign(kongZenerExact(x,low),v);
 double p=x*4096./40.;int i=std::min(4095,int(p));const auto& t=kongZenerTable.data[low];return std::copysign(t[i]+(t[i+1]-t[i])*(p-i),v);
}
// Godzilla Era 4: physical 16k series resistor in the asymmetric shunt branch.
inline double kongSoftZenerCurrentReference(double v,JoseEra mode,bool soft){
 if(!soft||mode!=JoseEra::ReverseAsymmetric)return kongZenerCurrent(v,mode);
 constexpr double rs=16000.;
 double x=std::abs(v),sign=std::copysign(1.,v),lo=0.,hi=x;
 for(int j=0;j<24;++j){double d=(lo+hi)*.5;double i=std::abs(kongZenerCurrent(sign*d,mode));if(d+rs*i>x)hi=d;else lo=d;}
 return kongZenerCurrent(sign*(lo+hi)*.5,mode);
}
// Invert the existing piecewise-linear diode table after adding the physical series resistor.
// If x=d+Rs*I(d), each transformed segment is still linear in x; no inner root solve is needed.
struct KongSoftZenerTable {
 std::array<std::array<double,4097>,2> voltage{};
 KongSoftZenerTable(){for(int d=0;d<2;++d)for(int j=0;j<=4096;++j)voltage[d][j]=40.*j/4096.+16000.*kongZenerTable.data[d][j];}
};
inline const KongSoftZenerTable kongSoftZenerTable{};
inline thread_local bool softClipReferenceTrial=false;
inline double kongSoftZenerCurrent(double v,JoseEra mode,bool soft){
 if(!soft||mode!=JoseEra::ReverseAsymmetric)return kongZenerCurrent(v,mode);
 if(softClipReferenceTrial)return kongSoftZenerCurrentReference(v,mode,soft);
 const bool low=v>=0.;const double x=std::abs(v);
 const auto& a=kongSoftZenerTable.voltage[low];const auto& i=kongZenerTable.data[low];
 if(x>a.back())return kongSoftZenerCurrentReference(v,mode,soft);
 const auto it=std::lower_bound(a.begin(),a.end(),x);
 const int j=int(it-a.begin());
 if(j==0)return std::copysign(i[0],v);
 const double f=(x-a[j-1])/(a[j]-a[j-1]);
 return std::copysign(i[j-1]+f*(i[j]-i[j-1]),v);
}
struct KongEraClip {
 double cap=0.; bool loadedReady=false; double loadedCap=0., cathHistory=0.;
 // Physical order: CF -> 10k / 330nF -> era shunt and master top -> wiper -> EQ.
 // EQ is represented by its current-sample Norton port (including cap history).
 template<class TubeCurrent> double loaded(double grid,double supply,double dt,JoseEra mode,double position,double eqG,double eqHistory,TubeCurrent tube,double& follower,double& followerCurrent,double series=10000.,double isolation=0.,double shunt=0.,bool post=false,double followerR=0.,bool soft=false,bool joseThresholds=false,double openIsolation=33000.){
  if(post)supply+=0.;const double rk=followerR>0.?followerR:post?56000.:100000.;
  constexpr double C=.33e-6, pot=1e6;
  const double a=dt/C, t=std::clamp(position,0.,1.);
  const double R=series, upper=post?(mode==JoseEra::Open?openIsolation:isolation):std::max(1.,pot*(1-t)), lower=std::max(1.,pot*t);
  const double gl=(post?0.:1./lower)+std::max(0.,eqG), den=1.+upper*gl;
  const bool modern=mode==JoseEra::Zener12;
  const double pos=modern?5.65:20.65, neg=mode==JoseEra::Asymmetric?12.65:pos;
  const double rd=modern?1000.:350., width=modern?.8:0.;
  auto knee=[&](double x){if(width==0.)return std::max(0.,x);if(x<=-width)return 0.;if(x>=width)return x;return (x+width)*(x+width)/(4*width);};
  auto clip=[&](double v){
   if(!joseThresholds)return kongSoftZenerCurrent(v,mode,soft);
   if(mode==JoseEra::Open)return 0.;
   const double p=mode==JoseEra::Zener12?12.65:20.65;
   const double n=(mode==JoseEra::Asymmetric||mode==JoseEra::SoftAsymmetric)?12.65:p;
   return (std::max(0.,v-p)-std::max(0.,-v-n))/(350.+(mode==JoseEra::SoftAsymmetric?16000.:0.));
  };
  if(!loadedReady){double lo=0.,hi=supply;for(int j=0;j<28;++j){double k=(lo+hi)*.5;if(tube(supply-k,grid-k)>k/rk)lo=k;else hi=k;}loadedCap=(lo+hi)*.5;cathHistory=loadedCap;loadedReady=true;}
  auto wiper=[&](double v){return (v-upper*eqHistory)/den;};
  auto branch=[&](double v){return (gl*v+eqHistory)/den+clip(v)+(shunt>0.?v/shunt:0.);};
  auto residual=[&](double v){const double i=branch(v), k=loadedCap+v+(R+a)*i;return tube(std::max(0.,supply-k),grid-k)-k/rk-i-(post&&!joseThresholds?470e-12/dt*(k-cathHistory):0.);};
  double lo=-2.*supply-std::abs(loadedCap),hi=2.*supply+std::abs(loadedCap);
  for(int j=0;j<40;++j){double v=(lo+hi)*.5;if(residual(v)>0.)lo=v;else hi=v;}
  const double v=(lo+hi)*.5,i=branch(v);follower=loadedCap+v+(R+a)*i;followerCurrent=tube(std::max(0.,supply-follower),grid-follower);loadedCap+=a*i;cathHistory=follower;
  return !post&&t==0.?0.:wiper(v);
 }
 double process(double input,double dt,JoseEra mode,double volume=1.,bool soft=false){
  constexpr double c=.33e-6, load=1e6; volume=std::clamp(volume,0.,1.);
  const double rs=10000.+load*volume*(1-volume), a=dt/c, drive=input*volume-cap;
  const bool modern=mode==JoseEra::Zener12;
  const double pos=modern?5.65:20.65, neg=mode==JoseEra::Asymmetric?12.65:pos;
  const double rd=modern?1000.:350., width=modern?.8:0.;
  auto knee=[&](double x){if(width==0.)return std::max(0.,x);if(x<=-width)return 0.;if(x>=width)return x;return (x+width)*(x+width)/(4*width);};
  auto current=[&](double v){return kongSoftZenerCurrent(v,mode,soft);};
  double lo=std::min(0.,drive),hi=std::max(0.,drive);
  for(int j=0;j<24;++j){double v=(lo+hi)*.5;if(v+(rs+a)*(v/load+current(v))>drive)hi=v;else lo=v;}
  const double v=(lo+hi)*.5;cap+=a*(v/load+current(v));return v;
 }
};
}
