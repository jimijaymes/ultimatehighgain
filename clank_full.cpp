#include "Amp.h"
#include <iostream>
#include <iomanip>
#include <cmath>
#include <chrono>
using namespace uhg;
#ifndef AUDIT_RATE
#define AUDIT_RATE 96000
#endif
constexpr double fs=AUDIT_RATE,pi=3.141592653589793;
struct Stat{double sum=0,sq=0,cs[33]{},sn[33]{};int n=0;void add(double x,const double* co,const double* si){sum+=x;sq+=x*x;for(int h=0;h<33;++h){cs[h]+=x*co[h];sn[h]+=x*si[h];}++n;}double peak(int h)const{return 2.*hypot(cs[h],sn[h])/n;}};
int main(int argc,char**argv){int chupa=atoi(argv[1]),before=atoi(argv[2]);peakAuditBefore=before;bilateralAudit=true;
std::cout<<std::setprecision(12)<<"chupa,before,tight,cap,gain2,amp,hz,two,solver,node,dc,rms,F";for(int h=2;h<=30;++h)std::cout<<",H"<<h;std::cout<<",HF,IMDlow,IMDhigh,plate_KCL_A,failed_samples,max_iterations,samples,pair_max_output_V,local_KCL_A,local_failures,local_iterations\n";
for(int tight:{0,1})for(int cap:{0,1,9,10,8,5})for(double gain2:{.05,.1,.2,.3,.5,.8,1.})for(double amp:{.02,.2,.8})for(double hz:{82.,100.,200.,400.,1000.}){
 int two=hz==8100.;double f=two?100.:hz,hf=8100.;
 double freq[33];for(int h=0;h<30;++h)freq[h]=(h+1)*f;freq[30]=hf;freq[31]=hf-f;freq[32]=hf+f;
 Engine e[3];for(auto& a:e){a.oversampling=1;a.prepare(fs);auto& c=a.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=JoseEra::Open;c.joseExtraStage=false;c.joseStageMode=0;c.joseAdd=false;c.kongSlope=0;c.kongSmooth=0;c.kongBright2=cap;c.brightMode=0;c.kongLowHT=chupa;c.kongTight=tight;c.gain=1.;c.joseGain2=gain2;c.master=.4;c.bass=c.mid=c.treble=.5;c.linkPower=false;c.power=PowerModel::Marshall;c.marshallModern=true;c.autoTube=false;c.tube=Tube::EL34;}
 bilateralResidual=dynamicResidual=0.;bilateralFailures=bilateralSamples=dynamicFailures=0;bilateralIterations=dynamicIterations=0;double maxOut=0.;
 Stat z[3][11];
 for(int n=0;n<int(.20*fs);++n){double t=n/fs,x=n<int(.05*fs)?0.:amp/5.493063*(sin(2*pi*f*t)+(two?sin(2*pi*hf*t):0.));double y[3];for(int k=0;k<3;++k){bilateral=k>0;dynamicGrid=k==2;y[k]=e[k].step(x,false,true);if(!std::isfinite(y[k]))return 2;}
 if(n>=int(.10*fs)){maxOut=std::max(maxOut,std::abs(y[0]-y[1]));double co[33],si[33];for(int h=0;h<33;++h){co[h]=cos(2*pi*freq[h]*t);si[h]=sin(2*pi*freq[h]*t);}for(int k=0;k<3;++k){auto& s=e[k].preamp.stages[2];auto& p=e[k].preamp.stages[1];double vals[]={y[k],p.auditPlate,s.auditIn,s.auditTop,s.auditW,s.auditGrid,s.auditPlate,s.auditPeakCurrent,s.auditGridCurrent,e[k].preamp.stages[0].auditPlate,p.auditGrid};for(int j=0;j<11;++j)z[k][j].add(vals[j],co,si);}}}
 const char* names[]={"output","previous_plate","network_in","top","wiper","grid","plate","peaker_cap_A","grid_current_A","first_plate","previous_grid"};
 for(int k=0;k<3;++k)for(int j=0;j<11;++j){auto& a=z[k][j];double dc=a.sum/a.n;std::cout<<chupa<<','<<before<<','<<tight<<','<<cap<<','<<gain2<<','<<amp<<','<<hz<<','<<two<<','<<k<<','<<names[j]<<','<<dc<<','<<sqrt(std::max(0.,a.sq/a.n-dc*dc));for(int h=0;h<33;++h)std::cout<<','<<(freq[h]<fs/2?a.peak(h):-1.);std::cout<<','<<bilateralResidual<<','<<bilateralFailures<<','<<bilateralIterations<<','<<bilateralSamples<<','<<maxOut<<','<<dynamicResidual<<','<<dynamicFailures<<','<<dynamicIterations<<'\n';}
}}
