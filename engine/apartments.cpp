#include "apartments.hpp"
#include "traffic.hpp"

namespace {
constexpr float cell = 32;
template <typename F> void visitCells(vec2 low, vec2 high, F fn) {
    for (int x = int(floorf(low.x / cell)); x <= int(floorf(high.x / cell)); x++)
        for (int z = int(floorf(low.y / cell)); z <= int(floorf(high.y / cell)); z++)
            fn(TileKey{x, z});
}

// A local sequence keeps a flat's furnishings independent of tile loading order.
unsigned hash32(unsigned x) {
    x ^= x >> 16;
    x *= 0x7feb352du;
    x ^= x >> 15;
    x *= 0x846ca68bu;
    return x ^ (x >> 16);
}

constexpr Color ivory = 0xf6f2e7, steel = 0x45494a;
constexpr Color accents[] = {0x887766, 0xb88566, 0x757678, 0x9b6551, 0x54606a, 0xc6a779, 0x99958e};
int storeys(float height) {
    return max(1, int(roundf(height / 3.12f)));
}

bool inside(const Lot &lot, vec2 p, float margin) {
    bool contained = false;
    vec2 a = lot.points.back();
    for (auto b : lot.points) {
        vec2 d = b - a;
        float t = clamp(dot(p - a, d) / max(.0001f, dot(d, d)), 0.f, 1.f);
        if (length(p - (a + t * d)) < margin)
            return false;
        if ((a.y > p.y) != (b.y > p.y) && p.x < a.x + d.x * (p.y - a.y) / d.y)
            contained = !contained;
        a = b;
    }
    return contained;
}
} // namespace

void Footprints::insert(const Lot &lot) {
    vec2 lo = lot.points.front(), hi = lo;
    for (auto p : lot.points) {
        lo = glm::min(lo, p);
        hi = glm::max(hi, p);
    }
    visitCells(lo, hi, [&](TileKey k) { cells[k].push_back(&lot); });
}

bool Footprints::clear(vec2 a, vec2 b, float depth) const {
    vec2 x = normalize(b - a), z = perp(x);
    // Leave room for an opposing stack and for a return at a concave corner.
    vec2 halfSize(length(b - a) * .5f + .12f, (depth + 2.2f) * .5f);
    vec2 center = (a + b) * .5f + z * (halfSize.y + .04f);
    vec2 extent = glm::abs(x) * halfSize.x + glm::abs(z) * halfSize.y;
    bool free = true;
    visitCells(center - extent, center + extent, [&](TileKey k) {
        auto it = cells.find(k);
        if (!free || it == cells.end())
            return;
        auto local = [&](vec2 p) { return vec2(dot(p - center, x), dot(p - center, z)); };
        for (auto lot : it->second) {
            vec2 u = local(lot->points.back());
            for (auto p : lot->points) {
                vec2 v = local(p);
                // Separating axes of the rectangle and footprint segment.
                vec2 n = perp(v - u);
                if (abs(u.x + v.x) <= 2 * halfSize.x + abs(n.y) &&
                    abs(u.y + v.y) <= 2 * halfSize.y + abs(n.x) &&
                    abs(dot(n, u)) <= dot(glm::abs(n), halfSize)) {
                    free = false;
                    return;
                }
                u = v;
            }
            if (inside(*lot, center, 0)) {
                free = false;
                return;
            }
        }
    });
    return free;
}

void apartment(World &w, const Footprints &neighbours, const Lot &lot, vec2 center, float signedArea,
               Color wall, Color roof, unsigned seed) {
    float h = lot.height, area = abs(signedArea);
    if (h < 5) {
        w.slab(lot, 1, 1 + h, roof, Roof, Plaster, wall);
        return;
    }
    w.slab(lot, 1 + h, 1 + h, roof, Roof);
    const auto &p = lot.points;
    bool home = area > 76 && area < 1700 && h >= 6 && h <= 65;
    bool detail = !w.compact || w.sea.island;
    if (!detail && home) {
        for (vec2 spot : {vec2(1200, -720), vec2(0, 0), forumOrigin, sayaOrigin, mosqueOrigin, towerOrigin,
                          ruinsOrigin})
            if (length(center - spot) < 420.f) {
                detail = true;
                break;
            }
    }
    Color trim = accents[seed % std::size(accents)];
    float floors = storeys(h);
    auto tile = [&](vec2 point) -> ApartmentTile & {
        auto key = glm::floor(point / ApartmentTile::size);
        return w.apartments[{int(key.x), int(key.y)}];
    };
    if (home && detail)
        tile(center).roofs.push_back({&lot, center, wall, seed});
    for (size_t i = 0; i < p.size(); i++) {
        vec2 a = p[i], b = p[(i + 1) % p.size()];
        // Local +Z must face out, even on a re-entrant edge.
        if (signedArea > 0)
            std::swap(a, b);
        float lengthAB = length(b - a);
        if (lengthAB < .02f)
            continue;
        vec2 axis = (b - a) / lengthAB;
        vec3 up(0, h, 0);
        unsigned side = hash32(seed + i);
        float room = float(side % 127);
        auto panel = [&](vec2 l, vec2 r, bool balcony) {
            float width = length(r - l);
            float rooms = balcony ? 1.f : max(1.f, roundf(width / 3.35f));
            Color c = !balcony && width < 5 && home ? trim : wall;
            vec3 u = xyz(l, 1), v = xyz(r, 1);
            w.face(u, v, v + up, u + up, c,
                   width < 1.75f ? Plaster
                   : balcony     ? Terrace
                                 : Wall,
                   {rooms, floors}, {room, 0});
            room += rooms;
        };
        if (!home || !detail || lengthAB < 6.4f || lengthAB > 49 || (lengthAB < 12 && side % 5 == 0)) {
            panel(a, b, false);
            continue;
        }
        bool pair = lengthAB >= 15 && seed % 4 != 0;
        float depth = 1.42f + .19f * (seed % 4);
        float span = min(pair ? lengthAB * .37f : lengthAB * .61f, 5.2f + .82f * (seed % 5));
        vec2 cursor = a;
        for (int j = 0; j <= int(pair); j++) {
            bool right = pair ? j == 1 : side % 2;
            vec2 l = right ? b - axis * span : a;
            vec2 r = right ? b : a + axis * span;
            if (!neighbours.clear(l + axis * .34f, r - axis * .34f, depth))
                continue;
            if (length(l - cursor) > .01f)
                panel(cursor, l, false);
            panel(l, r, true);
            tile((l + r) * .5f).stacks.push_back({l, r, h, depth, wall, trim, seed});
            cursor = r;
        }
        if (length(b - cursor) > .01f)
            panel(cursor, b, false);
    }
}

namespace {
void balcony(Mesh &m, const ApartmentTile::Stack &s, float width) {
    int floors = storeys(s.height);
    float rise = s.height / floors, d = s.depth, half = width * .5f - .28f;
    unsigned style = (s.seed / 11) % 4;
    Color fascia = style == 1 ? s.trim : ivory;
    Color guard = style == 0 ? s.wall : style == 1 ? 0x587077 : style == 2 ? 0x81999b : steel;
    // A vertical reveal, inset from both the wall corner and slab edge.
    float side = s.seed & 1 ? 1 : -1;
    unsigned stack = hash32(unsigned(int(s.a.x * 10)) * 467u + unsigned(int(s.a.y * 10)));
    float column = side * (half + .13f);
    m.box({column, 1 + s.height * .5f, .12f}, {.23, s.height + .24f, .33}, s.trim);
    if (style == 1)
        m.box({side * (half - .16f), 1 + (s.height + rise) * .5f, d * .46f},
              {.23, s.height - rise + .22f, d * .96f}, ivory);

    // Stone entrance threshold and an occasional planted box below the overhang.
    if (!inTraffic((s.a + s.b) * .5f, half + 1.5f)) {
        m.box({0, 1.063, .48}, {half * 1.78f, .17, 1.02}, 0xc7bba7, Stone);
        if (!m.compact && stack % 3 != 0) {
            vec3 p(side * (half - .93f), 1.29, 1.48);
            m.box(p, {1.76, .59, .72}, s.trim, Plaster);
            for (float dx : {-.55f, 0.f, .55f})
                m.oval(p + vec3(dx, .47, 0), {.45, .41, .38}, 0x576727, Leaf, 6, .18);
        }
    }
    float bevel = style == 2 ? .49f : 0.f;
    for (int floor = 1; floor <= floors; floor++) {
        float y = 1 + rise * floor;
        // Connect soffit, fascia and floor without a back face over the wall.
        float top = floor == floors ? y + .23f : y + .06f;
        float bottom = y - .17f;
        vec3 a(-half, bottom, -.035), b(-half, bottom, d - bevel);
        vec3 c(half, bottom, d - bevel), e(half, bottom, -.035);
        vec3 up(0, top - bottom, 0);
        auto edge = [&](vec3 l, vec3 r) { m.face(l, r, r + up, l + up, fascia); };
        m.face(a, e, c, b, 0xd1c7b8);
        m.face(a + up, b + up, c + up, e + up, ivory);
        edge(a, b);
        edge(c, e);
        if (bevel > 0) {
            vec3 l = b + vec3(bevel, 0, bevel), r = c + vec3(-bevel, 0, bevel);
            m.face(b, c, r, l, 0xd1c7b8);
            m.face(b + up, l + up, r + up, c + up, ivory);
            edge(b, l);
            edge(l, r);
            edge(r, c);
        } else
            edge(b, c);
        if (floor == floors)
            break;
        unsigned flat = hash32(stack + floor * 73);
        float x = half - .09f, z = d - .10f;
        bool enclosed = flat % 11 == 0;
        float high = enclosed ? y + rise - .17f : top + 1.04f;
        auto rail = [&](vec2 u, vec2 v) {
            float w = length(v - u);
            vec3 l = xyz(u, top), r = xyz(v, top), height(0, high - top, 0);
            m.face(l, r, r + height, l + height, enclosed ? 0x849699 : guard, Railing,
                   {max(1.f, roundf(w / 1.22f)), high - top}, {0, float(enclosed ? 4 : style) * 4});
        };
        float front = x - bevel;
        rail({-front, z}, {front, z});
        rail({-x, 0}, {-x, z - bevel});
        rail({x, z - bevel}, {x, 0});
        if (bevel > 0) {
            rail({-x, z - bevel}, {-front, z});
            rail({front, z}, {x, z - bevel});
        }
        m.box({0, top + 1.045f, z}, {2 * front + .09f, .064, .084}, steel, Metal);
        if (enclosed)
            continue;

        // Split air conditioner, terracotta planter and retractable sun shade.
        if (!m.compact && (flat >> 4) % 4 == 0) {
            vec3 p(-side * (half - .55f), y + rise - .69f, .21);
            m.box(p, {.85, .59, .40}, 0xe9e7dd);
            p.x += .12f;
            m.rod(p + vec3(0, 0, .20), p + vec3(0, 0, .23), .225, 0x686b66, Metal, 10);
        }
        if (!m.compact && (flat >> 8) % 5 == 0) {
            vec3 p(-side * (x - .61f), top + .29f, z - .44f);
            m.tube(p, .19, .58, 0xb56847, Flat, 6, .295);
            m.oval(p + vec3(0, .73, 0), {.39, .65, .35}, 0x496425, Leaf, 6, .29);
            if (flat & 2)
                m.oval(p + vec3(.12, .94, .11), {.32, .29, .27}, 0xca4770, Leaf, 6, .35);
        }
        if ((flat >> 12) % 8 == 0) {
            float h = y + rise - .23f;
            vec3 left(-x, h, d - .24f), right(x, h, d - .24f), drop(0, -.59, .74);
            Color fabric = flat & 1 ? 0xb05332 : 0x3f827a;
            m.face(left, right, right + drop, left + drop, fabric, Awning);
            m.face(left + drop, right + drop, right + drop - vec3(0, .16, 0), left + drop - vec3(0, .16, 0),
                   fabric, Awning);
        }
    }
}

void roofDetail(Mesh &m, const ApartmentTile::RoofPlan &r) {
    const Lot &lot = *r.lot;
    float y = 1 + lot.height;
    vec2 a = lot.points.back();
    for (vec2 b : lot.points) {
        m.along(a, b, [&](float length) {
            if (length > .34f)
                m.box({0, y + .24f, 0}, {length - .06f, .54, .19}, r.wall);
        });
        a = b;
    }
    if (!inside(lot, r.center, 2.85f))
        return;
    m.box(xyz(r.center, y + 1.12f), {3.6, 2.31, 3.4}, r.wall, Plaster);
    m.box(xyz(r.center, y + 2.35f), {3.98, .20, 3.78}, ivory);
    // South-facing solar hot-water collectors with horizontal header tanks.
    int collectors = m.compact ? 1 + int(r.seed % 2) : 2 + int(r.seed % 4);
    for (int j = 0; j < collectors; j++) {
        vec2 base = r.center + vec2((j - 1) * 2.12f, 4.1f);
        if (!inside(lot, base, 1.53f))
            continue;
        vec3 p = xyz(base, y + 1.52f) - vec3(0, 0, .68);
        m.rod(p - vec3(.91, 0, 0), p + vec3(.91, 0, 0), .34, 0xd8d6ce, Metal, 8);
        for (float x : {-.67f, .67f})
            m.box(p + vec3(x, -.73, 0), {.065, 1.5, .075}, steel);
        m.at(tr(p + vec3(0, -.76, .85)) * rot(.62, {1, 0, 0}),
             [&] { m.box({}, {1.72, .12, 1.88}, 0x263e51, Glass); });
    }
}
} // namespace

void ApartmentTile::build(Mesh &mesh) const {
    // Mesh::oval uses the scene RNG for leaf clusters. Visiting another
    // district and returning must reproduce the exact same geometry.
    auto saved = rng;
    for (auto &s : stacks) {
        rng.seed(s.seed);
        mesh.along(s.a, s.b, [&](float width) { balcony(mesh, s, width); });
    }
    rng = saved;
    for (auto &r : roofs)
        roofDetail(mesh, r);
}
