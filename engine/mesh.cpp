#include "world.hpp"

unsigned Mesh::vertex(vec3 p, vec3 n, vec2 uv, Color c, int m) {
    v.push_back({vec3(model * vec4(p, 1)), norm(glm::mat3(model) * n), uv, c, (unsigned short)m, bone});
    return v.size() - 1;
}
void Mesh::face(vec3 a, vec3 b, vec3 c, vec3 d, Color color, int m, vec2 span, vec2 uv0) {
    vec3 n = norm(cross(b - a, d - a));
    if (!span.x)
        span = {length(b - a), length(d - a)};
    unsigned k = vertex(a, n, uv0, color, m);
    vertex(b, n, uv0 + vec2(span.x, 0), color, m);
    vertex(c, n, uv0 + span, color, m);
    vertex(d, n, uv0 + vec2(0, span.y), color, m);
    idx.insert(idx.end(), {k, k + 1, k + 2, k, k + 2, k + 3});
}
void Mesh::box(vec3 p, vec3 dims, Color c, int m) {
    vec3 l = p - dims * .5f, u = p + dims * .5f;
    vec3 a(l.x, l.y, u.z), b(u.x, l.y, u.z), d(u.x, l.y, l.z), y(0, dims.y, 0);
    face(a, b, b + y, a + y, c, m);
    face(b, d, d + y, b + y, c, m);
    face(d, l, l + y, d + y, c, m);
    face(l, a, a + y, l + y, c, m);
    face(a + y, b + y, d + y, l + y, c, m);
    face(l, d, b, a, c, m);
}
void Mesh::rod(vec3 a, vec3 b, float r, Color c, int m, int n, float end) {
    if (compact && n > 6)
        n = n == 8 ? 8 : max(6, min(12, n / 2));
    if (end < 0)
        end = r;
    float h = length(b - a);
    if (h < .0001f)
        return;
    vec3 axis = (b - a) / h, x = norm(cross(axis, abs(axis.z) < .9f ? vec3(0, 0, 1) : vec3(1, 0, 0))),
         z = cross(x, axis);
    unsigned bot = vertex(a, -axis, {}, c, m), top = vertex(b, axis, {}, c, m);
    for (int j = 0; j <= n; j++) {
        float t = float(j) / n;
        vec3 radial = x * cosf(t * TAU) + z * sinf(t * TAU);
        vec3 normal = norm(radial * h + axis * (r - end)), p = a + radial * r, q = b + radial * end;
        unsigned k = vertex(p, normal, {t * TAU * r, 0}, c, m);
        vertex(q, normal, {t * TAU * r, h}, c, m);
        if (j)
            idx.insert(idx.end(), {k - 2, k - 1, k, k, k - 1, k + 1, bot, k - 2, k, top, k + 1, k - 1});
    }
}
void Mesh::tube(vec3 p, float r, float h, Color c, int m, int n, float end) {
    vec3 y(0, h * .5f, 0);
    rod(p - y, p + y, r, c, m, n, end);
}
void Mesh::oval(vec3 p, vec3 r, Color c, int m, int n, float noise) {
    if (compact)
        n = max(4, min(14, (n + 1) / 2));
    int rows = n / 2 + 1;
    for (int i = 0; i <= rows; i++) {
        float a = PI * (float(i) / rows - .5f);
        float first = rnd(-1, 1);
        for (int j = 0; j <= n; j++) {
            float b = TAU * j / n;
            vec3 d(cosf(a) * cosf(b), sinf(a), cosf(a) * sinf(b));
            float t = (j == 0 || j == n || i == 0 || i == rows) ? first : rnd(-1, 1);
            vec3 q = p + r * d * (1 + t * noise);
            unsigned k = vertex(q, norm(d / r + d * t * noise), {b * r.x, (a + PI / 2) * r.y}, c, m);
            if (i && j) {
                unsigned u = k - n - 1;
                idx.insert(idx.end(), {k - 1, k, u, u, k - 1, u - 1});
            }
        }
    }
}
void Mesh::slab(const Lot &poly, float base, float top, Color c, int m, int side, Color wall) {
    auto &points = poly.points;
    unsigned start = v.size();
    for (auto &p : points)
        vertex(xyz(p, top), {0, 1, 0}, p, c, m);
    for (auto &k : poly.triangles)
        idx.push_back(start + k);
    if (top == base)
        return;
    vec3 y(0, top - base, 0);
    for (unsigned i = 0; i < points.size(); i++) {
        vec3 a = xyz(points[i], base), b = xyz(points[(i + 1) % points.size()], base);
        face(a, b, b + y, a + y, wall ? wall : c, side);
    }
}
void Mesh::sign(string text, vec3 p, float w, float h, Color c) {
    vec3 x(w * .5f, 0, 0), y(0, h * .5f, 0);
    face(p - x - y, p + x - y, p + x + y, p - x + y, c, Letter, {1, 1}, {0, float(labelIndex(text))});
}

int Mesh::labelIndex(const string &s) {
    auto it = std::find(signs.begin(), signs.end(), s);
    if (it == signs.end()) {
        signs.push_back(s);
        return signs.size() - 1;
    }
    return it - signs.begin();
}
namespace {
struct Input {
    std::span<const unsigned char> bytes;
    template <class T> T read() {
        require(bytes.size() >= sizeof(T), "Incomplete map");
        T value;
        std::memcpy(&value, bytes.data(), sizeof(T));
        bytes = bytes.subspan(sizeof(T));
        return value;
    }
    template <class T> void block(vector<T> &result, size_t count) {
        require(count <= bytes.size() / sizeof(T), "Incomplete raster");
        result.resize(count);
        if (count)
            std::memcpy(result.data(), bytes.data(), count * sizeof(T));
        bytes = bytes.subspan(count * sizeof(T));
    }
    template <class T, class Fn> void many(vector<T> &out, Fn fn) {
        unsigned n = read<unsigned>();
        require(n < 100000, "Invalid map count");
        out.resize(n);
        for (auto &value : out)
            fn(value);
    }
    void line(vector<vec2> &points) {
        points.resize(read<uint16_t>());
        for (auto &p : points) {
            p.x = read<int>() * .1f;
            p.y = read<int>() * .1f;
        }
    }
    void polygon(Lot &p) {
        line(p.points);
        block(p.triangles, read<unsigned>());
        for (auto j : p.triangles)
            if (j >= p.points.size())
                throw std::runtime_error("Invalid polygon");
    }
};
} // namespace
void Data::load(std::span<const unsigned char> bytes, Ocean &water) {
    Input in{bytes};
    require(in.read<unsigned>() == 0x3253524d, "Wrong map version");
    water.island = in.read<uint8_t>();
    auto building = [&](Lot &lot) {
        in.polygon(lot);
        lot.height = in.read<float>();
        lot.id = in.read<unsigned>();
    };
    in.many(land, [&](Lot &p) { in.polygon(p); });
    in.many(buildings, building);
    in.many(roads, [&](RoadLine &r) {
        in.line(r.path);
        r.width = in.read<float>();
        r.flags = in.read<unsigned char>();
    });
    in.many(parks, [&](Lot &park) { in.polygon(park); });
    if (water.island) {
        in.line(outer);
        in.line(inner);
        require(land.size() == 2, "Missing island");
    } else {
        in.line(shore);
        in.many(piers, [&](vector<vec2> &pts) {
            in.line(pts);
            require(pts.size() >= 2, "Invalid pier");
        });
        in.many(forum, building);
        in.block(heights, 512 * 410);
        in.block(terrain, 321 * 257);
        require(land.size() == 1, "Missing mainland");
    }
    water.width = in.read<uint16_t>();
    water.height = in.read<uint16_t>();
    water.origin.x = in.read<float>();
    water.origin.y = in.read<float>();
    water.spacing = in.read<float>();
    require(water.spacing > 0 && water.width <= 4096 && water.height <= 4096, "Invalid coast");
    in.block(water.distance, water.width * water.height);
    require(in.bytes.empty(), "Map layout mismatch");
}

void World::flush(vec2 center, float radius, float reach) {
    addBarriers();
    if (!idx.empty())
        submit(*this, {center, radius, reach});
    v.clear();
    idx.clear();
}

void World::build() {
    rng.seed(2233);
    city();
    if (sea.island) {
        castle();
        flush({}, 185, 3500);
    } else {
        auto make = [&](vec2 center, float radius, float reach, auto fn) {
            at(tr(xyz(center)), [&] { (this->*fn)(); });
            flush(center, radius, reach);
        };
        make({}, 680, 1850, &World::port);
        make(towerOrigin, 195, 14000, &World::tower);
        make(forumOrigin, 240, 2100, &World::forum);
        make(sayaOrigin, 245, 2400, &World::saya);
        make(mosqueOrigin, 175, 8500, &World::mosque);
        make(ruinsOrigin, 160, 1300, &World::ruins);
    }
    traffic();
    v = {};
    idx = {};
    if (compact) {
        data.land = {};
        data.roads = {};
        data.parks = {};
        data.piers = {};
        data.shore = {};
        data.outer = {};
        data.inner = {};
        data.heights = {};
        data.forum = {};
    }
}
void World::tick(float dt) {
    constexpr double step = 1. / 60.;
    accumulator += dt;
    while (accumulator >= step) {
        clock += step;
        sea.update(step);
        for (auto &fn : physics)
            fn(float(clock), step);
        accumulator -= step;
    }
}
