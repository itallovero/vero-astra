#pragma once
#include "Fleet.h"
#include <algorithm>
#include <cmath>

namespace Orla {
// SI at the contact patch. UE conversion to cm happens once at the rigid body.
struct Load {
    double up, forward, side;
};
inline Load Contact(int model, double compression, double vertical, double speed, double lateral,
                    double pedal, bool locked, double condition, double wet) {
    const Tune &t = Fleet[model];
    const double quarter = t.kg * .25;
    const double support = quarter * std::clamp(9.81 + compression * 144. - vertical * 15., 0., 49.);
    const double friction = support * (locked ? .50 : 1.38) * (1. - .35 * wet);
    const double terminal = pedal < 0 ? 13. : t.speed;
    const double drive = pedal * t.force * (.32 + .68 * condition) *
                         std::clamp(1. - std::pow(std::abs(speed) / terminal, 3.), 0., 1.);
    const double brake = std::clamp(-speed * 10., -t.brake, t.brake);
    const double accel = locked || speed * pedal < -.05 ? brake : (drive - .0017 * speed);
    const double longitudinal = std::clamp(quarter * accel, -friction, friction);
    const double reserve = std::sqrt(std::max(0., friction * friction - longitudinal * longitudinal));
    return {support, longitudinal, std::clamp(-lateral * quarter * (locked ? 1.8 : 11.), -reserve, reserve)};
}
inline int Region(double x, double y, double z) {
    if (z > .93)
        return 4;
    if (std::abs(y) > .60 && std::abs(x) < 1.5)
        return y < 0 ? 2 : 3;
    return x > 0 ? 0 : 1;
}
inline double Severity(double normalImpulse, double speed, double mass) {
    return std::clamp((normalImpulse / mass - .8) * .027 + std::max(0., speed - 3.) * .0006, 0., .55);
}
// Positions in centimetres in the cooked UE level. The web city has a longer shoreline.
struct Stop {
    double x, y, z;
};
inline constexpr Stop FerryRoute[3] = {{-3900, 1740, 0}, {3900, 1740, 0}, {2000, 3830, 36}};
struct Progress {
    int cash = 2800;
    int owned = 1;
    int paint = 0;
    int job = 0;
    int kits = 2;
    double remaining = 0;
    double heat = 0;
    double health = 1.;
    bool Buy(int model) {
        if (model < 1 || model > 3 || cash < 2200 || (owned & (1 << model)))
            return false;
        cash -= 2200;
        owned |= 1 << model;
        return true;
    }
    bool Spend(int amount) {
        if (amount <= 0 || cash < amount)
            return false;
        cash -= amount;
        return true;
    }
    void Update(double dt) {
        heat = std::max(0., heat - dt * .052);
        remaining = std::max(0., remaining - dt);
        if (!remaining)
            job = 0;
    }
    bool FerryActive() const { return job >= 3 && job <= 5; }
    bool StartFerry() {
        if (job != 0)
            return false;
        job = 3;
        remaining = 85;
        return true;
    }
    double Range(double x, double y) const {
        if (!FerryActive())
            return -1.;
        const auto &spot = FerryRoute[job - 3];
        return std::hypot(spot.x - x, spot.y - y);
    }
    bool Exchange(double x, double y, bool aboard) {
        if (aboard || !FerryActive() || remaining <= 0 || Range(x, y) > 265.)
            return false;
        if (++job == 6) {
            cash += 1200;
            job = 0;
            remaining = 0;
        }
        return true;
    }
    bool Delivery(bool atShop, bool atGarage, bool aboard) {
        if (job == 0 && atGarage) {
            job = 1;
            remaining = 45;
            return true;
        }
        if (job == 1 && atShop && aboard) {
            job = 2;
            return true;
        }
        if (job == 2 && atGarage && aboard) {
            cash += 850;
            remaining = 0;
            job = 0;
            return true;
        }
        return false;
    }
};
inline double Daylight(double hour) {
    return std::sin((hour - 6.) * .2617993877991494);
}
// Nearest point on the stadium-shaped circuit, in centimetres. The two directions
// use different radii so both remain on their right side even on the back street.
struct Guide {
    double dx, dy, error;
};
inline Guide LaneGuide(double x, double y, bool outbound) {
    const double ux = x - std::clamp(x, -12000., 5000.);
    const double uy = y + 3100.;
    const double length = std::hypot(ux, uy);
    const double nx = length > 1. ? ux / length : 0.;
    const double ny = length > 1. ? uy / length : 1.;
    const double dir = outbound ? 1. : -1.;
    const double error = 3100. + 218. * dir - length;
    const double correction = std::clamp(error / 460., -1., 1.);
    return {dir * ny + correction * nx, -dir * nx + correction * ny, error};
}
inline double WheelRoll(double seconds) {
    return std::fmod(seconds, 64.) * (360. / 64.);
}
inline double StreetLight(double hour, double rain) {
    const double k = std::clamp((.205 - Daylight(hour)) / .225 + rain * .32, 0., 1.);
    return k * k * (3. - 2. * k);
}
struct WalkerPose {
    double x, y, yaw;
};
// Two continuous circuits with semicircular ends. Both directions have their own lane.
inline WalkerPose Stroll(int index, double seconds) {
    constexpr double pi = 3.141592653589793;
    const bool shore = index % 3 != 0;
    const double radius = shore ? 63. : 48.;
    const double axis = shore ? 1066. : -1035.;
    const double straight = 15300., turn = radius * pi;
    const double lap = 2. * (straight + turn);
    const double progress = std::fmod(seconds * (112. + (index % 4) * 9.) + index * 2301. + 790., lap);
    const bool reverse = progress >= straight + turn;
    const double along = progress - (reverse ? straight + turn : 0.);
    const double sign = reverse ? -1. : 1.;
    const double angle = std::max(0., (along - straight) / radius);
    const double dx = std::min(along, straight) - straight / 2. + radius * std::sin(angle);
    return {-3500. + sign * dx, axis - sign * radius * std::cos(angle),
            (reverse ? 180. : 0.) + angle * 180. / pi};
}
} // namespace Orla
