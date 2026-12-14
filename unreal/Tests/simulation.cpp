#include "../Source/Vero/Ride.h"
#include <cassert>
#include <cstdio>
using namespace Orla;
int main() {
    for (int i = 0; i < 4; ++i) {
        const auto &t = Fleet[i];
        auto rest = Contact(i, 0, 0, 0, 0, 0, false, 1, 0);
        assert(std::abs(rest.up * 4 - t.kg * 9.81) < 1e-7);
        assert(Contact(i, -.13, 0, 0, 0, 1, false, 1, 0).up == 0);
        assert(Contact(i, 0, 1, 0, 0, 0, false, 1, 0).up < rest.up);
        auto dry = Contact(i, 0, 0, 25, 4, 1, false, 1, 0);
        auto wet = Contact(i, 0, 0, 25, 4, 1, false, 1, 1);
        assert(std::hypot(wet.forward, wet.side) < std::hypot(dry.forward, dry.side));
        assert(Contact(i, 0, 0, 25, 0, 1, false, 0, 0).forward < dry.forward);
        assert(Contact(i, 0, 0, 25, 0, 0, true, 1, 0).forward < 0);
        assert(Contact(i, 0, 0, -2, 0, 1, false, 1, 0).forward > 0);
        for (int hz : {30, 60, 120}) {
            double x = 0, v = 0, distance = 0;
            for (int f = 0; f < hz * 60; f++) {
                const auto load = Contact(i, 0, 0, v, 0, 1, false, 1, 0);
                v += load.forward * 4 / t.kg / hz;
                x += v / hz;
                if (!distance && v * 3.6 > 300)
                    distance = x;
            }
            assert(v > t.speed * .99 && v <= t.speed);
            if (!i)
                assert(v * 3.6 > 345 && v * 3.6 < 353 && distance > 170);
            if (hz == 120)
                std::printf("model %d | 60 s straight line %.2f km/h | distance to 300 %.1f m\n", i, v * 3.6,
                            distance);
        }
    }
    assert(Region(1.8, 0, .4) == 0 && Region(-1.8, 0, .55) == 1 && Region(0, -.8, .51) == 2 &&
           Region(0, .8, .53) == 3 && Region(0, .5, 1) == 4);
    assert(Severity(200, 0, 830) == 0 && Severity(18000, 20, 830) > .3);
    assert(Daylight(12) > .999 && Daylight(0) < -.999);
    assert(StreetLight(12., 1.) == 0 && StreetLight(19., 0.) == 1.);
    assert(StreetLight(17.5, 1.) > StreetLight(17.5, 0.));
    assert(WheelRoll(0.) == 0. && WheelRoll(16.) == 90. && WheelRoll(64.) == 0.);
    for (int i = 0; i < 16; i++) {
        auto last = Stroll(i, 0.);
        for (int step = 1; step <= 60 * 330; step++) {
            auto next = Stroll(i, step / 60.);
            double dist = std::hypot(next.x - last.x, next.y - last.y);
            assert(dist > 1.8 && dist < 2.34);
            assert(std::abs(next.x + 3500.) < 7750 && std::abs(next.y) < 1150);
            last = next;
        }
    }
    // Integrate the guide field in both directions through both turns. No engine physics.
    for (bool out : {false, true}) {
        const double r = 3100. + (out ? 218. : -218.);
        const double distance = 34000. + 2. * 3.141592653589793 * r;
        double x = -3500., y = r - 3100.;
        for (int k = 0; k < 12500; k++) {
            const auto step = LaneGuide(x, y, out);
            assert(std::abs(step.error) < 1.);
            x += step.dx * distance / 12500.;
            y += step.dy * distance / 12500.;
        }
        assert(std::hypot(x + 3500., y + 3100. - r) < 5.);
    }
    std::puts("OK: two lane circuits, 16 pedestrian routes, wheel cycle and twilight");
    Progress p;
    assert(!p.Buy(0) && !p.Buy(4) && p.Buy(2) && !p.Buy(2) && p.cash == 600);
    assert(!p.Spend(-10) && !p.Spend(700));
    assert(p.Delivery(false, true, false) && !p.Delivery(true, false, false));
    p.Update(46);
    assert(!p.job && p.cash == 600);
    assert(p.Delivery(false, true, true) && p.Delivery(true, false, true) && p.Delivery(false, true, true));
    assert(p.cash == 1450 && p.job == 0);
    assert(p.StartFerry() && !p.StartFerry() && !p.Delivery(false, true, true));
    assert(!p.Exchange(3900, 1740, false) && !p.Exchange(-3900, 1740, true));
    for (const auto &s : FerryRoute) {
        p.Update(22.);
        assert(p.Range(s.x, s.y) == 0);
        assert(p.Exchange(s.x, s.y, false));
        assert(!p.Exchange(s.x, s.y, false));
    }
    assert(p.cash == 2650 && !p.job);
    assert(p.StartFerry());
    p.Update(85.);
    assert(!p.Exchange(-3900., 1740., false) && p.cash == 2650 && p.job == 0);
    puts("OK • isolated C++ rules, no Chaos, renderer or UE");
}
