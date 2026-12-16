#include "world.hpp"

namespace {
constexpr float cellSize = 64;
constexpr float padding = .58f;

template <typename F> void cells(vec2 lo, vec2 hi, F fn) {
    for (int x = int(floorf(lo.x / cellSize)); x <= int(floorf(hi.x / cellSize)); ++x)
        for (int z = int(floorf(lo.y / cellSize)); z <= int(floorf(hi.y / cellSize)); ++z)
            fn(std::make_pair(x, z));
}
} // namespace

// Keep the major static surfaces before their render batches leave CPU memory.
// A sparse horizontal grid limits queries to the blocks crossed in this frame.
void World::addBarriers() {
    collectBarriers(*this, barriers);
}

void World::collectBarriers(const Mesh &mesh, BarrierGrid &grid) {
    const auto &v = mesh.v;
    const auto &idx = mesh.idx;
    for (size_t i = 0; i + 2 < idx.size(); i += 3) {
        const auto &v0 = v[idx[i]];
        if (v0.bone || v0.m == Ground || v0.m == Leaf || v0.m == Branch || v0.m == Letter)
            continue;
        vec3 a = v0.p, b = v[idx[i + 1]].p, c = v[idx[i + 2]].p;
        if (max({a.y, b.y, c.y}) < 1.8f)
            continue;
        vec3 n = cross(b - a, c - a);
        if (dot(n, n) < 4.f)
            continue;
        vec2 low = glm::min(xz(a), glm::min(xz(b), xz(c)));
        vec2 high = glm::max(xz(a), glm::max(xz(b), xz(c)));
        if (mesh.compact && !mesh.sea.island &&
            (high.x < -4220 || low.x > 7730 || high.y < -6060 || low.y > 4530))
            continue;
        cells(low, high, [&](auto key) { grid[key].push_back({a, b - a, c - a}); });
    }
}

vec3 World::slide(vec3 point, vec3 motion) const {
    // Swept point versus triangles, with clearance for the camera near plane.
    // Remove only the normal component of the remaining motion at each contact.
    for (int pass = 0; pass < 3 && dot(motion, motion) > 1e-12f; ++pass) {
        vec2 a = xz(point), b = xz(point + motion);
        vec3 normal{};
        float nearest = 1;
        cells(glm::min(a, b) - padding, glm::max(a, b) + padding, [&](auto key) {
            auto test = [&](const BarrierGrid &grid) {
                auto it = grid.find(key);
                if (it == grid.end())
                    return;
                for (const auto &f : it->second) {
                    vec3 n = cross(f.ab, f.ac);
                    float approach = dot(n, motion);
                    if (abs(approach) < 1.e-8f)
                        continue;
                    float start = dot(f.a - point, n);
                    if (start * approach < 0)
                        continue;
                    float clearance = padding * length(n);
                    if (abs(start) > abs(approach) * nearest + clearance)
                        continue;
                    float fraction = max(0.f, (abs(start) - clearance) / abs(approach));
                    // Project the padded contact onto the face and check barycentrics.
                    vec3 offset = point + motion * fraction - f.a;
                    float u = dot(cross(offset, f.ac), n) / dot(n, n);
                    float v = dot(cross(f.ab, offset), n) / dot(n, n);
                    if (u < -.001f || v < -.001f || u + v > 1.001f)
                        continue;
                    nearest = fraction;
                    normal = normalize(n);
                }
            };
            test(barriers);
            for (const auto &[tile, grid] : apartmentBarriers)
                test(grid);
        });
        point += nearest * motion;
        motion = (1 - nearest) * (motion - normal * dot(motion, normal));
    }
    return point;
}
