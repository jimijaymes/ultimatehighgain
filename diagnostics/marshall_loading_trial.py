from pathlib import Path
import os
p=Path('Preamp.h')
s=p.read_text()
def sub(a,b):
 global s
 assert s.count(a)==1,a
 s=s.replace(a,b)
flags=set(os.environ['TRIAL'].split('+'))
sub('std::array<PreampStage,5> stages{};', 'double auditPlate[5]{},auditFollower=0.,auditTone=0.; double marshallEarly=0.,marshallLate=0.; std::array<PreampStage,5> stages{};')
sub('bool marshallLow=false){','bool marshallLow=false,double sourceR=0.,bool coupledFollower=false){')
sub('const double upstream=1./(zc+zp), upper=1./zb;', 'const double upstream=1./(zc+zp+sourceR), upper=1./zb;')
# Couple the plate load to follower grid current, using the same provisional grid law.
sub('auto residual=[&](double cur){double k=bypass?fixedCath:cur*s.rk;return triodeCurrent(supply-cur*s.rp-k,grid-k)-cur;};', '''auto plateFor=[&](double cur){
 double unloaded=supply-cur*s.rp;
 if(!coupledFollower)return unloaded;
 double lo=0.,hi=std::max(0.,unloaded);
 for(int j=0;j<18;++j){double p=(lo+hi)*.5, a=0.,b=supply;
 for(int k=0;k<16;++k){double f=(a+b)*.5;double ig=std::max(0.,p-f-.5)/68000.;if(triodeCurrent(supply-f,p-f)+ig>f/100000.)a=f;else b=f;}
 double ig=std::max(0.,p-(a+b)*.5-.5)/68000.;
 if(p+s.rp*ig>unloaded)hi=p;else lo=p;}
 return (lo+hi)*.5;};
 auto residual=[&](double cur){double k=bypass?fixedCath:cur*s.rk;return triodeCurrent(plateFor(cur)-k,grid-k)-cur;};''')
# plateFor is scoped inside solve; retain solved plate separately for final output.
sub('double brightHistory=0, gridHistory=0;', 'double loadedPlate=0.; double brightHistory=0, gridHistory=0;')
sub('lastCurrent=cur;return cur;};','lastCurrent=cur;loadedPlate=plateFor(cur);return cur;};')
sub('double plate=supply-i*s.rp;const double plateTau=', 'double plate=coupledFollower?loadedPlate:supply-i*s.rp;const double plateTau=')
sub('double next=cur+f/(1+slope);cur=', 'double next=coupledFollower?(lo+hi)*.5:cur+f/(1+slope);cur=')
# Separate provisional 10k/50uF supply nodes, downstream currents from previous sample.
sub('for(int i=low?1:0;i<p.count;++i){', '''if(stockMarshall){
 if(marshallLate==0.){marshallLate=supply-30.;marshallEarly=marshallLate-20.;}
 double g=1./10000.,c=50e-6/dt,a=c+2*g,b=c+g;
 double r1=c*marshallLate+g*supply-stages[2].lastCurrent-hbeFollowerCurrent,r2=c*marshallEarly-stages[0].lastCurrent-stages[1].lastCurrent;
 marshallLate=std::max(50.,(b*r1+g*r2)/(a*b-g*g));marshallEarly=std::max(50.,(a*r2+g*r1)/(a*b-g*g));
 }
 for(int i=low?1:0;i<p.count;++i){''')
sub('revF?i:-1,(stockMarshall||(traditional&&!joseAdd))?i:-1,low);','revF?i:-1,(stockMarshall||(traditional&&!joseAdd))?i:-1,low, '+('stockMarshall&&i>0?38000.:0.' if 'source' in flags else '0.')+', '+('stockMarshall&&i==p.count-1&&!eco' if 'follower' in flags else 'false')+'); auditPlate[i]=v;')
if 'rail' in flags:
 sub('modernJose?(i<(stageMode==-1?1:2)?hbeRail:hbeDriverRail):supply,dt,p.stages[i]', 'modernJose?(i<(stageMode==-1?1:2)?hbeRail:hbeDriverRail):stockMarshall?(i<2?marshallEarly:marshallLate):supply,dt,p.stages[i]')
 sub('const double followerSupply=modernJose?hbeDriverRail:supply;', 'const double followerSupply=modernJose?hbeDriverRail:stockMarshall?marshallLate:supply;')
if 'follower' in flags:
 sub('if(triodeCurrent(followerSupply-k,v-k)>k/100000.)','if(triodeCurrent(followerSupply-k,v-k)+(stockMarshall?std::max(0.,v-k-.5)/68000.:0.)>k/100000.)')
if 'rail' in flags:
 sub('if(modernJose)hbeFollowerCurrent=follower/100000.;','if(modernJose||stockMarshall)hbeFollowerCurrent=follower/100000.;')
sub('const bool clipping=model==PreampModel::Jose','auditFollower=v; const bool clipping=model==PreampModel::Jose')
sub('if(clipping&&postEQ)v=jose.process(v,dt,era,volume);return v;', 'auditTone=v; if(clipping&&postEQ)v=jose.process(v,dt,era,volume);return v;')
p.write_text(s)
