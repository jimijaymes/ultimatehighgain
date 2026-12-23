#define main full_power_original_main
#include "full_power_compare.cpp"
#undef main
#include <sstream>
int main(int argc,char**argv){
 const std::string dir=argc>1?argv[1]:".";
 std::ifstream cal(dir+"/calibration.csv");std::string line;std::getline(cal,line);
 std::vector<double> peaks;
 while(std::getline(cal,line)){std::istringstream in(line);std::string field;for(int i=0;i<=5;++i)std::getline(in,field,',');peaks.push_back(std::stod(field));}
 auto p=models<prod_uhg::Controls>();auto t=models<uhg::Controls>();
 if(peaks.size()!=p.size())return 1;
 struct Case{std::string name;int mode;bool high;};
 const std::vector<Case> cases={{"Velociraptor 80s",0,true},{"Velociraptor 80s",1,true},{"Velociraptor 80s",2,true},{"American Grey SLO power",0,true},{"Boutique HG SS",0,true},{"Boutique HG Valve",0,true},{"AC30CC 22uF",1,true},{"AC50 Modern",1,false},{"White Modern 6L6",2,false},{"Rectifier Modern SS",2,false},{"Gold Vintage 50W",0,false}};
 std::ofstream cf(dir+"/cpu_recheck.csv");cf<<std::setprecision(12)<<"model,mode,master,variant,median_wall_ns,median_thread_ns,realtime_pct,worst128_ns,replays,exhaust,finite,min_ns,max_ns\n";
 std::vector<double>x(8192);for(size_t i=0;i<x.size();++i)x[i]=.06*(sin(tau*82.*i/rate)+.5*sin(tau*221.*i/rate)+.2*sin(tau*892.*i/rate))/1.7;
 for(auto c:cases){
  auto it=std::find_if(p.begin(),p.end(),[&](const auto& m){return m.first==c.name;});if(it==p.end())return 2;
  size_t j=it-p.begin();std::array<std::array<Cpu,5>,2>a{};
  for(int rep=0;rep<5;++rep)for(int n=0;n<2;++n){int v=(rep+n)%2;
   if(!v){auto q=quality(p[j].second,c.mode,c.high);a[v][rep]=c.mode==1?cpu<PL>(q,x):cpu<PS>(q,x);}
   else{auto q=quality(trialConfig(t[j].second,c.name,3,peaks[j]),c.mode,c.high);a[v][rep]=c.mode==1?cpu<TL>(q,x):cpu<TS>(q,x);}
  }
  for(int v=0;v<2;++v){auto b=a[v];std::sort(b.begin(),b.end(),[](auto a,auto b){return a.threadNs<b.threadNs;});auto z=b[2];double worst=0;bool finite=true;for(auto c:b){worst=std::max(worst,c.worst);finite&=c.finite;}
   cf<<c.name<<','<<c.mode<<','<<(c.high?"high":"low")<<','<<v*3<<','<<z.ns<<','<<z.threadNs<<','<<z.threadNs*rate/1e7<<','<<worst<<','<<z.replays<<','<<z.exhaust<<','<<finite<<','<<b[0].threadNs<<','<<b[4].threadNs<<std::endl;
  }
 }
}
