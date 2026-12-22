#pragma once
#include <array>
#include <cstddef>
#include <cmath>
#include <stdexcept>

// Experimental supply kernel. SI units. Parent precedes child; -1 is ideal source.
// Backward Euler, simultaneous nodal solution with externally supplied load currents.
// No allocation or coefficient recomputation in step(). Not yet wired into amp DSP.
template<std::size_t N> class SupplyRcTree {
public:
 struct Node { int parent; double resistance, capacitance; };
 using Values = std::array<double,N>;
 void prepare(const std::array<Node,N>& nodes,double rate) {
  if (!(rate>0) || !std::isfinite(rate)) throw std::invalid_argument("rate");
  n=nodes;
  for(std::size_t i=0;i<N;++i) {
   const auto x=n[i];
   if(x.parent < -1 || x.parent>=static_cast<int>(i) || !(x.resistance>0) || !(x.capacitance>0) || !std::isfinite(x.resistance) || !std::isfinite(x.capacitance)) throw std::invalid_argument("node");
   g[i]=1/x.resistance; c[i]=x.capacitance*rate; d[i]=g[i]+c[i];
  }
  for(std::size_t i=0;i<N;++i) if(n[i].parent>=0) d[n[i].parent]+=g[i];
  for(std::size_t i=N;i-->0;) {
   inv[i]=1/d[i]; factor[i]=g[i]*inv[i];
   if(n[i].parent>=0) d[n[i].parent]-=g[i]*factor[i];
  }
 }
 void reset(const Values& initial) { v=initial; }
 const Values& step(double source,const Values& load) noexcept {
  Values rhs{};
  for(std::size_t i=0;i<N;++i) rhs[i]=c[i]*v[i]-load[i]+(n[i].parent<0?g[i]*source:0);
  for(std::size_t i=N;i-->0;) if(n[i].parent>=0) rhs[n[i].parent]+=factor[i]*rhs[i];
  for(std::size_t i=0;i<N;++i) v[i]=inv[i]*rhs[i]+(n[i].parent>=0?factor[i]*v[n[i].parent]:0);
  return v;
 }
private:
 std::array<Node,N> n{};
 Values g{},c{},d{},inv{},factor{},v{};
};
