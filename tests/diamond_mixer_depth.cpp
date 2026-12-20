#include "Amp.h"
#include <cmath>
#include <cstdio>

// Two 1 V inputs, 48 kHz, both channels at noon and master bypassed.
// Check the matrix rebuild and the following history-only update.
// Reference values independently checked with a 15-node conductance solve.
int main() {
  constexpr double expected[20][2] = {
    {0.2764120874963, 0.2040260888204},
    {0.2814587934577, 0.2096107228725},
    {0.2871821576499, 0.2159475275064},
    {0.294292593535, 0.2238250873866},
    {0.3018831998796, 0.2322407541543},
    {0.2763496357313, 0.2038736321678},
    {0.2813899625897, 0.2094387574711},
    {0.287107798497, 0.2157556000537},
    {0.2942138933141, 0.2236115680489},
    {0.301802957341, 0.2320081172045},
    {0.3135858637714, 0.2452278458206},
    {0.3307859662039, 0.264343067346},
    {0.3495296690748, 0.285210782406},
    {0.3691539733555, 0.3071002644713},
    {0.3914107380385, 0.3319772885653},
    {0.8095199546669, 0.8095199546669},
    {0.8095199546669, 0.8095199546669},
    {0.8095199546669, 0.8095199546669},
    {0.8095199546669, 0.8095199546669},
    {0.8095199546669, 0.8095199546669}
  };
  uhg::AC50Controls controls;
  for (int mode = 0; mode < 4; ++mode) {
    for (int depth = 0; depth < 5; ++depth) {
      uhg::AC50PassiveMixer mixer;
      controls.depth = {depth, depth};
      controls.eq = {mode, mode};
      for (int i = 0; i < 2; ++i) {
        const double y = mixer.process(1., 1., 1./48000., .5, .5, .5, .5, controls, 0);
        if (!(std::abs(y - expected[mode*5 + depth][i]) < 1e-8)) {
          std::fprintf(stderr, "EQ %d depth %d sample %d: %.12g\n", mode, depth, i, y);
          return 1;
        }
      }
    }
  }
}
