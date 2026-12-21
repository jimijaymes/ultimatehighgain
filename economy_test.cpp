#define UHG_ISOLATION
#include "Amp.h"
#include <cstdio>
using namespace uhg;

static bool check(PowerModel model, Tube tube, int rate, ReactiveLoad load, bool full) {
    Engine e;
    auto& c = e.controls;
    c.eco = true;
    c.linkPower = false;
    c.power = model;
    c.autoTube = false;
    c.tube = tube;
    c.powerOnly = !full;
    c.reactiveLoad = load;
    c.master = .6;
    e.prepare(rate);
    double peak = 0., tail = 0., current = 0.;
    for (int i = 0; i < rate / 4; ++i) {
        const double x = i < rate / 10 ? std::sin(6.283185307179586 * 220 * i / rate) : 0.;
        const double y = full ? e.process(.1*x) : e.step(6.*x, true);
        if (!std::isfinite(y) || !std::isfinite(e.fb) || !std::isfinite(e.supply)
            || !std::isfinite(e.screen) || !std::isfinite(e.measuredPlate1)) return false;
        peak = std::max(peak, std::abs(y));
        current = std::max(current, e.measuredPlate1);
        if (i > rate * .24) tail = std::max(tail, std::abs(y));
    }
    std::printf("%d %d %d %d %d %.6g %.6g %.6g %llu %.6g\n", int(model), int(tube), rate,
                int(load), full, peak, current, tail, e.auditFeedbackExhausted, e.maxMiss);
    return peak > 1.e-6 && peak < 5. && (tube == Tube::KT88 || current > .001)
        && tail < .01 && e.maxMiss < .01;
}

int main() {
    bool ok = true;
    for (int i = 0; i <= int(PowerModel::Boutique); ++i) {
        const auto model = PowerModel(i);
        for (int rate : {44100,48000,96000})
            for (auto load : {ReactiveLoad::Legacy, ReactiveLoad::I, ReactiveLoad::II})
                ok &= check(model, nativeTube(model), rate, load, false);
        ok &= check(model, nativeTube(model), 48000, ReactiveLoad::I, true);
    }
    ok &= check(PowerModel::BritishGold, Tube::KT77, 48000, ReactiveLoad::II, false);
    return ok ? 0 : 1;
}
