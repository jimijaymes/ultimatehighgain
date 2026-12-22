#pragma once
#include <algorithm>
#include <cmath>

namespace uhg {
// Provisional primary-referred core parameters. Flux linkage is V*s, L in H.
// Odd anhysteretic magnetisation: i = lambda/L * (1 + k*(lambda/knee)^2).
// No claim of measured iron data or hysteresis. A positive incremental L
// gives a passive, stateful magnetising branch (not output waveshaping).
struct TransformerCoreSpec { double inductance, knee, saturation; };
struct TransformerCompanion {
 double conductance, history, flux, dt, resistance;
 double current(double voltage) const { return history+conductance*voltage; }
 double nextFlux(double voltage) const {
  return flux+dt*(voltage-resistance*current(voltage));
 }
};
inline double magnetizingCurrent(TransformerCoreSpec s,double flux){
 const double x=flux/s.knee;
 return flux/s.inductance*(1.+s.saturation*x*x);
}
inline TransformerCompanion transformerCompanion(TransformerCoreSpec s,double flux,double dt,double resistance=100.){
 const double x=flux/s.knee;
 const double slope=(1.+3.*s.saturation*x*x)/s.inductance;
 const double g=dt*slope,den=1.+resistance*g;
 return {g/den,magnetizingCurrent(s,flux)/den,flux,dt,resistance};
}
}
