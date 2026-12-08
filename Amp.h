#pragma once
#include <cmath>
#include <algorithm>
#include "Circuits.h"
#include "Tubes.h"
#include "Preamp.h"
namespace uhg {
inline double clamp(double x,double a,double b){return std::clamp(x,a,b);}
inline double lp(double x,double &z,double f,double dt){z+=(1-std::exp(-6.283185307*f*dt))*(x-z);return z;}
// Reduced-order RC feedback divider, with series presence rheostat and capacitor.
struct PresenceNetwork {
 double seriesCap=0; double depthCap=0; double depthLow=0; double capacitor=0; double keyDt=0,keyRf=0,keyRg=0,keyRp=0,keyC=0,rth=0,a=0,den=0;
 double process(double tap,double dt,double rf,double rg,double rp,double c,double depth=0,double depthStrength=.75,double depthPot=0.,double depthC=4.7e-9,double seriesC=0.){
  if(seriesC>0.){const double rs=rf+dt/seriesC, load=rp+dt/c;const double node=((tap-seriesCap)/rs+capacitor/load)/(1./rs+1./rg+1./load);seriesCap+=(tap-seriesCap-node)/rs*dt/seriesC;capacitor+=(node-capacitor)/load*dt/c;return node;}

  if(depthPot>0.){const double rd=depthPot*std::clamp(depth,0.,1.);const double gp=1./std::max(rd,1e-6),gd=depthC/dt, gc=c/dt;const double gs=gp+gd;const double rs=rf+1./gs;const double source=tap-gd*depthCap/gs;const double load=rp+1./gc;const double node=(source/rs+capacitor/load)/(1./rs+1./rg+1./load);depthCap=( (source-node)/rs+gd*depthCap)/gs;capacitor+=(node-capacitor)/(load*gc);return node;}

  depthLow+=(1-std::exp(-6.283185307*120.*dt))*(tap-depthLow);tap-=depthStrength*std::clamp(depth,0.,1.)*depthLow;
  if(dt!=keyDt||rf!=keyRf||rg!=keyRg||rp!=keyRp||c!=keyC){keyDt=dt;keyRf=rf;keyRg=rg;keyRp=rp;keyC=c;rth=rf*rg/(rf+rg);a=dt/c;den=rth+rp+a;}
  const double vth=tap*rg/(rf+rg), i=(vth-capacitor)/den;
  capacitor+=a*i;
  return vth-rth*i;
 }
};
struct Circuit {double B=450, screen=440, primary=1700, load=8, pairs=2, reservoir=50e-6, supplyR=65, screenR=1000, feedbackR=100000, feedbackGround=4700, presenceR=25000, presenceC=100e-9, feedbackTap=4, transformerL=20, leakage=.001, fluxLimit=.65;};
enum class PowerModel { Marshall, Peavey, RectoVintage, RectoModern, VHT, EVH, MiniRecto, AC30, AC50, SLO };
// Provisional architecture seeds; not verified schematic transcriptions.
inline Circuit powerCircuit(PowerModel m){ Circuit q; switch(m){
case PowerModel::Peavey: q.B=490;q.screen=475;q.primary=1900;q.feedbackR=39000;q.presenceR=10000;q.presenceC=133e-9;q.reservoir=100e-6;q.supplyR=35;break;
case PowerModel::RectoVintage: case PowerModel::RectoModern: q.B=460;q.screen=450;q.primary=1900;q.reservoir=100e-6;q.feedbackR=47000;q.supplyR=45;break;
case PowerModel::VHT: q.B=500;q.screen=480;q.primary=1900;q.feedbackR=33000;q.supplyR=25;q.reservoir=150e-6;break;
case PowerModel::EVH: q.B=480;q.screen=465;q.primary=1900;q.feedbackR=47000;q.supplyR=35;q.reservoir=100e-6;break;
case PowerModel::MiniRecto: q.B=433;q.screen=321;q.primary=8000;q.pairs=1;q.reservoir=47e-6;q.supplyR=85;q.screenR=470;break;
case PowerModel::AC30: q.B=320;q.screen=310;q.primary=4000;q.reservoir=32e-6;q.supplyR=90;q.screenR=100;break;
case PowerModel::AC50: q.B=440;q.screen=420;q.primary=3400;q.pairs=1;q.feedbackR=56000;q.reservoir=50e-6;break;
case PowerModel::SLO: q.B=500;q.screen=480;q.primary=1900;q.feedbackR=39000;q.reservoir=100e-6;q.supplyR=35;break;
default: break;}return q;}
inline bool nativeDepth(PowerModel m,EVHVoice voice){return m==PowerModel::VHT||m==PowerModel::Peavey||m==PowerModel::SLO||(m==PowerModel::EVH&&(voice==EVHVoice::BlueEL34||voice==EVHVoice::BlueStealth||voice==EVHVoice::RedStealth));}
inline Tube nativeTube(PowerModel m){switch(m){case PowerModel::VHT:return Tube::KT88;case PowerModel::AC30:case PowerModel::MiniRecto:return Tube::EL84;case PowerModel::Peavey:case PowerModel::RectoVintage:case PowerModel::RectoModern:case PowerModel::EVH:case PowerModel::SLO:return Tube::L6;default:return Tube::EL34;}}
// plate1, plate2, total cathode/tail resistance, bias resistor, output coupling, branch grid leak, grid stopper.
// EVH 100W values remain provisional pending original power-board schematic.
inline PhaseInverterSpec inverterSpec(PowerModel m){switch(m){
case PowerModel::Marshall:return {82000,100000,10470,470,22e-9,220000,5600};
case PowerModel::Peavey:return {82000,100000,10470,470,47e-9,220000,2200};
case PowerModel::RectoVintage:return {82000,100000,10470,470,100e-9,220000,1500};
case PowerModel::RectoModern:return {82000,100000,10470,470,100e-9,220000,1500};
case PowerModel::EVH:return {82000,100000,10470,470,47e-9,220000,1500};
case PowerModel::SLO:return {82000,100000,10470,470,47e-9,220000,2200};
case PowerModel::AC30:return {100000,100000,48200,1200,150e-9,220000,1500};
case PowerModel::MiniRecto:return {82000,120000,10470,470,47e-9,220000,1500};
case PowerModel::VHT:return {82000,100000,10470,470,100e-9,220000,2200};
case PowerModel::AC50:return {82000,100000,10470,470,22e-9,220000,5600};
}return {};}
// Standard and Light share the optimized numerical baseline. light identifies the experimental Light mode only.
struct Controls {unsigned reactiveTrial=579;bool nonlinearPowerGrid=true;bool kongTight=false;bool uniformMaster=false;unsigned powerTrial=0;int joseStageMode=2;bool joseAdd=false,marshallLow=false,ac50Modern=false,ac50Hundred=false;AC50Controls ac50;bool vhtBuffered=true;bool vhtCathodyne=true;bool vhtReferenceNetwork=false;double vhtGain=32.;double ac30CathodeR=47.;bool pittHi=true,pittBoost=false,pittEdge=false,pittShift=false;bool disableFeedback=false;bool inverterOnly=false;bool powerOnly=false;bool benchResistive=false;bool benchDirect=false;bool eco=false;bool light=false;bool maxAccuracy=false;bool autoTube=true;bool linkPower=true; PowerModel power=PowerModel::Marshall;double ac50Damping=.5,resonance=0.,presence=.5, gain=.5, master=.25, bass=.5, mid=.5, treble=.5; bool spongy=false,tubeRect=false; Tube tube=Tube::EL34; PreampModel preamp=PreampModel::Marshall; JoseEra joseEra=JoseEra::Zener20; bool joseExtraStage=true; double joseGain2=.7; double volume=1.; bool josePostEQ=false; bool joseSAT=false; int brightMode=1; JoseArchitecture joseArchitecture=JoseArchitecture::Legacy; ColdBias joseBias=ColdBias::Native; CathodeBypass joseBypass=CathodeBypass::Native; ColdBias coldBias=ColdBias::Native; CathodeBypass coldBypass=CathodeBypass::Native; RectoVoice rectoVoice=RectoVoice::EarlyRed; EVHVoice evhVoice=EVHVoice::Blue;};
struct Triode {
 double cap=0, blocking=0;
 double process(double input,double dt,double supply,double cathodeR){
  // Solve static plate load line and self-bias approximation by bisection.
  auto solve=[&](double grid){double lo=0,hi=supply;for(int j=0;j<18;++j){double p=(lo+hi)*.5;double i=(supply-p)/100000.;double model=triodeCurrent(p-i*cathodeR,grid-i*cathodeR);if(model>i)hi=p;else lo=p;}return (lo+hi)*.5;};
  double grid=input-blocking;lp(std::max(0.,grid-1.)*.35,blocking,8,dt);
  double p=solve(grid);return p-lp(p,cap,12,dt);
 }
};
// Immutable factorised screen-loaded emission table. Effective overdrive U,
// available screen S, and loading coefficient K absorb grid, plate and tube parameters.
// Solve z + K*z*max(0,U+(z-S)/mu)^1.5 = S in normalized coordinates:
// r=z/S, w=U/(S/mu), k=K*(S/mu)^1.5.
struct LightEmissionTable {
 static constexpr int W=257,K=257;
 std::array<float,W*K> r{}; std::array<double,65537> axis{};
 LightEmissionTable(){for(size_t i=0;i<axis.size();++i)axis[i]=std::log1p(double(i)/1024.)*(K-1)/std::log(65.);for(int j=0;j<K;++j){double k=std::expm1(j*std::log(65.)/(K-1));for(int i=0;i<W;++i){double w=16.*i/(W-1),lo=0,hi=1;for(int n=0;n<28;++n){double x=(lo+hi)*.5,u=std::max(0.,w+x-1.);if(x+k*x*u*std::sqrt(u)>1)hi=x;else lo=x;}r[j*W+i]=float((lo+hi)*.5);}}}
 double axisCoordinate(double k)const{double p=k*1024.;int i=std::min(65535,int(p));return axis[i]+(axis[i+1]-axis[i])*(p-i);}
 double get(double w,double k)const{double x=w*(W-1)/16.,y=axisCoordinate(k);int i=std::min(W-2,int(x)),j=std::min(K-2,int(y));double f=x-i,g=y-j;return (1-g)*(r[j*W+i]*(1-f)+r[j*W+i+1]*f)+g*(r[(j+1)*W+i]*(1-f)+r[(j+1)*W+i+1]*f);}
};
inline const LightEmissionTable lightEmission{};
template<bool LightSolver> struct EngineImpl {
 // Experimental load state; reset and replay together with the existing speaker states.
 double lossyCoilI=0.,primaryCapV=0.,lastPrimaryRoot=0.,feedbackSlope=-1.;
 static constexpr bool lightSolver=LightSolver;
#ifdef UHG_ISOLATION
 bool freezeCath=false,freezeScreen=false,freezeSupply=false,directGrid=false;
 unsigned long long auditFeedbackCalls=0,auditFeedbackExhausted=0; double auditPiInput=0.,auditPreampVolts=0.,auditPiA=0.,auditPiB=0.;
 double testPrimaryV=0.,testPlateMin=0.,testPlateMax=0.,testSpeakerI=0.,testWindingLoss=0.,testCoreLoss=0.,testPrimaryKcl=0.; double testFeedbackResidual=0.; unsigned testBracketFailures=0; unsigned long long testPrimaryEvals=0,testPrimarySolves=0,testPrimaryBudgetExhausted=0;unsigned testPrimaryMaxEvals=0;
 double testCath=10.,testScreen=310.,testSupply=320.,testGrid1=0.,testGrid2=0.,testPrimaryResidual=0.,testScreenResidual=0.;
#endif
 struct Prepared {double dt=0;PowerModel model=PowerModel::Marshall;bool tubeRect=false,spongy=false,valid=false;double target=0;double invRatio,magStep,invFlux,capG,invG,coilG,invDen,indStep,rs,supplyStep,invSupplyR,screenAlpha,feedbackScale,reflectedZ,screenDrop,cathDen;PhaseInverterSpec ps;double cutA=0,cutDen=0,modernAlpha=0,outputAlpha=0;double presence=-1,modernGain=0,presenceR=0;Tube tube=Tube::EL34;bool tubeValid=false;TubeData tubeData{};double share=0,ref=0,u0=0,plateRef=0,plateSlopeDen=0,outputDen=0,magDen=0;}; Prepared coeff{};
 AuditAA auditInput,auditOutput; Circuit circuit; Controls controls; int oversampling=1; double fs=48000,dt=1./48000; Preamp preamp; AC50Preamp ac50Preamp; PhaseInverter pi; double piSupplyNode=0., rectoPiInputCap=0., rectoFilterA=0., rectoFilterB=0.; GridCoupling grid1,grid2; double magI=0; PresenceNetwork presenceNet; double supply=450, screen=440,bias=-40, fb=0,fbLow=0,flux=0,leak=0,capV=0,indI=0,coilI=0, bassZ=0,trebleZ=0, prev=0,gridBlock=0; double sagCurrentSum=0, sagScreenSum=0; int sagCount=0; double debugPreamp=0; double outputDC=0; double screenEstimate1=440,screenEstimate2=440; double measuredPlate1=0,measuredPlate2=0,measuredScreen=0; double peakPlate=0,cathodeV=0,cutState=0,modernState=0; Tube active=Tube::EL34; bool ready=false,activeAC50Hundred=false,activeAC50Modern=false,activeRevF=false; PowerModel activePower=PowerModel::Marshall;
 PowerModel selectedPower() const {if(!controls.linkPower)return controls.power; switch(controls.preamp){case PreampModel::AC50:return PowerModel::AC50;case PreampModel::Peavey5150:return PowerModel::Peavey;case PreampModel::DualRectifier:return rectoModern(controls.rectoVoice)?PowerModel::RectoModern:PowerModel::RectoVintage;case PreampModel::VHT:return PowerModel::VHT;case PreampModel::EVH5150III:return PowerModel::EVH;default:return PowerModel::Marshall;}}

 void prepare(double rate){fs=rate;dt=1/(oversampling*fs);reset();}
 void reset(){lossyCoilI=primaryCapV=lastPrimaryRoot=0.;feedbackSlope=-1.;auditInput={};auditOutput={};sagCurrentSum=sagScreenSum=0;sagCount=0;preamp={};ac50Preamp={};pi={};piSupplyNode=0.;rectoPiInputCap=rectoFilterA=rectoFilterB=0.;grid1={};grid2={};magI=0;presenceNet={};supply=circuit.B;screen=circuit.screen;fb=fbLow=flux=leak=capV=indI=coilI=bassZ=trebleZ=prev=gridBlock=peakPlate=0;active=controls.tube;outputDC=cathodeV=cutState=modernState=0;ready=false;economyLow=economyHigh=economyCap=economyInd=economyCoil=0;}
 // Provisional EL84 local rail conditioning; native EL84 hosts remain unchanged.
 double el84PlateDrop(PowerModel m,Tube t,const Circuit& q) const {return t==Tube::EL84&&m!=PowerModel::AC30&&m!=PowerModel::MiniRecto?std::max(0.,q.B-350.):0.;}
 double el84ScreenDrop(PowerModel m,Tube t,const Circuit& q) const {return t==Tube::EL84&&m!=PowerModel::AC30&&m!=PowerModel::MiniRecto?std::max(0.,q.screen-330.):0.;}
 // Provisional native idle dissipation targets; validate against revision-specific bench data.
 double nativeBiasFraction(PowerModel m) const {switch(m){case PowerModel::Peavey:return .35;case PowerModel::RectoVintage:case PowerModel::RectoModern:return .45;case PowerModel::VHT:return .50;case PowerModel::EVH:return .50;case PowerModel::MiniRecto:return .55;case PowerModel::AC50:return .60;case PowerModel::SLO:return .55;default:return .60;}}
 double biasFor(TubeData t,double v,double s){double lo=-200,hi=0;double target=std::min(t.idle,.65*t.rating/std::max(1.,v));for(int i=0;i<32;++i){double m=(lo+hi)*.5;if(plate(t,v,m,s)>target)hi=m;else lo=m;}return (lo+hi)*.5;}
 double nativeFixedBias(PowerModel m,Tube chosen,TubeData t,const Circuit& q,double target){
  double lo=-200.,hi=0.;
  for(int i=0;i<32;++i){double vg=(lo+hi)*.5,ip=0.,is=0.,b=target;
   for(int j=0;j<40;++j){double vp=std::max(1.,b-el84PlateDrop(m,chosen,q));double bus=std::max(0.,b-(q.B-q.screen)-2*q.pairs*is*100-el84ScreenDrop(m,chosen,q));double sl=0.,sh=bus;
    for(int k=0;k<24;++k){double vs=(sl+sh)*.5;if(vs+q.screenR*screenCurrent(t,vp,vg,vs)>bus)sh=vs;else sl=vs;}
    double vs=(sl+sh)*.5;ip=.5*ip+.5*plate(t,vp,vg,vs);is=.5*is+.5*screenCurrent(t,vp,vg,vs);b=.5*b+.5*std::clamp(target-q.supplyR*(2*q.pairs*(ip+is)+.008),target*.45,target);
   }
   double watts=ip*std::max(1.,b-el84PlateDrop(m,chosen,q));// AC50 Mk III reference: 2.2 V across each 47 ohm cathode sense resistor (plate + screen current).
   const bool ac50EL34=m==PowerModel::AC50&&chosen==Tube::EL34;
   // Modern is a proposed cooler fixed-bias variant of the same cathode-sense circuit.
   const double ac50SenseTarget=controls.ac50Modern?1.8:2.2;
   if(ac50EL34?(ip+is>ac50SenseTarget/47.):(watts>nativeBiasFraction(m)*t.rating))hi=vg;else lo=vg;
  }return (lo+hi)*.5;
 }
 mutable bool railValid=false,railSpongy=false,railRect=false;
 mutable PreampModel railModel=PreampModel::Marshall;
 mutable double railValue=0.;
 double preampSupply() const {
 if(railValid&&railModel==controls.preamp&&railSpongy==controls.spongy&&railRect==controls.tubeRect)return railValue;
 // Independent nominal preamp rail; preserve native family voltage anchors.
 PowerModel native=PowerModel::Marshall;
 switch(controls.preamp){
 case PreampModel::AC50:native=PowerModel::AC50;break;
 case PreampModel::Peavey5150:native=PowerModel::Peavey;break;
 case PreampModel::RectoOrange:case PreampModel::RectoRed:case PreampModel::RectoMulti:case PreampModel::DualRectifier:native=PowerModel::RectoVintage;break;
 case PreampModel::VHT:native=PowerModel::VHT;break;
 case PreampModel::EVHBlue:case PreampModel::EVHRed:case PreampModel::EVH5150III:native=PowerModel::EVH;break;
 default:break;
 }
 railModel=controls.preamp;railSpongy=controls.spongy;railRect=controls.tubeRect;railValid=true;
 return railValue=(powerCircuit(native).B*(controls.spongy?.85:1.)-(controls.tubeRect?20.:0.))*(isRecto(controls.preamp)?.90:.65);
 }

 double step(double x, bool externalPreamp=false, bool handoffOnly=false){auto m=selectedPower();const bool hundred=m==PowerModel::AC50&&controls.ac50Hundred;const bool modern=m==PowerModel::AC50&&controls.ac50Modern;const bool revF=(m==PowerModel::RectoVintage||m==PowerModel::RectoModern)&&controls.linkPower&&controls.preamp==PreampModel::DualRectifier&&resolveRecto(controls.preamp,controls.rectoVoice)!=PreampModel::RectoMulti;if(m!=activePower||hundred!=activeAC50Hundred||modern!=activeAC50Modern||revF!=activeRevF){circuit=powerCircuit(m);if(revF){circuit.primary=2000.;circuit.feedbackTap=8.;}activeRevF=revF;if(hundred){circuit.pairs=2;circuit.primary=1700.;circuit.reservoir=100e-6;circuit.supplyR=32.5;}activePower=m;activeAC50Hundred=hundred;activeAC50Modern=modern;reset();coeff.valid=false;}auto &q=circuit;
 if((m==PowerModel::RectoVintage||m==PowerModel::RectoModern)&&(controls.powerTrial&512)){q.B=475.;q.screen=471.;}
 const bool modelChanged=!coeff.valid||coeff.model!=m;
 const bool rateChanged=!coeff.valid||coeff.dt!=dt;
 const bool rectChanged=!coeff.valid||coeff.tubeRect!=controls.tubeRect;
 const bool supplyChanged=modelChanged||rectChanged||coeff.spongy!=controls.spongy;
 if(modelChanged){
 coeff.invRatio=std::sqrt(q.load/q.primary);coeff.invFlux=1/q.fluxLimit;coeff.rs=q.load*.12;
 coeff.outputDen=std::sqrt(2.*q.load*100.);coeff.screenDrop=q.B-q.screen;coeff.ps=inverterSpec(m);coeff.feedbackScale=std::sqrt(q.feedbackTap/q.load);
 }
 if(modelChanged||rateChanged){
 coeff.magStep=dt/q.transformerL;coeff.magDen=1+100*coeff.magStep;
 constexpr double Lm=.018,omega=6.283185307*95.;
 coeff.capG=1/(omega*omega*Lm*dt);coeff.indStep=dt/Lm;
 coeff.invG=1/(1/(q.load*5.45)+coeff.indStep+coeff.capG);
 coeff.coilG=(.0005+q.leakage*q.load/q.primary)/dt;
 coeff.invDen=1/(q.load*.8+coeff.rs+coeff.coilG+coeff.invG);
 coeff.reflectedZ=1/(coeff.invDen*coeff.invRatio*coeff.invRatio);
 coeff.supplyStep=dt/q.reservoir;
 }
 if(rateChanged){coeff.screenAlpha=-std::expm1(-6.283185307*35*dt);coeff.cutA=dt/4.7e-9;coeff.modernAlpha=1-std::exp(-6.283185307*2200*dt);coeff.outputAlpha=1-std::exp(-6.283185307*8.*(1./fs));}
 if(modelChanged||rectChanged)coeff.invSupplyR=1/(q.supplyR+(controls.tubeRect?65:0));
 if(supplyChanged)coeff.target=q.B*(controls.spongy?.85:1.)-(controls.tubeRect?20:0);
 if(modelChanged||rateChanged||coeff.presence!=controls.presence){coeff.presence=controls.presence;const double pr=1-clamp(controls.presence,0.,1.);coeff.presenceR=q.presenceR*pr*(modern?pr:1.);coeff.cutDen=1000.+250000.*(1-controls.presence)+100000.+coeff.cutA;coeff.modernGain=.65*(1-controls.presence);}
 coeff.valid=true;coeff.dt=dt;coeff.model=m;coeff.tubeRect=controls.tubeRect;coeff.spongy=controls.spongy;
 auto chosen=controls.autoTube?(m==PowerModel::EVH&&controls.evhVoice==EVHVoice::BlueEL34?Tube::EL34:nativeTube(m)):controls.tube;
 if(!coeff.tubeValid||coeff.tube!=chosen){coeff.tubeValid=true;coeff.tube=chosen;coeff.tubeData=data(chosen);const auto& t=coeff.tubeData;coeff.share=t.is/t.ia;coeff.ref=1+2*valveExp.get(t.va/t.knee);coeff.u0=1.5*t.ia/t.gm;coeff.plateRef=1-valveExp.get(t.va/t.knee);coeff.plateSlopeDen=t.rp*t.ia;}
 const auto& t=coeff.tubeData;auto ps=coeff.ps;if(m==PowerModel::VHT&&controls.vhtReferenceNetwork){ps.coupling=47e-9;ps.gridLeak=100000.;}bool cathodeBias=m==PowerModel::AC30;double target=coeff.target;if(!ready||active!=chosen){auto biasData=t;if(m==PowerModel::VHT&&chosen==Tube::EL34)biasData.idle=.035;bias=cathodeBias?biasFor(biasData,std::max(1.,target-el84PlateDrop(m,chosen,q)),std::max(1.,q.screen*target/q.B-el84ScreenDrop(m,chosen,q))):nativeFixedBias(m,chosen,t,q,target);if((m==PowerModel::RectoVintage||m==PowerModel::RectoModern)&&(controls.powerTrial&256)&&(chosen==Tube::L6||chosen==Tube::EL34))bias=(chosen==Tube::L6?-51.:-39.)*((controls.powerTrial&1024)&&controls.spongy?.85:1.);cathodeV=cathodeBias?-bias:0;grid1.charge=cathodeBias?0:-bias;grid2.charge=grid1.charge;active=chosen;ready=true;}
 // 0 dBu = .775 Vrms; -14 dBFS sine = .1995 peak.
 double v=externalPreamp?x:x*5.493063; if(!externalPreamp&&!controls.powerOnly&&!controls.inverterOnly)v=auditInput.run(v,dt,aaInputFc());
 if(!externalPreamp&&!controls.powerOnly&&!controls.inverterOnly){
 v=controls.preamp==PreampModel::AC50?ac50Preamp.process(v,preampSupply(),dt,controls.gain,controls.joseGain2,controls.bass,controls.treble,controls.ac50,false,((controls.eco||LightSolver)?(controls.ac50.architecture==0?12:controls.ac50.architecture==1?6:20):(controls.ac50.architecture==0?13:controls.ac50.architecture==1?7:22))):preamp.process(v,preampSupply(),dt,controls.preamp,controls.gain,controls.bass,controls.mid,controls.treble,controls.joseEra,controls.joseExtraStage,controls.joseGain2,controls.joseArchitecture,controls.preamp==PreampModel::Jose?controls.joseBias:controls.coldBias,controls.preamp==PreampModel::Jose?controls.joseBypass:controls.coldBypass,controls.rectoVoice,controls.evhVoice,false,controls.joseSAT?1.:controls.volume,controls.joseArchitecture==JoseArchitecture::JosePostEQ,controls.brightMode,controls.presence,controls.pittHi,controls.pittBoost,controls.pittEdge,controls.pittShift,controls.joseAdd,controls.marshallLow,controls.joseStageMode,controls.benchDirect?-1.:smoothMaster(controls.master),controls.kongTight,((controls.eco||LightSolver)?190:223),!controls.eco);
 if(controls.preamp!=PreampModel::Jose)v*=controls.volume;
   if(!controls.benchDirect&&!integratedMaster())v*=nativePreampMaster();
 v=auditOutput.run(v,dt,aaStageFc());}else if(!externalPreamp&&!controls.benchDirect)v*=smoothMaster(controls.master);
 if(handoffOnly)return v;
 

#ifdef UHG_ISOLATION
 auditPreampVolts=v;
#endif
 if(m==PowerModel::AC50&&controls.ac50Modern)v*=0.7943282347242815; // -2 dB input pad before PI
 // Rectifier PI input: AC-equivalent 20 nF coupling into 1 M grid return.
 // Provisional three-channel reference; source impedance and bootstrap loading not yet resolved.
 // Advance once per sample, outside feedback solver replay. Trial bit 16 restores legacy direct input.
 if((m==PowerModel::RectoVintage||m==PowerModel::RectoModern)&&!(controls.powerTrial&16)){
  rectoPiInputCap+=dt/(1e6*20e-9+dt)*(v-rectoPiInputCap);
  v-=rectoPiInputCap;
 }

#ifdef UHG_ISOLATION
 auditPiInput=v;
#endif
 debugPreamp=std::isfinite(v)?std::clamp(v/30.,-1.,1.):0.;
 if(controls.eco&&!controls.benchDirect&&!controls.inverterOnly)return economyClosedLoop(v,m,q,ps);
 const bool closed=!controls.disableFeedback&&!controls.inverterOnly&&m!=PowerModel::RectoModern&&m!=PowerModel::AC30&&!(m==PowerModel::AC50&&!controls.ac50Modern);
 if(!closed)return detailedTrial(v,m,q,t,ps,cathodeBias,target,0.);
 // Preserve the stable same-sample feedback solver for all detailed modes.
 // Same implicit bracketed feedback algorithm as Economy; replay physical state.
 const auto oldPI=pi;const double oldFA=rectoFilterA,oldFB=rectoFilterB;const auto oldPresence=presenceNet;const auto oldGrid1=grid1,oldGrid2=grid2;
 const double oldLossyCoilI=lossyCoilI,oldPrimaryCapV=primaryCapV,oldPrimaryRoot=lastPrimaryRoot;
 const double oldPiSupplyNode=piSupplyNode,oldSupply=supply,oldScreen=screen,oldCath=cathodeV,oldMag=magI,oldFlux=flux,oldCap=capV,oldInd=indI,oldCoil=coilI,oldPeak=peakPlate,oldCut=cutState,oldModern=modernState;
 auto trial=[&](double terminal){
#ifdef UHG_ISOLATION
 ++auditFeedbackCalls;
#endif
 pi=oldPI;rectoFilterA=oldFA;rectoFilterB=oldFB;piSupplyNode=oldPiSupplyNode;presenceNet=oldPresence;grid1=oldGrid1;grid2=oldGrid2;supply=oldSupply;screen=oldScreen;cathodeV=oldCath;magI=oldMag;flux=oldFlux;capV=oldCap;indI=oldInd;coilI=oldCoil;lossyCoilI=oldLossyCoilI;primaryCapV=oldPrimaryCapV;lastPrimaryRoot=oldPrimaryRoot;peakPlate=oldPeak;cutState=oldCut;modernState=oldModern;return detailedTrial(v,m,q,t,ps,cathodeBias,target,terminal);};
 // Same implicit feedback equation and physical state replay. Secant
 // steps before both signs are known avoid the slow fixed-point startup.
 // A strict evaluation budget includes the final replay, as in the original.
 if(controls.reactiveTrial&512){
  const double tolerance=(controls.powerTrial&2048)?1e-2:1e-5;
  double lo=-4096.,hi=4096.,fl=0.,fh=0.;
  bool haveL=false,haveH=false,havePrev=false;
  double x=std::clamp(fb,lo,hi),px=x,pf=0.,best=x,bestAbs=1e300;
  double slope=(controls.reactiveTrial&1024)?std::clamp(feedbackSlope,-100.,-.1):-1.;
  for(int k=0;k<32;++k){
   double y=trial(x),f=fb-x;
   if(std::abs(f)<bestAbs){best=x;bestAbs=std::abs(f);}
   if(havePrev&&std::abs(x-px)>1e-9){double df=(f-pf)/(x-px);if(std::isfinite(df)&&df<-.1&&df>-100.)slope=df;}
   if(std::abs(f)<tolerance){
    if(controls.reactiveTrial&1024)feedbackSlope=slope;
#ifdef UHG_ISOLATION
    testFeedbackResidual=std::abs(f);
#endif
    return y;
   }
   if(f>0.){lo=x;fl=f;haveL=true;}else{hi=x;fh=f;haveH=true;}
   double next=x-f/slope;
   if(haveL&&haveH){
    const double bracket=lo+(hi-lo)*fl/(fl-fh);
    if(!(next>lo&&next<hi)||k%4==3)next=(k%4==3)?(lo+hi)*.5:bracket;
   }else if(k==0&&!(controls.reactiveTrial&1024))next=x+f*.25;
   if(!(next>lo&&next<hi)||!std::isfinite(next)){
    if(haveL&&haveH)next=(lo+hi)*.5;
    else next=std::clamp(x+f*.25,lo,hi);
   }
   if(next==x)break;
   px=x;pf=f;havePrev=true;x=next;
  }
#ifdef UHG_ISOLATION
  ++auditFeedbackExhausted;
#endif
  double y=trial(best);
#ifdef UHG_ISOLATION
  testFeedbackResidual=std::abs(fb-best);
#endif
  return y;
 }
 double lo=-4096.,hi=4096.,estimate=std::clamp(fb,lo,hi),fl=0.,fh=0.;bool haveL=false,haveH=false;
 for(int k=0;k<32;++k){double y=trial(estimate);double f=fb-estimate;if(std::abs(f)<((controls.powerTrial&2048)?1e-2:1e-5)){
#ifdef UHG_ISOLATION
 testFeedbackResidual=std::abs(f);
#endif
 return y;}if(f>0){lo=estimate;fl=f;haveL=true;}else{hi=estimate;fh=f;haveH=true;}double next=haveL&&haveH?lo+(hi-lo)*fl/(fl-fh):std::clamp(estimate+f*.25,lo,hi);if(k%4==3||!(next>lo&&next<hi))next=(lo+hi)*.5;estimate=next;}
#ifdef UHG_ISOLATION
 ++auditFeedbackExhausted;
#endif
 double y=trial(estimate);
#ifdef UHG_ISOLATION
 testFeedbackResidual=std::abs(fb-estimate);
#endif
 return y;
 }
 // Provisional AC-equivalent 12AT7 follower: finite swing and source impedance.
 // Bias supply and exact driver load line require revision-specific schematic validation.
 double piRail(PowerModel m) {
  if(controls.powerTrial&32768)return m==PowerModel::VHT&&controls.vhtBuffered?375.*supply/500.:supply*.72;
  // PI supply branch: upstream HT, series dropper and local reservoir.
  // AC30 OS/065 reference; AC50 provisional earlier circuit.
  // Remaining networks are engineering starting points, not factory-verified.
  double r=22000.,cap=22e-6;
  switch(m){
   case PowerModel::Marshall:r=22000.;cap=50e-6;break;
   case PowerModel::Peavey:r=22000.;cap=47e-6;break;
   case PowerModel::RectoVintage:case PowerModel::RectoModern:r=10000.;cap=47e-6;break;
   case PowerModel::MiniRecto:r=22000.;cap=22e-6;break;
   case PowerModel::EVH:r=22000.;cap=47e-6;break;
   case PowerModel::SLO:r=22000.;cap=47e-6;break;
   case PowerModel::AC30:r=22000.;cap=8e-6;break;
   case PowerModel::AC50:r=22000.;cap=16e-6;break;
   case PowerModel::VHT:r=33000.;cap=47e-6;break;
  }
  const auto ps=coeff.ps;
  const double upstream=m==PowerModel::AC30?supply:screen;
  if(controls.powerTrial&1){cap=m==PowerModel::MiniRecto?47e-6:cap; }
  // VHT split-load reduced-order driver has no explicit triode current state.
  // Preserve its nominal rail ratio while adding independent reservoir dynamics.
  if(m==PowerModel::VHT&&controls.vhtCathodyne){
   const double target=(controls.vhtBuffered?.75:.72)*supply;
   if(piSupplyNode<=0.)piSupplyNode=target;
   piSupplyNode+=(dt/(r*cap+dt))*(target-piSupplyNode);
   return piSupplyNode;
  }
  if(piSupplyNode<=0.) {
   // Self-consistent unloaded idle estimate, without changing live PI history.
   PhaseInverter idle;
   double a=0.,b=0.,v=upstream;
   for(int k=0;k<32;++k){idle={};idle.process(0.,0.,v,dt,a,b,ps,false);
    v=.5*v+.5*std::max(1.,upstream-r*idle.tailEstimate/ps.tail);}
   piSupplyNode=v;
  }
  const double i=std::max(0.,pi.tailEstimate/ps.tail);
  if(pi.initialized)piSupplyNode=std::max(1.,(piSupplyNode+dt/cap*(upstream/r-i))/(1.+dt/(r*cap)));
  return piSupplyNode;
 }
 double vhtDriver(double drive) const {const double swing=std::max(1.,0.24*supply);const double x=0.97*drive;const double knee=0.85*swing;const double a=std::abs(x);if(a<=knee)return x;const double room=swing-knee;return std::copysign(knee+room*(-std::expm1(-(a-knee)/room)),x);}
 // Reduced-order VHT reference: voltage amplifier followed by a balanced split-load triode.
 // Provisional AC operating point, not verified factory component values.
 void splitPhase(double input,double feedback,PowerModel m,const PhaseInverterSpec& ps,bool eco,double& a,double& b){
  if(m!=PowerModel::VHT||!controls.vhtCathodyne){pi.process(input,feedback,piRail(m),dt,a,b,ps,eco);
   // Experimental AC plate shunts and differential snubber; topology provisional.
   if((m==PowerModel::RectoVintage||m==PowerModel::RectoModern)&&(controls.powerTrial&128)){
    const double r1=1./(1./ps.plate1+1./62000.),r2=1./(1./ps.plate2+1./62000.);
    const double c=120e-12/dt,d=75e-12/dt,A=1/r1+c+d,B=1/r2+c+d;
    const double x=a/r1+(c+d)*rectoFilterA-d*rectoFilterB,y=b/r2+(c+d)*rectoFilterB-d*rectoFilterA;
    const double det=A*B-d*d;rectoFilterA=(B*x+d*y)/det;rectoFilterB=(A*y+d*x)/det;a=rectoFilterA;b=rectoFilterB;
   }return;}
  const double rail=piRail(m);
  // Equal plate/cathode loads; reserve plate-cathode voltage at maximum current.
  const double idleDrop=rail*0.225, minPlateCath=rail*0.10;
  const double positiveRoom=(rail-minPlateCath)*0.5-idleDrop;
  const double negativeRoom=idleDrop;
  const double rawDrive=controls.vhtGain*(input-feedback);
  // Linear central region, smooth approach to physical swing limits.
  const auto softSwing=[](double x,double limit){const double knee=0.8*limit;return x<=knee?x:knee+(limit-knee)*(-std::expm1(-(x-knee)/(limit-knee)));};
  // Independent common-cathode stage: provisional 55% rail plate idle,
  // 10% rail minimum plate voltage; AC polarity follows engine convention.
  const double gainPositiveRoom=rail*0.45, gainNegativeRoom=rail*0.45;
  const double drive=rawDrive>=0.?softSwing(rawDrive,gainPositiveRoom):-softSwing(-rawDrive,gainNegativeRoom);
  const double split=drive>=0.?softSwing(0.97*drive,positiveRoom):-softSwing(-0.97*drive,negativeRoom);
  // Match existing engine polarity so global feedback remains negative.
  a=split;b=-split;
 }
 double detailedTrial(double v,PowerModel m,const Circuit& q,const TubeData& t,const PhaseInverterSpec& ps,bool cathodeBias,double target,double terminal){
#ifdef UHG_ISOLATION
 if(freezeCath)cathodeV=testCath;
 if(freezeScreen)screen=testScreen;
 if(freezeSupply)supply=testSupply;
 testScreenResidual=0.;
#endif
 double feedback=(controls.disableFeedback||activePower==PowerModel::RectoModern||activePower==PowerModel::AC30||(m==PowerModel::AC50&&!controls.ac50Modern))?0.:presenceNet.process(terminal*coeff.feedbackScale,dt,(m==PowerModel::AC50&&controls.ac50Modern?((controls.powerTrial&1048576)?470000.:(controls.powerTrial&524288)?330000.:(controls.powerTrial&262144)?220000.:(controls.ac50Damping<=.5?180000.-120000.*clamp(controls.ac50Damping,0.,.5):160000.-80000.*clamp(controls.ac50Damping,.5,1.))):m==PowerModel::VHT&&controls.vhtReferenceNetwork?68000.:((m==PowerModel::RectoVintage&&(controls.powerTrial&64))?90000.:q.feedbackR)),q.feedbackGround,coeff.presenceR,(m==PowerModel::RectoVintage&&(controls.powerTrial&64))?47e-9:(m==PowerModel::AC50&&controls.ac50Modern?47e-9:q.presenceC),(nativeDepth(m,controls.evhVoice)||(m==PowerModel::AC50&&controls.ac50Modern))&&!(controls.powerTrial&2097152)?controls.resonance:0.,m==PowerModel::AC50&&controls.ac50Modern?1.:.75,m==PowerModel::Peavey?1000000.:(m==PowerModel::AC50&&controls.ac50Modern?2000000.:0.),m==PowerModel::AC50&&controls.ac50Modern?3.3e-9:4.7e-9,activeRevF?100e-9:0.);
 double d1,d2;if(controls.inverterOnly){splitPhase(v,0.,m,ps,controls.eco,d1,d2);return (d1-d2)/100.*0.251188643150958;}splitPhase(v,feedback,m,ps,controls.eco,d1,d2);
 if(m==PowerModel::AC30){d1=-d1;d2=-d2; // Physical plate AC polarity; native open loop has no feedback sign dependency.
 double diff=d1-d2;double sourceR=100000.;double a=coeff.cutA;double i=(diff-cutState)/coeff.cutDen;cutState+=a*i;d1-=i*sourceR*.5;d2+=i*sourceR*.5;}
 // Modern presence belongs to the preamp; no invented PI high-cut in power-only or modular mode.
 
 auto gridSpec=ps;
 const bool rectoNonlinearGrid=m==PowerModel::RectoVintage||m==PowerModel::RectoModern;
 // Shared nonlinear conduction law only; retain each amplifier's native grid components.
 const bool trialGrid=controls.nonlinearPowerGrid||(controls.powerTrial&4)!=0;
 if(rectoNonlinearGrid){gridSpec.coupling=47e-9;gridSpec.gridStop=(controls.powerTrial&32)?750.:1500.;}
 if(m==PowerModel::VHT&&controls.vhtBuffered){d1=vhtDriver(d1);d2=vhtDriver(d2);gridSpec.gridStop+=600.;}
 double source1=(m==PowerModel::VHT&&controls.vhtBuffered)?600.:m==PowerModel::VHT&&controls.vhtCathodyne?1000.:1./(1./ps.plate1+1./62000.);
 double source2=(m==PowerModel::VHT&&controls.vhtBuffered)?600.:m==PowerModel::VHT&&controls.vhtCathodyne?1000.:1./(1./ps.plate2+1./62000.);
 if(controls.powerTrial&2){source1=1./(1./source1+1./100000.);source2=1./(1./source2+1./100000.);}
 if(controls.powerTrial&8)gridSpec.coupling*=.5;
 // Per-tube equivalent of a shared coupling capacitor, grid return and PI source.
 // N identical parallel grids: divide shared C by N, multiply shared R by N,
 // retain each physical stopper and single-tube nonlinear current law.
 // Trial bit 32 restores legacy single-current / aggregate-stopper approximation.
 if(rectoNonlinearGrid&&!(controls.powerTrial&32)){
  gridSpec.coupling/=q.pairs;gridSpec.gridLeak*=q.pairs;
  source1*=q.pairs;source2*=q.pairs;
 }
 double g1=grid1.process(d1,cathodeBias?0:bias,dt,gridSpec,cathodeV,source1,((rectoNonlinearGrid||trialGrid)&&!(controls.powerTrial&65536)))-cathodeV,g2=grid2.process(d2,cathodeBias?0:bias,dt,gridSpec,cathodeV,source2,(rectoNonlinearGrid||trialGrid))-cathodeV;

#ifdef UHG_ISOLATION
 if(directGrid){g1=v-cathodeV;g2=-v-cathodeV;}
 testGrid1=g1;testGrid2=g2;
#endif
 // Solve plate/screen current against the same instantaneous reflected voltage.
 struct Branch {double ip,is;};
 const double localPlate=std::max(0.,supply-el84PlateDrop(m,active,q));
 const double localScreen=std::max(0.,screen-el84ScreenDrop(m,active,q));
 const double screenAvailable=std::max(0.,localScreen-cathodeV);
 const double gridBase1=coeff.u0+g1-t.vg,gridBase2=coeff.u0+g2-t.vg;
 const double screenScale=screenAvailable/t.mu;const double screenPow=std::pow(screenScale/coeff.u0,1.5);const double screenK=q.screenR*coeff.share/coeff.ref/t.vs*t.ia*screenPow;
 auto branchRaw=[&](double vp,double vg){const double plateV=vp-cathodeV;const double p=std::max(0.,plateV);const double expPlate=valveExp.get(p/t.knee);const double collect=1+2*expPlate;const double gridBase=vg==g1?gridBase1:gridBase2;auto emit=[&](double vs){double u=std::max(0.,gridBase+(vs-t.vs)/t.mu);return t.ia*(u/coeff.u0)*std::sqrt(u/coeff.u0);};double lastEmission=0.;if(controls.powerTrial&131072){double emission=emit(screenAvailable);return Branch{emission*(1-expPlate)/coeff.plateRef*std::max(0.,1+(p-t.va)/coeff.plateSlopeDen),emission*coeff.share*collect/coeff.ref*screenAvailable/t.vs};}auto screenAt=[&](double vs){lastEmission=emit(vs);return lastEmission*coeff.share*collect/coeff.ref*std::max(0.,vs)/t.vs;};if(!controls.eco&&!(controls.powerTrial&0x2000000u)&&screenAvailable>1e-6){const double w=(gridBase+(screenAvailable-t.vs)/t.mu)/screenScale;const double k=(controls.powerTrial&0x1000000u)?screenK*collect:q.screenR*coeff.share*collect/coeff.ref/t.vs*t.ia*screenPow;if(w<=0)return Branch{0.,0.};if(w<=16&&k>=0&&k<=64){double z=screenAvailable*lightEmission.get(w,k);double cur=screenAt(z);double err=z+q.screenR*cur-screenAvailable;
            if(!controls.maxAccuracy&&std::abs(err)>=.05){
              double u=std::max(0.,gridBase+(z-t.vs)/t.mu);
              double derivative=1+q.screenR*coeff.share*collect/coeff.ref/t.vs*(lastEmission+(u>1e-12?1.5*lastEmission*z/(u*t.mu):0.));
              z=std::clamp(z-err/derivative,0.,screenAvailable);
              cur=screenAt(z);err=z+q.screenR*cur-screenAvailable;
            }
            if(std::abs(err)<.05)return Branch{lastEmission*(1-expPlate)/coeff.plateRef*std::max(0.,1+(p-t.va)/coeff.plateSlopeDen),cur};}}double low=0,high=localScreen,fl=-localScreen,fh=screenAt(screenAvailable)*q.screenR;double vs=localScreen,lastScreenCurrent=0;for(int j=0;j<(controls.eco?3:6);++j){vs=(fh>fl)?low+(high-low)*(-fl)/(fh-fl):low;lastScreenCurrent=screenAt(std::max(0.,vs-cathodeV));double f=vs+lastScreenCurrent*q.screenR-localScreen;if(std::abs(f)<.05)break;if(f>0){high=vs;fh=f;fl*=.5;}else{low=vs;fl=f;fh*=.5;}} 
#ifdef UHG_ISOLATION
 testScreenResidual=std::max(testScreenResidual,std::abs(vs+lastScreenCurrent*q.screenR-localScreen));
#endif
 const double knee=(1-expPlate)/coeff.plateRef;const double slope=std::max(0.,1+(p-t.va)/coeff.plateSlopeDen);return Branch{lastEmission*knee*slope,lastScreenCurrent};};
 // Experimental physical load network. Bits: 1 lossy voice coil; 2 adaptive bracket;
 // 4 primary shunt capacitance and parallel core loss; 8 provisional open-back profile;
 // 16 resistive speaker with identical transformer; 32 explicit half-primary copper loss.
 const unsigned rt=controls.reactiveTrial;
 const bool lossy=(rt&1)!=0, adaptive=(rt&2)!=0, parasitic=(rt&4)!=0;
 const bool openBack=(rt&8)&&(m==PowerModel::AC30||m==PowerModel::AC50);
 const bool resistor=(rt&16)!=0, splitCopper=(rt&32)!=0;
 // Retain the original total differential winding resistance when moving primary
 // copper loss out of the secondary equivalent and into both plate branches.
 const double halfDcr=splitCopper?.04*q.primary:0.;
 auto branch=[&](double vp,double vg){
  auto b=branchRaw(vp,vg);
  if(!splitCopper||b.ip<=0.)return b;
  double lo=0.,hi=b.ip;
  for(int k=0;k<18;++k){double i=(lo+hi)*.5;auto a=branchRaw(vp-halfDcr*q.pairs*i,vg);
   if(a.ip>i)lo=i;else hi=i;
  }
  return branchRaw(vp-halfDcr*q.pairs*(lo+hi)*.5,vg);
 };
 // A passive BE companion model. Existing motional resonance is retained in
 // the generic lossy trial. Open-back values are deliberately provisional.
 const double scale=q.load/8.;
 const double motL=.018*scale;
 const double motHz=openBack?75.:95.;
 const double motC=1./(39.47841760435743*motHz*motHz*motL);
 const double motR=q.load*(openBack?3.5:5.45);
 const double motG=motC/dt,motStep=dt/motL;
 const double motZ=resistor?0.:1./(1./motR+motStep+motG);
 const double motHist=resistor?0.:motG*capV-indI;
 // Series L0 plus a lossy L1 || R1 voice-coil branch. Not an output EQ.
 const double voiceL=resistor?0.:(lossy?.00008:.0005)*scale;
 const double lossL=.00042*scale,lossR=(openBack?18.:24.)*scale;
 const double lossStep=dt/lossL;
 const double lossZ=lossy&&!resistor?1./(1./lossR+lossStep):0.;
 const double lossHist=-lossZ*lossyCoilI;
 const double speakerR=resistor?q.load:q.load*.8;
 const double windingR=coeff.rs-(splitCopper?.08*q.load:0.);
 const double seriesG=(voiceL+q.leakage*coeff.invRatio*coeff.invRatio)/dt;
 const double seriesZ=speakerR+windingR+seriesG+motZ+lossZ;
 const double seriesHist=motHist*motZ+lossHist-seriesG*coilI;
 const double reflectedHistory=controls.benchResistive?0.:seriesHist/coeff.invRatio;
 const double loadZ=controls.benchResistive?q.primary:seriesZ/(coeff.invRatio*coeff.invRatio);
 // Optional differential primary capacitance and core-loss shunt. Values are
 // engineering trial anchors, not measurements of a particular transformer.
 const double magDen=parasitic?1.:coeff.magDen;
 const double primaryCapG=parasitic?300e-12/dt:0.;
 const double coreG=parasitic?1./100000.:0.;
 const double reflectedZ=1./(1./loadZ+coeff.magStep/magDen+primaryCapG+coreG);
 const double primaryHistory=-magI/magDen+reflectedHistory/loadZ+primaryCapG*primaryCapV;
 double lo=-2*localPlate,hi=2*localPlate;
 Branch cachedA{},cachedB{};double cachedV=0;bool cached=false;
 unsigned primaryEvals=0;
 auto residual=[&](double v){++primaryEvals;auto a=branch(localPlate-v*.5,g1),b=branch(localPlate+v*.5,g2);cachedA=a;cachedB=b;cachedV=v;cached=true;return ((a.ip-b.ip)*q.pairs*.5+primaryHistory)*reflectedZ-v;};
 double primaryV=0;
 const bool bounded=adaptive&&(rt&64);
 const double primaryTol=(rt&128)?.01:((controls.powerTrial&0x4000000u)?.01:.00001);
 if(bounded){
  // Monotone plate-current load line: F(v) is decreasing with slope <= -1.
  // A single residual therefore bounds the root between v and v+F(v).
  // Verify the opposite sign explicitly; fall back to a widened bracket
  // only on a violation. All paths share the old 24-evaluation budget.
  constexpr unsigned budget=24;
  double x=(rt&256)?primaryHistory*reflectedZ:lastPrimaryRoot;
  double f=residual(x);double best=x,bestF=std::abs(f);
  if(bestF>primaryTol){
   double y=x+f;double fy=residual(y);
   if(std::abs(fy)<bestF){best=y;bestF=std::abs(fy);}
   double l=std::min(x,y),h=std::max(x,y);
   double fl=x<y?f:fy,fh=x<y?fy:f;
   for(int k=0;k<6&&bestF>primaryTol&&(fl<0.||fh>0.)&&primaryEvals<budget;++k){
    double span=std::max(1.,h-l);
    if(fl<0.){l-=span;fl=residual(l);if(std::abs(fl)<bestF){best=l;bestF=std::abs(fl);}}
    else {h+=span;fh=residual(h);if(std::abs(fh)<bestF){best=h;bestF=std::abs(fh);}}
   }
   const bool bracket=fl>=0.&&fh<=0.;
#ifdef UHG_ISOLATION
   if(!bracket&&bestF>primaryTol)++testBracketFailures;
#endif
   // Use a safeguarded secant step from the last two evaluations, rather
   // than repeatedly testing the physical supply endpoints.
   double prevX=x,prevF=f,curX=y,curF=fy;
   for(unsigned k=0;bracket&&primaryEvals<budget&&bestF>primaryTol;++k){
    double z=(l+h)*.5;
    if(k%4!=3&&curF!=prevF){
     double sec=curX-curF*(curX-prevX)/(curF-prevF);
     if(sec>l&&sec<h)z=sec;
    }
    if(z==l||z==h)break;
    double fz=residual(z);
    if(std::abs(fz)<bestF){best=z;bestF=std::abs(fz);}
    if(fz>0.){l=z;fl=fz;}else{h=z;fh=fz;}
    prevX=curX;prevF=curF;curX=z;curF=fz;
   }
  }
  primaryV=best;
#ifdef UHG_ISOLATION
  if(bestF>primaryTol)++testPrimaryBudgetExhausted;
#endif
 }else{
 // Reactive energy can drive the unloaded plate below cathode briefly. Do not
 // silently force a non-root at +/-2B+. Record excursions; no fictitious diode.
 if(adaptive){for(int k=0;k<12;++k){double fl=residual(lo),fh=residual(hi);if(fl>=0.&&fh<=0.)break;double span=hi-lo;if(fl<0.)lo-=span;if(fh>0.)hi+=span;}}
#ifdef UHG_ISOLATION
 if(adaptive&&(residual(lo)<0.||residual(hi)>0.))++testBracketFailures;
#endif
 double trialV=(lo+hi)*.5,oldV=0.,oldF=0.;for(int k=0;k<24;++k){double v=trialV;double f=residual(v);if(std::abs(f)<((controls.powerTrial&0x4000000u)?.01:.00001)){lo=hi=v;break;}if(f>0)lo=v;else hi=v;trialV=(lo+hi)*.5;if(!controls.eco&&k>0&&((controls.powerTrial&0x8000000u)?k%8!=7:k%4!=3)&&f!=oldF){double next=v-f*(v-oldV)/(f-oldF);if(next>lo&&next<hi)trialV=next;}oldV=v;oldF=f;}
 primaryV=(lo+hi)*.5;
 if(adaptive&&std::abs(residual(primaryV))>1e-5){for(int k=0;k<48;++k){primaryV=(lo+hi)*.5;double f=residual(primaryV);if(std::abs(f)<1e-5)break;if(f>0.)lo=primaryV;else hi=primaryV;}}
 }
 lastPrimaryRoot=primaryV;
#ifdef UHG_ISOLATION
 // Include a possible final branch re-evaluation in the workload count.
 unsigned totalEvals=primaryEvals+unsigned(!cached||cachedV!=primaryV);
 testPrimaryEvals+=totalEvals;++testPrimarySolves;
 testPrimaryMaxEvals=std::max(testPrimaryMaxEvals,totalEvals);
#endif
 const bool reuse=cached&&cachedV==primaryV;auto a1=reuse?cachedA:branch(localPlate-primaryV*.5,g1),a2=reuse?cachedB:branch(localPlate+primaryV*.5,g2);double i1=a1.ip,i2=a2.ip;
 
#ifdef UHG_ISOLATION
 testPrimaryResidual=std::abs(((i1-i2)*q.pairs*.5+primaryHistory)*reflectedZ-primaryV);
 testPrimaryKcl=testPrimaryResidual/reflectedZ;testPrimaryV=primaryV;
 testPlateMin=std::min(localPlate-primaryV*.5-halfDcr*q.pairs*i1,localPlate+primaryV*.5-halfDcr*q.pairs*i2)-cathodeV;
 testPlateMax=std::max(localPlate-primaryV*.5-halfDcr*q.pairs*i1,localPlate+primaryV*.5-halfDcr*q.pairs*i2)-cathodeV;
#endif
 peakPlate=std::max(peakPlate,std::max(i1,i2)*localPlate);
 double screens=(a1.is+a2.is)*q.pairs;measuredPlate1=i1;measuredPlate2=i2;measuredScreen=screens;if(cathodeBias){double ck=250e-6;cathodeV=clamp((cathodeV+dt*((i1+i2)*q.pairs+screens)/ck)/(1+dt/(controls.ac30CathodeR*ck)),0.,80.);}double current=(i1+i2)*q.pairs+screens+.008;
 // Backward Euler reservoir update avoids stiff explicit supply oscillation.
 supply=clamp((supply+coeff.supplyStep*(target*coeff.invSupplyR-current))/(1+coeff.supplyStep*coeff.invSupplyR),target*.45,target);
 if(controls.powerTrial&1){const double sr=m==PowerModel::MiniRecto?2200.:1000.;const double sc=m==PowerModel::MiniRecto?47e-6:22e-6;const double upstream=std::max(30.,supply-coeff.screenDrop);screen=clamp((screen+dt/sc*(upstream/sr-screens))/(1.+dt/(sr*sc)),30.,supply);}else screen+=coeff.screenAlpha*(clamp(supply-coeff.screenDrop-screens*100,30.,supply)-screen);
 double emf=primaryV;magI=(magI+coeff.magStep*emf)/magDen;primaryCapV=emf;flux+=dt*(emf-flux*35);
 // Use the same transformer voltage in the load solve and state update.
 double source=emf*coeff.invRatio;
 if(controls.benchResistive){fb=source;return 0.251188643150958*fb/coeff.outputDen;}
 // Same companion network and history as the primary root equation.
 const double oldCoilI=coilI;
 const double nextI=(source-seriesHist)/seriesZ;
 capV=(nextI+motHist)*motZ;if(!resistor)indI+=motStep*capV;
 const double lossV=lossZ*nextI+lossHist;if(lossy&&!resistor)lossyCoilI+=lossStep*lossV;
 coilI=nextI;fb=speakerR*coilI+capV+lossV+voiceL/dt*(coilI-oldCoilI);
#ifdef UHG_ISOLATION
 testSpeakerI=coilI;testWindingLoss=windingR*coilI*coilI+halfDcr*q.pairs*q.pairs*(i1*i1+i2*i2);testCoreLoss=coreG*emf*emf;
#endif
 return 0.251188643150958*fb/coeff.outputDen;
 
 }

 double economyLow=0,economyHigh=0,economyCap=0,economyInd=0,economyCoil=0;
 double economyClosedLoop(double input,PowerModel m,const Circuit& q,const PhaseInverterSpec& ps){
 const bool closed=!controls.disableFeedback&&m!=PowerModel::RectoModern&&m!=PowerModel::AC30&&!(m==PowerModel::AC50&&!controls.ac50Modern);
 const auto oldPI=pi;const double oldFA=rectoFilterA,oldFB=rectoFilterB;const auto oldPresence=presenceNet;
 const double low=economyLow,cap=economyCap,ind=economyInd,coil=economyCoil,cut=cutState,modern=modernState;
 const double oldPiSupplyNode=piSupplyNode;
 auto trial=[&](double terminal){
#ifdef UHG_ISOLATION
 ++auditFeedbackCalls;
#endif
 pi=oldPI;rectoFilterA=oldFA;rectoFilterB=oldFB;piSupplyNode=oldPiSupplyNode;presenceNet=oldPresence;economyLow=low;economyCap=cap;economyInd=ind;economyCoil=coil;cutState=cut;modernState=modern;
 double feedback=closed?presenceNet.process(terminal*coeff.feedbackScale,dt,(m==PowerModel::AC50&&controls.ac50Modern?((controls.powerTrial&1048576)?470000.:(controls.powerTrial&524288)?330000.:(controls.powerTrial&262144)?220000.:(controls.ac50Damping<=.5?180000.-120000.*clamp(controls.ac50Damping,0.,.5):160000.-80000.*clamp(controls.ac50Damping,.5,1.))):m==PowerModel::VHT&&controls.vhtReferenceNetwork?68000.:((m==PowerModel::RectoVintage&&(controls.powerTrial&64))?90000.:q.feedbackR)),q.feedbackGround,coeff.presenceR,(m==PowerModel::RectoVintage&&(controls.powerTrial&64))?47e-9:(m==PowerModel::AC50&&controls.ac50Modern?47e-9:q.presenceC),(nativeDepth(m,controls.evhVoice)||(m==PowerModel::AC50&&controls.ac50Modern))&&!(controls.powerTrial&2097152)?controls.resonance:0.,m==PowerModel::AC50&&controls.ac50Modern?1.:.75,m==PowerModel::Peavey?1000000.:(m==PowerModel::AC50&&controls.ac50Modern?2000000.:0.),m==PowerModel::AC50&&controls.ac50Modern?3.3e-9:4.7e-9,activeRevF?100e-9:0.):0.;
 double a,b;splitPhase(input,feedback,m,ps,true,a,b);
 if(m==PowerModel::VHT&&controls.vhtBuffered){a=vhtDriver(a);b=vhtDriver(b);}
 if(m==PowerModel::AC30){double i=(a-b-cutState)/coeff.cutDen;cutState+=coeff.cutA*i;a-=i*50000.;b+=i*50000.;}
 // Modern presence belongs to the preamp; no invented PI high-cut in power-only or modular mode.
 return economyPower(a-b,m,q);};
 if(!closed)return trial(0.);
 // Implicit feedback: evaluate from identical old states, commit only the accepted trial.
 double lo=-4096.,hi=4096.,x=std::clamp(fb,lo,hi),y=0.,fl=0.,fh=0.;bool haveL=false,haveH=false;
 for(int k=0;k<32;++k){y=trial(x);double f=fb-x;if(std::abs(f)<1e-5)return y;if(f>0){lo=x;fl=f;haveL=true;}else{hi=x;fh=f;haveH=true;}double next=haveL&&haveH?lo+(hi-lo)*fl/(fl-fh):std::clamp(x+f*.25,lo,hi);if(k%4==3||!(next>lo&&next<hi))next=(lo+hi)*.5;x=next;}
#ifdef UHG_ISOLATION
 ++auditFeedbackExhausted;
#endif
 return trial(x);
 }
 double economyPower(double v,PowerModel m,const Circuit& q){
 // Linear Thevenin source into passive speaker impedance; no nonlinear tube solver.
 // Open-loop source impedance; closed-loop damping emerges from the PI feedback.
 const double damping=1.1;
 const double rs=q.load*damping;
 const double low=lp(v,economyLow,m==PowerModel::AC30?65.:35.,dt);
 const double ac=v-low;
 // Approximate class-AB full drive: differential grid peak ~= twice idle bias.
 const double watts=m==PowerModel::VHT?(active==Tube::EL34?100.:120.):m==PowerModel::AC30?30.:m==PowerModel::MiniRecto?25.:m==PowerModel::AC50?50.:100.;
 const double gridPeak=2*std::max(5.,std::abs(bias));
 const double drive=ac*(std::sqrt(2*q.load*watts)/gridPeak)*(1+damping);
 constexpr double L=.018,w=6.283185307*95.;
 const double gc=1/(w*w*L*dt), gl=dt/L, z=1/(1/(q.load*5.45)+gc+gl);
 const double hist=gc*economyCap-economyInd;
 const double series=.0005/dt;
 const double current=(drive+series*economyCoil-z*hist)/(rs+q.load*.8+series+z);
 economyCap=z*(current+hist);economyInd+=gl*economyCap;economyCoil=current;
 // Physical speaker terminal voltage, before digital monitoring scaling.
 fb=drive-rs*current;
 return 0.251188643150958*fb/coeff.outputDen;
 }
 static double smoothMaster(double x){x=std::clamp(x,0.,1.);return std::expm1(4.394449154672439*x)/80.;}
 // Reduced-order loaded master: source Thevenin resistance, pot track and native PI/loop grid return.
 // Values other than the stock Marshall reference are provisional until schematic verification.
 bool integratedMaster() const {
 const auto m=controls.preamp;
 return m==PreampModel::Marshall||m==PreampModel::Peavey5150||m==PreampModel::DualRectifier||m==PreampModel::RectoOrange||m==PreampModel::RectoRed||m==PreampModel::RectoMulti||(m==PreampModel::Jose&&(controls.joseArchitecture==JoseArchitecture::Stock||controls.joseArchitecture==JoseArchitecture::HBE||(controls.joseArchitecture==JoseArchitecture::Legacy&&controls.joseExtraStage)));
 }
 double nativePreampMaster() const {
  if(controls.preamp==PreampModel::AC50&&controls.ac50.masterBypass)return 1.;
  const double t=smoothMaster(controls.master);
  if(controls.uniformMaster)return t;
  double pot=1e6,source=38000.,load=1e6;
  switch(controls.preamp){
   case PreampModel::Marshall: source=38000.;break;
   case PreampModel::Jose: source=38000.;break;
   case PreampModel::Peavey5150: source=100000.;break;
   case PreampModel::RectoOrange:case PreampModel::RectoRed:case PreampModel::RectoMulti:case PreampModel::DualRectifier: pot=1e6;source=38000.;break;
   case PreampModel::VHT: pot=1e6;source=38000.;break;
   case PreampModel::EVHBlue:case PreampModel::EVHRed:case PreampModel::EVH5150III: pot=1e6;source=38000.;break;
   case PreampModel::AC50: return t; // preserve existing AC50 master architecture
  }
  if(t<=0.)return 0.;
  const double lower=pot*t,upper=pot*(1.-t);
  const double shunt=lower*load/(lower+load);
  // Preamp output already includes nominal tone-stack termination. Normalize to
  // unloaded wiper at full travel to avoid counting source loading twice.
  const double full=pot*load/(pot+load);
  return (shunt/(source+upper+shunt))/(full/(source+full));
 }
 double preampOnlyStep(double x){double v=x*(.775*std::sqrt(2.)/std::pow(10.,-14./20.));
 v=controls.preamp==PreampModel::AC50?ac50Preamp.process(v,preampSupply(),dt,controls.gain,controls.joseGain2,controls.bass,controls.treble,controls.ac50,false,((controls.eco||LightSolver)?(controls.ac50.architecture==0?12:controls.ac50.architecture==1?6:20):(controls.ac50.architecture==0?13:controls.ac50.architecture==1?7:22))):preamp.process(v,preampSupply(),dt,controls.preamp,controls.gain,controls.bass,controls.mid,controls.treble,controls.joseEra,controls.joseExtraStage,controls.joseGain2,controls.joseArchitecture,controls.preamp==PreampModel::Jose?controls.joseBias:controls.coldBias,controls.preamp==PreampModel::Jose?controls.joseBypass:controls.coldBypass,controls.rectoVoice,controls.evhVoice,false,controls.joseSAT?1.:controls.volume,controls.joseArchitecture==JoseArchitecture::JosePostEQ,controls.brightMode,controls.presence,controls.pittHi,controls.pittBoost,controls.pittEdge,controls.pittShift,controls.joseAdd,controls.marshallLow,controls.joseStageMode,controls.benchDirect?-1.:smoothMaster(controls.master),controls.kongTight,((controls.eco||LightSolver)?190:223),!controls.eco);
 if(controls.preamp!=PreampModel::Jose)v*=controls.volume;
 if(!controls.benchDirect&&!integratedMaster())v*=nativePreampMaster();
 return 0.251188643150958*v/30.;}
 double processPreampOnly(double x){if(!std::isfinite(x))x=0;double out=0;for(int j=1;j<=oversampling;++j)out+=preampOnlyStep(prev+(x-prev)*j/oversampling);prev=x;return out/oversampling;}
 double process(double x){if(!std::isfinite(x))x=0;double out=0;for(int j=1;j<=oversampling;++j){double y=step(prev+(x-prev)*j/oversampling);if(!std::isfinite(y)){reset();return 0;}out+=y;}prev=x;double y=out/oversampling;outputDC+=coeff.outputAlpha*(y-outputDC);return y-outputDC;}
};
using Engine=EngineImpl<false>;
using LightEngine=EngineImpl<true>;
}
