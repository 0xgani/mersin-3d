#include "traffic.hpp"
#include "world.hpp"

void Mesh::car(vec3 p, float yaw, Color c, std::function<float(float)> distance, int style,
               Motion chassis) {
    auto travel = [=](float t) { return distance ? distance(t) : 0.f; };
    auto body = [&] {
        float extra = style == 1   ? .18f
                      : style == 2 ? .07f
                                   : 0,
              tail = style == 1   ? -.51f
                     : style == 2 ? -.25f
                                  : 0;
        struct Slice {
            float z, w, hood, roof, top;
        };
        Slice shape[] = {{-2.23, .67, .73, .75, .56},
                         {-2.14, .806, .87, .93, .69},
                         {-1.74f + min(0.f, tail * .64f), .895, .94, 1.02f, .76},
                         {-1.4f + tail, .89, .97, 1.16f + extra, .745},
                         {-.92f + tail, .891, .98, 1.43f + extra, .683},
                         {-.65, .897, .98, 1.49f + extra, .68},
                         {.18, .894, .956, 1.47f + extra, .674},
                         {.49, .898, .92, 1.389f + extra, .692},
                         {1.17, .89, .867, .98, .792},
                         {1.73, .868, .827, .88, .78},
                         {2.14, .78, .742, .78, .69},
                         {2.23, .64, .61, .663, .61}};
        auto ring = [](Slice a, float s) {
            return std::array<vec3, 8>{{{0, .175, a.z},
                                        {a.w * s * .92f, .186, a.z},
                                        {a.w * s, .43, a.z},
                                        {a.w * s, a.hood - .076f, a.z},
                                        {a.w * s * .95f, a.hood, a.z},
                                        {a.top * s, a.roof - .052f, a.z},
                                        {a.top * s * .87f, a.roof, a.z},
                                        {0, a.roof + .021f, a.z}}};
        };
        if (compact) {
            constexpr int pickSlice[6] = {0, 2, 4, 6, 8, 11};
            for (float s : {1.f, -1.f}) {
                for (int j = 0; j < 5; j++) {
                    auto q = ring(shape[pickSlice[j]], s), b = ring(shape[pickSlice[j + 1]], s);
                    for (int i = 0; i < 7; i++) {
                        bool glass = (i == 4 && j >= 1 && j <= 3) || (i >= 5 && (j == 1 || j == 3));
                        face(q[i], b[i], b[i + 1], q[i + 1],
                             glass    ? 0x202832
                             : i == 0 ? 0x191c1d
                                      : c,
                             glass ? CarGlass : Paint);
                    }
                }
                for (int e : {0, 11}) {
                    auto q = ring(shape[e], s);
                    for (int i = 1; i < 7; i++)
                        face(q[0], q[i], q[i + 1], q[0], c, Paint);
                }
                for (float z : {-1.381f, 1.361f}) {
                    vec3 axle = {s * .848f, .333, z};
                    at(tr(axle), [&] {
                        rod({-.112, 0, 0}, {.112, 0, 0}, .331, 0x17181b, Flat, 6);
                        rod({.102f * s, 0, 0}, {.122f * s, 0, 0}, .22, 0xadaeae, Metal, 6);
                    });
                }
                for (float e : {-1.f, 1.f})
                    at(pose({s * .574f, e > 0 ? .61f : .732f, e * 2.173f}, .32f * s * e),
                       [&] { box({}, {.345, .12, .072}, e > 0 ? 0xffe7bc : 0xae1711, Glow); });
            }
            box({0, .44, 2.23}, {1.03, .29, .045}, 0x151718);
            box({0, .297, -2.214}, {1.38, .143, .066}, 0x222327);
            return;
        }
        for (float s : {1.f, -1.f}) {
            for (int j = 0; j < 11; j++) {
                auto q = ring(shape[j], s), b = ring(shape[j + 1], s);
                for (int i = 0; i < 7; i++) {
                    bool glass = (i == 4 && j >= 3 && j <= 7) || (i >= 5 && (j == 3 || j == 7));
                    face(q[i], b[i], b[i + 1], q[i + 1],
                         glass    ? 0x202832
                         : i == 0 ? 0x191c1d
                                  : c,
                         glass ? CarGlass : Paint);
                }
            }
            for (int e : {0, 11}) {
                auto q = ring(shape[e], s);
                for (int i = 1; i < 7; i++)
                    face(q[0], q[i], q[i + 1], q[0], c, Paint);
            }
            for (float section : {-1.01f, -.29f, .971f}) {
                rod({s * .856f, .227, section - .07f}, {s * .902f, .63, section}, .009, 0x262622, Flat, 4);
                rod({s * .902f, .63, section}, {s * .858f, .914, section}, .009, 0x262622, Flat, 4);
            }
            rod({s * .853f, .927, -1.22f + tail}, {s * .841f, .862, 1.12}, .017, 0xb9bcbf, Metal, 6);
            rod({s * .86f, .944, -.264}, {s * .67f, 1.433f + extra, -.23}, .047, 0x242628, Metal, 6);
            rod({s * .84f, .96, -1.37f + tail}, {s * .67f, 1.41f + extra, -.92f + tail}, .044, c, Paint, 6);
            rod({s * .831f, .862, 1.16}, {s * .67f, 1.36f + extra, .49}, .042, c, Paint, 6);
            oval({s * .945f, 1.012, .766}, {.115, .063, .093}, c, Paint, 8);
            for (float z : {-.99f, .04f})
                box({s * .896f, .824, z}, {.025, .046, .18}, 0xc6c9c9, Metal);
            box({s * .862f, .241, 0}, {.04, .07, 1.89}, 0x26282a);
            for (float z : {-1.381f, 1.361f}) {
                auto wheel = [&] {
                    rod({-.112, 0, 0}, {.112, 0, 0}, .331, 0x17181b, Flat, 18);
                    rod({.102f * s, 0, 0}, {.12f * s, 0, 0}, .229, 0xadaeae, Metal, 16);
                    rod({.119f * s, 0, 0}, {.123f * s, 0, 0}, .189, 0x343435, Metal);
                    for (int i = 0; i < 7; i++)
                        at(rot(TAU * i / 7, {1, 0, 0}),
                           [&] { box({s * .132f, .094, 0}, {.017, .212, .034}, 0xe1dfd7, Metal); });
                    rod({.12f * s, 0, 0}, {.145f * s, 0, 0}, .068, 0x848a8f, Metal);
                };
                vec3 axle = {s * .848f, .333, z};
                if (distance)
                    move([=](float t) { return tr(axle) * rot(travel(t) / .331f, {1, 0, 0}); }, wheel);
                else
                    at(tr(axle), wheel);
            }
            for (float e : {-1.f, 1.f}) {
                at(pose({s * .574f, e > 0 ? .61f : .732f, e * 2.173f}, .32f * s * e), [&] {
                    box({}, {.345, .12, .072}, e > 0 ? 0xffe7bc : 0xae1711, Glow);
                    box({0, .053, e * .048f}, {.34, .019, .015}, e > 0 ? 0xd3efff : 0xff341a, Light);
                });
            }
        }
        for (float x : {-.37f, 0.f, .37f})
            box({x, .453, 2.259}, {.011, .262, .013}, 0x5f6566, Metal);
        for (int i = -3; i <= 3; i++)
            box({0, .433f + i * .039f, 2.256}, {1.017, .012, .011}, 0x49494b, Metal);
        box({0, .297, -2.214}, {1.38, .143, .066}, 0x222327);
        box({0, .659, -2.246}, {.678, .031, .019}, 0xbfc4c2, Metal);
        box({0, .44, 2.23}, {1.03, .29, .045}, 0x151718);
        if (compact) {
            constexpr int pickSlice[6] = {0, 2, 4, 6, 8, 11};
            for (float s : {1.f, -1.f}) {
                for (int j = 0; j < 5; j++) {
                    auto q = ring(shape[pickSlice[j]], s), b = ring(shape[pickSlice[j + 1]], s);
                    for (int i = 0; i < 7; i++) {
                        bool glass = (i == 4 && j >= 1 && j <= 3) || (i >= 5 && (j == 1 || j == 3));
                        face(q[i], b[i], b[i + 1], q[i + 1],
                             glass    ? 0x202832
                             : i == 0 ? 0x191c1d
                                      : c,
                             glass ? CarGlass : Paint);
                    }
                }
                for (int e : {0, 11}) {
                    auto q = ring(shape[e], s);
                    for (int i = 1; i < 7; i++)
                        face(q[0], q[i], q[i + 1], q[0], c, Paint);
                }
                for (float z : {-1.381f, 1.361f}) {
                    vec3 axle = {s * .848f, .333, z};
                    at(tr(axle), [&] {
                        rod({-.112, 0, 0}, {.112, 0, 0}, .331, 0x17181b, Flat, 6);
                        rod({.102f * s, 0, 0}, {.122f * s, 0, 0}, .22, 0xadaeae, Metal, 6);
                    });
                }
                for (float e : {-1.f, 1.f})
                    at(pose({s * .574f, e > 0 ? .61f : .732f, e * 2.173f}, .32f * s * e),
                       [&] { box({}, {.345, .12, .072}, e > 0 ? 0xffe7bc : 0xae1711, Glow); });
            }
            box({0, .44, 2.23}, {1.03, .29, .045}, 0x151718);
            box({0, .297, -2.214}, {1.38, .143, .066}, 0x222327);
            return;
        }
        for (float s : {1.f, -1.f}) {
            box({0, .46, 2.27f * s}, {.50, .116, .026}, 0xecebe6);
            box({-.218, .46, 2.286f * s}, {.04, .116, .017}, 0x1a3c88);
            for (int i = -4; i < 5; i++)
                box({.041f * i, .456, 2.288f * s}, {.016, .058, .012}, 0x232327);
        }
    };
    if (distance)
        move(chassis, body);
    else
        at(pose(p, yaw), body);
}
void Mesh::person(vec3 p, float yaw, float speed, float scale) {
#ifdef MERSIN_TESTING
    ++pedestrians;
#endif
    Color skin = pick({0xde996d, 0xc2885b, 0xf1c09d, 0xbd8464, 0xdba580}),
          hair = pick({0x2b1d16, 0x392a22, 0x1e1b1a, 0x6c4331, 0x907055});
    Color shirt = pick({0xe3ddd1, 0xc99b59, 0xc7c4bb, 0x4b688b, 0x923b30, 0x34464c, 0x68807a, 0x333342,
                        0x262122, 0x7296ab});
    if (sinf(p.x * 9.75f) > 0)
        shirt = tint(shirt, .73f);
    Color pants = pick({0x333033, 0x303e4b, 0x38506c, 0x565355, 0xbfa481, 0x393c42});
    bool slim = rnd() < .45;
    float phase = rnd(0, TAU);
    bool collar = rnd() < .48f, shortSleeve = rnd() < .62f;
    float hem = slim ? .162f : .178f;
    bool pack = !slim && phase < 2.46f;
    bool coat = phase > 4.19f;
    if (coat)
        shortSleeve = false;
    Color shoe = pick({0x332a20, 0xe4e1dc, 0x393839, 0x18191b});
    auto stride = [=](float t) {
        // Accumulated length of the sinusoidal path, including the return leg.
        float a = t * speed * .28f;
        float legs = floorf((a + PI * .5f) / PI);
        float travel = 3.56f * (2 * legs + sinf(a - legs * PI));
        return phase + travel * TAU / (1.39f * scale);
    };
    float girth = .97f + .085f * cosf(phase * 2.f);
    move(
        [=](float t) {
            // Reverse at each end of the walk, slowing through each turn.
            float a = t * speed * .28f;
            float travel = 3.56f * sinf(a);
            float turn = smooth(-.17f, .17f, -cosf(a)) * PI;
            return pose(p, yaw) * tr({0, 0, travel}) * rot(turn) * size3(scale * vec3(girth, 1, girth));
        },
        [&] {
            auto bob = [=](float t) { return speed > 0 ? .018f * cosf(stride(t) * 2) : 0.f; };
            if (compact) {
                move([=](float t) { return pose({0, bob(t), 0}, .065f * sinf(stride(t))); },
                     [&] {
                         oval({0, .915, 0}, {.161, .13, .127}, pants, Cloth, 6);
                         at(size3({1, 1, .72}), [&] {
                             rod({0, .92, 0}, {0, 1.39, .04}, hem, shirt, Cloth, 6,
                                 slim ? .187f : .203f);
                         });
                         oval({0, 1.36, .03}, {slim ? .192 : .223, .095, .12}, shirt, Cloth, 6);
                         if (pack) {
                             Color fabric = phase < 1.2 ? 0x1c2730 : 0x835436;
                             oval({0, 1.174, -.147}, {.165, .213, .109}, fabric, Cloth, 6);
                         }
                         tube({0, 1.46, .031}, .064, .14, skin, Skin, 5);
                         oval({0, 1.614, .047}, {.101, .136, .115}, skin, Skin, 8);
                         oval({0, 1.66, .018}, {.112, .112, .118}, hair, Flat, 8);
                         if (slim)
                             oval({0, 1.54, -.06}, {.112, .165, .072}, hair, Flat, 6);
                         for (float s : {-1.f, 1.f})
                             move(
                                 [=](float t) {
                                     return tr({s * (slim ? .169f : .195f), 1.365, .03}) *
                                            rot(s * .42f * cosf(stride(t)), {1, 0, 0});
                                 },
                                 [&] {
                                     vec3 hand(s * .058f, -.572, .078);
                                     rod({}, hand, .06, shortSleeve ? skin : shirt, Cloth, 5, .034);
                                     oval(hand, {.038, .068, .036}, skin, Skin, 4);
                                 });
                     });
                for (float s : {-1.f, 1.f})
                    move(
                        [=](float t) {
                            return tr({.087f * s, .904f + bob(t), 0}) *
                                   rot(speed > 0 ? -s * .38f * cosf(stride(t)) : 0.f, {1, 0, 0});
                        },
                        [&] {
                            rod({}, {0, -.84, 0}, .088, pants, Cloth, 5, .056);
                            box({0, -.865, .045}, {.11, .08, .25}, shoe);
                        });
                return;
            }
            move([=](float t) { return pose({0, bob(t), 0}, .065f * sinf(stride(t))); },
                 [&] {
                     oval({0, .915, 0}, {.161, .13, .127}, pants, Cloth);
                     at(size3({1, 1, .714}), [&] {
                         tube({0, .916, 0}, hem, .045, tint(shirt, .76), Flat, 16);
                         rod({0, .926, 0}, {0, 1.11, .015}, hem, shirt, Cloth, 16, slim ? .136f : .162f);
                         rod({0, 1.11, .015}, {0, 1.33, .045}, slim ? .136f : .162f, shirt, Cloth, 16,
                             slim ? .187f : .203f);
                         rod({0, 1.33, .045}, {0, 1.408, .045}, slim ? .187f : .203f, shirt, Cloth, 16,
                             .119);
                         if (collar) {
                             for (float s : {-1.f, 1.f})
                                 rod({0, 1.35, .214}, {s * .083f, 1.432, .114}, .018, tint(shirt, .71),
                                     Flat, 5);
                             for (int i = 0; i < 5; i++)
                                 oval({0, 1.305f - i * .074f, .223f - i * .013f}, {.007, .007, .006},
                                      0xddd2c1, Flat, 4);
                         }
                     });
                     oval({0, 1.36, .03}, {slim ? .192 : .223, .095, .12}, shirt, Cloth);
                     if (coat) {
                         at(size3({1, 1, .75}), [&] {
                             rod({0, .769, 0}, {0, 1.14, .015}, .202, shirt, Cloth, 14, .17);
                             rod({0, 1.14, .015}, {0, 1.36, .044}, .17, shirt, Cloth, 14, .215);
                             rod({0, .77, .203}, {0, 1.15, .189}, .009, 0x252424, Metal, 5);
                             rod({0, 1.15, .189}, {0, 1.36, .261}, .009, 0x252424, Metal, 5);
                         });
                         oval({0, 1.357, -.094}, {.161, .104, .076}, tint(shirt, .78), Cloth);
                     }
                     if (pack) {
                         Color fabric = phase < 1.2 ? 0x1c2730 : 0x835436;
                         oval({0, 1.174, -.147}, {.165, .213, .109}, fabric, Cloth, 12);
                         oval({0, 1.071, -.209}, {.135, .091, .061}, tint(fabric, .75), Cloth);
                         for (float s : {-1.f, 1.f}) {
                             rod({s * .134f, 1.305, -.136}, {s * .122f, 1.429, .032}, .025, fabric, Cloth);
                             rod({s * .122f, 1.429, .032}, {s * .109f, 1.33, .172}, .023, fabric, Cloth);
                             rod({s * .109f, 1.33, .172}, {s * .158f, 1.058, .049}, .025, fabric, Cloth);
                         }
                     }
                     tube({0, 1.46, .031}, .064, .14, skin, Skin, 9);
                     oval({0, 1.614, .047}, {.101, .136, .115}, skin, Skin, 14);
                     oval({0, 1.551, .085}, {.079, .071, .071}, skin);
                     tube({0, 1.438, .029}, .082, .024, tint(shirt, .72), Flat, 12);
                     rod({-.024, 1.543, .152}, {.024, 1.543, .152}, .005, tint(skin, .47), Flat, 5);
                     oval({0, 1.624, .014}, {.109, .115, .108}, hair);
                     oval({-.03, 1.685, .076}, {.093, .062, .073}, hair, Flat, 10, .067);
                     if (!slim && rnd() < .45)
                         oval({0, 1.516, .102}, {.074, .046, .056}, tint(hair, 1.28), Flat, 9, .065);
                     if (slim && rnd() < .44) {
                         oval({-.168, 1.03, -.09}, {.074, .168, .197}, 0x5a3a25, Flat, 9);
                         rod({-.15, .98, -.19}, {-.169, 1.404, .015}, .015, 0x6f4224, Flat, 6);
                         rod({-.18, 1.4, .02}, {-.17, 1.12, .09}, .015, 0x6f4224, Flat, 6);
                     }
                     oval({0, 1.677, .022}, {.112, .103, .121}, hair);
                     for (int i = 0; i < 12; i++) {
                         float a = i * TAU / 12;
                         oval(
                             {.073f * cosf(a), 1.698f + .027f * sinf(3 * a + p.x), .023f + .069f * sinf(a)},
                             {.043, .067, .053}, hair, Flat, 7, .12f);
                     }
                     oval({0, 1.589, .154}, {.018, .026, .018}, skin, Skin, 6);
                     if (slim) {
                         oval({0, 1.559, -.052}, {.112, .164, .075}, hair);
                         if (phase > 3.2f)
                             oval({0, 1.47, -.09}, {.131, .19, .062}, hair, Flat, 12, .08);
                         else
                             oval({0, 1.665, -.096}, {.069, .076, .068}, hair, Flat, 9, .08);
                     } else if (phase > 3.7f) {
                         oval({0, 1.702, .038}, {.122, .091, .133}, tint(shirt, .74), Cloth);
                         oval({0, 1.66, .163}, {.119, .011, .083}, tint(shirt, .69), Cloth);
                     }
                     for (float s : {-1.f, 1.f}) {
                         oval({s * .04f, 1.613, .151}, {.018, .006, .006}, 0xe0c3a2, Flat, 7);
                         oval({s * .04f, 1.614, .156}, {.006, .006, .005}, 0x291f17, Flat, 5);
                         rod({s * .019f, 1.632, .158}, {s * .058f, 1.635, .138}, .006, hair, Flat, 6);
                         oval({s * .083f, 1.658, .081}, {.025, .064, .033}, hair, Flat, 8);
                         oval({s * .1f, 1.59, .021}, {.017, .029, .018}, skin, Skin, 6);
                         if (phase > 2.83f && phase < 4.66f) {
                             oval({s * .045f, 1.613, .162}, {.039, .024, .009}, 0x171219, CarGlass);
                             rod({s * .081f, 1.619, .157}, {s * .099f, 1.609, .028}, .004, 0x27201b, Metal,
                                 5);
                             rod({0, 1.618, .164}, {s * .021f, 1.622, .164}, .004, 0x27201b, Metal, 5);
                         }
                         move(
                             [=](float t) {
                                 return tr({s * (slim ? .169f : .195f), 1.365, .03}) *
                                        rot(s * .42f * cosf(stride(t)), {1, 0, 0});
                             },
                             [&] {
                                 vec3 elbow(s * .041f, -.305, -.046), hand(s * .058f, -.572, .078);
                                 oval({}, {.066, .068, .072}, shirt, Cloth, 8);
                                 rod({}, elbow, .063, shortSleeve ? skin : shirt, Cloth, 9, .047);
                                 rod({}, elbow * (shortSleeve ? .58f : 1.f), .073, shirt, Cloth, 10, .064);
                                 oval(elbow, {.049, .052, .05}, shortSleeve ? skin : shirt, Cloth, 7);
                                 rod(elbow, hand, .052, shortSleeve ? skin : shirt, Cloth, 9, .031);
                                 if (!shortSleeve)
                                     rod(mix(elbow, hand, .89f), hand, .037, tint(shirt, .81), Flat, 8);
                                 oval(hand, {.038, .072, .036}, skin, Skin, 7);
                             });
                     }
                 });
            for (float s : {-1.f, 1.f}) {
                // Stance foot moves backwards by exactly the distance covered by the hips.
                auto joints = [=](float t) {
                    float u = glm::fract(stride(t) / TAU + (s < 0 ? .5f : 0.f));
                    float z = speed == 0 ? 0
                              : u < .5f  ? .3475f - 1.39f * u
                                         : -.3475f + .695f * smooth(.5, 1, u);
                    float lift = speed && u > .5f ? .134f * sinf((u - .5f) * TAU) : 0;
                    vec3 hip(.087f * s, .904f + bob(t), 0), foot(.095f * s, .09f + lift, z),
                        dir = foot - hip;
                    vec3 knee =
                        (hip + foot) * .5f + norm(cross(vec3(1, 0, 0), -dir)) *
                                                 sqrtf(max(.0001f, sq(.452f) - dot(dir, dir) * .25f));
                    return std::array{hip, knee, foot};
                };
                for (int i = 0; i < 2; i++) {
                    move(
                        [=](float t) {
                            auto j = joints(t);
                            vec3 v = j[i + 1] - j[i];
                            return tr(j[i]) * rot(atan2f(-v.z, -v.y), {1, 0, 0}) * size3({1, length(v), 1});
                        },
                        [&] {
                            rod({}, {0, -1, 0}, i ? .069 : .092, pants, Cloth, 10, i ? .052 : .068);
                            oval({}, {.072, .151, .077}, pants, Cloth, 8);
                            rod({0, -.79, 0}, {0, -.95, 0}, i ? .057 : .074, tint(pants, .86), Flat, 8,
                                i ? .059 : .071);
                            if (i)
                                rod({0, -.93, 0}, {0, -1.02, 0}, .057, pants, Cloth, 8, .059);
                        });
                }
                move([=](float t) { return tr(joints(t)[2]); },
                     [&] {
                         oval({0, -.03, .052}, {.06, .057, .136}, shoe, Flat, 10);
                         oval({0, -.071, .051}, {.062, .018, .132}, 0xdfdaca, Flat, 10);
                         for (float z : {.055f, .074f, .093f})
                             box({0, .023f - z * .2f, z}, {.062, .006, .008}, 0xcac3bc);
                     });
            }
        });
}

// A circuit follows both carriageways of one boulevard. Turning arcs at
// either end make vehicle position and heading continuous through a lap.
namespace {
struct Driver {
    float s, v, desired, wheelDistance = 0;
};
struct Flow {
    Circuit road;
    vector<Driver> drivers;
    void advance(float dt) {
        float first = drivers.front().s + road.lap(), firstV = drivers.front().v;
        for (size_t i = 0; i < drivers.size(); i++) {
            auto &c = drivers[i];
            float lead = i + 1 == drivers.size() ? first : drivers[i + 1].s;
            float dv = c.v - (i + 1 == drivers.size() ? firstV : drivers[i + 1].v);
            float gap = max(.01f, lead - c.s - 4.72f);
            float want = 2 + max(0.f, 1.12f * c.v + c.v * dv / 4.95f);
            float toBend = max(0.f, road.straight() - fmodf(c.s, .5f * road.lap()));
            float limit = min(c.desired, sqrtf(2.95f * road.radius + 4.4f * toBend));
            float acc = clamp(1.94f * (1 - sq(sq(c.v / limit)) - sq(want / gap)), -7.8f, 1.94f);
            c.v = max(0.f, c.v + acc * dt);
            float step = min(dt * c.v, max(0.f, gap - 1.4f));
            c.s += step;
            c.wheelDistance = fmodf(c.wheelDistance + step, TAU * .331f);
        }
        if (drivers.front().s >= road.lap())
            for (auto &c : drivers)
                c.s -= road.lap();
    }
};
} // namespace
void World::traffic() {
    if (sea.island)
        return;
    // Metres on the shared OSM grid. Keep turnarounds clear of intersections.
    for (Circuit route : routes) {
        // Pave the turning lanes across gaps between mapped carriageways.
        int arcSteps = compact ? 12 : 24;
        for (float offset : {0.f, route.lap() * .5f}) {
            for (int i = 0; i < arcSteps; ++i) {
                auto side = [&](int step, float sign) {
                    vec3 q =
                        route.at(offset + route.straight() + PI * route.radius * (step / float(arcSteps)));
                    return xyz(vec2(q) + vec2(cosf(q.z), -sinf(q.z)) * (1.95f * sign), 1.075f);
                };
                face(side(i, -1), side(i + 1, -1), side(i + 1, 1), side(i, 1), 0x535357, Road);
            }
        }
        auto flow = std::make_shared<Flow>();
        flow->road = route;
        int count = int(route.lap() / (compact ? 42 : 31));
        for (int i = 0; i < count; i++)
            flow->drivers.push_back({i * route.lap() / count, 3.5f, rnd(9, 14)});
        physics.push_back([flow](float, float dt) { flow->advance(dt); });
        for (int i = 0; i < count; i++) {
#ifdef MERSIN_TESTING
            vehicles.push_back(anim.size());
#endif
            auto dist = [flow, i](float) { return flow->drivers[i].wheelDistance; };
            car({}, 0,
                pick({0xece9df, 0xe8e9e7, 0xbcc3c6, 0x474b4f, 0x242730, 0xbed0d9, 0x93231a, 0xefb11c,
                      0x202f43}),
                dist, rng() % 3, [flow, i](float) {
                    vec3 q = flow->road.at(flow->drivers[i].s);
                    return pose(xyz(vec2(q), 1.08f), q.z);
                });
        }
        flush((route.a + route.b) * .5f, route.straight() * .5f + 12, 1280);
    }
}
