#pragma once
#include "world.hpp"

struct Circuit {
    vec2 a, b;
    float radius;
    float straight() const { return length(b - a); }
    float lap() const { return 2 * straight() + TAU * radius; }
    float clearance(vec2 p) const {
        vec2 d = b - a;
        float u = clamp(dot(d, p - a) / dot(d, d), 0.f, 1.f);
        return abs(length(p - a - d * u) - radius);
    }
    vec3 at(float distance) const {
        vec2 d = normalize(b - a), right = perp(d);
        float l = straight();
        float s = fmodf(distance, lap());
        vec2 p = a;
        if (s >= lap() * .5f) {
            s -= lap() * .5f;
            p = b;
            d = -d;
            right = -right;
        }
        float theta = clamp((s - l) / radius, 0.f, PI);
        vec2 pos = p + d * (min(s, l) + radius * sinf(theta)) + right * (radius * cosf(theta));
        return {pos, atan2f(d.x, d.y) + theta};
    }
};

inline constexpr Circuit routes[] = {
    {{-1573, 198}, {-1351, 42}, 7.7f},     {{1574, -1515}, {1700, -1615}, 6.4f},
    {{1262, -807}, {1413, -858}, 6.2f},    {{1441, -868}, {1590, -932}, 6.35f},
    {{4818, -3790}, {4912, -3849}, 4.18f}, {{4695, -3724}, {4798, -3783}, 5.8f},
    {{1781, -1659}, {1853, -1688}, 6.25f}, {{-1647, 175}, {-1710, 46}, 6.6f}};

// Allow for front corner swing as the car follows a turning arc.
inline bool inTraffic(vec2 x, float margin = 0) {
    for (auto &route : routes)
        if (route.clearance(x) < 1.58f + margin)
            return true;
    return false;
}
