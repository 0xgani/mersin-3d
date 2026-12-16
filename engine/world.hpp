#pragma once
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "ocean.hpp"
#include <map>
#include <span>
#include <cstring>
#include <array>
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <functional>
#include <iostream>
#include <memory>
#include <random>
#include <stdexcept>
#include <string>
#include <vector>
using glm::cross;
using glm::dot;
using glm::length;
using glm::mat4;
using glm::mix;
using glm::normalize;
using glm::vec2;
using glm::vec3;
using glm::vec4;
using std::abs;
using std::clamp;
using std::max;
using std::min;
using std::string;
using std::vector;
using Color = uint32_t;

constexpr float PI = 3.14159265f, TAU = 2 * PI;
inline vec3 xyz(vec2 p, float y = 0) {
    return {p.x, y, p.y};
}
inline vec2 xz(vec3 p) {
    return {p.x, p.z};
}
inline vec2 perp(vec2 d) {
    return {-d.y, d.x};
}
inline vec3 norm(vec3 v) {
    return dot(v, v) < 1e-14f ? vec3(0, 1, 0) : normalize(v);
}
inline mat4 tr(vec3 p) {
    return glm::translate(mat4(1), p);
}
inline mat4 rot(float a, vec3 axis = {0, 1, 0}) {
    return glm::rotate(mat4(1), a, axis);
}
inline mat4 pose(vec3 p, float a = 0) {
    return tr(p) * rot(a);
}
inline mat4 size3(vec3 s) {
    return glm::scale(mat4(1), s);
}
inline float smooth(float a, float b, float x) {
    float u = clamp((x - a) / (b - a), 0.f, 1.f);
    return u * u * (3 - 2 * u);
}
inline float sq(float a) {
    return a * a;
}
inline void require(bool ok, string error) {
    if (!ok)
        throw std::runtime_error(error);
}
inline thread_local std::mt19937 rng(403);
inline float rnd(float a = 0, float b = 1) {
    return a + (b - a) * (rng() >> 8) * (1.f / 16777216);
}
inline Color pick(std::initializer_list<Color> colors) {
    return colors.begin()[rng() % colors.size()];
}
inline Color tint(Color c, float k) {
    Color r = 0;
    for (int shift : {0, 8, 16})
        r |= Color(min(255.f, ((c >> shift) & 255) * k)) << shift;
    return r;
}
enum Material {
    Flat,
    Rock,
    Paving,
    Stone,
    Brick,
    Plaster,
    Bark,
    Gravel,
    Glass = 9,
    Metal,
    Light,
    Wall,
    Road,
    Leaf,
    Ground,
    Paint = 18,
    Grass,
    Letter,
    Tile,
    Roof,
    Pane,
    Glow,
    Trunk = 26,
    Branch,
    Cloth,
    Skin,
    CarGlass,
    Skylight,
    LedMesh,
    Marble,
    Terrace,
    Railing,
    Awning,
    Limestone
};
struct Lot {
    vector<vec2> points;
    vector<unsigned short> triangles;
    float height{};
    unsigned id{};
};
struct RoadLine {
    vector<vec2> path;
    float width;
    unsigned char flags;
};
struct Data {
    vector<Lot> land, buildings, parks, forum;
    vector<RoadLine> roads;
    vector<vector<vec2>> piers;
    vector<vec2> shore, outer, inner;
    vector<unsigned char> heights;
    vector<unsigned short> terrain;
    void load(std::span<const unsigned char> bytes, Ocean &water);
};
struct Vertex {
    vec3 p, n;
    vec2 uv;
    Color c;
    unsigned short m, bone;
};
using Motion = std::function<mat4(float)>;
struct Mesh {
    Ocean sea;
    struct Wake {
        vec2 center;
        float turnRadius, speed, length, halfBeam;
    };
    vector<Wake> wakes;
    vector<std::function<void(float, float)>> physics;
    vector<string> signs;
    int labelIndex(const string &text);
    vector<Vertex> v;
    vector<unsigned> idx;
#ifdef MERSIN_TESTING
    size_t pedestrians = 0;
    vector<size_t> vehicles;
#endif
    vector<Motion> anim{[](float) { return mat4(1); }};
    mat4 model{1};
    unsigned short bone = 0;
    bool compact = false;
    template <class F> void at(mat4 m, F f) {
        auto old = model;
        model *= m;
        f();
        model = old;
    }
    template <class F> void move(Motion motion, F build) {
        auto old = model;
        auto k = bone;
        auto parent = anim[bone];
        require(anim.size() < 65535, "Motion buffer full");
        bone = anim.size();
        anim.push_back([=](float t) { return parent(t) * old * motion(t); });
        model = mat4(1);
        build();
        model = old;
        bone = k;
    }
    template <class F> void along(vec2 a, vec2 b, F f) {
        vec2 d = b - a;
        if (length(d) < .001f)
            return;
        at(pose(xyz((a + b) * .5f), -atan2f(d.y, d.x)), [&] { f(length(d)); });
    }
    unsigned vertex(vec3 p, vec3 n, vec2 uv, Color c, int m);
    void face(vec3 a, vec3 b, vec3 c, vec3 d, Color color, int m = Flat, vec2 span = {0, 0},
              vec2 uv0 = {0, 0});
    void box(vec3 center, vec3 dims, Color c, int m = Flat);
    void rod(vec3 a, vec3 b, float r, Color c, int m = Flat, int n = 10, float end = -1);
    void tube(vec3 p, float r, float h, Color c, int m = Flat, int n = 16, float end = -1);
    void oval(vec3 p, vec3 radius, Color c, int m = Flat, int n = 10, float noise = 0);
    void slab(const Lot &polygon, float base, float top, Color c, int m = Flat, int side = Flat,
              Color wall = 0);
    void sign(string label, vec3 center, float w, float h, Color color = 0xfff8da);
    void palm(vec3 p, float h, bool close = true);
    void tree(vec3 p, float h, bool detailed = true);
    void person(vec3 p, float yaw, float speed = 1.2f, float scale = 1);
    void car(vec3 p, float yaw, Color c, std::function<float(float)> distance = {}, int style = 0,
             Motion chassis = {});
};
// Keep lightweight floor plans for the entire city. Only nearby tiles need
// the projecting slabs, railings, awnings and rooftop equipment.
using TileKey = std::pair<int, int>;
struct ApartmentTile {
    static constexpr float size = 112;
    struct Stack {
        vec2 a, b;
        float height, depth;
        Color wall, trim;
        unsigned seed;
    };
    struct RoofPlan {
        const Lot *lot;
        vec2 center;
        Color wall;
        unsigned seed;
    };
    vector<Stack> stacks;
    vector<RoofPlan> roofs;
    void build(Mesh &mesh) const;
    static vec2 center(TileKey key) { return vec2(key.first + .5f, key.second + .5f) * size; }
};
struct Bounds {
    vec2 center;
    float radius, reach;
};
vec3 sailCourse(float time);
struct World : Mesh {
    Data data;
    struct Barrier {
        vec3 a, ab, ac;
    };
    using BarrierGrid = std::map<TileKey, vector<Barrier>>;
    BarrierGrid barriers;
    std::map<TileKey, ApartmentTile> apartments;
    std::map<TileKey, BarrierGrid> apartmentBarriers;
    static void collectBarriers(const Mesh &mesh, BarrierGrid &grid);
    void addBarriers();
    vec3 slide(vec3 point, vec3 motion) const;
    std::function<void(const Mesh &, Bounds)> submit;
    void flush(vec2 center = {}, float r = 30000, float reach = 40000);
    void build();
    void city();
    void port();
    void castle();
    void tower();
    void forum();
    void saya();
    void mosque();
    void ruins();
    void traffic();
    float ground(vec2 p) const;
    void tick(float dt);
    double clock = 0, accumulator = 0;
};
constexpr vec2 towerOrigin(4814.41f, -3736.7f), forumOrigin(1694.27f, -1587.01f),
    sayaOrigin(-1462.43f, 221.96f), ruinsOrigin(-2794.66f, 2885.48f), mosqueOrigin(2799.12f, -1387.25f);

// Sayapark axes follow Hüseyin Okan Merzeci Bulvarı (+x) and face it (+z).
constexpr float sayaYaw = PI + .615f;
inline vec3 sayaPoint(vec3 p) {
    return vec3(rot(sayaYaw) * vec4(p, 1));
}
