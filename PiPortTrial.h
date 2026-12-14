#pragma once
#ifdef UHG_PI_FULLAMP_TRIAL
namespace uhg {
inline thread_local int piFullMode=0;
inline thread_local bool piFast=false;
inline thread_local bool piJacobian=false;
inline thread_local double piFullSourceR=50000.;
struct Port{double grid=0,ig=0,returnI=0,capI=0;};
struct Plate{double p=0,ip=0,g=0,ic=0,slope=0,ipP=0,ipG=0,ipK=0,capP=0;};
struct PhysicalPiTrial{
 double dt=1./48000.,feedback=0.,feedbackCap=0.,diffHistory=0.,lastInput=0.,lastError=0.;
 PhaseInverterSpec spec;double supply=0.,bias=0.,threshold=0.,pairs=2.,sourceR=50000.;bool nonlinear=true;
 double inputC=22e-9,referenceC=100e-9,rg=1e6; // provisional common LTP values, not a schematic transcription
 double inCharge[2]{},outCharge[2]{},dc[2]{},plateSeed[2]{},cath=0,ref=0;bool ready=false;
 double current(double p,double g,double k){constexpr double K=.0012/(1.125*1.0606601717798212);double u=std::max(0.,1.125+g-k+2.+(p-k-250.)/100.);return K*u*std::sqrt(u)*std::clamp((p-k)/10.,0.,1.);}
 // Monotonic positive-grid equation A*u+B*u^(3/2)=D.
 // Solve in sqrt(u) with safeguarded Newton, preserving the original current law.
 static double positiveRoot(double A,double B,double D){
  if(D<=0.)return 0.;
  double hi=std::sqrt(D/A),lo=0.,x=std::min(hi,std::cbrt(D/B));
  for(int j=0;j<16;++j){double f=x*x*(A+B*x)-D;if(std::abs(f)<1e-12)return x*x;if(f>0.)hi=x;else lo=x;double d=x*(2.*A+3.*B*x),next=x-f/d;x=next>lo&&next<hi?next:(lo+hi)*.5;}return x*x;
 }
  Port input(double signal,double k,double j,int side){
  double gc=1./((side?0.:sourceR)+dt/(side?referenceC:inputC)),gl=1./rg,rhs=gc*(signal-inCharge[side])+gl*j,g=rhs/(gc+gl);
  if(g>k&&piFast)g=k+positiveRoot(gc+gl,1e-4,rhs-(gc+gl)*k);
  else if(g>k){double lo=k,hi=g;for(int z=0;z<16;++z){double v=(lo+hi)*.5,u=v-k;if((gc+gl)*v+1e-4*u*std::sqrt(u)>rhs)hi=v;else lo=v;}g=(lo+hi)*.5;}
  double u=std::max(0.,g-k);return {g,1e-4*u*std::sqrt(u),gl*(g-j),gc*(signal-inCharge[side]-g)};
 }
 Plate output(double p,double g,double k,double rp,int side,bool coupled){
  double gc=spec.coupling/dt,gl=1./spec.gridLeak,gs=1./(spec.gridStop*pairs);
  double rhs=gc*(p-outCharge[side])+gl*bias,den=gc+gl,v=rhs/den,w=v;
  if(v>threshold&&nonlinear&&piFast){double u=positiveRoot(den,(den/gs+1.)*pairs*1e-4,rhs-den*threshold);v=threshold+u;w=v+pairs*1e-4*u*std::sqrt(u)/gs;}
  else if(v>threshold){if(nonlinear){double lo=threshold,hi=v;double x=(lo+hi)*.5;for(int z=0;z<18;++z){double u=std::max(0.,x-threshold),ig=pairs*1e-4*u*std::sqrt(u),f=den*(x+ig/gs)+ig-rhs;if(std::abs(f)<1e-10)break;if(f>0)hi=x;else lo=x;double d=den+(den/gs+1.)*pairs*1.5e-4*std::sqrt(u),next=x-f/d;if(z<17)x=next>lo&&next<hi?next:(lo+hi)*.5;}v=x;double u=v-threshold;w=v+pairs*1e-4*u*std::sqrt(u)/gs;}else{w=(rhs+gs*threshold)/(den+gs);v=threshold;}}
  double slope=0.,ipP=0.,ipG=0.,ipK=0.,capP=0.,ip=0.;
  if(piFast){
   constexpr double K=.0012/(1.125*1.0606601717798212);
   double vp=p-k,u=std::max(0.,1.125+g-k+2.+(vp-250.)/100.),root=std::sqrt(u);
   double knee=std::clamp(vp/10.,0.,1.);ip=K*u*root*knee;
    double ipSlope=K*(.015*root*knee+((vp>0.&&vp<10.)?u*root/10.:0.));
   double dg=(v>threshold&&nonlinear)?pairs*1.5e-4*std::sqrt(v-threshold):0.;
   double capSlope=gc*gl/den;
   if(rhs/den>threshold)capSlope=nonlinear?gc*(gl*(1.+dg/gs)+dg)/(den*(1.+dg/gs)+dg):gc*(gl+gs)/(den+gs);
   slope=ipSlope+capSlope;ipP=ipSlope;ipG=K*1.5*root*knee;ipK=-ipP-ipG;capP=capSlope;
  }
  return {p,piFast?ip:current(p,g,k),v,gc*(p-outCharge[side]-w),slope,ipP,ipG,ipK,capP};
 }
 Plate solvePlate(double g,double k,double rp,int side,bool loaded){
  if(!loaded){double p=supply-rp*PhaseInverter::current(g,k,supply,rp);return output(p,g,k,rp,side,false);}
  // Physical polarity: a rising plate sources charging current into the power grid network.
  // Plate KCL includes that current, without a second artificial plate source resistor.
  double lo=std::min(0.,outCharge[side]+bias)-supply,hi=std::max(supply,outCharge[side]+threshold)+supply;
  double p=std::clamp(piFast?plateSeed[side]:dc[side],lo,hi);Plate a{};for(int z=0;z<26;++z){a=output(p,g,k,rp,side,true);double f=(supply-p)/rp-a.ip-a.ic;if(std::abs(f)<1e-9||z==25){if(piJacobian)plateSeed[side]=p;return a;}if(f>0)lo=p;else hi=p;double d;if(piFast)d=-1./rp-a.slope;else{double pp=p+.01;auto b=output(pp,g,k,rp,side,true);d=-1./rp-(b.ip+b.ic-a.ip-a.ic)/.01;}double next=p-f/d;p=std::isfinite(next)&&next>lo&&next<hi?next:(lo+hi)*.5;}return a;
 }
 struct Sample{double in,g1,g2,p1,p2,k,j,ig1,ig2,ic1,ic2,residual;};
 Sample step(double drive,int mode,double fb,double rail,double step,PhaseInverterSpec cfg,double fixedBias,double pairCount,bool nl){
 dt=step;feedback=fb;supply=rail;spec=cfg;bias=fixedBias;pairs=pairCount;nonlinear=nl;
  bool physicalInput=mode==1||mode==4,loaded=mode>=3;
  if(!ready){PhaseInverter pi;double a,b;pi.process(0.,0.,supply,dt,a,b,spec);cath=pi.tailEstimate;ref=pi.gridReference;dc[0]=pi.dc1;dc[1]=pi.dc2;for(int z=0;z<2;++z){inCharge[z]=-ref;outCharge[z]=dc[z]-bias;plateSeed[z]=dc[z];}ready=true;}
  feedbackCap+=dt/(.1+dt)*(feedback-feedbackCap);const double acFeedback=feedback-feedbackCap;
 Port a{},b{};Plate p{},q{};double j=0.,f=0.,df=0.;
  auto eval=[&](double k){
   if(physicalInput){
    // Junction below bias resistor: current balance includes grid-return current.
    double rt=spec.tail-spec.biasR;j=feedback+(k-feedback)*rt/spec.tail;
    for(int z=0;z<4;++z){a=input(drive,k,j,0);b=input(feedback,k,j,1);j=(k/spec.biasR+feedback/rt+a.returnI+b.returnI)/(1./spec.biasR+1./rt);}
    a=input(drive,k,j,0);b=input(feedback,k,j,1);
   }else{j=(k-feedback)*(1.-spec.biasR/spec.tail);a={drive+ref,0.,0.,0.};b={acFeedback+ref,0.,0.,0.};}
   p=solvePlate(a.grid,k,spec.plate1,0,loaded);q=solvePlate(b.grid,k,spec.plate2,1,loaded);
   f=physicalInput?(p.ip+q.ip+a.ig+b.ig)*spec.biasR+j-k:feedback+(p.ip+q.ip)*spec.tail-k;
   if(piJacobian&&physicalInput&&loaded){
    const double gl=1./rg,rt=spec.tail-spec.biasR;
    double ga[2],gk[2],ig[2];Port ports[]={a,b};
    for(int z=0;z<2;++z){double gc=1./((z?0.:sourceR)+dt/(z?referenceC:inputC));ig[z]=1.5e-4*std::sqrt(std::max(0.,ports[z].grid-k));double d=gc+gl+ig[z];ga[z]=gl/d;gk[z]=ig[z]/d;}
    double jp=(1./spec.biasR+gl*(gk[0]+gk[1]))/(1./spec.biasR+1./rt+gl*(2.-ga[0]-ga[1]));
    double gp1=gk[0]+ga[0]*jp,gp2=gk[1]+ga[1]*jp;
    auto deriv=[](const Plate& a,double gp,double rp){double x=1./rp+a.capP;return (a.ipG*gp+a.ipK)*x/(x+a.ipP);};
    df=spec.biasR*(deriv(p,gp1,spec.plate1)+deriv(q,gp2,spec.plate2)+ig[0]*(gp1-1.)+ig[1]*(gp2-1.))+jp-1.;
   }
   return f;
  };
  double lo=std::min(0.,feedback),hi=supply,k=std::clamp(cath,lo,hi),prev=0.,prevF=0.;for(int z=0;z<24;++z){double f=eval(k);if(std::abs(f)<1e-6)break;if(f>0)lo=k;else hi=k;double next=(lo+hi)*.5;if(piJacobian&&physicalInput&&loaded&&df<0.){double n=k-f/df;if(n>lo&&n<hi)next=n;}else if(z&&f!=prevF){double sec=k-f*(k-prev)/(f-prevF);if(sec>lo&&sec<hi&&z%5!=4)next=sec;}prev=k;prevF=f;if(z<23)k=next;}
  cath=k;if(!piJacobian)eval(cath);
  ref+=dt/(.022+dt)*(j-ref);
  if(physicalInput){inCharge[0]+=dt/inputC*a.capI;inCharge[1]+=dt/referenceC*b.capI;}
  if(loaded){outCharge[0]+=dt/spec.coupling*p.ic;outCharge[1]+=dt/spec.coupling*q.ic;plateSeed[0]=p.p;plateSeed[1]=q.p;}
  double err=std::abs(f)/spec.tail;if(loaded)err=std::max({err,std::abs((supply-p.p)/spec.plate1-p.ip-p.ic),std::abs((supply-q.p)/spec.plate2-q.ip-q.ic)});
  lastInput=physicalInput?a.grid-j:drive;lastError=err;return {lastInput,p.g,q.g,p.p,q.p,cath,j,a.ig,b.ig,p.ic,q.ic,err};
 }
};
}
#endif
