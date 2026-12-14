#pragma once
#include <array>
#include <cmath>
#include <algorithm>
namespace uhg {
// Fixed-size passive nodal network; backward Euler companion histories.
// Trial only: linear network connected in one solve, no gain normalization.
template<int N,int C> struct PassiveNetwork{
 double a[N][N]{},rhs[N]{},h[C]{},inv[N][N]{},v[N]{};bool ready=false;
 void start(){for(int i=0;i<N;++i){rhs[i]=0.;for(int j=0;j<N;++j)a[i][j]=0.;}}
 void stamp(int i,int j,double g,double x=0.){if(i>=0){a[i][i]+=g;rhs[i]+=x;}if(j>=0){a[j][j]+=g;rhs[j]-=x;}if(i>=0&&j>=0){a[i][j]-=g;a[j][i]-=g;}}
 void resistor(int i,int j,double r){stamp(i,j,1./std::max(1.,r));}
 void cap(int i,int j,double c,double dt,int k){stamp(i,j,c/dt,c/dt*h[k]);}
 void save(int i,int j,int k){h[k]=(i<0?0.:v[i])-(j<0?0.:v[j]);}
 void solve(){if(!ready){double b[N][2*N]{};for(int i=0;i<N;++i){for(int j=0;j<N;++j)b[i][j]=a[i][j];b[i][N+i]=1.;}for(int i=0;i<N;++i){double d=b[i][i];for(int j=0;j<2*N;++j)b[i][j]/=d;for(int k=0;k<N;++k)if(k!=i){double f=b[k][i];for(int j=0;j<2*N;++j)b[k][j]-=f*b[i][j];}}for(int i=0;i<N;++i)for(int j=0;j<N;++j)inv[i][j]=b[i][N+j];ready=true;}for(int i=0;i<N;++i){v[i]=0.;for(int j=0;j<N;++j)v[i]+=inv[i][j]*rhs[j];}}
};
struct AC50MixerTrial{
 PassiveNetwork<15,8> n;
 double process(double a,double b,double dt,double bass1,double treble1,double bass2,double treble2,double mixR,double load,double midR,double sourceR=600.,double portCurrent=0.){
 n.start();double src[]={a,b},bass[]={bass1,bass2},treble[]={treble1,treble2};
 for(int k=0;k<2;++k){int o=k*7,c=k*4; n.stamp(o,-1,1./sourceR,src[k]/sourceR);n.resistor(o,o+1,100000.);n.resistor(o,o+6,68000.);n.cap(o+6,o+2,47e-12,dt,c);n.cap(o+1,o+3,22e-9,dt,c+1);n.cap(o+1,o+4,22e-9,dt,c+2);
 n.resistor(o+3,o+4,100.+1e6*bass[k]);n.resistor(o+4,-1,100.+1e6*(1.-bass[k]));n.resistor(o+4,-1,midR);
 n.resistor(o+2,o+5,100.+1e6*(1.-treble[k]));n.resistor(o+5,o+3,100.+1e6*treble[k]);n.resistor(o+5,14,mixR);}
 n.resistor(14,-1,load);n.rhs[14]-=portCurrent;n.solve();for(int k=0;k<2;++k){int o=k*7,c=k*4;n.save(o+6,o+2,c);n.save(o+1,o+3,c+1);n.save(o+1,o+4,c+2);}return n.v[14];}
};
struct RectoStackTrial{
 PassiveNetwork<15,10> n;
 double process(double input,double dt,double bass,double mid,double treble,double presence,int selected,bool trueMid,bool twoStacks,int presenceMode,int orangeMode=0,double piLoad=1e6){
 n.start();n.stamp(0,-1,1./600.,input/600.);
 for(int k=0;k<2;++k){int o=1+6*k,c=4*k; // slope, treble top, bass top, mid wiper, mid top, treble wiper
 n.resistor(0,13+k,k==selected?1.:(twoStacks?1e6:1e12));
 n.resistor(13+k,o,47000.);n.cap(13+k,o+1,k?680e-12:500e-12,dt,c);
 n.cap(o,o+2,20e-9,dt,c+1);n.cap(o,o+3,20e-9,dt,c+2);
 n.resistor(o+2,o+4,100.+1e6*bass);
 if(trueMid){n.resistor(o+4,o+3,100.+25000.*(1.-mid));n.resistor(o+3,-1,100.+25000.*mid);}else{n.resistor(o+4,o+3,1.);n.resistor(o+3,-1,100.+25000.*mid);}
 n.resistor(o+1,o+5,100.+250000.*(1.-treble));n.resistor(o+5,o+2,100.+250000.*treble);
 n.resistor(o+5,-1,1e6);if(k==selected)n.resistor(o+5,-1,piLoad);
 // Orange fixed branch not yet reconstructed; isolate documented Red RC network.
 if((k==1&&presenceMode)||(k==0&&orangeMode)){double r=22000.+(k==1?25000.*presence:orangeMode==1?10000.:0.),g=1./(r+dt/3e-9);n.stamp(o+5,-1,g,g*n.h[c+3]);}
 }
 n.solve();for(int k=0;k<2;++k){int o=1+6*k,c=4*k;n.save(13+k,o+1,c);n.save(o,o+2,c+1);n.save(o,o+3,c+2);if((k==1&&presenceMode)||(k==0&&orangeMode)){double z=dt/3e-9;n.h[c+3]+=(n.v[o+5]-n.h[c+3])*z/(22000.+(k==1?25000.*presence:orangeMode==1?10000.:0.)+z);}}return n.v[1+6*selected+5];}
};
}
