#pragma once
#include <cmath>
#include <array>
#include <algorithm>
namespace uhg {
#ifdef UHG_FOLLOWER_GRID_TRIAL
// Trial only: the nonlinear coefficients bracket plausible conduction rather
// than claiming a measured ECC83 Ig curve. Mode 1 is the existing linear law.
inline thread_local int followerGridTrial=0;
struct FollowerAudit { double peakIg=0.,maxVgk=-1e9,maxResidual=0.,grid=0.,cathode=0.,ip=0.,ig=0.; };
inline thread_local FollowerAudit followerAudit{};
inline double followerIg(double vgk){
 const double u=std::max(0.,vgk-(followerGridTrial<=1?.5:0.));
 return followerGridTrial<=1?u/68000.:(followerGridTrial==2?1e-5:1e-4)*u*std::sqrt(u);
}
inline double followerGridPort(double drive,double cath,double rs){
 if(rs<=0.||followerIg(drive-cath)==0.)return drive;
 double lo=cath+(followerGridTrial<=1?.5:0.),hi=drive;
 for(int j=0;j<20;++j){double x=(lo+hi)*.5;if(x+rs*followerIg(x-cath)>drive)hi=x;else lo=x;}
 return (lo+hi)*.5;
}
inline void auditFollower(double g,double k,double ip,double ig,double residual){
 followerAudit.peakIg=std::max(followerAudit.peakIg,ig);followerAudit.maxVgk=std::max(followerAudit.maxVgk,g-k);
 followerAudit.maxResidual=std::max(followerAudit.maxResidual,std::abs(residual));followerAudit.grid=g;followerAudit.cathode=k;followerAudit.ip=ip;followerAudit.ig=ig;
}
#endif

enum class JoseEra { Open, Zener20, Zener12, Asymmetric, ReverseAsymmetric, SoftAsymmetric };
enum class ClipCurve { Jose, Kong };
inline double clippingCurrent(double v,JoseEra mode,ClipCurve curve,bool soft=false);
// Reduced-order AC-coupled shunt clipper. Voltages are physical volts.
struct JoseClip {
 double cap=0;
 double process(double input,double dt,JoseEra mode,double volume=1.){
  constexpr double c=.33e-6, load=1e6;
  volume=std::clamp(volume,0.,1.);const double rs=10000.+load*volume*(1-volume);input*=volume;
  const double a=dt/c, drive=input-cap;
  auto current=[&](double v){return clippingCurrent(v,mode,ClipCurve::Jose);};
  double lo=std::min(0.,drive), hi=std::max(0.,drive);
  for(int j=0;j<24;++j){double v=(lo+hi)*.5; if(v+(rs+a)*(v/load+current(v))>drive)hi=v;else lo=v;}
  double v=(lo+hi)*.5;cap+=a*(v/load+current(v));return v;
 }
};
// Shared Zener reference fit, originally developed for the King Kong era network.
// Transistor knee is a listening estimate, not a measured device curve.
// Reference 24/15 V Zener fit; 4096 intervals per curve. Other voltages use translation.
inline double kongZenerExact(double x,bool low){
 const double vz=low?15.:24.,it=low?.017:.0105,rt=low?14.:25.,rk=low?700.:750.;
 const double a=(rk-rt)/(4000.-1./it),r=rt-a/it,b=a+.052,i0=1e-9;
 const double offset=vz-r*it-a*std::log(it)+.65-.052*std::log(.001);
 if(x<=offset+b*std::log(i0))return 0.;
 double lo=0.,hi=.1;for(int j=0;j<40;++j){double i=(lo+hi)*.5;if(offset+r*i+b*std::log(i+i0)>x)hi=i;else lo=i;}return (lo+hi)*.5;
}
struct KongZenerTable {std::array<std::array<double,4097>,2> data{};KongZenerTable(){for(int d=0;d<2;++d)for(int i=0;i<=4096;++i)data[d][i]=kongZenerExact(40.*i/4096,d!=0);}};
inline const KongZenerTable kongZenerTable{};
// One monotone piecewise-linear branch evaluator. A physical series R transforms
// every diode knot (V,I) to (V+R*I,I); inverse interpolation is exact on each segment.
// Both families share the same fitted nonlinear table and inverse interpolation.
// No per-sample nested diode iteration or changes to the outer circuit solvers.
struct SoftZenerKnots {
 std::array<std::array<double,4097>,2> voltage{};
 SoftZenerKnots(){for(int d=0;d<2;++d)for(int j=0;j<=4096;++j)voltage[d][j]=40.*j/4096.+16000.*kongZenerTable.data[d][j];}
};
inline const SoftZenerKnots softZenerKnots{};
inline double clippingCurrent(double v,JoseEra mode,ClipCurve curve,bool soft){
 if(mode==JoseEra::Open)return 0.;
 // Both amp families use the same nonlinear Zener fit. The breakdown
 // parameter enters the voltage equation as an additive offset, so translate
 // the existing 24/15 V table to 20/12 V for Jose without another solver.
 const bool jose=curve==ClipCurve::Jose;
 const bool low=mode==JoseEra::Zener12||((mode==JoseEra::Asymmetric||(jose&&mode==JoseEra::SoftAsymmetric))&&v<0.)||(mode==JoseEra::ReverseAsymmetric&&!jose&&v>=0.);
 const bool seriesSoft=(jose&&mode==JoseEra::SoftAsymmetric)||(soft&&mode==JoseEra::ReverseAsymmetric);
 const double voltageOffset=jose?(low?3.:4.):0.;
 const double x=std::abs(v)+voltageOffset;const auto& i=kongZenerTable.data[low];
 if(seriesSoft){
  const auto& a=softZenerKnots.voltage[low];
  // Both original Zener curves reach their existing 0.1 A bound below 40 V.
  if(x>=a.back())return std::copysign(i.back(),v);
  const int j=int(std::lower_bound(a.begin(),a.end(),x)-a.begin());
  if(j==0)return std::copysign(i[0],v);
  const double f=(x-a[j-1])/(a[j]-a[j-1]);
  return std::copysign(i[j-1]+f*(i[j]-i[j-1]),v);
 }
 if(x>40.)return std::copysign(i.back(),v);
 const double p=x*4096./40.;const int j=std::min(4095,int(p));
 return std::copysign(i[j]+(i[j+1]-i[j])*(p-j),v);
}
inline double kongZenerCurrent(double v,JoseEra mode){return clippingCurrent(v,mode,ClipCurve::Kong);}
inline double kongSoftZenerCurrent(double v,JoseEra mode,bool soft){return clippingCurrent(v,mode,ClipCurve::Kong,soft);}
struct KongEraClip {
 double cap=0.; bool loadedReady=false; double loadedCap=0., cathHistory=0.;
 // Physical order: CF -> 10k / 330nF -> era shunt and master top -> wiper -> EQ.
 // EQ is represented by its current-sample Norton port (including cap history).
 template<class TubeCurrent> double loaded(double grid,double supply,double dt,JoseEra mode,double position,double eqG,double eqHistory,TubeCurrent tube,double& follower,double& followerCurrent,double series=10000.,double isolation=0.,double shunt=0.,bool post=false,double followerR=0.,bool soft=false,bool joseThresholds=false,double openIsolation=33000.,double trialSource=0.){
  if(post)supply+=0.;const double rk=followerR>0.?followerR:post?56000.:100000.;
  constexpr double C=.33e-6, pot=1e6;
  const double a=dt/C, t=std::clamp(position,0.,1.);
  const double R=series, upper=post?(mode==JoseEra::Open?openIsolation:isolation):std::max(1.,pot*(1-t)), lower=std::max(1.,pot*t);
  const double gl=(post?0.:1./lower)+std::max(0.,eqG), den=1.+upper*gl;
  auto clip=[&](double v){return clippingCurrent(v,mode,joseThresholds?ClipCurve::Jose:ClipCurve::Kong,soft);};
  if(!loadedReady){double lo=0.,hi=supply;for(int j=0;j<28;++j){double k=(lo+hi)*.5;if(tube(supply-k,grid-k)>k/rk)lo=k;else hi=k;}loadedCap=(lo+hi)*.5;cathHistory=loadedCap;loadedReady=true;}
  auto wiper=[&](double v){return (v-upper*eqHistory)/den;};
  auto branch=[&](double v){return (gl*v+eqHistory)/den+clip(v)+(shunt>0.?v/shunt:0.);};
  auto residual=[&](double v){const double i=branch(v), k=loadedCap+v+(R+a)*i;double g=grid,ig=0.;
#ifdef UHG_FOLLOWER_GRID_TRIAL
 if(followerGridTrial){g=followerGridPort(grid,k,trialSource);ig=followerIg(g-k);}
#endif
 return tube(std::max(0.,supply-k),g-k)+ig-k/rk-i-(post&&!joseThresholds?470e-12/dt*(k-cathHistory):0.);};
  double lo=-2.*supply-std::abs(loadedCap),hi=2.*supply+std::abs(loadedCap);
  for(int j=0;j<40;++j){double v=(lo+hi)*.5;if(residual(v)>0.)lo=v;else hi=v;}
  const double v=(lo+hi)*.5,i=branch(v);follower=loadedCap+v+(R+a)*i;followerCurrent=tube(std::max(0.,supply-follower),grid-follower);
#ifdef UHG_FOLLOWER_GRID_TRIAL
 if(followerGridTrial){double g=followerGridPort(grid,follower,trialSource),ig=followerIg(g-follower);followerCurrent=tube(std::max(0.,supply-follower),g-follower);auditFollower(g,follower,followerCurrent,ig,residual(v));}
#endif
 loadedCap+=a*i;cathHistory=follower;
  return !post&&t==0.?0.:wiper(v);
 }
 double process(double input,double dt,JoseEra mode,double volume=1.,bool soft=false){
  constexpr double c=.33e-6, load=1e6; volume=std::clamp(volume,0.,1.);
  const double rs=10000.+load*volume*(1-volume), a=dt/c, drive=input*volume-cap;
  auto current=[&](double v){return clippingCurrent(v,mode,ClipCurve::Kong,soft);};
  double lo=std::min(0.,drive),hi=std::max(0.,drive);
  for(int j=0;j<24;++j){double v=(lo+hi)*.5;if(v+(rs+a)*(v/load+current(v))>drive)hi=v;else lo=v;}
  const double v=(lo+hi)*.5;cap+=a*(v/load+current(v));return v;
 }
};
}
