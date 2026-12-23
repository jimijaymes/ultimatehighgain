#define main full_power_original_main
#include "full_power_compare.cpp"
#undef main
#include <sstream>
template<class E,class C> auto drive(C c,double input,double f){
 c.powerOnly=true;c.benchDirect=true;c.master=1.;auto e=std::make_unique<E>();e->controls=c;e->prepare(rate*wf);
 constexpr int sr=rate*wf,warm=sr/5,n=sr/10;
 for(int i=0;i<warm;++i)e->step(input*sin(tau*f*i/sr),true);
 Tone z;std::array<std::complex<double>,11>d{};auto count=e->auditFeedbackExhausted;
 for(int i=0;i<n;++i){double y=e->step(input*sin(tau*f*(i+warm)/sr),true);z.rms+=y*y;z.p+=e->supply;z.s+=e->screen;z.flux=std::max(z.flux,std::abs(e->flux));z.finite&=std::isfinite(y)&&std::isfinite(e->supply)&&std::isfinite(e->screen)&&e->supply>0&&e->screen>0;
   for(int h=1;h<=10;++h)d[h]+=std::complex<double>(y*cos(tau*h*f*i/sr),-y*sin(tau*h*f*i/sr));
 }
 z.fund=2*std::abs(d[1])/n;z.rms=sqrt(z.rms/n);double harm=0;for(int i=2;i<=10;++i)harm+=norm(d[i]);double den=std::max(std::abs(d[1]),1e-30);z.thd=100*sqrt(harm)/den;z.h2=100*std::abs(d[2])/den;z.h3=100*std::abs(d[3])/den;z.p/=n;z.s/=n;z.exhaust=double(e->auditFeedbackExhausted-count)/n;return z;
}
int main(int argc,char**argv){
 std::string dir=argc>1?argv[1]:".";
 std::ifstream cal(dir+"/calibration.csv");std::string line;std::getline(cal,line);std::vector<double> peaks;
 while(std::getline(cal,line)){std::istringstream in(line);std::string f;for(int i=0;i<=5;++i)std::getline(in,f,',');peaks.push_back(std::stod(f));}
 auto p=models<prod_uhg::Controls>();auto t=models<uhg::Controls>();if(peaks.size()!=p.size())return 1;
 std::ofstream o(dir+"/drive_sweep.csv");o<<std::setprecision(12)<<"model,variant,hz,pi_input_volts_peak,fund,thd_pct,h2_pct,h3_pct,flux_Vs,plate,screen,exhaust,finite\n";
 for(auto name:{"AC30 SS 32uF","AC50 MkIII","AC50 Modern","American Tight KT88","Velociraptor 80s"}){
  auto it=std::find_if(p.begin(),p.end(),[&](const auto&a){return a.first==name;});if(it==p.end())return 2;size_t j=it-p.begin();
  for(double f:{80.,1000.})for(double input:{.25,1.,4.,16.,32.})for(int v:{0,1,3}){
   auto z=v==0?drive<prod_uhg::Engine>(p[j].second,input,f):drive<uhg::Engine>(trialConfig(t[j].second,name,v,peaks[j]),input,f);
   o<<name<<','<<v<<','<<f<<','<<input<<','<<z.fund<<','<<z.thd<<','<<z.h2<<','<<z.h3<<','<<z.flux<<','<<z.p<<','<<z.s<<','<<z.exhaust<<','<<z.finite<<std::endl;
  }
 }
 return 0;
}
