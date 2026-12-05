#pragma once

#include <algorithm>
#include <cmath>

namespace liquidui {

// The closed-form solution used by Glisse's web springs. All times are seconds.
struct Spring {
    double value = 0;
    double target = 0;
    double velocity = 0;

    explicit Spring(double initial = 0) : value(initial), target(initial) {}

    void to(double next, bool immediately = false) {
        target = next;
        if (immediately) {
            value = next;
            velocity = 0;
        }
    }

    bool moving() const {
        return std::abs(value - target) >= 1e-4 || std::abs(velocity) >= 1e-3;
    }

    bool step(double dt, double stiffness, double damping) {
        if (!moving()) {
            value = target;
            velocity = 0;
            return false;
        }
        dt = std::clamp(dt, 0.0, 0.1);
        const auto x = value - target;
        const auto v = velocity;
        const auto half = damping / 2;
        const auto discriminant = half * half - stiffness;

        if (std::abs(discriminant) < 1e-4) {
            const auto decay = std::exp(-half * dt);
            const auto b = v + half * x;
            value = target + decay * (x + b * dt);
            velocity = decay * (v - half * b * dt);
        } else if (discriminant > 0) {
            const auto root = std::sqrt(discriminant);
            const auto r1 = -half + root;
            const auto r2 = -half - root;
            const auto a = (v - r2 * x) / (r1 - r2);
            const auto b = x - a;
            const auto e1 = std::exp(r1 * dt);
            const auto e2 = std::exp(r2 * dt);
            value = target + a * e1 + b * e2;
            velocity = a * r1 * e1 + b * r2 * e2;
        } else {
            const auto omega = std::sqrt(-discriminant);
            const auto decay = std::exp(-half * dt);
            const auto cosine = std::cos(omega * dt);
            const auto sine = std::sin(omega * dt);
            value = target + decay * (x * cosine + (v + half * x) / omega * sine);
            velocity = decay * (v * cosine - (half * v + stiffness * x) / omega * sine);
        }
        if (!moving()) to(target, true);
        return true;
    }
};

}
