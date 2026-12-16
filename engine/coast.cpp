#include "world.hpp"

namespace {
constexpr vec2 sailCenter(-40, 500);
constexpr float sailSpeed = 1.69f, sailRadius = 84.f;
vec3 courseAt(vec2 p, float radius, float speed, float time) {
    float a = speed * time / radius;
    return vec3(p + radius * vec2(-cosf(a), sinf(a)), a);
}
} // namespace
vec3 sailCourse(float time) {
    return courseAt(sailCenter, sailRadius, sailSpeed, time);
}

namespace {
constexpr Color ivory = 0xf5f1df;
void boat(Mesh &m, vec2 p, float yaw, float l, int type, float speed = 0) {
    float r = type == 2 ? 1.68f : l * rnd(.137, .157), h = .078f * l;
    Color paint = type == 2 ? 0xede9d9 : pick({0xfff6e9, 0xebe5d9, 0xe0e1e9, 0x223347, 0xf7f7f4});
    auto body = std::make_shared<FloatBody>();
    float radius = type == 3 ? sailRadius : p.x > 0 ? 15.f : 12.f;
    if (speed)
        m.wakes.push_back({p, radius, speed, l, r});
    auto course = [=](float t) { return speed ? courseAt(p, radius, speed, t) : vec3(p, yaw); };
    m.physics.push_back([=, &sea = m.sea](float t, float dt) {
        auto q = course(t);
        body->step(sea, vec2(q), {sinf(q.z), cosf(q.z)}, l, r, t, dt);
    });
    m.move(
        [=](float t) {
            auto q = course(t);
            vec3 v = body->state;
            return pose(xyz(vec2(q), v.x + .065f), q.z) * rot(v.z, {0, 0, 1}) * rot(v.y, {1, 0, 0});
        },
        [&] {
            auto hull = [&](float u, float s) {
                float w = r * powf(max(.012f, cosf((u - .3f) * 2.21f)), .59f), z = l * (u - .5f),
                      y = h * (1 + .24f * powf(u, 5));
                return std::array<vec3, 6>{{{0, -.58, z * .91f},
                                            {w * s * .81f, -.19, z * .948f},
                                            {w * s * .86f, .06, z * .955f},
                                            {w * s, y - .133f, z},
                                            {w * s, y, z},
                                            {0, y + .034f, z}}};
            };
            int slices = m.compact ? 6 : 13;
            for (float s : {-1.f, 1.f}) {
                for (int j = 0; j < slices; j++) {
                    auto a = hull(j / float(slices), s), b = hull((j + 1) / float(slices), s);
                    for (int k = 0; k < 5; k++)
                        m.face(a[k], b[k], b[k + 1], a[k + 1],
                               k == 4             ? 0xc6a681
                               : k == 3 || k == 1 ? type == 2 ? 0x983c16 : 0x1a3044
                                                  : paint,
                               Paint);
                    if (j == 0)
                        for (int i = 1; i < 5; i++)
                            m.face(a[0], a[i], a[i + 1], a[0], paint, Paint);
                }
                if (!m.compact)
                    for (int i = 0; i < 5; i++) {
                        auto a = hull(.102f + .141f * i, s), b = hull(.243f + .141f * i, s);
                        vec3 y(0, .52, 0);
                        m.rod(a[4], a[4] + y, .024, 0xc6c7c9, Metal, 4);
                        m.rod(a[4] + y, b[4] + y, .02, 0xc6c7c9, Metal, 4);
                        m.oval(a[3] - vec3(0, .23, 0), {.079, .116, .238}, 0x15242f, Glass, 6);
                    }
            }
            if (type == 2) {
                Color wood = 0x964a27;
                m.box({0, h + .11f, -.51}, {2.96, .25, l * .74}, wood);
                m.box({0, 3.08, -.65}, {3.43, .14, l * .68}, 0xd6b075);
                for (float s : {1.f, -1.f}) {
                    m.box({1.4 * s, 1.35, -.52}, {.33, .46, l * .69}, wood);
                    for (int i = 0; i < 8; i++) {
                        float z = l * (i * .091f - .381f);
                        m.tube({s * 1.52, 2, z}, .041, 2.05, wood, Flat, 6);
                        if (i % 3 == 0) {
                            m.rod({s * 1.57, 1.53, z}, {s * 1.69, 1.53, z}, .361, 0xf75b0f, Flat, 16);
                            m.rod({s * 1.57, 1.53, z}, {s * 1.7, 1.53, z}, .235, wood, Flat, 16);
                        }
                        if (rnd() < .69f) {
                            m.tube({s * 1.14, 1.74, z}, .14, .52, pick({0xa34c31, 0x4a656b, 0xede4cd}),
                                   Flat, 7, .19);
                            m.oval({s * 1.14, 2.15, z}, {.108, .157, .121}, 0xc1804f);
                        }
                    }
                }
                m.tube({0, 2.76, -l * .436f}, .038, 3.75, wood);
                m.box({.51, 4.12, -l * .436f}, {1, .66, .023}, 0xcd1020);
                m.oval({.427, 4.12, -l * .436f}, {.172, .172, .026}, ivory, Flat, 18);
                m.oval({.469, 4.12, -l * .436f}, {.143, .143, .031}, 0xcd1020, Flat, 18);
                for (int k = 0; k < 5; k++)
                    m.at(tr({.633, 4.12, -l * .436f}) * rot(TAU * k / 5, {0, 0, 1}),
                         [&] { m.box({.031, 0, 0}, {.08, .021, .04}, ivory); });
                return;
            }
            m.box({0, 1.21f * h, -.04f * l}, {r * 1.43f, h * .591f, .48f * l}, ivory, Paint);
            m.box({0, 1.59f * h, -.061f * l}, {r * 1.38f, h * .38f, .36f * l}, 0x1c303b, Glass);
            m.box({0, 1.83f * h, -.061f * l}, {r * 1.46f, h * .132f, .387f * l}, ivory, Paint);
            if (type != 1) {
                float mast = l * rnd(1.04, 1.37);
                vec3 peak(0, mast, l * .06f);
                m.rod({0, h, .06 * l}, peak, .064, 0xbbbdc3, Metal, 7, .032);
                for (float s : {-1.f, 1.f}) {
                    m.rod({0, h, l * .45f * s}, peak, .015, 0x92918e, Metal, 4);
                    m.rod({r * s, h, 0}, peak, .014, 0xb5afaa, Metal, 4);
                }
                m.rod({0, h * 2, .07 * l}, {0, h * 2, -.39 * l}, .087, 0x25334d, Flat, 7);
                m.oval(peak, vec3(.075), 0xffdea2, Glow, 6);
                if (type == 3) {
                    for (float s : {-1.f, 1.f})
                        for (int i = 0; i < 14; i++) {
                            auto sail = [&](float u, float v) {
                                return mix(vec3(.58f * sinf(PI * u), h * 2, l * (.06f + u * s * .4f)), peak,
                                           v);
                            };
                            m.face(sail(i / 14.f, 0), sail((i + 1) / 14.f, 0), sail((i + 1) / 14.f, .94),
                                   sail(i / 14.f, .94), ivory);
                        }
                }
            } else {
                m.box({0, h * 2.13, -.105 * l}, {r * 1.04, h * .49, l * .208}, 0x182533, Glass);
                m.box({0, h * 2.41, -.11 * l}, {r * 1.31, h * .13, l * .26}, ivory, Paint);
                m.oval({0, h * 2.65, -.12 * l}, vec3(.31), ivory, Paint, 8);
            }
        });
}
} // namespace

void World::port() {

    rng.seed(8811);
    int index = 0;
    for (auto &pier : data.piers) {
        vec2 a = pier[0], b = pier[1];
        if (length(a) < length(b) && index == 0)
            std::swap(a, b);
        along(a, b, [&](float l) {
            box({0, .67, 0}, {l, .66, 3.21}, 0xc2a685, Paving);
            for (int s : {-1, 1})
                box({0, .91, s * 1.56}, {l, .19, .1}, 0xbabdc0, Metal);
            for (float x = 4; x < l; x += 13.6f) {
                tube({x - l / 2, .79, 1.21}, .14, 1.81, 0x454344, Metal, 7);
                tube({x - l / 2, 1.77, 1.21}, .147, .23, 0xffc560, Light, 7);
            }
            for (int i = 0; i < (compact ? 2 : 4); i++)
                person({(i - 1.5f) * l * .169f, 1.01, i % 2 ? .56f : -.51f}, i % 2 ? PI / 2 : -PI / 2,
                       rnd(.86, 1.28));
        });
        if (index < 6) {
            vec2 f = normalize(b - a);
            for (float x = 9; x < length(b - a) - 10; x += compact ? 9.5f : 6.07f)
                for (float side : {1.f, -1.f}) {
                    if (rnd() > .79)
                        continue;
                    float l = rnd(9.5, 15.8);
                    vec2 o = a + f * x + perp(f) * (side * (l / 2 + 2.12f));
                    boat(*this, o, -atan2f(f.y, f.x) + (side < 0 ? PI : 0), l, rnd() < .7 ? 0 : 1);
                }
        }
        index++;
    }
    boat(*this, sailCenter, 0, 20, 3, sailSpeed);
    for (int j = 0; j < 45; j++) {
        float x = j * 7.97f - 130;
        float z = 289.f - .0024f * sq(x);
        if (x > 111)
            z = 259 - (x - 111) * .91f;
        if (x < -72 || x > 208)
            continue;
        tube({x, 2.71, z}, .074, 3.43, 0x4f4f4e, Metal, 5);
        oval({x, 4.57, z}, {.26, .22, .22}, 0xffd580, Light, 6);
    }
    for (int j = 0; j < 36; j++) {
        float x = -146 + j * 10.4f;
        palm({x, 1, -105 - .636f * x}, rnd(6, 11), false);
    }
    for (float x = -150; x < 186; x += 18) {
        float z = -159 - x * .61f;
        tree({x, 1, z}, rnd(6, 9), false);
    }
}
void World::castle() {

    slab(data.land[0], -.74, 1.51, 0xf7e0c0, Gravel, Rock, 0xe9d2ad);
    auto &shore = data.land[0].points;
    for (unsigned i = 0; i < shore.size(); i++)
        along(shore[i], shore[(i + 1) % shore.size()], [&](float l) {
            for (int j = 0; j < l * (compact ? 2 : 5); j++) {
                float z = rnd(-3.45, 5.52);
                oval({rnd(-l / 2, l / 2), 1.25f - abs(z) * .254f, z},
                     {rnd(.62, 2.2), rnd(.47, 1.27), rnd(.78, 2.15)}, tint(0xffeed2, rnd(.82, 1.12)), Rock,
                     9, .39);
            }
        });
    for (string id : {"557210886", "557210887"}) {
        bool outer = id == "557210886";
        auto &pts = outer ? data.outer : data.inner;
        for (unsigned i = 1; i < pts.size(); i++) {
            if (!outer && (i == 2 || i == 3))
                continue;
            along(pts[i - 1], pts[i], [&](float l) {
                float h = (outer ? 9.7f : 7.31f) + rnd(-.46, .34), w = outer ? 2.41 : 1.42;
                box({0, h / 2 + .49f, 0}, {l + 1, h, w}, tint(0xffefd6, rnd(.89, 1.08)), Stone);
                box({0, 1.79, 0}, {l + 1.42, 2.51, w + .71}, 0xc2ac95, Brick);
                for (float x = -l / 2; x < l / 2; x += .78f) {
                    box({x, h + .51f, 0}, {.803, rnd(.16, .93), w + .04}, tint(ivory, rnd(.85, 1.1)),
                        Stone);
                    if (outer && rnd() < .086)
                        box({x, h - 1.97f, 0}, {.19, 1.13, w + .09}, 0x372d23);
                }
            });
        }
    }
    struct Tower {
        float x, z, r, h, angle;
    };
    for (auto [x, z, r, h, angle] : vector<Tower>{{-59, -25, 5.56, 13.4, 0},
                                                  {-25, -42, 6.2, 12.78, 0},
                                                  {-51, 5, 3.81, 10.3, 0},
                                                  {-39, 37, 5.54, 17.4, .33},
                                                  {13, 27, 4.92, 11.37, .35},
                                                  {58, 1, 5.21, 18.2, -.81},
                                                  {0, -37, 4.4, 10.89, 0}}) {
        at(pose({x, 0, z}, angle), [&] {
            if (angle) {
                box({0, h * .5f, 0}, {2 * r, h, 2 * r}, ivory, Stone);
                box({0, h, 0}, {2.04 * r, .41, 2.04 * r}, ivory, Brick);
                for (int i = 0; i < 4; i++)
                    at(rot(i * PI / 2), [&] {
                        for (float x : {-2.f, 0.f, 2.f})
                            box({x, h - 2.46f, r}, {.29, 1.21, .12}, 0x342a20);
                    });
            } else {
                tube({0, h / 2, 0}, r * 1.08f, h, ivory, Stone, 40, r);
                tube({0, 1.59, 0}, r * 1.24f, 3.17, 0xdbc1a2, Stone, 40, r * 1.08f);
                int merlons = compact ? 20 : 40;
                for (int i = 0; i < merlons; i++)
                    at(rot(TAU * i / merlons), [&] {
                        box({0, h, r - .51f}, {r * .17, rnd(.28, .98), 1.09}, ivory, Stone);
                        if (i % (compact ? 3 : 6) == 0)
                            box({0, h - 2.57f, r + .08f}, {.21, 1.2, .34}, 0x473629);
                    });
            }
        });
    }
    along({-47, -20}, {-30, 29}, [&](float l) {
        box({0, 8.09, 2.45}, {l, 1.43, 6.7}, ivory, Brick);
        for (int i = 0; i < 10; i++)
            box({(i / 9.f - .5f) * l, 4.46, .19}, {.55, 6.01, .8}, ivory, Brick);
        for (int i = 0; i < 9; i++)
            for (int k = 0; k < 14; k++)
                at(tr({((i + .5f) / 9 - .5f) * l, 5, .1}) * rot((k + .5f) * PI / 14, {0, 0, 1}),
                   [&] { box({l / 18, 0, 0}, {.43, .67, .66}, ivory, Brick); });
    });
    at(pose({-5, 0, -1}, .34), [&] {
        box({0, 1.54, 0}, {41, .16, 35}, 0xe4d2ae, Gravel);
        for (float x : {-19.f, -1.f, 17.f})
            box({x, 2, 0}, {.79, 1.07, 32}, ivory, Stone);
        for (float z : {-16.f, -7.f, 5.f, 16.f})
            box({-1, 2, z}, {37, 1.03, .73}, ivory, Stone);
        for (float x : {-10.f, 8.f}) {
            tube({x, 1.67, 0}, 3.7, .15, 0xdca979, Paving, 36);
            for (int i = 0; i < 22; i++)
                at(pose({x, 0, 0}, i * PI / 21),
                   [&] { box({0, 2.18, 3.72}, {.59, rnd(.82, 1.75), .62}, ivory, Brick); });
            tube({x, 1.8, 11}, 1.6, .62, ivory, Brick, 28);
            tube({x, 2.12, 11}, 1.27, .052, 0x46362c, Flat, 28);
        }
    });
    for (int i = 0; i < (compact ? 140 : 460); i++) {
        float x = rnd(-38, 39), z = rnd(-21, 20);
        oval({x, 1.59, z}, {rnd(.12, 1.24), rnd(.06, .36), rnd(.12, .89)}, 0xd6c89d, Rock, 7, .39);
    }
    for (int i = 0; i < 6; i++)
        tree({i < 3 ? -30.f : 23.f, 1.51f, -12.f + 11.f * (i % 3)}, rnd(2.6, 4.6));
    at(pose({-43, 0, -33.1}, PI + .45f), [&] {
        box({0, 2.45, 1.41}, {3.41, 3.08, .61}, 0x1e1810);
        rod({0, 3.91, 1}, {0, 3.91, 1.79}, 1.71, 0x272219, Flat, 32);
        box({0, 1.29, 10}, {3.76, .63, 22}, 0x987752, Paving);
    });
    boat(*this, {-60, -59}, 2.6, 12.4, 2);
    boat(*this, {22, -83}, -1.19, 12.91, 2, 2.47);
    boat(*this, {-94, -73}, .88, 10.83, 2, 1.33);
    for (int i = 0; i < 9; i++)
        person({-17.f + i * 3.13f, 1.55, -26.2}, PI / 2, .71, rnd(.91, 1.07));
}
