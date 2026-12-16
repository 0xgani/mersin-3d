#include "world.hpp"

namespace {
// Local +x follows the boulevard to the northeast. +z runs down the open street.
constexpr Color ivory = 0xfff4dc, bronze = 0x413836, steel = 0x474952, terracotta = 0xbc5834,
                sky = 0x87c6df;
constexpr float floorY = 1.15f, storey = 5.03f, deck = floorY + storey;
struct Forum {
    Mesh &m;
    int tenant = 0;
    void rail(float span, float y, float z) {
        m.box({0, y + 1.08f, z}, {span, .105, .115}, 0x613520);
        m.box({0, y + .13f, z}, {span, .07, .065}, steel, Metal);
        int n = int(span / .21f);
        for (int i = 0; i <= n; i++) {
            float x = span * (float(i) / n - .5f), r = i % 8 ? .017f : .045f;
            m.face({x - r, y, z}, {x + r, y, z}, {x + r, y + 1.06f, z}, {x - r, y + 1.06f, z}, bronze);
        }
    }
    // Elliptic arch cut through an arcade spandrel.
    void arch(float w, float h, float rise, Color c, int mat = Plaster) {
        float r = w * .46f;
        for (float side : {-1.f, 1.f})
            m.box({side * w * .48f, h * .5f, 0}, {w * .04f, h, .55}, c, mat);
        auto point = [&](int i) {
            float t = PI * i / 16;
            return vec3(r * cosf(t), h - .32f - rise + rise * sinf(t), .275);
        };
        vec3 d(0, 0, .55);
        for (int i = 0; i < 16; i++) {
            auto a = point(i), b = point(i + 1);
            vec3 u(a.x, h, a.z), v(b.x, h, b.z);
            m.face(a, b, v, u, c, mat, {length(b - a), h - a.y}, {r - a.x, a.y});
            m.face(a - d, b - d, v - d, u - d, c, mat);
            m.face(a, b, b - d, a - d, ivory);
        }
    }
    void shops(float span, int levels, bool arcade = false, bool outside = false, bool dining = false) {
        constexpr const char *names[] = {"Mavi",    "İPEKYOL",     "PULL&BEAR",   "KOTON", "Yargıcı",
                                         "Bershka", "Faik Sönmez", "MANGO",       "ZARA",  "HOTİÇ",
                                         "ADL",     "Skechers",    "Foot Locker", "FLO",   "LC WAIKIKI",
                                         "Penti",   "Colin's",     "D&R"};
        int n = max(1, int(roundf(span / 8.5f)));
        float w = span / n;
        for (int i = 0; i < n; i++) {
            float x = w * (i + .5f) - span * .5f;
            m.at(tr({x, 0, 0}), [&] {
                for (int j = 0; j < levels; j++) {
                    float y = floorY + j * storey;
                    string label = names[tenant++ % std::size(names)];
                    if (dining && j == 2) {
                        constexpr const char *food[] = {"BURGER KING",   "Popeyes", "KFC",   "Usta Dönerci",
                                                        "Tavuk Dünyası", "Arby’s",  "Sbarro"};
                        label = food[i % std::size(food)];
                        m.box({0, y + 1.89f, .07}, {w, 3.78, .12}, bronze);
                        m.box({0, y + .51f, .69}, {w - .5f, 1.02, 1.27}, 0xab703d);
                        m.box({0, y + 1.08f, .69}, {w - .39f, .12, 1.38}, ivory);
                        for (int k = -2; k <= 2; k++) {
                            float pos = k * w * .18f;
                            m.box({pos, y + 2.93f, .21}, {w * .17f, 1.12, .12}, 0x992e18, Glow);
                            m.oval({pos, y + 2.94f, .29}, {.44, .35, .04}, 0xffc15c, Glow, 8);
                            m.tube({pos, y + 1.34f, .54}, .14, .38, ivory);
                        }
                    } else {
                        if (!outside)
                            m.box({0, y + 2.5f, -.27}, {w, 5.03, .54}, ivory, Plaster);
                        m.box({0, y + 1.94f, .045}, {w, 3.88, .08}, 0x413534, Pane);
                        for (int k = -2; k <= 2; k++)
                            m.box({k * w * .178f, y + 1.92f, .11}, {.054, 3.84, .09}, bronze, Metal);
                    }
                    m.box({0, y + 4.36f, .18}, {w, 1.33, .32}, ivory, Plaster);
                    m.box({0, y + 4.09f, .37}, {w - .54f, .92, .13}, label == "FLO" ? 0xb5361b : 0x241e21);
                    m.sign(label, {0, y + 4.09f, .45}, min(w - .83f, .62f * label.size()), .91);
                    m.box({0, y + 3.61f, .32}, {w - .72f, .048, .23}, 0xffdda3, Light);
                    m.box({-w * .5f + .22f, y + 2.51f, .22}, {.47, 5.02, .5}, ivory, Tile);
                    if (arcade && j == 1)
                        m.at(tr({0, y, 2.82}), [&] { arch(w, 5.42, 2.1, ivory); });
                    if (outside && !j)
                        m.at(tr({0, y, .65}),
                             [&] { arch(w, 4.93, .91, arcade ? 0xdd9060 : ivory, arcade ? Brick : Tile); });
                }
            });
        }
        if (!outside)
            return;
        m.box({0, deck - .19f, 1.56}, {span, .38, 3.16}, ivory, Tile);
        rail(span, deck, 3.03);
        m.box({0, 11.61, 1.52}, {span, .37, 3.24}, arcade ? ivory : sky, arcade ? Plaster : Glass);
        for (float x = -span / 2; x < span / 2; x += 2.1f) {
            if (!arcade)
                m.box({x, 11.43, 1.57}, {.093, .16, 3.25}, steel, Metal);
            m.box({x, 5.77, 1.94}, {.2, .08, .18}, 0xffdb97, Light);
        }
    }
    void sail(vec3 a, vec3 b, vec3 c) {
        // Tensioned fabric with a low centre and curved hem.
        auto p = [&](int i, int j) {
            float u = i / 8.f, v = j / 8.f, w = 1 - u - v;
            return a * u + b * v + c * w - vec3(0, 2.5f * (u * v + v * w + w * u), 0);
        };
        for (int i = 0; i < 8; i++)
            for (int j = 0; j < 8 - i; j++) {
                auto u = p(i + 1, j), v = p(i, j + 1);
                m.face(p(i, j), u, i + j == 7 ? v : p(i + 1, j + 1), v, 0xfff3da, Flat);
            }
        for (int i = 0; i < 8; i++) {
            m.rod(p(i, 0), p(i + 1, 0), .036, steel, Metal, 5);
            m.rod(p(0, i), p(0, i + 1), .036, steel, Metal, 5);
            m.rod(p(i, 8 - i), p(i + 1, 7 - i), .036, steel, Metal, 5);
        }
    }
    void lift(vec3 p, float height) {
        m.at(tr(p), [&] {
            m.box({0, height / 2, 0}, {3.16, height, 3.16}, 0x6196af, Glass);
            for (float x : {-1.6f, 1.6f})
                for (float z : {-1.6f, 1.6f})
                    m.box({x, height / 2, z}, {.16, height, .16}, steel, Metal);
            for (float y = height; y > 0; y -= 1.67f)
                m.box({0, y, 0}, {3.46, .16, 3.46}, steel, Metal);
            for (float y = 0; y + 2.5f < height; y += storey) {
                m.box({0, y + 1.22f, 1.59}, {1.85, 2.44, .14}, 0xd2c9b7, Metal);
                m.box({0, y + 1.22f, 1.68}, {.035, 2.44, .04}, steel);
            }
        });
    }
    void escalator(vec3 foot) {
        m.at(tr(foot), [&] {
            for (int i = 0; i < 30; i++) {
                float y = storey * (i + 1) / 30;
                m.box({0, y - .13f, -.33f * i}, {3.38, .26, .336}, 0x535358, Metal);
                m.box({0, y, -.33f * i + .15f}, {3.38, .023, .04}, 0xd6ad53);
            }
            m.at(rot(atan2f(storey, 9.9f), {1, 0, 0}), [&] {
                m.box({0, -.32, -5.5}, {3.6, .54, 11.15}, steel, Metal);
                for (float x : {-1.72f, 0.f, 1.72f}) {
                    m.box({x, .44, -5.5}, {.17, 1.08, 11.1}, sky, Glass);
                    m.box({x, 1, -5.5}, {.21, .14, 11.1}, bronze);
                    m.box({x, .88, -5.5}, {.19, .05, 11.1}, ivory, Light);
                }
            });
        });
    }
    void logo(vec3 p, float s) {
        m.at(tr(p) * size3(vec3(s)), [&] {
            vec3 o{};
            auto triangle = [&](vec3 a, vec3 b, Color c) { m.face(o, a, b, b, c, Glow); };
            triangle({-1, .48, 0}, {-.59, -.7, 0}, 0x368ede);
            triangle({-.89, .54, 0}, {.42, .28, 0}, 0x182579);
            triangle({.1, -.03, 0}, {.94, .59, 0}, 0x92c733);
            triangle({.96, .48, 0}, {.97, -.55, 0}, 0x44b29a);
            m.sign("FORUM  MERSİN", {0, -.92, 0}, 3, .47, 0x1e2455);
        });
    }
    void planter(vec3 p, float h) {
        m.tube(p + vec3(0, .21, 0), 1.42, .42, 0xb79374, Tile, 24);
        m.tube(p + vec3(0, .44, 0), 1.31, .16, 0x839037, Grass, 24);
        m.palm(p, h);
        for (int j = 0; j < 24; j++)
            m.at(pose(p, TAU * j / 24), [&] { m.box({0, .5, 1.5}, {.37, .1, .46}, 0x81472c); });
    }
    void fountain(vec3 p, float r) {
        m.tube(p + vec3(0, .15, 0), r, .3, ivory, Tile, 48);
        m.tube(p + vec3(0, .31, 0), r - .32f, .08, 0x20bfc0, Glass, 48);
        for (int j = 0; j < 24; j++) {
            vec3 d(cosf(j * TAU / 24), 0, sinf(j * TAU / 24));
            m.rod(p + d * (r * .63f) + vec3(0, .33, 0), p + d * (r * .44f) + vec3(0, 1.36, 0), .04,
                  0xa8ecff, Glow, 5);
        }
    }
    void crossing() {
        m.along({-34, 8}, {-23, -53}, [&](float l) {
            m.box({0, deck - .48f, 0}, {l, .81, 6.5}, steel, Metal);
            m.box({0, deck - .06f, 0}, {l, .12, 6.56}, 0xb68b64, Tile);
            for (float side : {-1.f, 1.f}) {
                rail(l, deck, side * 3.14f);
                m.box({0, deck - .19f, side * 3.28f}, {l, .055, .07}, 0xffc261, Light);
            }
            for (int i = 0; i < 5; i++) {
                float x = l * (i * .25f - .5f), s = i % 2 ? 1 : -1;
                vec3 tip(x, 14, s * 4.8f);
                m.rod({x, 5.5, s * 3}, tip, .17, steel, Metal);
                if (i < 4) {
                    float next = x + l / 4;
                    sail(tip, {next, 13.6f, -s * 4.8f}, {next - 2, 10.7, s * 3});
                    m.rod({next - 2, deck, s * 3}, {next - 2, 10.7, s * 3}, .075, steel);
                }
            }
            for (float x : {-21.f, 21.f})
                m.box({x, 3.22, 0}, {.72, 4.48, 5.6}, ivory, Tile);
            for (int i = 0; i < 7; i++)
                m.person({i * 6.f - 18, deck, i % 2 ? 1.f : -1.f}, i % 2 ? PI / 2 : -PI / 2);
        });
        lift({-20.45, floorY, -41}, 12.6);
        lift({-28, floorY, 1}, 12.6);
        m.box({-22, deck - .23f, -63}, {7, .46, 26}, 0xbe9476, Tile);
        m.box({-16, deck - .23f, -81}, {19, .46, 10}, ivory, Tile);
        for (float x : {-25.18f, -18.8f})
            m.at(pose({x, 0, -63}, PI / 2), [&] { rail(25, deck, 0); });
        for (float z : {-56.f, -70.f})
            m.tube({-22, 3.47, z}, .39, 4.8, ivory);
        vec3 peak(-6, 16, -56);
        m.tube({-6, 8.55, -56}, .24, 15, steel, Metal);
        vec3 corners[] = {{-27, 13, -44}, {-25.7, 15, -63}, {-15, 13, -81},
                          {5, 15, -74},   {10, 13, -50},    {-3, 11, -39}};
        for (int i = 0; i < 6; i++) {
            auto a = corners[i], b = corners[(i + 1) % 6];
            sail(peak, mix(a, b, .04f), mix(a, b, .94f));
            m.rod({a.x, 1.1, a.z}, a, .12, steel, Metal);
        }
        for (int i = 0; i < 12; i++) {
            float x = -17 + (i % 4) * 4.2f;
            m.person({x, floorY, -45.f - 9 * (i / 4) + rnd(-2, 2)}, i % 2 ? 0 : PI);
        }
        for (int i = 0; i < 4; i++)
            cafe({-52 + 5.f * i, floorY, -45}, ivory);
        fountain({12, floorY, -36}, 3.45);
        for (float x : {-53.f, -1.f, 30.f})
            planter({x, floorY, x < 0 ? -41.f : -34.f}, 7.9);
    }
    void street(const Lot &lot) {
        bool west = lot.id == 1495440271, east = lot.id == 1495440272;
        m.slab(lot, 1, 11.85, 0xb4aea6, Roof, Plaster, west ? 0xf5cf80 : ivory);
        auto &p = lot.points;
        for (unsigned i = 0; i < p.size(); i++) {
            auto a = p[i], b = p[(i + 1) % p.size()];
            if (length(a - b) < 4)
                continue;
            // Both long retail frontages face into the pedestrian street.
            bool inner = west ? (i >= 1 && i <= 3) : east ? (i >= 4 && i <= 7) : i >= 5 && i <= 9;
            std::swap(a, b);
            m.along(a, b, [&](float l) {
                m.box({0, 12, 0}, {l, .55, .39}, ivory, Plaster);
                m.box({0, 11.65, .32}, {l, .18, 1}, inner && west ? steel : terracotta);
                if (inner)
                    shops(l, 2, east, true);
                else if (east && i == 10) {
                    int n = int(l / 9);
                    for (int j = 0; j < n; j++)
                        m.at(tr({l * ((j + .5f) / n - .5f), floorY, .38}), [&] {
                            m.box({0, 4.74, -.27}, {l / n, 9.48, .12}, 0x51423f, Pane);
                            m.box({0, 4.8, -.14}, {l / n, .54, .23}, bronze);
                            arch(l / n, 10.55, 3.3, 0xe6a076, Brick);
                        });
                } else if (!west && !east && (i == 0 || i == 1)) {
                    for (float x = -l / 2 + 2; x < l / 2 - 1; x += 3.4f)
                        m.box({x, 9, .15}, {3, 3.5, .18}, 0x66584d, Pane);
                    m.box({0, 2.86, .15}, {l - .65f, 3.58, .15}, 0x274668, Glass);
                    m.sign(i ? "MediaMarkt" : "BOYNER", {0, 5.84, .22}, 12, 1.73, 0xed2a27);
                } else {
                    for (float x = -l / 2 + 2; x < l / 2; x += 5.4f)
                        m.box({x, 8.74, .13}, {.79, 2.08, .18}, steel, Glass);
                    m.box({0, 5.81, .14}, {l, .26, .38}, 0xe0b984);
                }
                for (float x = -l / 2 + 10; x < l / 2 - 5; x += 18) {
                    m.box({x, 12.3, -4}, {2.3, .97, 1.43}, 0xcdc9bf, Metal);
                    m.tube({x, 12.82, -4}, .56, .11, steel, Metal);
                }
            });
        }
    }
    void cafe(vec3 p, Color fabric) {
        m.at(tr(p), [&] {
            m.tube({0, 1.61, 0}, .054, 3.22, bronze);
            m.tube({0, 3.22, 0}, 2.19, .76, fabric, Flat, 8, .07);
            m.tube({0, .79, 0}, .85, .08, 0x8f5d3e);
            for (int i = 0; i < 4; i++)
                m.at(rot(i * PI / 2), [&] {
                    m.box({0, .45, 1.2}, {.56, .11, .54}, ivory);
                    m.box({0, .74, 1.46}, {.56, .64, .07}, 0x98694a);
                    for (float x : {-.21f, .21f})
                        m.box({x, .22, 1.2}, {.056, .44, .43}, steel);
                });
        });
    }
    void square() {
        // Eastern end of the promenade, with the open passage under the bell tower.
        m.at(pose({-4, 0, 149}, .23), [&] {
            m.at(tr({0, deck, 5.5}), [&] { arch(8.7, 6.15, 2.73, 0xe35029); });
            m.box({0, 15.96, 1.75}, {8.7, 7.29, 8.2}, 0xe35029, Plaster);
            m.box({0, 19.66, 1.75}, {10.5, .4, 10.1}, 0x77321f);
            m.at(pose({0, 20.79, 1.75}, PI / 4), [&] { m.tube({}, 7.35, 2, terracotta, Flat, 4, 0); });
            m.box({0, 16.04, 5.9}, {9, .24, .43}, 0x88351d);
            m.box({0, 17.84, 5.91}, {1.1, 2.24, .19}, steel, Glass);
            logo({0, 14.23, 5.99}, 1.89);
            m.box({0, deck - .28f, 2}, {8.7, .56, 8.5}, ivory, Tile);
            for (float x : {-3.46f, 3.46f})
                m.box({x, 6.7, 2}, {1.75, 11.3, 7.2}, 0xe35029, Plaster);
            escalator({0, floorY, 16});
        });
        m.at(pose({14, 0, 231}, .4), [&] {
            m.box({0, 15, 0}, {5, 28, 5}, 0x3e4146, Metal);
            for (int j = 0; j < 4; j++)
                m.at(rot(PI * .5f * j), [&] {
                    for (float side : {-1.f, 1.f})
                        m.box({side * 2.37f, 18.3, 2.66}, {.14, 21, .16}, 0xff3318, Glow);
                    m.box({0, 18.3, 2.54}, {4.74, 21, .16}, 0x3c3c43, Metal);
                    for (int i = 0; i < 5; i++)
                        m.sign(string(1, "FORUM"[i]), {0, 26.79f - 3.4f * i, 2.67}, 2.69, 3.19, 0xf1e5d9);
                });
        });
        m.at(pose({9.5, 0, 152.6}, .41), [&] {
            m.box({0, 6.1, 0}, {23, .45, 4.7}, terracotta);
            for (int i = -2; i <= 2; i++)
                m.box({i * 4.93f, 3.56, 1.96}, {.31, 5.18, .31}, ivory);
            m.box({0, 8.57, -1.83}, {23, 4.69, .48}, ivory, Plaster);
            m.sign("MANGO", {0, 8.55, -1.5}, 11.2, 2.21, 0x241a18);
            m.box({0, 11.13, -1.7}, {23, .5, 2.23}, terracotta);
        });
        for (int i = 0; i < 6; i++)
            cafe({3 + 4.4f * i, floorY, 157}, ivory);
        for (int i = 0; i < 3; i++)
            cafe({16.5f + 4.5f * i, floorY, 149}, 0xc5805c);
        for (int i = 0; i < 8; i++)
            m.person({-6.f + 3 * i, floorY, 168.f + rnd(-2, 2)}, i % 2 ? PI / 2 : -PI / 2);
        fountain({14, floorY, 177}, 5.6);
        for (int i = 0; i < 4; i++)
            m.at(pose({14, 0, 177}, i * PI / 2), [&] { m.box({0, 1.38, 8}, {4.8, .47, .85}, 0x976544); });
        // Planted edge between the square and the boulevard.
        m.box({39, 1.18, 116}, {3.8, .16, 208}, 0x738037, Grass);
        for (int i = 0; i < 85; i++) {
            float z = 14 + 2.4f * i;
            m.oval({39, 1.68, z}, {1.71, rnd(.64, 1.18), 1.74}, pick({0x496225, 0x70813a, 0x819240}), Leaf,
                   8, .19);
            if (i % 7 == 0)
                m.tree({39, 1.2, z}, rnd(5.4, 7.6), false);
        }
        for (int i = 0; i < 5; i++) {
            float x = 24 + i * 1.65f;
            m.tube({x, 5.45, 188}, .063, 8.62, steel, Metal);
            m.box({x, 7.97, 189.2}, {.038, 3.34, 2.4}, i % 2 ? 0xd22624 : ivory);
        }
        for (int i = 0; i < 5; i++)
            m.tree({26, floorY, 195.f + i * 8}, rnd(5, 7));
        for (int i = 0; i < 4; i++)
            m.at(pose({14, 0, 177}, .39f + i * PI / 2), [&] {
                for (int k = 0; k < 3; k++)
                    m.at(rot(.123f * k), [&] { m.box({0, 1.16, 7}, {.19, .04, 2.6}, 0x985c3c, Tile); });
            });
        for (int i = 0; i < 10; i++)
            planter({32, floorY, 29.f + i * 20}, rnd(6, 10));
        for (int i = 0; i < 7; i++) {
            float z = 19 + 18 * i, x = z < 65 ? -29.4f : -29.4f + .195f * (z - 65);
            planter({x, floorY, z}, rnd(5.35, 6.12));
            for (int j = 0; j < 4; j++) {
                float side = j % 2 ? 1 : -1;
                m.person({x + side * (2.45f + .64f * (j / 2)), floorY, z + (j < 2 ? -4 : 4) + rnd(-1, 1)},
                         (z > 65 ? .195f : 0) + (side > 0 ? PI : 0), rnd(.86, 1.42), rnd(.88, 1.07));
            }
            if (i == 3 || i == 5) {
                m.at(pose({x, 0, z + 7}, -.1), [&] {
                    m.box({0, deck - .28f, 0}, {14, .56, 3.4}, 0x924e32);
                    for (float s : {-1.f, 1.f})
                        rail(8, deck, 1.61f * s);
                });
            } else {
                sail({x - 6, 12, z - 7}, {x + 6, 12, z - 6}, {x - 5, 14, z + 8});
                sail({x + 6, 12, z - 5}, {x + 6, 13, z + 8}, {x - 4, 14, z + 8});
            }
        }
    }
    // Faceted cinema envelope. The colour bands follow the folds of the roof.
    void cinema() {
        constexpr Color blue = 0x16449c, deep = 0x152e72, green = 0x125450, silver = 0x9cafc6,
                        yellow = 0xffc029;
        auto panel = [&](vec3 a, vec3 b, vec3 c, Color col) { m.face(a, b, c, c, col, Metal); };
        vec3 a(-60, 7, -50), b(-26, 7, -47), c(-26, 22, -46), d(-61, 24, -51), e(-42, 9, -48),
            f(-35, 17, -47), g(-54, 19, -50);
        panel(a, d, g, yellow);
        panel(a, g, e, deep);
        panel(g, d, e, silver);
        panel(d, f, e, blue);
        panel(d, c, f, deep);
        panel(f, c, b, green);
        panel(e, f, b, silver);
        panel(a, e, b, blue);
        m.rod(g, e, .14, 0x4499ff, Glow);
        m.rod(e, c, .16, 0xf96834, Glow);
        m.box({-31.4, 12, -46.22}, {8.4, 5.38, .11}, ivory);
        logo({-31.4, 12.8, -46.08}, 2.46);
        for (int i = 0; i < 4; i++) {
            float t = (i + 1) / 4.f, z = -51 - 22 * i;
            vec3 l(-61 - 3 * t, 21, z - 19), r(-25, 25, z - 17);
            vec3 u = mix(d, l, .48f) + vec3(0, 4, 0), v = mix(c, r, .48f) + vec3(0, -2, 0);
            panel(d, c, u, 0xd9dce1);
            panel(u, c, v, 0xbcc2c9);
            panel(u, v, l, 0xe9e8e2);
            panel(v, r, l, 0xc2c4ce);
            for (auto edge : {std::pair{d, c}, std::pair{u, c}, std::pair{u, v}, std::pair{v, l}})
                m.rod(edge.first, edge.second, .089, 0x994b40, Metal, 6);
            for (int j = 0; j < 2; j++) {
                vec3 top = j ? c : d, end = j ? r : l, mid = j ? v : u;
                vec3 low(top.x, j && i >= 2 ? 16.5 : 7, top.z),
                    bottom(end.x, j && i >= 1 ? 16.5 : 7, end.z), k = mix(low, bottom, .4f);
                panel(low, top, k, j ? green : blue);
                panel(top, mid, k, i % 2 ? blue : deep);
                panel(mid, end, k, i == 1 ? yellow : silver);
                panel(k, end, bottom, i % 2 ? green : deep);
                m.rod(top, k, .1, i % 2 ? 0xff6020 : 0x2577ff, Glow);
            }
            c = r;
            d = l;
        }
        m.face(d, c, {c.x, 16, c.z}, {d.x, 16, d.z}, 0xb7bcc5);
    }
    void exterior(const Lot &lot) {
        auto &p = lot.points;
        m.slab(lot, floorY, floorY, 0xe3d8bf, Tile);
        for (float x : {-21.7f, -10.3f})
            m.box({x, 1.161, -119}, {.35, .018, 60}, 0x86553d, Tile);
        for (float z : {-107.f, -128.f, -139.f}) {
            m.tube({-16, 1.163, z}, 3.66, .015, 0xad8263, Tile, 40);
            m.tube({-16, 1.176, z}, 3.38, .015, 0xefddba, Tile, 40);
        }
        // The two long sides of the forecourt recess meet the glazed entrance at the back.
        for (unsigned i = 0; i < p.size(); i++) {
            if (i == 11 || i == 12)
                continue;
            auto a = p[i], b = p[(i + 1) % p.size()];
            m.along(a, b, [&](float l) {
                m.box({0, 8.78, -.21}, {l, 15.44, .42}, ivory, Plaster);
                if (i >= 7 && i <= 19) {
                    int n = max(1, int(roundf(l / 8)));
                    for (int j = 0; j < n; j++)
                        m.at(tr({l * ((j + .5f) / n - .5f), floorY, .34}), [&] {
                            m.box({0, 2.55, -.23}, {l / n, 5, .13}, 0x534139, Pane);
                            arch(l / n, 5.82, 1.55, i >= 13 ? 0xd5906e : ivory, i >= 13 ? Brick : Plaster);
                            if (i >= 13) {
                                m.box({0, 9.16, .08}, {1.19, 1.84, .26}, steel, Glass);
                                m.box({0, 12.66, .13}, {l / n - .83f, 3.45, .32}, bronze, Pane);
                            }
                        });
                    if (i == 16)
                        m.sign("MediaMarkt", {0, 8.03, .41}, 13, 1.77, 0xe72a1a);
                    if (i == 18)
                        logo({0, 9, .4}, 2.94);
                } else {
                    m.box({0, 6.45, 0}, {l, .43, .61}, 0xc89d6e);
                    for (float x = -l / 2 + 4; x < l / 2; x += 9) {
                        m.box({x, 9.4, .06}, {4.63, 2.36, .12}, steel, Glass);
                        m.box({x, 3, .06}, {5.23, 3.83, .14}, 0x797574, Metal);
                    }
                }
                m.box({0, 16.61, 0}, {l, .58, .51}, ivory);
            });
        }
        // Roof deck strips leave the two vaulted roof lights open to the galleries.
        auto roof = [&](vec2 a, vec2 b, vec2 c, vec2 d) {
            m.face(xyz(a, 16.5), xyz(b, 16.5), xyz(c, 16.5), xyz(d, 16.5), 0xd1cdc6, Roof);
        };
        vec2 rear(-25, -151), corner(-25, -88);
        vec2 edge = mix(p[0], p[21], (-151 - p[0].y) / (p[21].y - p[0].y));
        roof(p[6], p[5], p[2], rear);
        roof(p[5], p[4], p[3], p[2]);
        roof(p[2], p[1], edge, rear);
        roof(p[1], p[0], edge, edge);
        roof(p[6], rear, corner, p[10]);
        roof(p[6], p[10], p[8], p[7]);

        roof({-7, -151}, {31, -151}, {31, -88}, {-7, -88});
        roof({49, -151}, edge, p[21], {49, -109});
        roof({31, -117}, {49, -117}, {49, -88}, {31, -88});
        roof({49, -109}, p[21], p[20], p[19]);
        roof({49, -109}, p[19], {49, -88}, {49, -88});
        roof({49, -88}, p[19], p[18], p[17]);
        roof({-15, -88}, {49, -88}, p[17], p[14]);
        roof({-15, -88}, p[14], p[13], p[13]);
        roof(p[14], p[17], p[16], p[15]);
        for (float z = -140; z < -91; z += 10) {
            m.box({3, 17.68, z}, {6, 2.3, 6}, 0x438c90, Metal);
            m.tube({3, 19.86, z}, 4.18, 2.3, 0x579998, Metal, 4, 1.8);
            m.box({3, 21.33, z}, {2.65, .76, 2.65}, steel, Metal);
        }
        // Restaurant terrace and broad timber canopy.
        for (int j = 0; j < 12; j++) {
            float x = 11 + j * 3.8f;
            float y = 19.6f - 0.004f * sq(x - 33);
            m.box({x, y, -94}, {3.85, .48, 46}, 0xede3ca);
            m.box({x, y - .58f, -92}, {.32, .82, 54}, 0x98542c);
            for (int k = 0; k < 4; k++)
                if ((j + k) % 3 == 1)
                    m.box({x, y + .27f, -109.f + 10 * k}, {3.41, .14, 5.4}, sky, Glass);
        }
        for (int j = 0; j < 6; j++) {
            float x = 22 + j * 5.f;
            m.tube({x, 17.83, -60}, .06, 2.67, bronze);
            m.tube({x, 19.36, -60}, 2.38, .8, ivory, Flat, 8, .15);
            m.tube({x, 17.36, -60}, .87, .12, 0x7d5035);
            m.tube({x, 17, -60}, .09, .83, steel);
            m.rod({x, 16.5, -70}, {x, 18.6, -70}, .14, bronze);
            m.rod({x, 18.6, -70}, {x + 1.8f, 19, -70}, .13, bronze);
        }
        m.at(pose({10, 0, -47}, -.16), [&] {
            m.box({0, 11, 0}, {10, 20, 9}, ivory, Plaster);
            m.box({0, 21.2, 0}, {10.5, .48, 9.48}, bronze);
            m.box({0, 25, 0}, {6, 7.6, 6}, 0x326677, Glass);
            for (int i = 0; i < 4; i++)
                m.at(rot(PI * i / 2), [&] {
                    for (float x = -3; x <= 3; x += 1.2f)
                        m.box({x, 25, 3}, {.37, 7.81, .7}, 0x995234, Metal);
                    for (int j = 0; j < 3; j++) {
                        float y = 6.11f + j * 5.44f;
                        m.box({0, y, 4.56}, {6.42, 5.25, .39}, bronze);
                        m.box({0, y, 4.82}, {5.94, 4.84, .25}, 0xbdcb89, Glow);
                    }
                });
            logo({0, 17.3, 5.01}, 2);
            m.box({0, 28.99, 0}, {6.65, .37, 6.65}, bronze);
            for (int j = -2; j <= 2; j++)
                m.tube({j * 3.64f, 4.13, 6.5}, 2.53, 1.05, j % 2 ? ivory : 0x298ecf, Flat, 4, .01);
        });
        cinema();
    }
    void vault(float x, float z, float end) {
        auto arc = [&](int i, float depth) {
            float t = i * PI / 18;
            return vec3(x + 9 * cosf(t), 16.5f + 5.2f * sinf(t), depth);
        };
        int n = int(roundf((end - z) / 4));
        for (int i = 0; i < 18; i++) {
            auto a = arc(i, z), b = arc(i + 1, z), c = arc(i + 1, end), d = arc(i, end);
            m.face(a, b, c, d, 0xb6dce2, Skylight);
            m.rod(a, d, .067, steel, Metal, 6);
            for (float t : {z, end}) {
                vec3 u = arc(i, t), v = arc(i + 1, t);
                m.face(u, v, {v.x, 16.5, t}, {u.x, 16.5, t}, sky, Skylight);
            }
            for (int k = 0; k <= n; k++) {
                float t = mix(z, end, float(k) / n);
                m.rod(arc(i, t), arc(i + 1, t), k % 3 ? .095f : .21f, steel, Metal, 7);
            }
        }
    }
    void hall() {
        vault(-16, -151, -88);
        vault(40, -151, -117);
        m.box({-16, 13.66, -88}, {18, 5.58, .32}, sky, Skylight);
        for (float x = -25; x <= -7; x += 3) {
            m.box({x, 13.66, -87.74}, {.18, 5.59, .19}, steel, Metal);
            if (abs(x + 16) > 3)
                m.box({x, 5.95, -87.74}, {.2, 10.1, .23}, steel);
        }
        for (float x : {-26.5f, -5.5f})
            m.box({x, 8.78, -88}, {3, 15.44, .39}, ivory, Plaster);
        for (float x : {-22.f, -10.f})
            m.box({x, 5.98, -88}, {6, 9.83, .14}, 0x638f99, Glass);
        m.box({-16, deck - .21f, -90}, {20, .42, 9}, ivory, Tile);
        m.box({-16, 10.7, -87.6}, {18, .6, .9}, steel);
        m.sign("Forum Mersin", {-16, 12.39, -87.52}, 10, 1.52);
        auto gallery = [&](vec2 a, vec2 b) {
            m.along(a, b, [&](float l) {
                shops(l, 3, false, false, a.y == -94 && b.y == -94);
                for (float y : {deck, deck + storey}) {
                    m.box({0, y - .24f, 2.64}, {l, .48, 5.32}, ivory, Tile);
                    m.box({0, y - .36f, 5.33}, {l, .21, .09}, 0xab7048, Metal);
                    rail(l, y, 5.2);
                    for (float x = -l / 2 + 2; x < l / 2; x += 3.3f)
                        m.tube({x, y - .53f, 3.25}, .18, .075, 0xffdda3, Light, 10);
                }
                for (float x = -l / 2 + 4; x < l / 2; x += 8) {
                    m.tube({x, 8.75, 4.81}, .37, 15.3, ivory, Plaster);
                    m.tube({x, 15.72, 4.81}, .39, 1.45, ivory, Plaster, 12, .93);
                }
            });
        };
        // Upper food court opens onto the cross-gallery.
        m.box({11.5, deck + storey - .28f, -105.7}, {34, .56, 13.1}, ivory, Tile);
        for (int j = 0; j < 6; j++) {
            float x = -1.5f + j * 5.3f;
            m.at(tr({x, deck + storey, -104.5}), [&] {
                for (float z : {0.f, -4.f}) {
                    m.tube({0, .4, z}, .095, .8, steel);
                    m.tube({0, .81, z}, .81, .09, ivory);
                    for (float side : {-1.f, 1.f}) {
                        m.tube({side * 1.09f, .22, z}, .088, .44, steel);
                        m.box({side * 1.09f, .47, z}, {.53, .12, .54}, 0xd36531);
                        m.box({side * 1.33f, .72, z}, {.085, .5, .54}, 0xd36531);
                    }
                }
                m.box({0, 4.71, -2}, {.096, .1, 11}, ivory, Light);
            });
        }
        gallery({-28, -88}, {-28, -151});
        gallery({-28, -151}, {52, -151});
        gallery({52, -151}, {52, -94});
        gallery({52, -94}, {-4, -94});
        gallery({-4, -94}, {-4, -88});
        gallery({-4, -151}, {-4, -122});
        gallery({-4, -122}, {28, -122});
        gallery({28, -122}, {28, -151});
        // Cross-gallery over the central void, panoramic lift and pairs of escalators.
        for (float y : {deck, deck + storey}) {
            for (float z : {-133.f, -115.f}) {
                m.at(tr({-16, 0, z}), [&] {
                    m.box({0, y - .29f, 0}, {14, .58, 3.64}, 0xc4b9a8, Tile);
                    m.box({0, y - .42f, 1.85}, {14, .18, .12}, 0x89614b, Metal);
                    for (float s : {-1.f, 1.f}) {
                        if ((z == -115 && y == deck && s > 0) || (z == -133 && y > deck && s > 0)) {
                            m.at(tr({-3, 0, 0}), [&] { rail(7.7, y, s * 1.79f); });
                        } else
                            rail(13.7, y, s * 1.79f);
                    }
                });
            }
            m.box({2, y - .29f, -115}, {22, .58, 3.64}, 0xc4b9a8, Tile);
            m.at(tr({.5, 0, -115}), [&] {
                for (float side : {-1.f, 1.f})
                    rail(19, y, side * 1.79f);
            });
            m.box({40, y - .26f, -109}, {14, .52, 5}, ivory, Tile);
            m.box({40, y - .26f, -132}, {14, .52, 4}, ivory, Tile);
            m.box({34, y - .26f, -115}, {2.5, .52, 13}, ivory, Tile);

            if (y == deck)
                m.box({12, y - .26f, -108}, {4, .52, 18}, ivory, Tile);
            else
                m.box({12, y - .26f, -114.8}, {4, .52, 5.2}, ivory, Tile);
        }
        lift({-12.55, floorY, -118.43}, 14.8);
        escalator({-14.8, floorY, -103.7});
        escalator({-14, deck, -122});
        escalator({39, floorY, -97.4});
        escalator({39, deck, -133});
        for (float x : {-16.f, 40.f})
            for (float z : {-141.f, -124.f, -104.f}) {
                for (int j = 0; j < 32; j++) {
                    auto point = [&](int k) {
                        return vec3(x + 2.22f * cosf(k * TAU / 32), 14.42, z + 2.22f * sinf(k * TAU / 32));
                    };
                    m.rod(point(j), point(j + 1), .086, ivory, Light, 6);
                    if (j % 8 == 0)
                        m.rod(point(j), point(j) + vec3(0, (x < 0 || z < -117) ? 7.15f : 2.12f, 0), .019,
                              steel);
                }
            }
        for (float z : {-98.f, -109.f, -128.f, -139.f})
            for (float y : {deck, deck + storey}) {
                m.tube({-23.57, y + .31f, z}, .55, .62, 0x9b663d, Flat, 10, .72);
                for (int k = 0; k < 7; k++)
                    m.oval({-23.57f + .45f * cosf(k), y + 1.09f, z + .45f * sinf(k)}, {.52, .65, .5},
                           pick({0x568039, 0x8f9b38, 0x466135}), Leaf, 7, .24);
            }
        for (int i = 0; i < 3; i++) {
            float z = -96.f - i * 7;
            m.person({-19.4f, floorY, z}, 0);
            m.person({-11.3f, floorY, z}, PI);
        }
        for (int j = 0; j < 16; j++) {
            float x = j % 2 ? -25.31f : -7.83f;
            float y = j % 3 == 0 ? deck : floorY;
            if (x > -10 && j < 10)
                continue;
            m.person({x, y, -97.f - 6 * (j / 2)}, j % 2 ? 0 : PI, rnd(.94, 1.3));
        }
    }
};
} // namespace

void World::forum() {
    Forum mall{*this};
    at(rot(PI / 4), [&] {
        box({-8, 1.075, 117}, {110, .15, 236}, 0xe9dec9, Tile);
        along({-64, -42}, {40, -31.5},
              [&](float l) { box({0, 1.057, -29}, {l, .15, 62}, 0xe9dec9, Tile); });
        for (auto lot : data.forum) {
            for (auto &p : lot.points)
                p = xz(vec3(rot(-PI / 4) * vec4(xyz(p), 1)));
            if (lot.id == 217477732) {
                // Square off the recessed entrance to meet the end of the barrel vault.
                require(lot.points.size() == 22, "Unexpected Forum footprint");
                lot.points[11] = {-25, -88};
                lot.points[12] = {-15, -88};
                mall.exterior(lot);
                mall.hall();
            } else
                mall.street(lot);
        }
        // Landscaped roundabout across from the tower.
        tube({68, 1.15, -6}, 16.5, .25, ivory, Tile, 48);
        tube({68, 1.29, -6}, 16, .12, 0x8b9c49, Grass, 48);
        mall.fountain({68, 1.35, -6}, 6.1);
        for (int i = 0; i < 7; i++)
            palm({68 + 12 * cosf(i * TAU / 7), 1.36, -6 + 12 * sinf(i * TAU / 7)}, 7.8);
        mall.crossing();
        mall.square();
    });
}
