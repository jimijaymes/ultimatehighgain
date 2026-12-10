#include <sstream>
#include <cstdlib>
#include "Amp.h"
#include <iostream>
#include <vector>
#include <array>
#include <algorithm>
#include <cmath>
using namespace uhg;
constexpr double pi0=3.141592653589793;
struct F {std::array<double,8> v{};};
F measure(Controls c){Engine e;e.controls=c;e.prepare(48000);F f;int j=0;for(double hz:{100.,400.,1000.,3000.}){double ss=0,si=0,co=0;for(int n=0;n<9600;n++){double a=2*pi0*hz*n/48000.;double y=e.process(.035*sin(a));if(n>=4800){ss+=y*y;si+=y*sin(a);co+=y*cos(a);}}double rms=sqrt(ss/4800),fund=sqrt(2*(si*si+co*co))/4800;f.v[j++]=20*log10(std::max(rms,1e-12));f.v[j++]=sqrt(std::max(0.,rms*rms-fund*fund))/std::max(fund,1e-12);}return f;}
int main(){Controls c;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseEra=static_cast<JoseEra>(0);c.master=.4;c.bass=c.mid=c.treble=c.presence=.5;c.joseStageMode=0;c.joseExtraStage=false;c.joseSAT=true;c.kongTrim=.6;c.kongBright2=0;c.kongSmooth=false;c.kongTight=false;c.brightMode=10;std::cout<<"cold,trial,seriesOhms,gain1,gain2,hz,stage,rms,thd,vpp,gridMax,cathMean,gridOverFraction\n";for(bool cold:{false,true})for(int gang:{-1,0})for(double r:{470000.,330000.,220000.,100000.})for(double g:{.2,.5,.8,1.})for(double g2:{.5,.7,1.})for(double hz:{100.,400.,1000.,3000.}){if(!cold&&r!=470000.)continue;c.joseAdd=cold;c.gain=g;c.joseGain2=g2;godzillaFrontR=gang<0?0.:470000.;godzillaLaterR=0.;godzillaMovePad=false;godzillaDualPad=0;godzillaSecondPad=1.;godzillaPhysicalGang=0;godzillaPhysicalSeries=0.;godzillaPotTrial=0;godzillaColdSeries=r;const double warm[]={0.,220000.,470000.,680000.},cl[]={0.,100000.,220000.,330000.};godzillaRecoveryStop=0.;Engine e;e.controls=c;e.prepare(48000);double sum[5]{},sq[5]{},si[5]{},co[5]{},lo[5],hi[5],gm[5],ca[5]{},over[5]{};for(int j=0;j<5;j++){lo[j]=1e9;hi[j]=gm[j]=-1e9;}for(int n=0;n<14400;n++){double a=2*pi0*hz*n/48000.;e.process(.035*sin(a));if(n<9600)continue;for(int j=0;j<5;j++){double v=e.preamp.frontAudit[j];sum[j]+=v;sq[j]+=v*v;si[j]+=v*sin(a);co[j]+=v*cos(a);lo[j]=std::min(lo[j],v);hi[j]=std::max(hi[j],v);if(j<4){double grid=e.preamp.frontGrid[j], cath=e.preamp.frontCath[j];gm[j]=std::max(gm[j],grid);ca[j]+=cath;over[j]+=grid>cath+.5;}}}for(int j=0;j<5;j++){if(j==0&&gang<0)continue;double rms=sqrt(std::max(0.,sq[j]/4800.-pow(sum[j]/4800.,2))),fund=sqrt(2*(si[j]*si[j]+co[j]*co[j]))/4800.;std::cout<<cold<<","<<gang<<","<<r<<","<<g<<","<<g2<<","<<hz<<","<<j<<","<<rms<<","<<sqrt(std::max(0.,rms*rms-fund*fund))/std::max(fund,1e-12)<<","<<hi[j]-lo[j]<<","<<(j<4?gm[j]:0)<<","<<ca[j]/4800.<<","<<over[j]/4800.<<"\n";}}}
