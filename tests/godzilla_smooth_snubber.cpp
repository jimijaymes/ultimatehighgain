#include "Amp.h"
#include <cmath>
#include <iostream>
#include <cstdlib>
#include <array>
using namespace uhg;
int main(int argc,char** argv){
 constexpr double pi=3.141592653589793,fs=48000.,cal=.775*1.4142135623730951/.19952623149688797;constexpr int N=4800,W=9600;
 const int mode=argc>1?std::atoi(argv[1]):0,voice=argc>2?std::atoi(argv[2]):0;
 std::cout<<"trial,mode,voice,smooth,gain,input_vpeak,freq,fundamental_vpeak,rms,thd_pct,h2,h3,h4,h5,h6,h7,h8,h9,h10,hf_harmonic_rms,finite\n";
 for(int trial: {0,1,2,3})for(int smooth:{0,1,2,3}){if(smooth==0&&trial!=0)continue;for(double gain:{.5,.85})for(double input:{.015,.15})for(double freq:{20.,50.,100.,200.,400.,800.,1000.,1600.,2500.,3000.,4000.,5000.,6300.,8000.,10000.,12500.,16000.,20000.}){
  smoothSnubberTrial=trial;Engine e;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=mode;c.joseExtraStage=true;c.joseAdd=voice!=0;c.joseBias=voice==2?ColdBias::Soldano:voice==1?ColdBias::Marshall:ColdBias::Native;c.kongSmooth=smooth;c.gain=gain;c.joseGain2=gain;c.kongTrim=.67;c.kongBoostLevel=.7;c.joseEra=JoseEra::Open;c.brightMode=c.kongBright2=10;c.master=.25;e.oversampling=2;e.prepare(fs);
  std::array<double,11> re{},im{},mag{};double ss=0.,mean=0.;bool finite=true;
  for(int i=0;i<W+N;++i){double y=e.processPreampOnly(input/cal*std::sin(2*pi*freq*i/fs));finite&=std::isfinite(y);if(i<W)continue;ss+=y*y;mean+=y;for(int h=1;h<=10&&h*freq<fs/2;++h){double a=2*pi*h*freq*i/fs;re[h]+=y*std::cos(a);im[h]+=y*std::sin(a);}}
  double hs=0,hf=0;for(int h=1;h<=10&&h*freq<fs/2;++h){mag[h]=2*std::hypot(re[h],im[h])/N;if(h>1){hs+=mag[h]*mag[h];if(h*freq>=6000)hf+=mag[h]*mag[h];}}
  if(!finite)return 2;std::cout<<trial<<','<<mode<<','<<voice<<','<<smooth<<','<<gain<<','<<input<<','<<freq<<','<<mag[1]<<','<<std::sqrt(std::max(0.,ss/N-mean*mean/(N*N)))<<','<<100*std::sqrt(hs)/std::max(1e-15,mag[1]);for(int h=2;h<=10;++h)std::cout<<','<<mag[h];std::cout<<','<<std::sqrt(hf/2)<<','<<finite<<'\n';
 }}
}
