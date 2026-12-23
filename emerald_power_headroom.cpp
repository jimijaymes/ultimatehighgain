#define main emerald_comparison_main
#include "emerald_power_compare.cpp"
#undef main
int main(){
 aaTrial=1;std::cout<<"power,edition,freq,pi_input_vpeak,fundamental_v,rms_v,thd_pct,H2_dBc,H3_dBc,plate_idle_v,plate_driven_v,screen_idle_v,screen_driven_v,exhausted\n"<<std::setprecision(9);
 for(double freq:{80.,330.,1000.})for(double drive:{.1,.25,.5,1.,2.,4.,8.,16.,32.})for(int p=0;p<2;++p)for(int e=0;e<2;++e){
  LightEngine power;Controls c;c.preamp=PreampModel::BritishDiamond;c.ac50.architecture=2;c.light=true;c.linkPower=false;c.power=p?PowerModel::Boutique:PowerModel::BritishDiamond50;c.ac50Modern=!p;c.reactiveLoad=ReactiveLoad::I;c.benchDirect=true;c.powerOnly=true;
  power.controls=c;configurePowerEdition(power,e);power.prepare(sr);
  Harmonic h;double bi=0,bd=0,si=0,sd=0;unsigned long long x=0;
  for(int i=0;i<total;++i){double th=tau*freq*(i-idle)/sr,y=power.step(i<idle?0.:drive*sin(th),true)*power.coeff.outputDen/.3981071705534972;
   if(!std::isfinite(y))return 1;if(i>=idle-n&&i<idle){bi+=power.supply;si+=power.screen;}
   if(i==idle+warm)x=power.auditFeedbackExhausted;
   if(i>=idle+warm){h.add(y,th,freq);bd+=power.supply;sd+=power.screen;}}
  std::cout<<(p?"Boutique_50W":"Diamond_Modern_50W")<<','<<(e?"Power":"Reference")<<','<<freq<<','<<drive<<','<<h.fundamental()<<','<<h.rms()<<','<<h.thd()<<','<<h.hd(2)<<','<<h.hd(3)<<','<<bi/n<<','<<bd/n<<','<<si/n<<','<<sd/n<<','<<(power.auditFeedbackExhausted-x)<<'\n';
 }
}
