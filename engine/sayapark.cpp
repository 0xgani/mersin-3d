#include "world.hpp"

namespace {
constexpr Color cream = 0xf2ebdc, trim = 0x34353a, steel = 0x92969a, amber = 0xffd89b, red = 0xff2225;
constexpr float grade = 1.16f, level = 5.03f;
struct Sayapark {
    Mesh &m;

    // The flower and wordmark sit on the inclined end of the corner screen.
    void flower(vec3 p, float radius) {
        constexpr Color colors[] = {0xe1408f, 0x6bb74b, 0xff8f46, 0xdd4687, 0x53abc7, 0x3270c2};
        m.at(tr(p) * size3(vec3(radius)), [&] {
            for (int i = 0; i < 6; ++i)
                m.at(rot(i * PI / 3 + .22f, {0, 0, 1}), [&] {
                    m.oval({0, .59, 0}, {.32, .49, .06}, cream, Glow, 12);
                    m.oval({0, .59, .05}, {.27, .44, .05}, colors[i], Glow, 12);
                    m.oval({-.13, .62, .082}, {.12, .35, .025}, colors[(i + 2) % 6], Glow, 10);
                });
            m.oval({0, 0, .12}, {.32, .32, .05}, cream, Glow, 12);
        });
    }
    void tower() {
        m.at(pose({49, grade, 45}, .04f), [&] {
            // Oval section, cut by an inclined plane from 24 to 33 metres.
            constexpr float slope = .45f;
            auto rim = [](int i) {
                float a = i * TAU / 96;
                return vec3(5.45f * cosf(a), 0, 10.f * sinf(a));
            };
            vec3 center(0, 28.5, 0);
            for (int i = 0; i < 96; i++) {
                vec3 a = rim(i), b = rim(i + 1);
                auto peak = [&](vec3 p) { return p + center - vec3(0, slope * p.z, 0); };
                vec3 u = peak(a), v = peak(b);
                m.face(a, u, v, b, tint(0x898f96, rnd(.93, 1.05)), LedMesh, {length(u - a), 1});
                m.face(center, v, u, center, 0xaeb0ae, Metal, {1, 1});
                m.rod(a, u, .023, 0x535961, Metal, 5);
                m.rod(u, v, .045, steel, Metal, 5);
            }
            m.at(tr(center) * rot(-atanf(1 / slope), {1, 0, 0}), [&] {
                for (float y : {3.f, -.9f, -2.6f, -4.3f})
                    m.box({0, y, .09}, {8.6, .1, .14}, trim, Metal);
                m.sign("SAYAPARK", {0, 3.1, .24}, 9.6, 2.25);
                flower({0, -2.45, .26}, 3.17);
            });
        });
    }

    void window(float w, float y, const string &name, Color fascia = trim, Color text = cream,
                Material glazing = Pane) {
        m.box({0, y + 1.87f, 0}, {w, 3.74, .14}, 0x32404b, glazing);
        int n = int(ceilf(w / 2.2f));
        for (int j = 0; j <= n; j++)
            m.box({w * (float(j) / n - .5f), y + 1.88f, .1}, {.062, 3.76, .1}, trim, Metal);
        m.box({0, y + 4.31f, .07}, {w, 1.23, .31}, fascia);
        m.box({0, y + 3.71f, .24}, {w - .32f, .043, .07}, amber, Light);
        m.sign(name, {0, y + 4.23f, .25}, min(w - .38f, .59f * name.size() + .53f), 1.02, text);
        for (int s : {-1, 1})
            m.box({s * (w / 2 - .14f), y + 2.5f, .12}, {.28, 5, .45}, 0x615c55, Tile);
    }

    void directory(float x, float z, float h) {
        m.at(tr({x, 0, z}), [&] {
            m.box({0, h / 2 + .5f, 0}, {7.2, h - 1, 2.6}, 0x55565b, Metal);
            m.box({0, h / 2 + .5f, 1.32}, {5.7, h - 1.1f, .14}, 0x212428);
            flower({0, h - .83f, 1.48}, .59);
            m.sign("SAYAPARK", {0, h - 2, 1.46}, 5.85, 1.15);
            int i = 0;
            for (auto label : {"5M MİGROS", "KOTON", "DeFacto", "FLO", "Mavi", "LC WAIKIKI", "PENTİ"}) {
                m.sign(label, {0, h - 3.76f - i * 1.52f, 1.46}, i == 3 ? 3.3 : 5.1, 1.24,
                       i == 0 || i == 3 ? 0xff862f
                       : i == 4         ? 0x61a1ff
                                        : cream);
                i++;
            }
        });
    }
    void table(vec3 p, Color chair) {
        m.at(tr(p), [&] {
            m.tube({0, .38, 0}, .061, .76, trim, Metal, 6);
            m.box({0, .77, 0}, {1.03, .07, .9}, 0xc49668);
            for (int s : {-1, 1}) {
                m.box({0, .46, s * .85f}, {.49, .07, .5}, chair);
                m.box({0, .7, s * 1.08f}, {.49, .51, .066}, chair);
                for (int k : {-1, 1})
                    m.box({k * .18f, .23, s * .85f}, {.04, .46, .36}, trim, Metal);
            }
        });
    }
    void awning(float w, float d) {
        for (float x = -w / 2; x <= w / 2; x += 2.5f)
            m.box({x, 5.412, d * .5f}, {.105, .19, d}, trim, Metal);
        m.box({0, 5.22, d * .5f}, {w, .15, d}, trim, Metal);
        int n = int(w / 3);
        for (int i = 0; i < n; i++) {
            float x = w * ((i + .5f) / n - .5f);
            m.box({x, 5.31, d * .5f}, {w / n - .14f, .06, d - .25f}, 0xb5a993, Cloth);
            m.box({x, 5.11, d - .22f}, {w / n - .27f, .06, .09}, amber, Glow);
            if (i % 2 == 0)
                m.box({x - w / n * .5f, 3.13, d - .14f}, {.1, 4.1, .1}, trim, Metal);
        }
    }
    void boulevard() {
        // Longer, low former Kipa frontage and its entrance on the boulevard.
        for (int i = 0; i < 6; i++) {
            float x = -102 + 12 * i;
            m.at(tr({x, 0, 45}), [&] {
                constexpr const char *cafes[] = {"Gloria Jean’s", "STARBUCKS",     "ROBERTS COFFEE",
                                                 "CARIBOU",       "Tavuk Dünyası", "SOULMATE"};
                window(12, grade, cafes[i], trim, cream, Glass);
                awning(12, 6);
                for (int j = -1; j <= 1; j++)
                    table({j * 3.1f, grade, 3}, trim);
                constexpr Color panels[] = {0xe1dfd8, 0xc8c4b8, 0x52838b, 0x48757b, 0x753d3c, 0x945448};
                m.box({0, 9.22, 0}, {12, 6.3, .7}, panels[i], Metal);
                for (int j = 0; j < 6; ++j)
                    m.box({-6.f + 2 * j, 9.22, .41}, {.18, 6.38, .4}, cream, Metal);
            });
        }
        m.box({-23, 9.24, 45}, {14, 6.35, 1}, 0x776760, Metal);
        m.box({-23, 5.53, 47}, {13, .33, 5}, trim, Metal);
        m.sign("SAYAPARK", {-23, 7.57, 45.6}, 11, 1.85);
        for (int s : {-1, 1}) {
            m.box({-23 + s * 5.f, 3.32, 45}, {4, 4.4, .43}, 0x25303d, Glass);
            m.box({-23 + s * 5.f, 3.32, 48.75}, {.38, 4.4, .38}, steel, Metal);
        }
        m.at(tr({12, 0, 40}), [&] {
            m.box({0, 11.63, 0}, {48, 11.42, .68}, 0x192633, Glass);
            for (int j = 0; j < 6; j++)
                m.box({0, 6.25f + j * 2.14f, .41}, {48, .1, .21}, steel, Metal);
            for (int j = -11; j < 12; j++)
                m.box({j * 2.f, 11.67, .35}, {.054, 11.26, .08}, trim, Metal);
            m.box({0, 17.6, 0}, {48, .5, 1.24}, steel, Metal);
            m.sign("MediaMarkt", {0, 19.5, .6}, 23, 3.76, red);
            for (int i = -1; i <= 1; i++)
                m.at(tr({i * 13.f, 0, .1}), [&] {
                    window(13, grade,
                           i == 0  ? "ROBERTS COFFEE"
                           : i < 0 ? "Gloria Jean’s"
                                   : "STARBUCKS",
                           trim, cream, Glass);
                    awning(13, 10);
                    for (int k = -2; k <= 2; k++)
                        for (float z : {3.f, 7.f})
                            table({k * 2.23f, grade, z}, trim);
                });
        });
        directory(-12, 42, 18.7);
        directory(36, 41, 17.8);
    }
    void squareWall() {
        // In this frame +x runs from the tower toward the rear street.
        m.at(pose({52, 0, 0}, PI / 2), [&] {
            m.box({-28, 12.05, -.26}, {24, 11.85, .74}, steel, Metal);
            m.box({-28, 12.47, .19}, {24, 4.72, .2}, 0x1d2732, Glass);
            for (int i = 0; i <= 12; i++)
                m.box({-40 + 2.f * i, 12.47, .31}, {.06, 4.72, .08}, trim);
            for (float y : {6.23f, 10.12f, 14.86f, 17.95f})
                m.box({-28, y, .14}, {24, .095, .2}, amber, Glow);
            m.sign("MediaMarkt", {-28, 19.54, .18}, 18.4, 3.34, red);
            m.sign("Tavuk Dünyası", {-25.3, 13.89, .39}, 12, 1.64, 0xff7433);
            for (float x : {-36.f, -22.f})
                m.tube({x, 3.67, -.65}, .39, 5.1, steel, Metal);
            for (int i = 0; i < 7; i++)
                for (int j = 0; j < 5; j++)
                    m.box({-37.3f + i * 3.06f, 6.09, -1 - j * 1.5f}, {2.68, .055, .26}, amber, Light);
            // Square-facing terrace with staggered champagne and graphite tiles.
            for (int i = 0; i < 27; i++)
                for (int j = 0; j < 7; j++) {
                    if (i >= 4 && i < 23 && j < 3)
                        continue;
                    m.box({-14.9f + i * 2.2f, 12.95f + j * 1.4f, -.23}, {2.18, 1.38, .54},
                          pick({0xd4c8b6, 0x75797c, 0x555b61, 0xaea99f, 0x87827b}), Metal);
                }
            m.box({13.7, 8.96, .43}, {59.4, 6.59, 1.58}, 0x676b71, Metal);
            for (int i = 0; i < 16; ++i)
                m.box({13.7, 5.92f + i * .404f, 1.26f}, {59.4, .113, .15}, i % 4 ? 0xf5eee1 : 0xb9c4ca,
                      Glow);
            for (int i = 0; i < 4; i++)
                m.at(tr({-8.575f + i * 14.85f, 0, 0}), [&] {
                    const char *shops[] = {"GANT", "SNEAKS UP", "Lufian", "İPEKYOL"};
                    window(14.85, grade, shops[i], 0x968e83);
                    awning(14.85, 2.73);
                });
            m.box({13.7, 11.58, -4}, {59.4, .73, 8}, cream, Tile);
            m.box({13.7, 14.91, -7.66}, {59.4, 6.21, .23}, 0x283037, Glass);
            for (int j = 0; j < 8; j++) {
                float x = -4.55f + 5.12f * j;
                m.tube({x, 13.36, -2.48}, .048, 2.87, trim, Metal);
                m.tube({x, 14.87, -2.48}, 2.6, 1.03, 0xffebc7, Cloth, 8, .13);
                table({x, 11.96, -2.48}, trim);
            }
            m.box({48, 10.2, -.44}, {10, 18.7, 1.12}, 0x9e9f9d, Metal);
            directory(48, 1.15, 17.9);
            m.sign("MediaMarkt", {48, 18.82, .22}, 9.42, 1.49, red);
        });
    }
    void shell() {
        // Rear step in way 394345197, with lower loading bays and rooftop equipment.
        auto mass = [&](float a, float b, float c, float d, float top, Color color) {
            m.box({(a + b) / 2, (top + 1) / 2, (c + d) / 2}, {b - a, top - 1, d - c}, color, Tile);
            m.box({(a + b) / 2, top + .09f, (c + d) / 2}, {b - a, .18, d - c}, 0xc7bfb1, Roof);
        };
        mass(-108, -12, -78, -20, 12, 0xc4bcb2);
        mass(-108, -60, -20, 44.8, 12, 0xbcb7af);
        mass(-60, -30, 20, 44.8, 12, 0xbcb7af);
        mass(-16, -12, 20, 44.8, 12, 0xbcb7af);
        mass(-12, 44, -53, -20, 18, 0x939395);
        mass(44, 51.9, -53, -43.4, 18, 0x939395);
        mass(44, 51.9, -43.4, -20, 11.24, 0x878a8c);
        m.box({48, 18.25, 15.85}, {8, 2.4, .3}, steel, Metal);
        m.box({48, 18.25, -43.25}, {8, 2.4, .3}, steel, Metal);
        m.box({48, 19.2, -13.7}, {8, .46, 59.4}, 0xb9b2a8, Roof);
        m.box({44.1, 18.62, -13.7}, {.27, 1.48, 59.4}, steel, Metal);
        mass(38, 44, -20, 25, 18, 0x797c81);
        mass(44, 51.9, -20, 16, 11.24, 0x878a8c);
        mass(-12, 44, 35, 39.83, 17.45, 0x6d7176);
        m.box({-23, 9.12, 32.5}, {14, 5.91, 25}, 0xb9b4af, Tile);
        m.box({16, 11.84, 27.5}, {56, 11.35, 15}, 0x999593, Tile);
        m.box({48, 11.94, 28}, {8, 11.61, 24}, 0x71757b, Metal);
        m.box({-17, 3.38, 40}, {2, 4.9, 10}, 0x4d4743, Tile);
        m.box({-11, 18.15, 0}, {98, .52, 40}, 0x555357, Roof);
        // Vent stacks and clerestory strips seen from the boulevard.
        for (int j = 0; j < 5; j++) {
            float x = -50 + 18 * j;
            m.box({x, 18.54, 0}, {2.4, .28, 16.5}, steel, Metal);
            m.box({x, 18.71, 0}, {2.18, .1, 16.23}, 0xabc5dc, Skylight);
            for (int k = -4; k <= 4; k++)
                m.box({x, 18.79, 2.f * k}, {2.3, .1, .08}, trim, Metal);
            for (int side : {-1, 1}) {
                m.tube({x + 6, 19.24, side * 14.f}, .44, 1.73, steel, Metal);
                m.rod({x + 6, 19.97, side * 14.f}, {x + 6, 20.39, side * 14.f - .52f}, .45, steel, Metal);
                m.rod({x + 6, 20.39, side * 14.f - .52f}, {x + 6, 20.39, side * 14.f - 1.22f}, .45, trim,
                      Metal);
            }
        }
        m.box({41, 3.47, 24.85}, {6, 4.99, .28}, 0x433c37, Tile);
        m.box({44, 3.47, 20.46}, {.28, 5, 9}, 0x323942, Glass);
        m.box({44, 3.47, 37.5}, {.28, 5, 5}, 0x323942, Glass);
        m.box({40, 3.47, 39.96}, {8, 5, .34}, 0x323942, Glass);
        m.box({44, 5.59, 30}, {.35, 1, 10}, trim, Metal);
        for (float z : {26.f, 27.f, 33.f, 34.f})
            m.box({44.16, 3.17, z}, {.14, 4.1, .07}, steel, Metal);
        m.at(pose({44.2, 5.58, 30}, PI / 2), [&] {
            m.sign("SAYAPARK", {0, 0, 0}, 5.6, 1.1);
            flower({3.02, 0, 0}, .43);
        });
        for (float s : {-1, 1}) {
            m.box({-11, 15.02, s * 20.f}, {98, 6.27, .25}, 0x99958c, Tile);
            m.box({-11 + s * 49, 15.02, 0}, {.25, 6.27, 40}, 0x99958c, Tile);
        }
        // Parapets, service doors, vents and downpipes on the plain elevations.
        auto service = [&](float w, float h, int count) {
            m.box({0, h + .38f, 0}, {w, .6, .28}, 0x999795, Metal);
            m.box({0, 1.83, .08}, {w, 1.58, .29}, 0x57575b);
            for (float x = -w / 2 + 2; x < w / 2; x += 9) {
                m.box({x, h / 2 + .5f, .2}, {.21, h - 1, .23}, steel, Metal);
                m.box({x + .45f, 6, .28}, {.58, .14, .5}, amber, Glow);
                m.box({x + 2.1f, h - 2, .13}, {2.8, 1.17, .15}, trim);
                for (int k = -2; k <= 2; k++)
                    m.box({x + 2.1f, h - 2 + .2f * k, .25}, {2.8, .055, .15}, steel, Metal);
            }
            for (int j = 0; j < count; j++) {
                float x = 8.f * (j - (count - 1) * .5f);
                m.box({x, 3.44, .36}, {5.75, 4.64, .26}, trim);
                for (int k = 0; k < 13; k++)
                    m.box({x, 1.31f + k * .323f, .53}, {5.23, .306, .09}, steel, Metal);
                m.box({x, 5.98, 1.38}, {6, .19, 3.25}, 0x57595e, Metal);
                for (int s : {-1, 1})
                    m.tube({x + s * 2.83f, 1.72, 1.32}, .098, 1.22, 0xfac13a, Metal);
            }
        };
        m.at(pose({-60, 0, -78}, PI), [&] { service(96, 12, 5); });
        m.at(pose({20, 0, -53}, PI), [&] { service(64, 18, 2); });
        m.at(pose({-108, 0, -16.6}, -PI / 2), [&] { service(122.8, 12, 3); });
        for (int i = 0; i < 34; i++) {
            float x = i < 20 ? rnd(-102, -20) : rnd(-8, 43), z = i < 20 ? rnd(-72, -26) : rnd(-49, -27);
            float y = i < 20 ? 12.2f : 18.2f;
            m.box({x, y + .68f, z}, {2.15, 1.38, 1.7}, 0xd0cec6, Metal);
            m.tube({x, y + 1.4f, z}, .63, .14, trim, Metal, 10);
            for (int k = -2; k <= 2; k++)
                m.box({x + k * .2f, y + 1.49f, z}, {.05, .04, 1}, steel);
        }
        for (float x = -98; x < -61; x += 11) {
            m.tube({x, 13.1, 16}, .55, 2, steel, Metal);
            m.rod({x, 13.9, 16}, {x, 14.49, 15.36}, .56, steel, Metal);
            m.rod({x, 14.49, 15.36}, {x, 14.49, 14.47}, .56, trim, Metal);
        }
    }
    void rail(vec2 a, vec2 b, float y) {
        m.along(a, b, [&](float w) {
            m.box({0, y + 1.09f, 0}, {w, .088, .11}, 0x644534);
            m.box({0, y + .15f, 0}, {w, .069, .07}, steel, Metal);
            int n = int(ceilf(w / 1.42f));
            for (int j = 0; j <= n; j++)
                m.box({(float(j) / n - .5f) * w, y + .54f, 0}, {.059, 1.08, .063}, steel, Metal);
        });
    }
    void escalator(float x, float y, int s) {
        m.at(pose({x, y, 0}, s < 0 ? PI : 0), [&] {
            float angle = atanf(level / 16);
            m.at(rot(-angle, {1, 0, 0}), [&] {
                for (float side : {-1.f, 1.f}) {
                    m.box({side * .85f, 2.55, 0}, {.21, 1.54, 16.77}, steel, Metal);
                    m.box({side * .85f, 3.36, 0}, {.22, .15, 16.77}, trim);
                    m.box({side * .74f, 2.98, 0}, {.04, .045, 16.77}, amber, Light);
                }
                m.box({0, 1.97, 0}, {1.66, .63, 16.8}, trim);
            });
            for (int i = 0; i < 36; i++) {
                float z = (i + .5f) * 16 / 36 - 8, h = (i + 1) * level / 36;
                m.box({0, h - .16f, z}, {1.51, .32, .45}, 0x494849, Metal);
                m.box({0, h, z - .2f}, {1.51, .021, .043}, 0xf3be4b);
            }
        });
    }
    void counter(float w, float y, int i) {
        constexpr const char *food[] = {"Popeyes", "BURGER KING",   "Arby’s", "PİDEM",    "Tavuk Dünyası",
                                        "DÜRÜMLE", "Özgür Tantuni", "SUBWAY", "Gündoğdu", "Pidemiz"};
        Color color = i % 3 == 0 ? 0xed641c : i % 3 == 1 ? 0xaf2015 : 0x482e23;
        m.at(tr({0, y, 0}), [&] {
            m.box({0, 2.58, 0}, {w, 5.22, .42}, 0x4b372f);
            m.box({0, 4.05, .24}, {w - .22f, 1.36, .38}, color);
            m.sign(food[i % 10], {0, 4.08, .47}, min(w - .65f, 6.7f), 1.32);
            m.box({0, .59, 1}, {w - .46f, 1.18, 1.21}, 0xb68157, Tile);
            m.box({0, 1.21, 1}, {w - .29f, .13, 1.36}, cream);
            for (int k = -2; k <= 2; k++) {
                float x = k * w * .187f;
                m.box({x, 2.73, .28}, {w * .175f, 1, .1}, k % 2 ? color : 0xe2a040, Glow);
                m.oval({x, 2.75, .35}, {.45, .34, .04}, k % 2 ? 0xf9ad47 : 0xc05222, Glow, 8);
                m.box({x, 2.44, .41}, {1.39, .054, .035}, cream, Light);
                m.box({x, 2.82, .4}, {.91, .11, .031}, k % 2 ? 0x853522 : 0x659842);
                m.box({x, 2.93, .42}, {.8, .11, .046}, 0xffbc68);
                m.box({x, 1.46, .8}, {.35, .4, .12}, trim);
            }
        });
    }
    void foliage(vec3 p, Color c) {
        for (int k = 0; k < 16; k++) {
            float a = 2.4f * k;
            vec3 center = p + vec3(.43f * cosf(a), rnd(-.3, .34), .43f * sinf(a));
            vec3 r(.43f * sinf(a), 0, -.43f * cosf(a)), up(.16f * cosf(a), .46f, .16f * sinf(a));
            m.face(center - r - up, center + r - up, center + r + up, center - r + up, c, Branch, {1, .54});
        }
    }
    void atrium() {
        constexpr const char *brands[] = {
            "İPEKYOL",    "Mavi",   "AVVA",         "Penti",     "KOTON",     "D&R",
            "LC WAIKIKI", "GUSTO",  "DeFacto",      "Watsons",   "Lufian",    "SUWEN",
            "FLO",        "OXXO",   "Atasun Optik", "Skechers",  "D’S DAMAT", "Yves Rocher",
            "B&G",        "Kiğılı", "GS STORE",     "Deichmann", "KARACA",    "EViDEA"};
        int brand = 0;
        auto row = [&](vec2 a, vec2 b, float y, int n, bool dining = false) {
            m.along(a, b, [&](float length) {
                float w = length / n;
                for (int j = 0; j < n; j++)
                    m.at(tr({(j + .5f) * w - length / 2, 0, 0}), [&] {
                        if (dining)
                            counter(w, y, j);
                        else {
                            int k = brand++ % std::size(brands);
                            bool pale = k % 5 == 0;
                            window(w, y, brands[k],
                                   pale    ? cream
                                   : k % 3 ? trim
                                           : 0x79372b,
                                   pale ? 0x493023 : cream);
                        }
                    });
            });
        };
        // Flowering planters and the lighting installation above the dining tables.
        for (float x : {-8.f, 25.f}) {
            m.at(tr({x, grade, 30}), [&] {
                m.tube({0, .32, 0}, 1.15, .64, 0x59534b, Metal, 16);
                m.tube({0, .61, 0}, 1.18, .11, 0xb49375, Flat, 16);
                m.tube({0, 1.25, 0}, .119, 1.44, 0x624a35, Trunk);
                for (int j = 0; j < 14; j++) {
                    vec3 tip(.94f * cosf(j * 2.4f), rnd(1.96, 2.72), .94f * sinf(j * 2.4f));
                    m.rod({0, 1.18, 0}, tip, .053, 0x624a35, Trunk, 6);
                    foliage(tip, pick({0xff9886, 0xff4380, 0xffc0ae, 0xce6598}));
                }
            });
        }
        for (float x = -28; x < 42; x += .54f)
            m.box({x, 5.48, 30}, {.065, .07, 9.71}, 0x434041);
        for (int i = -8; i <= 8; i++)
            m.box({7, 5.48, 30 + i * .54f}, {73.8, .07, .065}, 0x434041);
        for (int side : {-1, 1}) {
            float z = side * 13.7f;
            m.at(tr({-11, grade + 2 * level, z}), [&] {
                m.tube({0, 1.61, 0}, .4, 3.22, 0x714428, Trunk, 12, .29);
                for (int i = 0; i < 28; i++) {
                    vec3 p(2.83f * cosf(i * 2.4f), rnd(4.4, 5.14), 2.63f * sinf(i * 2.4f));
                    m.rod({0, 2.46, 0}, p, .08, 0x936536, Metal, 6, .035);
                    foliage(p, 0xffffb6);
                    for (int j = 0; j < 3; j++) {
                        vec3 q = p * (.44f + j * .29f);
                        vec3 bulb(q.x, rnd(2.84, 4.17), q.z);
                        m.rod({q.x, 4.95, q.z}, bulb, .017, trim, Flat, 5);
                        m.oval(bulb, {.084, .17, .084}, amber, Light, 8);
                    }
                }
            });
        }
        m.box({-11, 1.09, 0}, {98, .15, 40}, 0xe3d6c6, Marble);
        for (int j = 0; j < 3; j++) {
            float y = grade + level * j;
            if (j) {
                for (int s : {-1, 1}) {
                    m.box({-11, y - .25f, s * 14.f}, {98, .5, 12}, cream, Marble);
                    m.box({-11, y - .4f, s * 8.f}, {98, .54, .17}, 0x46454a, Metal);
                    m.box({-11, y - .69f, s * 8.f}, {98, .053, .16}, amber, Light);
                    m.box({-11 + s * 41.f, y - .25f, 0}, {16, .5, 16}, cream, Marble);
                    float z = s * 8.f;
                    rail({-44, z}, {-34, z}, y);
                    rail({-28, z}, {6, z}, y);
                    rail({12, z}, {22, z}, y);
                    rail({-11 + s * 33.f, -8}, {-11 + s * 33.f, 8}, y);
                }
            }
            for (int s : {-1, 1}) {
                float z = s * 19.76f;
                if (s > 0 && !j) {
                    row({10, z}, {-18, z}, y, 3);
                    row({-28, z}, {-60, z}, y, 4);
                    row({38, z}, {20, z}, y, 2);
                } else
                    row({-11 + 49.f * s, z}, {-11 - 49.f * s, z}, y, 10, j == 2);
                for (float x = -52; x < 36; x += 9.2f) {
                    m.box({x, y + .01f, s * 17.84f}, {9.2, .024, .67}, 0x564940, Marble);
                    if (j < 2) {
                        m.box({x, y + 4.32f, s * 13.f}, {9.22, .16, 9.2}, 0x29272a);
                        for (int k = -1; k <= 1; k++)
                            m.at(pose({x + 3 * k, y + 4.2f, s * (12.6f + k * .78f)},
                                      s * .61f * (k == 0 ? -1 : 1)),
                                 [&] { m.box({}, {1.98, .066, .15}, 0xfff3dc, Light); });
                    } else {
                        for (int k = -6; k < 7; k++)
                            m.box({x + k * .707f, 16.87, s * 15.f}, {.34, .43, 10}, 0x9d6239);
                        for (int k = -1; k <= 1; k++)
                            if (abs(x + 2.8f * k + 11) > 1.3f)
                                table({x + 2.8f * k, y, s * 13.75f}, pick({0x424349, 0x97674f, 0x737444}));
                    }
                }
                for (float x = -47; x <= 26; x += 12.4f)
                    m.person({x, y, s * (j == 2 ? 10.1f : 14.4f)}, s * PI / 2, rnd(.94, 1.24));
                m.at(pose({-11 + s * 48.77f, 0, 0}, -s * PI / 2), [&] {
                    window(39.6, y,
                           j == 2   ? (s > 0 ? "SİNEMA" : "FUN CITY")
                           : j == 1 ? (s > 0 ? "MediaMarkt" : "EViDEA")
                                    : (s > 0 ? "LC WAIKIKI" : "5M MİGROS"),
                           j == 2 ? 0x6e1b23 : trim, cream, Glass);
                });
            }
            if (j < 2)
                for (float x : {-31.f, 9.f}) {
                    escalator(x - 1.06f, y, 1);
                    escalator(x + 1.06f, y, -1);
                }
        }
        // Steel space frame, roof lights and suspended industrial pendants.
        for (float x = -56; x <= 34; x += 6) {
            for (float h : {16.2f, 17.67f})
                m.rod({x, h, -10}, {x, h, 10}, .075, steel, Metal, 6);
            for (int k = -5; k < 5; k++)
                m.rod({x, k % 2 ? 16.2f : 17.67f, k * 2.f}, {x, k % 2 ? 17.67f : 16.2f, k * 2.f + 2}, .058,
                      steel, Metal, 6);
            for (int s : {-1, 1}) {
                m.box({x, 17.84, s * 4.5f}, {4.79, .07, 3.5}, 0xc7dae5, Skylight);
                m.rod({x, 17.66, s * 7.f}, {x, 15.42, s * 7.f}, .032, trim);
                m.tube({x, 15.54, s * 7.f}, .47, .56, steel, Metal, 10, .2);
                m.tube({x, 15.25, s * 7.f}, .41, .06, amber, Light);
            }
        }
        for (int k = -4; k <= 4; k++)
            m.rod({-60, 16.2, k * 2.f}, {38, 16.2, k * 2.f}, .067, steel, Metal, 6);
        for (float x : {-23.f, -11.f, 1.f}) {
            m.box({x, 1.64, 0}, {5, .96, 2.6}, 0x74523c, Tile);
            m.box({x, 2.15, 0}, {5.24, .11, 2.78}, cream);
            for (int k = -2; k <= 2; k++)
                m.oval({x + k, 2.41, 0}, {.32, .31, .29}, pick({0xe87533, 0x5fa4b8, 0xddbd46}), Glow, 8);
            m.person({x, grade, 4.5}, PI / 2);
        }
        // The two portals join a dark, low gallery with angled strip lighting.
        m.box({7, 1.09, 30}, {74, .15, 20}, 0xe5d7c7, Marble);
        m.box({7, 5.75, 30}, {74, .49, 20}, 0x232327);
        m.box({-23, 1.09, 42.5}, {14, .15, 5}, 0xe5d7c7, Marble);
        row({-18, 25}, {10, 25}, grade, 3);
        row({20, 25}, {38, 25}, grade, 2);
        row({44, 35}, {-18, 35}, grade, 7);
        row({-29.9, 45}, {-29.9, 20}, grade, 3);
        for (float x : {-28.f, -18.f, 10.f, 20.f}) {
            m.box({x, 3.41, 22.48}, {.27, 4.6, 5}, 0x554c49, Tile);
            if (x == -18)
                m.box({x, 3.41, 40}, {.27, 4.6, 10}, 0x554c49, Tile);
        }
        for (int j = 0; j < 22; j++) {
            float x = 41 - j * 3.1f;
            for (int s : {-1, 1}) {
                m.at(pose({x, 5.42, 30 + s * 1.43f}, j % 2 ? s * .55f : -s * .55f),
                     [&] { m.box({}, {2.11, .08, .14}, 0xfff8eb, Light); });
                m.box({x, grade + .016f, 30 + s * 3.52f}, {3.11, .02, .7}, 0x443b36, Marble);
            }
            if (j % 3 == 1)
                m.person({x, grade, 30 + (j % 2 ? 2 : -2)}, j % 2 ? PI / 2 : -PI / 2);
        }
        for (int s : {-1, 1})
            m.box({44, 3.51, 30 + s * 4.f}, {.28, 4.89, 2}, 0x2e4054, Glass);
    }
    void pavilion(vec2 center, vec2 size, const string &name, bool tall) {
        m.at(tr(xyz(center)), [&] {
            float h = tall ? 10.31f : 5.94f;
            m.box({0, (h + 1) * .5f, 0}, {size.x - .18f, h - 1, size.y - .18f}, trim);
            m.box({0, h - .43f, 0}, {size.x + .73f, .91, size.y + .73f}, 0xb7ad9e, Metal);
            m.box({0, h + .04f, 0}, {size.x - .32f, .09, size.y - .32f}, 0x55565a, Roof);
            for (int side = 0; side < 4; side++) {
                float w = side % 2 ? size.y : size.x, d = side % 2 ? size.x : size.y;
                m.at(rot(side * PI / 2) * tr({0, 0, d / 2}), [&] {
                    Color ink = name == "SuperStep" ? red : name == "KAHVE DÜNYASI" ? 0xffca43 : cream;
                    window(w, grade, name, trim, ink, !tall || name == "KAHVE DÜNYASI" ? Glass : Pane);
                    if (!tall)
                        return;
                    m.box({0, 7.67, .18}, {w, 3.52, .22}, 0x262325, Glass);
                    int n = int(w / .46f);
                    for (int i = 0; i < n; i++)
                        m.box({w * ((i + .5f) / n - .5f), 7.76, .39}, {.21, 3.43, .34},
                              tint(0xb06d3f, rnd(.6, 1.27)));
                    for (float x = -w / 2 + .2f; x < w / 2; x += 5.1f)
                        m.box({x, 5.23, .45}, {.42, 8.42, .56}, 0xd9cfc0, Stone);
                    m.box({0, 6.02, .54}, {w, .24, .63}, trim, Metal);
                    m.sign(name, {0, 7.98, .78}, min(w - .8f, .88f * name.size() + 2), 1.46, ink);
                });
            }
        });
    }
    // A bay of fabric sails held by four steel girders and a raised hub.
    void canopy(float x, float z) {
        m.at(tr({x, 9, z}), [&] {
            for (int i = 0; i < 4; i++)
                m.at(rot(i * PI / 2), [&] {
                    m.box({0, 0, 7}, {14, .49, .23}, trim, Metal);
                    m.rod({0, 1.83, 0}, {7, 0, 7}, .087, trim, Metal, 6);
                    auto sail = [](float u, float v) {
                        float edge = 6.89f - .79f * sinf(PI * u);
                        return vec3((u - .5f) * 13.4f * v,
                                    1.93f - 1.78f * v - .74f * sinf(PI * v) + .25f * cosf(TAU * u) * v,
                                    edge * v);
                    };
                    for (int j = 0; j < 8; j++)
                        for (int k = 0; k < 6; k++) {
                            float u = j / 8.f, v = k / 6.f;
                            m.face(sail(u, v), sail(u, v + 1 / 6.f), sail(u + .125f, v + 1 / 6.f),
                                   sail(u + .125f, v), 0xffedc4, Cloth);
                        }
                });
        });
    }
    void gardens() {
        // Low stepped planters in the middle of Yeni Meydan.
        for (int i = 0; i < 3; i++) {
            float y = 1.35f + i * .24f;
            m.box({76, y, 0}, {17.f - 4 * i, .4, 29.f - 6 * i}, 0xe0d5c3, Stone);
            m.box({76, y + .22f, 0}, {16.17f - 4 * i, .12, 28.25f - 6 * i}, 0x718137, Grass);
            for (int s : {-1, 1})
                for (int k = -5; k <= 5; k++) {
                    vec3 p(76 + s * (7.14f - 2 * i), y + .38f, k * (2.52f - i * .55f));
                    m.at(tr(p) * size3({.76, .47, .76}),
                         [&] { foliage({}, pick({0xedeaaa, 0xccf577, 0xff9188})); });
                }
        }
        for (int s : {-1, 1}) {
            for (float z : {-12.f, 0.f, 12.f})
                m.palm({76 + s * 6.f, 1.47, z}, rnd(3, 4.8));
            for (float z : {-9.f, 6.f}) {
                m.box({76 + s * 9.f, 1.51, z}, {.72, .16, 4.61}, 0x945f35);
                for (int k : {-1, 1})
                    m.box({76 + s * 9.f, 1.33, z + k * 1.88f}, {.6, .33, .28}, trim);
            }
        }
        m.box({113, 1.24, 6}, {11, .31, 81}, 0x57782b, Grass);
        for (int i = 0; i < 10; i++) {
            float z = -29 + 7.6f * i;
            m.palm({109.4, 1.39, z}, rnd(5, 8.4));
            m.tree({116, 1.39, z + 1}, rnd(3.4, 5.79));
            m.box({115, 1.66, z}, {.74, .68, 6.23}, 0x466522, Grass);
            Color c = i % 2 ? 0xe4ab22 : 0xb63239;
            for (int j = 0; j < 22; j++) {
                float a = j * 2.4f, r = sqrtf(j / 22.f);
                m.oval({112 + r * 1.69f * cosf(a), 1.55, z + r * 2.26f * sinf(a)}, {.59, .29, .63}, c, Leaf,
                       6, .24);
            }
        }
        m.at(pose({111, 2.11, 45}, .6f), [&] {
            m.sign("SAYAPARK", {0, 0, 0}, 8.3, 1.48);
            flower({4.41, 0, 0}, .82);
        });
    }
    void plaza() {
        m.box({-19, 1.065, 6}, {192, .18, 126}, 0xcfc6b7, Tile);
        m.box({98, 1.064, 6}, {42, .18, 126}, 0xcfc6b7, Tile);
        m.box({84, 1.17, 60}, {79, .045, 5.7}, 0x6f6d69, Road);
        for (int i = 0; i < 15; i++) {
            float x = 47 + i * 4.77f;
            m.box({x, 1.305, 66}, {3.7, .24, .8}, 0xabab9c, Stone);
            m.oval({x, 1.62, 66}, {1.74, .45, .51}, 0x4b5a24, Leaf, 8, .24);
            if (i % 2 == 0)
                m.tree({x, 1.44, 66}, 4.35);
        }
        for (float x : {63.f, 82.f, 101.f}) {
            m.box({x, 1.33, 46.8}, {9, .35, 1.84}, 0xb6ad98, Stone);
            for (int i = -4; i <= 4; i++)
                m.oval({x + i, 1.77, 46.8}, {.64, .47, .75}, 0x57662a, Leaf, 7, .19);
            m.palm({x, 1.5, 46.8}, 6.4);
        }
        for (int j = 0; j < 6; j++)
            for (int s : {-1, 1}) {
                m.box({76 + 5.f * j, 1.168, 53 + s * 1.7f}, {3.7, .023, .32}, 0x716c69);
                m.box({76 + 5.f * j + s * 1.7f, 1.168, 53}, {.32, .023, 3.1}, 0x716c69);
            }
        m.box({-60, 1.054, -72}, {110, .09, 30}, 0x666464, Road);
        // Outline squares along the side entrance and tactile guidance strips.
        for (float z = -48; z < 48; z += 4.12f) {
            for (int s : {-1, 1}) {
                m.box({61 + s * 1.73f, 1.164, z}, {.31, .025, 3.76}, 0x716c69);
                m.box({61, 1.164, z + s * 1.73f}, {3.18, .025, .31}, 0x716c69);
            }
        }
        for (float x : {56.1f, 56.32f})
            m.box({x, 1.17, -9}, {.131, .022, 75}, 0xeac061);
        pavilion({81, 36}, {29, 13}, "MANGO", true);
        pavilion({97.5, 16}, {13, 18}, "KAHVE DÜNYASI", true);
        pavilion({97.5, -8}, {13, 22}, "SuperStep", true);
        pavilion({75, -37}, {10, 11}, "ROC'S", false);
        pavilion({97, -37}, {10, 11}, "WAFLIN", false);
        for (int i = 0; i < 2; i++)
            for (int j = 0; j < 4; j++)
                canopy(72 + i * 14, -29 + j * 14);
        for (float x : {65.f, 93.f})
            for (float z : {-36.f, -22.f, -8.f, 6.f, 20.f}) {
                m.box({x, 5.06, z}, {.29, 8.09, .29}, trim, Metal);
                m.box({x, 8.45, z}, {.66, .09, .66}, amber, Glow);
            }
        for (float x : {66.f, 83.f, 88.f})
            for (float z : {-37.f, -33.f, -29.f, 22.f, 26.f})
                table({x, grade, z}, trim);
        for (int i = 0; i < 11; i++) {
            float z = i * 6.33f - 35;
            m.person({i % 2 ? 58.6f : 62.f, grade, z}, i % 2 ? 0 : PI);
            m.person({i % 2 ? 88.2f : 66.3f, grade, z * .52f}, i % 2 ? PI : 0);
        }
        gardens();
        for (int i = 0; i < 14; i++) {
            float x = 49 + i * 4.23f;
            m.tube({x, 1.69, 51}, .091, 1.04, trim, Metal);
            m.tube({x, 2.07, 51}, .097, .08, cream, Glow);
        }
        for (int i = 0; i < 14; i++) {
            float x = -101 + i * 9.83f;
            if (abs(x + 23) < 7)
                continue;
            m.person({x, grade, 53}, i % 2 ? PI / 2 : -PI / 2);
            m.box({x, 1.36, 57}, {3, .42, 1.4}, 0x807c73, Stone);
            m.oval({x, 1.83, 57}, {1.33, .58, .7}, 0x436022, Leaf, 9, .29);
            if (i % 2)
                m.tree({x, 1.55, 57}, 5.12);
        }
        m.box({-34, 1.166, 62.9}, {157, .035, 10.4}, 0x777576, Road);
        for (int i = 0; i < 49; i++) {
            float x = -108 + i * 3.08f;
            if (abs(x + 23) < 7 || abs(x + 59) < 4)
                continue;
            m.box({x - 1.52f, 1.2, 64}, {.087, .02, 5.41}, cream);
            if (i % 4)
                m.car({x, 1.19, 64}, rnd(-.09, .09), pick({0x394248, 0xb1b3b7, 0x962825, 0xe8e6df}), {},
                      i % 3);
        }
    }
};
} // namespace
void World::saya() {
    // Verge beside the westbound carriageway, leaving 2352 Sokak open.
    along({-43.25, -83.48}, {-126.3, -24.3}, [&](float l) {
        box({0, 1.097, 7.96}, {l, .16, 2.02}, 0x858341, Grass);
        for (float z : {6.91f, 9.03f})
            box({0, 1.132, z}, {l, .19, .18}, 0xb9aca1, Stone);
        for (float x = -l * .5f + .62f; x < l * .5f - .8f; x += .54f) {
            float height = .23f + .08f * sinf(x * .51f);
            oval({x, 1.22, 7.95}, {.46, height, .59}, pick({0x5a6724, 0x3c501f, 0x61702d}), Leaf, 8, .26);
            for (int k = 0; k < 16; k++) {
                vec3 c(x + rnd(-.32, .32), 1.16, 7.97f + rnd(-.48, .48));
                vec3 right(.285f * sinf(k), 0, .285f * cosf(k));
                vec3 up(-.28f * cosf(k), rnd(.27, .47) + height, .28f * sinf(k));
                face(c - right, c + up - right, c + up + right, c + right, 0xf9eeb8, Branch, {1, .54});
            }
        }
        for (float x = -l * .5f + .7f; x < l * .5f - .6f; x += 1.8f)
            box({x, 1.15, 6.89}, {.015, .17, .22}, 0x615648);
    });
    at(rot(sayaYaw), [&] {
        Sayapark mall{*this};
        mall.shell();
        mall.tower();
        mall.boulevard();
        mall.squareWall();
        mall.plaza();
        mall.atrium();
    });
}
