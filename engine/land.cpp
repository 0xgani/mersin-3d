#include "apartments.hpp"
#include "traffic.hpp"
#include "world.hpp"

void Mesh::palm(vec3 p, float h, bool close) {
    float r = clamp(h * .026f, .17f, .36f);
    if (inTraffic(xz(vec3(model * vec4(p, 1))), .6f))
        return;
    if (compact)
        close = false;
    vec3 top = p + vec3(rnd(-.45, .45), h, rnd(-.4, .4));
    rod(p, top, r, 0xffdfb7, Bark, close ? 10 : 5, r * .69f);
    oval(top - vec3(0, .35, 0), {r * 1.6f, .74, r * 1.6f}, 0x93653a, Bark, compact ? 4 : 8, .25);
    int count = compact ? 9 : close ? 23 : 13, steps = compact ? 3 : close ? 9 : 4;
    for (int i = 0; i < count; i++) {
        float a = i * 2.4f + rnd(-.3, .3), u = float(i) / count;
        vec3 d(cosf(a), 0, sinf(a)), right(-d.z, 0, d.x);
        float l = rnd(2.4, 4.4) * min(h / 6, 1.f);
        Color col =
            tint(u < .14f ? 0x93853a : pick({0x55701e, 0x5d762a, 0x344f1d, 0x73813a}), rnd(.69, 1.24));
        auto path = [&](float t) {
            return top + l * (d * t * (1 - u * .41f) +
                              vec3(0, t * (1.83f * u + .14f) - t * t * (.97f + .31f * u), 0));
        };
        for (int j = 0; j < steps; j++) {
            float t = float(j) / steps, b = float(j + 1) / steps;
            vec3 q = path(t), z = path(b);
            auto width = [&](float f) { return (.05f + .31f * sinf(PI * powf(f, .78f))) * l * .28f; };
            if (close) {
                for (float s : {-1.f, 1.f}) {
                    vec3 edge = right * s * width(t) + d * .21f - vec3(0, .13, 0);
                    for (int k = 0; k < 3; k++) {
                        vec3 x = mix(q, z, k / 3.f), y = mix(q, z, (k + .94f) / 3.f);
                        face(x, y, y + edge * .95f, x + edge * rnd(.88, 1.18), tint(col, rnd(.78, 1.22)),
                             Leaf);
                    }
                }
            } else
                face(q - right * width(t), q + right * width(t), z + right * width(b), z - right * width(b),
                     col, Leaf);
        }
    }
}
void Mesh::tree(vec3 p, float h, bool detailed) {
    if (inTraffic(xz(vec3(model * vec4(p, 1))), .5f))
        return;
    if (compact) {
        vec3 trunk = p + vec3(0, h * .44f, 0);
        rod(p, trunk, h * .026f, 0x68472e, Trunk, 4, h * .017f);
        for (int j = 0; j < 5; j++) {
            float a = j * 2.4f, r = h * rnd(.12, .31);
            vec3 d(cosf(a), 0, sinf(a)), right(-d.z, 0, d.x);
            vec3 tip = trunk + d * r + vec3(0, h * rnd(.13, .43), 0);
            rod(trunk, tip, h * .014f, 0x68472e, Trunk, 4, h * .006f);
            for (int k = 0; k < 2; ++k) {
                vec3 up = vec3(0, 1, 0);
                vec3 axis = k ? right : d;
                vec3 center = tip + h * (k ? -.04f : .04f) * up;
                vec3 x = axis * (.30f * h);
                vec3 y = norm(up + cross(axis, up) * (k ? -.95f : .74f)) * (.24f * h);
                face(center - x - y, center + x - y, center + x + y, center - x + y,
                     tint(0xd6d098, rnd(.67, 1.12)), Branch, {1, 1});
            }
        }
        return;
    }
    if (!detailed) {
        // Crossed clusters preserve holes in the canopy at boulevard scale.
        vec3 trunk = p + vec3(0, h * .44f, 0);
        rod(p, trunk, h * .026f, 0x68472e, Trunk, 6, h * .017f);
        for (int j = 0; j < 9; j++) {
            float a = j * 2.4f, r = h * rnd(.12, .31);
            vec3 d(cosf(a), 0, sinf(a)), right(-d.z, 0, d.x);
            vec3 tip = trunk + d * r + vec3(0, h * rnd(.13, .43), 0);
            rod(trunk, tip, h * .014f, 0x68472e, Trunk, 4, h * .006f);
            for (int k = 0; k < 4; ++k) {
                vec3 up = vec3(0, 1, 0);
                vec3 axis = k % 2 ? right : d;
                vec3 center = tip + h * (k < 2 ? .052f : -.068f) * up;
                vec3 x = axis * (.24f * h);
                vec3 y = norm(up + cross(axis, up) * (k < 2 ? .74f : -1.1f)) * (.19f * h);
                face(center - x - y, center + x - y, center + x + y, center - x + y,
                     tint(0xd6d098, rnd(.67, 1.12)), Branch, {1, 1});
            }
        }
        return;
    }
    vec3 trunk = p + vec3(.11, h * .43f, .1);
    rod(p, trunk, .029f * h, 0x67513f, Trunk, 9, .016f * h);

    for (int j = 0; j < 8; j++) {
        float a = j * 2.4f, r = h * rnd(.1, .32);
        vec3 tip = p + vec3(cosf(a) * r, h * rnd(.61, .98) - r * .54f, sinf(a) * r);
        rod(trunk, tip, .013f * h, 0x725238, Trunk, 5, .004f * h);
        // Branch fans support the scanned Jacaranda leaf clusters.
        for (int k = 0; k < 11; k++) {
            float az = 2.4f * k + rnd(-.35, .35);
            vec3 n = norm(vec3(cosf(az), rnd(-.91, .9), sinf(az)));
            vec3 q = tip + n * rnd(.08, .206) * h;
            float l = h * rnd(.1, .214);
            vec3 x = norm(cross(n, {0, 1, 0})) * l;
            vec3 y = norm(cross(n, x)) * l;
            for (int k = 0; k < 3; k++) {
                vec3 dir = n * l * .7f + x * cosf(k * TAU / 3) * .72f + y * sinf(k * TAU / 3) * .77f;
                vec3 right = norm(cross(dir, n)) * l * .42f;
                vec3 p = q - n * l * .57f;
                face(p - right, p + dir - right, p + dir + right, p + right, tint(0xeae6c9, rnd(.68, 1.12)),
                     Branch, {1, .54}, {0, 0});
            }
        }
    }
}

namespace {
constexpr int tile = 512;
using Key = std::pair<int, int>;
Key key(vec2 p) {
    return {int(floorf(p.x / tile)), int(floorf(p.y / tile))};
}
vec2 midpoint(Key k) {
    return vec2(k.first + .5, k.second + .5) * float(tile);
}
bool customBuilding(unsigned id, vec2 q) {
    if (id == 217477732 || (id >= 1495440270 && id <= 1495440272) || id == 394345197 || id == 633209302)
        return true;
    // Suppress satellite-only outlines over the Forum cafés and traffic island.
    if (!id) {
        vec2 d = q - forumOrigin;
        float x = (d.x - d.y) * .707107f, z = (d.x + d.y) * .707107f;
        if ((x > 0 && x < 47 && z > 14 && z < 165) || sq(x - 68) + sq(z + 6) < sq(15))
            return true;
    }
    vec2 r = q - ruinsOrigin, m = q - mosqueOrigin;
    return (abs(r.x + 3.64f - .5315f * r.y) < 23 && abs(r.y) < 160) ||
           (m.x > -59 && m.x < 40 && m.y > -92 && m.y < 55);
}
} // namespace
float World::ground(vec2 p) const {
    if (sea.island)
        return 1;
    int i = clamp(int((p.x + 20480) / 128), 0, 319);
    int j = clamp(int((p.y + 24576) / 128), 0, 255);
    auto sample = [&](int x, int z) {
        float h = data.terrain[x + 321 * z];
        return mix(-32.f, h - 12, smooth(36, 104, h));
    };
    vec2 t = glm::fract(p / 128.f);
    return max(1.f, mix(mix(sample(i, j), sample(i + 1, j), t.x),
                        mix(sample(i, j + 1), sample(i + 1, j + 1), t.x), t.y));
}

void World::city() {
    if (!sea.island) {
        auto sample = [&](int x, int z) {
            return float(data.terrain[clamp(x, 0, 320) + 321 * clamp(z, 0, 256)]);
        };
        int step = compact ? 2 : 1, cols = 320 / step + 1;
        for (int z = 0; z <= 256; z += step)
            for (int x = 0; x <= 320; x += step) {
                float h = sample(x, z);
                vec2 p(x * 128 - 20480, z * 128 - 24576);
                vec3 n =
                    norm({sample(x - 1, z) - sample(x + 1, z), 256, sample(x, z - 1) - sample(x, z + 1)});
                unsigned k = vertex(xyz(p, mix(-32.f, h - 12, smooth(36, 104, h))), n, p, 0xffffff, Ground);
                if (x && z) {
                    unsigned a = k - cols;
                    idx.insert(idx.end(), {a - 1, a, k, k, k - 1, a - 1});
                }
            }
    }
    slab(data.land[sea.island ? 1 : 0], -7, 1, sea.island ? 0xe8c991 : 0xffffff,
         sea.island ? Gravel : Ground, Rock, 0xb4ada0);
    for (auto &park : data.parks)
        slab(park, 1.018, 1.018, 0x758b41, Grass);
    flush();
    if (compact && !sea.island) {
        data.land = {};
        data.parks = {};
    }

    struct Block {
        Lot *lot;
        vec2 center;
        float signedArea;
    };
    Footprints neighbours;
    std::map<Key, vector<Block>> blocks;
    for (auto &b : data.buildings)
        if (b.points.size() >= 3) {
            vec2 q{};
            for (auto p : b.points)
                q += p;
            q /= float(b.points.size());
            if (!sea.island && customBuilding(b.id, q)) {
                b.height = -1;
                continue;
            }
            if (compact && !sea.island && (q.x < -4800 || q.x > 8200 || q.y < -6600 || q.y > 4900)) {
                b.height = -1;
                continue;
            }
            float signedArea = 0;
            for (unsigned j = 0; j < b.points.size(); j++)
                signedArea += dot(perp(b.points[j] - q), b.points[(j + 1) % b.points.size()] - q) * .5f;
            float area = abs(signedArea);
            if (b.height <= 0) {
                float grid =
                    sea.island ? 13.f
                               : .25f * data.heights[clamp(int((q.x + 8192) / 40), 0, 511) +
                                                     512 * clamp(int((q.y + 8192) * 410 / 16384), 0, 409)];
                float estimate = grid > 2 ? grid : area > 200 ? 16.f : 9.f;
                // The neighbourhood mean includes low shops. Larger seafront
                // apartment footprints commonly rise well above this mean.
                if (!sea.island && q.x < 3750 && length(q) > 390 && area > 150 && area < 1100) {
                    float distance = 520;
                    for (size_t i = 1; i < data.shore.size(); i++) {
                        vec2 a = data.shore[i - 1], edge = data.shore[i] - a;
                        float t = clamp(dot(q - a, edge) / max(.01f, dot(edge, edge)), 0.f, 1.f);
                        distance = min(distance, length(q - a - edge * t));
                    }
                    float coastal = (1 - smooth(160, 520, distance)) * smooth(150, 310, area);
                    estimate = mix(estimate, max(estimate, q.x < -400 ? 36.f : 28.f), coastal);
                }
                b.height = 3.12f * roundf(clamp(estimate * rnd(.72, 1.31), 3.1f,
                                                area < 90     ? 10.f
                                                : area > 2100 ? 19.f
                                                              : 62.f) /
                                          3.12f);
                if (length(q - towerOrigin) < 220)
                    b.height = min(b.height, 25.f);
            }
            b.height = min(b.height, 95.f);
            if (!sea.island && length(q) < 330)
                b.height = 6.24f;
            if (b.id == 1216406208 || b.id == 1216406205 || b.id == 211496807)
                b.height = 14;
            bool needNeighbours = !compact || sea.island || length(q - vec2(1420, -840)) < 720.f;
            if (!needNeighbours) {
                for (vec2 spot : {vec2(1200, -720), vec2(0, 0), forumOrigin, sayaOrigin, mosqueOrigin,
                                  towerOrigin, ruinsOrigin})
                    if (length(q - spot) < 460.f) {
                        needNeighbours = true;
                        break;
                    }
            }
            if (needNeighbours)
                neighbours.insert(b);
            blocks[key(q)].push_back({&b, q, signedArea});
        }
    for (auto &[k, lots] : blocks) {
        for (auto [b, q, area] : lots) {
            Color c = tint(pick({0xfff8ec, 0xf4f4f1, 0xe0ceba, 0xf2ddc7, 0xecc698, 0xe6ecea, 0xd7dad5,
                                 0xfff6e5, 0xe5b69f, 0xf8f5ec}),
                           rnd(.88, 1.02));
            Color roof = pick({0xbfb9ac, 0xafa99f, 0x9d9692, 0xc9bdae, 0xceb6a0, 0xb97955});
            apartment(*this, neighbours, *b, q, area, c, roof, rng());
        }
        flush(midpoint(k), 525, 8400);
    }
    if (compact) {
        for (auto &b : data.buildings)
            b.triangles = {};
        data.heights = {};
    }

    std::map<Key, vector<std::pair<RoadLine *, int>>> ways;
    for (auto &road : data.roads)
        for (size_t i = 1; i < road.path.size(); i++) {
            vec2 mid = (road.path[i] + road.path[i - 1]) * .5f;
            if (compact && !sea.island &&
                (mid.x < -4800 || mid.x > 8200 || mid.y < -6600 || mid.y > 4900))
                continue;
            ways[key(mid)].push_back({&road, int(i)});
        }
    for (auto &[k, lines] : ways) {
        for (auto [road, i] : lines) {
            float w = road->width;
            bool walk = road->flags & 1, major = !walk && w >= 9;
            along(road->path[i - 1], road->path[i], [&](float l) {
                auto strip = [&](float z, float y, float width, Color c, int m) {
                    float r = .5f * l + .28f, s = width * .5f;
                    face({-r, y, z + s}, {r, y, z + s}, {r, y, z - s}, {-r, y, z - s}, c, m);
                    // Round joins close wedges at bends, including when the
                    // next segment belongs to a different OSM way or tile.
                    if (m != Paving && m != Road)
                        return;
                    if (compact && (walk || m == Paving))
                        return;
                    auto cap = [&](float x) {
                        const int steps = compact ? 4 : 14;
                        unsigned k = vertex({x, y, z}, {0, 1, 0}, {s, s}, c, m);
                        for (int j = 0; j < steps; j++) {
                            float a = TAU * j / steps;
                            vec2 d = s * vec2(cosf(a), -sinf(a));
                            vertex({x + d.x, y, z + d.y}, {0, 1, 0}, vec2(s) + d, c, m);
                            idx.insert(idx.end(), {k, k + 1 + j, k + 1 + (j + 1) % steps});
                        }
                    };
                    if (i == 1)
                        cap(-l * .5f);
                    cap(l * .5f);
                };
                if (walk) {
                    strip(0, (road->flags & 8) ? 1.049f : 1.036f, w,
                          (road->flags & 8) ? 0x3382aa : 0xb3a696, Paving);
                    return;
                }
                strip(0, 1.054, w + (major ? 4 : 2), 0xbcb5a6, Paving);
                strip(0, 1.08, w, 0x535357, Road);
                if (!major)
                    return;
                for (float s : {-1.f, 1.f})
                    if (!compact)
                        strip(s * (w * .5f - .29f), 1.09, .14, 0xf9f6db, Flat);
                for (float x = -l / 2 + 1.6f; x < l / 2 - 1; x += compact ? 14 : 7)
                    if (!compact || l > 6.f)
                        for (float z : {-1.61f, 1.61f}) {
                            if (!(road->flags & 2) && z < 0)
                                continue;
                            if (!(road->flags & 2))
                                z = 0;
                            face({x - 1.36f, 1.095, z - .08f}, {x + 1.36f, 1.095, z - .08f},
                                 {x + 1.36f, 1.095, z + .08f}, {x - 1.36f, 1.095, z + .08f}, 0xefeadd);
                        }
                if (road->flags & 4) {
                    vec2 a = road->path[i - 1], b = road->path[i];
                    vec2 axis = normalize(b - a);
                    for (float x = 6; x < l; x += compact ? 26 : 17) {
                        vec2 q = a + axis * x;
                        bool close = length(q - vec2(1420, -840)) < 690;
                        palm({x - l / 2, 1, w * .5f + 1.6f}, rnd(7, 11), close);
                        // Plant along the inland setback, leaving side streets open.
                        if (close && axis.x < 0 && x > 8 && x < l - 8) {
                            vec2 garden = q + perp(axis) * (w * .5f + 4);
                            if (neighbours.clear(garden - axis * 3.f, garden + axis * 3.f, 4)) {
                                if (compact)
                                    tree({x - l / 2, 1, w * .5f + rnd(6, 9)}, rnd(4, 9), false);
                                else
                                    for (float d : {-4.f, 2.f, 5.f})
                                        tree({x - l / 2 + d, 1, w * .5f + rnd(6, 9)}, rnd(4, 9), false);
                            }
                        }
                    }
                }
                if (!compact || i % 3 == 1 || l > 50.f)
                    for (float x = -l / 2 + 9; x < l / 2; x += compact ? 85 : 40) {
                        float z = -w * .5f - .47f;
                        if (inTraffic(xz(vec3(model * vec4(x, 1, z, 1))), .2f))
                            continue;
                        rod({x, 1, z}, {x, 9, z}, .118, 0x818586, Metal, compact ? 4 : 5, .069);
                        rod({x, 8.8, z}, {x, 9.4, z + 2.4f}, .061, 0x818586, Metal, 4);
                        box({x, 9.37f, z + 2.41f}, {.35, .14, 1.02}, 0xffda93, Glow);
                    }
            });
        }
        flush(midpoint(k), 780, 5200);
    }
    if (compact)
        data.roads = {};
    auto &pts = data.shore;
    for (unsigned i = 1; i < pts.size(); i++) {
        vec2 a = pts[i - 1], b = pts[i];
        if (length((a + b) * .5f - vec2(1000, 0)) > 4650)
            continue;
        along(a, b, [&](float l) {
            box({0, 1.04, -.6}, {l, .22, 1.38}, 0xbebab2, Brick);
            bool path = a.x > 690 && a.x < 3700 && b.x - a.x > 8 && abs(b.y - a.y) < .73f * (b.x - a.x) &&
                        !(a.x > 1389 && a.x < 1418);
            if (path) {
                box({0, 1.056, -4}, {l + .4f, .09, 6.1}, 0xcab7a0, Paving);
                box({0, 1.067, -8.3}, {l + .22f, .09, 2.45}, 0x428ca7);
                for (float x = 6; x < l; x += compact ? 22.f : 12.5f) {
                    palm({x - l / 2, 1, -11}, rnd(6, 11), a.x < 2000);
                    for (int j = 0; j < (compact ? 1 : 3); j++)
                        tree({x - l / 2 + rnd(-4, 4), 1, -rnd(16, 48)}, rnd(4, 10), false);
                    if (x > 13 && x < l - 6 && rnd() < .32f)
                        person({x - l / 2, 1.11, rnd(-5, -3)}, rnd() < .5f ? PI / 2 : -PI / 2, 1.24);
                }
            }
            for (float x = compact ? 1.5f : .6f; x < l; x += compact ? 4.4f : 1.73f)
                oval({x - l / 2, .34, rnd(.42, 1.35)},
                     compact ? vec3(2.3, .76, 1.4) : vec3(1.38, .76, 1.14), 0xb9ae9d, Rock,
                     compact ? 4 : 5, .3);
        });
        if (idx.size() > 45000)
            flush((a + b) * .5f, 880, 3200);
    }
    flush();
    if (compact)
        data.shore = {};
}
