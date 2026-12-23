#define main full_power_original_main
#include "full_power_compare.cpp"
#undef main
#include <sstream>
using US=uhg::processing::Split<uhg::Engine>;
uhg::Controls mini(uhg::Controls c,int v,double peak){
  c.supplyTrial=v==0?0:2;c.supplyPeak=peak;c.transformerTrial=v>0;
  if(v>=2){c.miniPrimary=7000.;c.ironProfileOverride=v==2?8:9;c.ironLeakageH=.012;c.ironParasitics=true;}
  return c;
}
uhg::Controls ac30(uhg::Controls c,int v,double cap,double bias,double peak){
 c.tubeRect=true;c.supplyTrial=2;c.supplyPeak=peak;c.ac30FilterUF=cap;c.ac30CathodeR=bias;c.transformerTrial=true;
 if(v>=1){c.ironProfileOverride=v==1?10:11;c.ironLeakageH=.015;c.ironParasitics=true;}
 return c;
}
int main(int argc,char**argv){
 std::string dir=argc>1?argv[1]:".";
 auto p=models<prod_uhg::Controls>();auto t=models<uhg::Controls>();
 auto idx=[&](std::string name){return std::find_if(t.begin(),t.end(),[&](auto m){return m.first==name;})-t.begin();};
 auto mi=idx("Diamond Mini"),ai=idx("AC30 SS 32uF");auto mc=t[mi].second,ac=t[ai].second;
 std::ofstream mt(dir+"/mini_tone.csv");mt<<std::setprecision(12)<<"variant,master,hz,fund,thd_pct,plate,screen,flux,finite\n";
 double mp=439.9;for(int k=0;k<2;++k){double target=idle<prod_uhg::Engine>(p[mi].second).plate;mp+=1.08*(target-idle<uhg::Engine>(mini(mc,2,mp)).plate);}
 for(int v:{0,1,2,3})for(bool h:{false,true})for(double f:{40.,80.,1000.,8000.}){
  auto z=v==0?tone<PS>(quality(p[mi].second,0,h),f):tone<US>(quality(mini(mc,v,mp),0,h),f);
  mt<<v<<','<<(h?"high":"low")<<','<<f<<','<<z.fund<<','<<z.thd<<','<<z.p<<','<<z.s<<','<<z.flux<<','<<z.finite<<std::endl;
 }
 // AC30: calibrate once at Hot/Vintage, then do not retune source when caps/bias switch.
 double peak=390.;
 for(int k=0;k<4;++k)peak+=1.08*(339.-idle<uhg::Engine>(ac30(ac,1,22.,50.,peak)).plate);
 std::ofstream ao(dir+"/ac30_switch_tone.csv");ao<<std::setprecision(12)<<"iron,cap_uF,cathode_ohm,source_peak,idle_plate,idle_screen,idle_plate_mA,idle_screen_mA,master,hz,fund,thd_pct,plate,screen,plate_pkpk,screen_pkpk,flux,finite\n";
 for(int v:{0,1,2})for(double cap:{22.,44.})for(double rk:{50.,82.}){
  auto c=ac30(ac,v,cap,rk,peak);auto i=idle<uhg::Engine>(c);
  for(bool h:{false,true})for(double f:{40.,80.,1000.}){
   auto z=tone<US>(quality(c,0,h),f);
   ao<<v<<','<<cap<<','<<rk<<','<<peak<<','<<i.plate<<','<<i.screen<<','<<i.plateMA<<','<<i.screenMA<<','<<(h?"high":"low")<<','<<f<<','<<z.fund<<','<<z.thd<<','<<z.p<<','<<z.s<<','<<z.pmax-z.pmin<<','<<z.smax-z.smin<<','<<z.flux<<','<<z.finite<<std::endl;
  }
 }
 return 0;
}
