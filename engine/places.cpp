#include "world.hpp"
namespace {
constexpr Color cream = 0xf4eee0, gold = 0xd4a34e;
void arch(Mesh &m, vec3 p, float r, float h, float w, Color c, bool window = false) {
    for (float s : {-1.f, 1.f})
        m.box(p + vec3(s * (r + w * .5f), h * .5f, 0), {w, h, 1.34f * w}, c, Plaster);
    int segs = m.compact ? 8 : 18;
    for (int j = 0; j < segs; j++) {
        float a = PI * (j + .5f) / segs;
        m.at(tr(p + vec3(0, h, 0)) * rot(a, {0, 0, 1}), [&] {
            m.box({r + w * .5f, 0, 0}, {w, (r + w) * PI / segs, w * 1.34f}, tint(c, rnd(.90, 1.04)),
                  Plaster);
        });
    }
    if (window) {
        m.box(p + vec3(0, h * .5f, -.04), {r * 2, h, .13}, 0x172836, Glass);
        m.rod(p + vec3(0, h, -.12), p + vec3(0, h, .01), r, 0x182831, Glass, 26);
        for (float x : {-.5f, 0.f, .5f})
            m.box(p + vec3(x * r, h * .5f + r * .41f, .07), {.065, h + .82f * r, .07}, gold, Metal);
        for (float y : {.3f, .67f, 1.f})
            m.box(p + vec3(0, h * y, .07), {r * 2, .077, .07}, gold, Metal);
    }
}
} // namespace

void World::tower() {
    // Four edges of OSM way 211496814. Spandrel spacing is in metres.
    at(pose({0, 1, 0}, .549f), [&] {
        float w = 43.1f, d = 29.36f, h = 167.f;
        box({0, h / 2, 0}, {w, h, d}, 0xd5ccb9, Tile);
        for (int j = 0; j < 4; j++)
            at(rot(j * PI / 2), [&] {
                float width = j % 2 ? d : w, depth = (j % 2 ? w : d) * .5f;
                int n = j % 2 ? 10 : 19;
                for (int k = 0; k < 52; k++) {
                    float y = 1.74f + k * 3.165f;
                    bool band = k == 32 || k == 4;
                    float height = band ? 2.86f : k > 32 ? 1.82f : 1.61f;
                    for (int i = 0; i < n; i++) {
                        float x = (i - (n - 1) * .5f) * (j % 2 ? 2.09f : 2.065f);
                        auto c = tint(band ? 0x292825 : 0x374956, rnd(.63, 1.31));
                        box({x, y, depth + .043f}, {1.09, height, .112}, c, Glass);
                        if (!compact) {
                            box({x, y - height / 2, depth + .133f}, {1.22, .12, .29}, 0xded9cf);
                            box({x - .58f, y, depth + .073f}, {.114, height, .18}, 0xccc6b8);
                        }
                    }
                }
                for (float s : {-1.f, 1.f})
                    box({s * (width * .5f - .5f), h * .5f, depth}, {1.11, h, .55}, cream, Tile);
                box({0, h - .22f, depth}, {width + .25f, .72, .58}, 0xc9c6ba, Metal);
                box({0, 3.67, depth + .33f}, {width - 2, 6.89, 1.07}, 0x1c3340, Glass);
                for (float x = -width / 2 + 1; x < width / 2; x += 2.45f)
                    box({x, 3.7, depth + .98f}, {.48, 7.48, .54}, cream);
            });
        box({0, h + 1, 0}, {26, 2, 17}, 0xc7c5b7, Roof);
        for (float x : {-10.f, -4.f, 6.f, 10.f}) {
            float y = x == 6 ? 176.8f : 173.f;
            rod({x, h + 1, 0}, {x, y, 0}, .15, 0xaaa99d, Metal, 8, .06);
            oval({x, y, 0}, {.13, .13, .13}, 0xf54017, Glow);
        }
        box({0, 1.15, 0}, {52, 2.24, 36}, 0xdad2c4, Brick);
        {
            box({0, .08, 27}, {55, .14, 18}, 0xb5aba4, Paving);
            for (int i = 0; i < 13; ++i)
                box({0, 2.12f - .163f * i, 18.21f + .37f * i}, {22, .23, .4}, 0xcebeab, Stone);
            for (int i = -3; i <= 3; ++i) {
                float x = i * 3.22f;
                box({x, 3.93, 16.33}, {3.16, 3.48, .23}, 0x142336, Glass);
                box({x, 3.93, 16.47}, {.12, 3.48, .17}, 0xa59c81, Metal);
            }
            box({0, 5.91, 17.4}, {25, .47, 5}, 0x7b7066, Metal);
            sign("MERSİN TİCARET MERKEZİ", {0, 6.77, 18.12}, 18, 1.38, 0xe9c488);
            for (float side : {-1.f, 1.f}) {
                for (int i = 0; i < 4; ++i) {
                    float x = side * (14.f + i * 3.31f);
                    box({x, .28, 24}, {3.26, .46, 3.14}, 0xb5a89b, Stone);
                    tree({x, .49, 24}, rnd(4.3, 6.9));
                }
                palm({side * 12.95f, .16, 30}, 10);
                for (int i = 0; i < 4; i++)
                    person({side * (18.f + i * 2.97f), .15, side > 0 ? 32.f : 33.4f}, -side * PI / 2,
                           rnd(1.08, 1.31), rnd(.89, 1.04));
            }
        }
    });
}
void World::mosque() {
    auto dome = [&](vec3 p, float r, bool ribs) {
        tube(p - vec3(0, r * .12f, 0), r * 1.02f, r * .27f, cream, Plaster, 36);
        tube(p, r * 1.056f, r * .055f, 0x6d6253, Metal, 36);
        oval(p, {r, .88f * r, r}, pick({0x72777b, 0x756e63, 0x77797b}), Metal, ribs ? 36 : 16);
        if (ribs) {
            for (int i = 0; i < 28; i++)
                at(pose(p, i * TAU / 28), [&] {
                    box({0, -r * .125f, r * 1.02f}, {r * .079, r * .14, r * .024}, 0x233439, Glass);
                    if (!compact)
                        for (int j = 0; j < 9; j++) {
                            auto pt = [&](float a) { return vec3(0, sinf(a) * r * .88f, cosf(a) * r); };
                            rod(pt(PI * j / 18), pt(PI * (j + 1) / 18), r * .0075f, 0xb6b5ae, Metal, 5);
                        }
                });
        }
        tube(p + vec3(0, r, 0), r * .023f, r * .34f, gold, Metal, 8, r * .004f);
        oval(p + vec3(0, r, 0), vec3(.042f * r), gold, Metal, 8);
    };
    at(pose({-7, 0, -4}, PI - .3f), [&] {
        box({0, 1.43, 7}, {74, 1.01, 114}, cream, Paving);
        box({0, 10.73, -13}, {52, 17.71, 49}, cream, Plaster);
        box({0, 19.62, -13}, {53, .72, 49.89}, 0xa09076, Tile);
        box({0, 23.7, -13}, {36, 9, 36}, cream, Brick);
        for (int i = 0; i < 4; i++)
            at(pose({0, 0, -13}, i * PI / 2), [&] {
                dome({0, 20.92, 17}, 11, true);
                dome({-17, 20, 16}, 7.71, false);
                for (int j = -2; j <= 2; j++) {
                    box({j * 10.f, 10.4, 24.47}, {1.48, 16.93, 4.52}, cream, Plaster);
                    if (j == 2)
                        continue;
                    for (int k = 0; k < 2; k++)
                        arch(*this, {j * 10.f + 5, 3.f + 7.27f * k, 24.66}, 1.82, 4.4, .41, 0xd3b795, true);
                }
            });
        tube({0, 29, -13}, 16.74, 5, cream, Tile, 40);
        dome({0, 33, -13}, 16.68, true);
        for (float side : {-1.f, 1.f}) {
            for (float z : {-38.f, 12.f, 56.f})
                at(tr({28 * side, 0, z}), [&] {
                    tube({0, 8, 0}, 2.58, 14, cream, Tile, 12, 2.23);
                    tube({0, 16.5, 0}, 2.23, 3, cream, Plaster, 12, 1.46);
                    tube({0, 41.5, 0}, 1.46, 47, cream, Plaster, 24, 1.02);
                    for (float h : {36.f, 48.f, 60.f}) {
                        tube({0, h - 1, 0}, 1.24, 2.32, cream, Brick, 20, 2.26);
                        tube({0, h + .24f, 0}, 2.31, .32, 0xcab899, Plaster, 24);
                        tube({0, h + 1.48f, 0}, 2.26, .18, cream, Plaster, 24);
                        int posts = compact ? 12 : 32;
                        for (int j = 0; j < posts; j++)
                            tube({2.16f * cosf(j * TAU / posts), h + .88f, 2.16f * sinf(j * TAU / posts)},
                                 .116, 1.12, cream, Flat, compact ? 4 : 5);
                    }
                    tube({0, 71.7, 0}, 1.31, 13.5, 0x3b444a, Metal, 24, .05);
                    tube({0, 79.5, 0}, .107, 2.92, gold, Metal, 7, .025);
                    oval({0, 78.68, 0}, vec3(.31), gold, Metal, 8);
                });
            box({26 * side, 7.94, 34}, {6.29, .69, 44}, cream, Plaster);
            for (int j = 0; j < 7; j++) {
                float z = 15.5f + j * 6;
                at(pose({26 * side, 1.91, z}, PI / 2), [&] { arch(*this, {}, 2.61, 3.28, .53, cream); });
                dome({26 * side, 8.34, z}, 2.92, false);
            }
            for (int j = 0; j < 14; j++) {
                vec3 p = {side * rnd(36, 41), 1, -46.f + j * 8.1f};
                if (j % 3)
                    tree(p, rnd(6, 13));
                else
                    palm(p, rnd(9, 14));
            }
        }
        for (int j = -4; j <= 4; j++) {
            float x = j * 5.61f;
            arch(*this, {x, 1.93, 55}, 2.51, 3.52, .54, cream);
            box({x, 8, 55}, {5.65, .77, 6}, cream, Plaster);
            dome({x, 8.54, 55}, 2.75, false);
        }
        tube({0, 2.72, 35}, 4.39, 1.68, cream, Plaster, 8);
        tube({0, 4.83, 35}, 2.52, 4, cream, Brick, 8);
        dome({0, 6.91, 35}, 4.19, false);
        for (int j = 0; j < 16; j++)
            person({j < 8 ? -14.f : 15.f, 1.95, 18.f + 2.69f * (j % 8)}, j < 8 ? PI / 2 : -PI / 2,
                   rnd(.72, 1.03));
    });
}
void World::ruins() {
    // Midline of the two long sides of OSM archaeological site 869828272.
    at(pose({-3.64f, 0, 0}, .4885f), [&] {
        // A tapering gravel bed with a broken edge. Use site coordinates for
        // the UVs so the texture continues through all the triangles.
        for (float side : {-1.f, 1.f}) {
            unsigned start = v.size();
            for (int i = 0; i <= 120; ++i) {
                float z = i * 1.86f - 125;
                float edge = min(1.f, min(i, 120 - i) / 13.f);
                float width = (14 + 2 * sinf(z * .18f) + rnd(-1, 2)) * edge;
                for (float x : {0.f, 4.8f * edge, width * .68f, width}) {
                    vec2 p(x * side, z);
                    float y = x == width ? 1.006f : x < 6 ? 1.064f : rnd(1.02, 1.13);
                    unsigned k = vertex(xyz(p, y), {0, 1, 0}, p, x == width ? 0xb7ac82 : 0xeadac0, Gravel);
                    if (i && (k - start) % 4)
                        idx.insert(idx.end(), {k - 5, k - 4, k, k, k - 1, k - 5});
                }
            }
        }
        // Weathered, offset limestone runs, partly buried in the path.
        for (float z = -74; z < 44;) {
            float depth = rnd(.48, 1.15);
            for (float x = rnd(-5.7, -4.8); x < 4.6f;) {
                float w = min(5.15f - x, rnd(.64, 2.19));
                float worn = smooth(2, 5, abs(x)) + smooth(28, 56, abs(z));
                if (rnd() > .04f + .42f * worn) {
                    vec2 center(x + w / 2, z + depth / 2);
                    float y = rnd(1.088, 1.15) - .055f * worn;
                    Color stone = tint(0xfff8e7, rnd(.92, 1.04));
                    float u = w * .49f, v = depth * .49f;
                    vec2 rim[] = {{-u, -v * rnd(.48, .91)}, {-u * rnd(.6, .92), -v},
                                  {u * rnd(.59, .94), -v},  {u, -v * rnd(.57, .91)},
                                  {u, v * rnd(.49, .88)},   {u * rnd(.65, .96), v},
                                  {-u * rnd(.71, .93), v},  {-u, v * rnd(.6, .94)}};
                    for (int j = 0; j < 8; ++j) {
                        vec2 a = rim[j], b = rim[(j + 1) % 8];
                        face(xyz(center + a, 1.01), xyz(center + b, 1.01), xyz(center + b * .96f, y),
                             xyz(center + a * .96f, y), stone, Limestone);
                        unsigned k = vertex(xyz(center, y), {0, 1, 0}, center, stone, Limestone);
                        for (vec2 p : {b, a}) {
                            auto q = center + p * .96f;
                            vertex(xyz(q, y), {0, 1, 0}, q, stone, Limestone);
                        }
                        idx.insert(idx.end(), {k, k + 1, k + 2});
                    }
                }
                x += w;
            }
            z += depth;
        }
        for (float s : {-1.f, 1.f})
            for (int j = -15; j <= 9; j++) {
                at(tr({s * 6.1f, 1.07, j * 5.45f}), [&] {
                    Color stone = tint(0xfbf4e2, rnd(.85, 1.05));
                    bool tall = j >= -10 && j < 5 && rnd() > .14;
                    box({0, .19, 0}, {1.52, .4, 1.51}, stone, Limestone);
                    for (int k = 0; k < 4; k++)
                        tube({0, .42f + .104f * k, 0}, .73f - .044f * k, .14, stone, Limestone, 28);
                    float h = tall ? 8.21f : rnd(.45, 3.41);
                    tube({0, .82f + h * .5f, 0}, .528, h, stone, Limestone, 38, .413);
                    for (int k = 0; k < 4 && tall; k++)
                        tube({0, 1.53f + k * 2.09f, 0}, .52f - k * .027f, .028, 0x918470, Limestone, 32);
                    if (tall) {
                        int flutes = compact ? 10 : 22;
                        for (int k = 0; k < flutes; k++)
                            at(rot(TAU * k / flutes), [&] {
                                rod({0, 6.02, .45}, {0, 9, .396}, .04, stone, Limestone, compact ? 4 : 6,
                                    .035);
                            });
                        tube({0, 9.1, 0}, .46, .28, stone, Limestone, 26, .49);
                        tube({0, 9.58, 0}, .46, .88, stone, Limestone, 24, .79);
                        int leaves = compact ? 8 : 16;
                        for (int k = 0; k < leaves; k++)
                            at(rot(k * TAU / leaves), [&] {
                                for (int level = 0; level < 2; level++)
                                    at(tr({0, 9.38f + level * .37f, .49f + level * .12f}) *
                                           rot(.46f, {1, 0, 0}),
                                       [&] {
                                           // Acanthus lobes fan out from a raised central rib.
                                           oval({}, {.108, .30, .113}, stone, Limestone, 8, .17);
                                           if (compact)
                                               return;
                                           rod({0, -.24, .10}, {0, .21, .11}, .036, stone, Limestone, 6,
                                               .018);
                                           for (float side : {-1.f, 1.f})
                                               for (int leaf = 0; leaf < 3; leaf++) {
                                                   float y = -.175f + .121f * leaf;
                                                   rod({0, y, .06}, {side * .135f, y + .118f, .139}, .066,
                                                       stone, Limestone, 7, .014);
                                               }
                                       });
                            });
                        tube({0, 10.05, 0}, .78, .13, stone, Limestone, 20, .89);
                        int volutes = compact ? 4 : 14;
                        for (int k = 0; k < 4; k++)
                            at(rot(k * PI / 2 + PI / 4), [&] {
                                for (float side : {-1.f, 1.f}) {
                                    vec3 prev(.0, 9.69, .74);
                                    for (int i = 0; i <= volutes; i++) {
                                        float f = float(i) * (14.f / volutes);
                                        float a = f * .56f, r = .15f - f * .0095f;
                                        vec3 q(side * (.18f - cosf(a) * r), 9.91f + sinf(a) * r, .78f);
                                        rod(prev, q, .044, stone, Limestone, compact ? 4 : 7);
                                        prev = q;
                                    }
                                }
                                oval({0, 10.09, .77}, {.28, .10, .23}, stone, Limestone, 9, .14);
                            });
                    }
                    for (int i = 0; i < (compact ? 3 : 9); i++)
                        oval({rnd(-1.6, 1.6), .03, rnd(-2, 2)}, {.44, .2, .5}, stone, Limestone, 7, .32);
                });
            }
        for (int i = 0; i < (compact ? 120 : 450); ++i) {
            float r = rnd(.11, .64);
            oval({rnd(7, 15) * (i % 2 ? 1 : -1), 1.05, rnd(-95, 65)}, {r, .39f * r, .73f * r},
                 tint(0xe6d5af, rnd(.75, 1.09)), Limestone, 7, .34);
        }
        int grassCount = compact ? 2500 : 13500;
        int blades = compact ? 1 : 3;
        for (int i = 0; i < grassCount; i++) {
            vec3 p = {rnd(5, 19) * (i % 2 ? 1 : -1), 1.02, rnd(-94, 53)};
            p.x += 1.85f * sinf(p.z * .28f);
            for (int k = 0; k < blades; k++)
                face(p, p + vec3(.036, 0, 0), p + vec3(rnd(-.15, .15), rnd(.18, .55), .06), p,
                     tint(0x908343, rnd(.46, 1.28)), Leaf);
        }
        for (int k = 0; k < (compact ? 28 : 64); k++)
            tree({rnd(16, 22) * (k % 2 ? 1 : -1), 1, rnd(-94, 45)}, rnd(3, 9), k < 28);
        for (int k = 0; k < (compact ? 24 : 56); k++)
            tree({-24 - rnd(0, 23), 1, rnd(-110, 26)}, rnd(4, 11), false);
    });
}
