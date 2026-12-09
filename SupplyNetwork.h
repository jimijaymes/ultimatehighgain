#pragma once
#include <array>
#include <cstddef>
namespace uhg {
// Backward Euler nodal solve for a series HT ladder. Loads in amperes,
// resistances in ohms, capacitances in farads. No nominal voltage scaling.
template<std::size_t N> struct SupplyNetwork {
 static_assert(N>0,"Supply ladder must have nodes");
 std::array<double,N> voltage{};
 bool initialized=false;
 double sourceCurrent=0.;
 void reset(){*this=SupplyNetwork{};}
 void advance(double source,double dt,const std::array<double,N>& r,
 const std::array<double,N>& c,const std::array<double,N>& load){
  std::array<double,N> d{},b{},g{};
  for(std::size_t i=0;i<N;++i)g[i]=1./r[i];
  for(std::size_t i=0;i<N;++i){
   const double gc=initialized?c[i]/dt:0.;
   d[i]=gc+g[i]+(i+1<N?g[i+1]:0.);
   b[i]=gc*voltage[i]-load[i]+(i==0?g[0]*source:0.);
   if(i){d[i]-=g[i]*g[i]/d[i-1];b[i]+=g[i]*b[i-1]/d[i-1];}
  }
  for(std::size_t j=N;j-->0;)voltage[j]=(b[j]+(j+1<N?g[j+1]*voltage[j+1]:0.))/d[j];
  sourceCurrent=(source-voltage[0])*g[0];initialized=true;
 }
};
}
