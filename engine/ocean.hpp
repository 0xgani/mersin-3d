#pragma once
#include <glm/glm.hpp>
#include <array>
#include <cmath>
#include <vector>

// Local metres, seconds, Y up. The GPU evaluates these same components at
// every mesh vertex. The steepness bound keeps the horizontal map invertible.
struct Ocean {
    using V = glm::vec2;
    using F = glm::vec4;
    static constexpr int count = 10;
    std::array<F, count> bands{}, phase{};
    std::vector<unsigned char> distance;
    V origin{};
    int width = 0, height = 0;
    float spacing = 1, strength = 1, target = 1;
    bool island = false;

    Ocean() {
        const float wavelength[] = {53, 33, 21.7f, 16.3f, 11.9f, 8.2f, 5.7f, 4.1f, 2.7f, 1.87f};
        const float amplitude[] = {.58f, .42f, .29f, .21f, .141f, .098f, .064f, .043f, .031f, .018f};
        const float angle[] = {.42f, -.05f, .76f, .26f, -.58f, .48f, 1.21f, -.13f, .81f, -1.14f};
        for (int i = 0; i < count; i++) {
            float k = 6.2831853f / wavelength[i];
            bands[i] = {sinf(angle[i]), -cosf(angle[i]), k, amplitude[i]};
            phase[i] = {sqrtf(9.81f * k * tanhf(k * 32)), i * 2.399963f, .68f, 0};
        }
    }
    float shore(V p) const {
        V q = (p - origin) / spacing;
        if (q.x < 0 || q.y < 0 || q.x >= width - 1 || q.y >= height - 1)
            return 255;
        int i = int(q.x) + width * int(q.y);
        V a = glm::fract(q);
        return glm::mix(glm::mix(float(distance[i]), float(distance[i + 1]), a.x),
                        glm::mix(float(distance[i + width]), float(distance[i + width + 1]), a.x), a.y);
    }
    float exposure(V p) const {
        float d = shore(p);
        // The marina breakwater screens the moorings from offshore swell.
        float shield =
            island ? 1.f : glm::mix(.105f, 1.f, glm::smoothstep(270.f, 384.f, glm::length(p - V(-8, -31))));
        return strength * shield * glm::smoothstep(0.f, 46.f, d) *
               (1 + .18f * expf(-.0011f * (d - 42) * (d - 42)));
    }
    glm::vec3 displacement(V p, float time) const {
        glm::vec3 result(0);
        for (int i = 0; i < count; i++) {
            auto b = bands[i], f = phase[i];
            float a = b.z * glm::dot(V(b), p) - time * f.x + f.y;
            V dx = V(b) * (b.w * f.z * cosf(a));
            result += glm::vec3(dx.x, b.w * sinf(a), dx.y);
        }
        return result * exposure(p);
    }
    float surface(V p, float t) const {
        // Invert the horizontal Gerstner displacement at a world-space probe.
        V q = p;
        for (int i = 0; i < 3; i++) {
            auto d = displacement(q, t);
            q = p - V(d.x, d.z);
        }
        return displacement(q, t).y;
    }
    void update(float dt) { strength += (target - strength) * (1 - expf(-dt * 1.8f)); }
};

struct FloatBody {
    glm::vec3 state{}, velocity{};
    void step(const Ocean &ocean, glm::vec2 p, glm::vec2 forward, float length, float beam, float t,
              float dt) {
        glm::vec2 f = forward * (length * .32f), right = glm::vec2(forward.y, -forward.x) * beam;
        float a = ocean.surface(p + f, t), b = ocean.surface(p - f, t);
        float c = ocean.surface(p + right, t), d = ocean.surface(p - right, t);
        glm::vec3 equilibrium((a + b + c + d) * .25f, atan2f(b - a, .64f * length),
                              atan2f(c - d, 2 * beam));
        // Linearized hydrostatic restoring force per unit mass g/draft.
        float w = sqrtf(9.81f / (length * .055f));
        velocity += ((equilibrium - state) * (w * w) - velocity * (1.34f * w)) * dt;
        state += velocity * dt;
    }
};
