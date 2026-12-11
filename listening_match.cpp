#include <Amp.h>
#include <iostream>
#include <iomanip>
#include <cmath>
#include <vector>
using namespace uhg;
constexpr double pi=3.141592653589793;
void setup(Engine& e,int fs,double gain,bool boost){e.oversampling=1;auto& c=e.controls;c.preamp=PreampModel::Jose;c.joseArchitecture=JoseArchitecture::HBE;c.joseStageMode=boost?1:0;c.joseExtraStage=boost;c.joseAdd=false;c.joseEra=JoseEra::Open;c.joseSAT=true;c.kongTight=true;c.kongSmooth=0;c.kongLowHT=false;c.gain=c.joseGain2=gain;c.brightMode=c.kongBright2=10;c.kongTrim=.67;c.bass=c.mid=c.treble=c.presence=.5;c.master=.25;c.linkPower=true;c.marshallModern=true;c.modernNfb=.75;c.resonance=c.modernResonance=.7;c.modernPresenceC=100e-9;c.modernResonanceC=4.7e-9;c.modernDeep=false;c.autoTube=false;c.tube=Tube::EL34;e.prepare(fs);}
double mag(const std::vector<double>& x,double f,int fs){double a=0,b=0;for(size_t i=0;i<x.size();++i){double p=2*pi*f*i/fs;a+=x[i]*sin(p);b+=x[i]*cos(p);}return sqrt(2*(a*a+b*b))/x.size();}
int main(int argc,char**argv){double gain=atof(argv[1]);bool boost=atoi(argv[2]);int fs=atoi(argv[3]);std::cout<<std::setprecision(12)<<"gain,boost,rate,node,input_peak,hz,two,rms,F,H2,H3,H4,H5,H6,H7,H8,H9,H10,H11,H12,H13,H14,H15,H16,H17,H18,H19,H20,THD,IMD1300,IMD1700\n";
for(double amp:{.02,.2,.8})for(int hz:{100,400,700,1000,2000})for(int two=0;two<=(hz==700);++two){for(int full:{0,1}){if(full&&fs!=48000)continue;Engine e;setup(e,fs,gain,boost);for(int n=0;n<fs/5;++n){if(full)e.process(0.);else e.processPreampOnly(0.);}std::vector<double> y;for(int n=0;n<fs/2;++n){double t=double(n)/fs;double x=amp*(sin(2*pi*hz*t)+(two?sin(2*pi*1000*t):0.))/(two?2:1)/5.493063;double v=full?e.process(x):e.processPreampOnly(x);if(n>=4*fs/10)y.push_back(v);}double mean=0,sq=0;for(auto v:y){mean+=v;sq+=v*v;}mean/=y.size();double rms=sqrt(std::max(0.,sq/y.size()-mean*mean)),f=mag(y,hz,fs),h2=0;std::cout<<gain<<','<<boost<<','<<fs<<','<<(full?"full":"pre")<<','<<amp<<','<<hz<<','<<two<<','<<rms<<','<<f;for(int h=2;h<=20;++h){double v=h*hz<fs/2?mag(y,h*hz,fs):-1.;if(v>=0)h2+=v*v;std::cout<<','<<v;}std::cout<<','<<(two?-1.:sqrt(h2)/std::max(f,1e-15))<<','<<(two?mag(y,1300,fs):0.)<<','<<(two?mag(y,1700,fs):0.)<<'\n';}}}
