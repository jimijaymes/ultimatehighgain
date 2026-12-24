from pathlib import Path
import sys,shutil
name=sys.argv[1];p=Path(name);p.mkdir(exist_ok=True)
for h in Path('base').glob('*.h'):shutil.copyfile(h,p/h.name)
s=Path('base/Amp.h').read_text();t=Path('base/Tubes.h').read_text()
def rep(a,b):
 global s
 assert a in s,a
 s=s.replace(a,b,1)
if 'reuse' in name:
 start=s.index(' const double loadHistory=coeff.capG*capV-indI;',s.index('double detailedTrial('))
 end=s.index(' double lo=std::min(-2*localPlate',start)
 block=s[start:end]
 fields='loadHistory,reflectedHistory,loadZ,magDen,magHistory,reflectedZ,primaryDen,totalHistory,freeV'
 rep(' struct ScreenSeeds {',' struct FixedLoad {double '+fields+';bool parasitics;};\n FixedLoad fixedLoad(const Circuit& q){\n'+block+' return {'+fields+',parasitics};\n }\n struct ScreenSeeds {')
 start=s.index(' const double loadHistory=coeff.capG*capV-indI;',s.index('double detailedTrial('))
 end=s.index(' double lo=std::min(-2*localPlate',start)
 s=s[:start]+''' const auto& ['''+fields+''',parasitics]=fixed?*fixed:fixedLoad(q);
'''+s[end:]
 rep('ScreenSeeds* seeds=nullptr){','ScreenSeeds* seeds=nullptr,const FixedLoad* fixed=nullptr){')
 rep(' ScreenSeeds screens;', ' const auto fixed=fixedLoad(q);\n ScreenSeeds screens;')
 rep('nullptr,&screens);};','nullptr,&screens,&fixed);};')
if 'grad' in name:
 t=t.replace('dipDs=0.,disDp=0.;','dipDs=0.,disDp=0.,ipG=0.,isG=0.;')
 t=t.replace('if(vs>0.){double w=f.soft','double dg=v>0.?1.:0.;if(vs>0.){double w=f.soft').replace('u=w*y;du=', 'dg=d;u=w*y;du=')
 t=t.replace('return {ik*a,is,ds,','const double ig=scale*dg*std::min(1.,den);return {ik*a,is,ds,').replace('ik*daDp:0.};','ik*daDp:0.,ig*a,ig*(1.-a)};')
 t=t.replace('c.dp-=c.dipDs*resistance', 'c.ipG-=c.dipDs*resistance*c.isG/(1.+resistance*c.ds);c.dp-=c.dipDs*resistance')
 rep('struct ScreenSeeds { double a=-1.,b=-1.;','struct ScreenSeeds { double a=-1.,b=-1.,g1=0.,g2=0.,k1=0.,k2=0.;')
 rep('struct Branch {double ip,is,dp=0.;','struct Branch {double ip,is,dp=0.,ipG=0.;')
 rep('return Branch{c.ip,c.is,c.dp};','return Branch{c.ip,c.is,c.dp,c.ipG};')
 rep('double z=primarySeed?std::clamp(*primarySeed,lo,hi):0.;','''double z=primarySeed?std::clamp(*primarySeed,lo,hi):0.;
  if(seeds&&seeds->a>=0.&&primarySeed){
   const double delta=seeds->k1*(g1-seeds->g1)-seeds->k2*(g2-seeds->g2);
   if(std::abs(delta)<64.&&z+delta>lo&&z+delta<hi)z+=delta;
  }''')
 rep('if(t.coupledPowerLaw&&seeds)*seeds={powerSeed1,powerSeed2};','''if(t.coupledPowerLaw&&seeds){
  const double k=q.pairs*.5*reflectedZ/(1.+q.pairs*.25*reflectedZ*(a1.dp+a2.dp));
  *seeds={powerSeed1,powerSeed2,g1,g2,k*a1.ipG,k*a2.ipG};
 }''')
if 'simd' in name:
 t='#include <emmintrin.h>\n'+t.replace('inline PowerTubeCurrents el34Currents',Path('pair.inc').read_text()+'\ninline PowerTubeCurrents el34Currents')
 rep('auto residual=[&](double v){auto a=branch(localPlate-v*.5,g1,false),b=branch(localPlate+v*.5,g2,true);','''auto residual=[&](double v){Branch a{},b{};
 if(t.coupledPowerLaw&&!fastPair&&!(controls.powerTrial&131072)&&cathodeV==cath2&&q.screenR>0.&&localScreen-cathodeV>50.){
   const auto pair=loadedPair(t.kind,localPlate-v*.5-cathodeV,localPlate+v*.5-cath2,g1,g2,localScreen-cathodeV,q.screenR,powerSeed1,powerSeed2);
   a={pair.a.ip,pair.a.is,pair.a.dp};b={pair.b.ip,pair.b.is,pair.b.dp};
#ifdef UHG_ISOLATION
   testScreenResidual=std::max(testScreenResidual,pair.err);
#endif
 }else{a=branch(localPlate-v*.5,g1,false);b=branch(localPlate+v*.5,g2,true);}''')
(p/'Amp.h').write_text(s);(p/'Tubes.h').write_text(t)
if 'warm' in name:
 rep(' ScreenSeeds screens;', ' double replayTail=oldPI.tailEstimate;\n ScreenSeeds screens;')
 rep('pi=oldPI;rectoFilterA=oldFA;', 'pi=oldPI;if(!fastPair&&oldPI.initialized)pi.replayGuess=replayTail;rectoFilterA=oldFA;')
 rep('modernState=oldModern;return detailedTrial(', 'modernState=oldModern;const double replayOutput=detailedTrial(')
 rep('&screens);};' if 'reuse' not in name else '&screens,&fixed);};', ('&screens);' if 'reuse' not in name else '&screens,&fixed);')+'replayTail=pi.tailEstimate;return replayOutput;};')
 (p/'Amp.h').write_text(s)
 c=Path('base/Circuits.h').read_text().replace('double tailEstimate=0,','double replayGuess=-1e30;double tailEstimate=0,').replace('double cath=initialized?std::clamp(tailEstimate,lo,hi):supply*.03;', 'double cath=initialized?std::clamp(replayGuess>-1e20?replayGuess:tailEstimate,lo,hi):supply*.03;replayGuess=-1e30;')
 (p/'Circuits.h').write_text(c)
if 'tight' in name:
 c=(p/'Circuits.h').read_text()
 start=c.index('struct PhaseInverter {');end=c.index('// Coupled reduced-order PI output port',start)
 c=c[:start]+c[start:end].replace('std::abs(f)<1e-10','std::abs(f)<1e-12').replace('std::abs(f)<1e-5','std::abs(f)<1e-8')+c[end:]
 (p/'Circuits.h').write_text(c)
