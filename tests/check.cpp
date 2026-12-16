#include "apartments.hpp"
#include "traffic.hpp"
#include <zlib.h>

namespace {
void ocean() {
    Ocean sea;
    const vec2 p(805, 281);
    float maximum = 0, error = 0;
    FloatBody boat;
    sea.strength = 1.65f;
    for (int i = 0; i < 7200; ++i) {
        float t = i / 60.f;
        vec3 d = sea.displacement(p, t);
        float y = sea.surface(p + xz(d), t);
        error = max(error, abs(y - d.y));
        maximum = max(maximum, abs(y));
        boat.step(sea, p, {0, 1}, 12, 2, t, 1.f / 60);
        require(length(boat.state) < 5 && length(boat.velocity) < 10, "Unstable hull");
    }
    std::cout << "Peak displacement " << maximum << " m, max inverse error " << error << " m\n";
    require(error < .06f && maximum > 2.f, "Invalid wave or inverse solution");
    require(sea.exposure({0, 0}) < .2f && sea.exposure(p) > 1.6f, "Bad harbour shielding");
    sea.target = .25f;
    for (int i = 0; i < 300; ++i)
        sea.update(1.f / 60);
    require(abs(sea.strength - .25f) < .001f, "Sea state did not settle");
    for (auto r : routes)
        for (float s = 0; s < r.lap(); s += .15f) {
            vec3 q = r.at(s), end = r.at(s + .1f);
            vec2 forward(sinf(q.z), cosf(q.z));
            require(r.clearance(vec2(q)) < .002f, "Vehicle left route");
            require(length(vec2(end - q) - forward * .1f) < .003f, "Heading or motion discontinuity");
        }
}

void checkMap(const char *file, bool island) {
    auto f = gzopen(file, "rb");
    require(f, string("Build the web data before testing ") + file);
    vector<unsigned char> bytes(16 << 20);
    int n = gzread(f, bytes.data(), bytes.size());
    require(n > 0 && gzeof(f) && gzclose(f) == Z_OK, "Bad map archive");
    bytes.resize(n);
    World w;
    w.data.load(bytes, w.sea);
    require(w.sea.island == island, "Wrong map");
    require(w.sea.shore(island ? vec2(-100, -148) : vec2(-80, 550)) > 42, "Missing open sea");
    require(w.sea.shore(island ? vec2(0) : towerOrigin) < 1, "Land mask");
    // The road network is level. Test the DEM between nodes as well as at
    // junctions, and count the full-width faces emitted by the road builder.
    size_t segments = 0, strips = 0, stones = 0;
    for (const auto &road : w.data.roads) {
        for (size_t i = 1; i < road.path.size(); ++i) {
            auto a = road.path[i - 1], b = road.path[i];
            if (length(b - a) < .001f)
                continue;
            if (!(road.flags & 1))
                ++segments;
            int steps = 1 + int(length(b - a) / 16);
            for (int j = 0; j <= steps; ++j)
                require(w.ground(mix(a, b, float(j) / steps)) <= 1.01f, "Road below terrain");
        }
    }
    size_t triangles = 0, blocked = 0;
    w.submit = [&](const Mesh &mesh, Bounds bounds) {
        bool forum = !island && bounds.center == forumOrigin;
        bool soli = !island && bounds.center == ruinsOrigin;
        for (auto idx : mesh.idx)
            if (idx >= mesh.v.size())
                throw std::runtime_error("Missing vertex");
        triangles += mesh.idx.size() / 3;
        for (const auto &v : mesh.v) {
            if (!std::isfinite(dot(v.p, v.p) + dot(v.n, v.n) + dot(v.uv, v.uv)) ||
                v.bone >= mesh.anim.size())
                throw std::runtime_error("Invalid vertex");
            if (forum && !v.bone && v.p.y > 16.5f && v.m == CarGlass)
                throw std::runtime_error("Parked car on Forum roof");
            if (soli && v.m == Limestone)
                ++stones;
            // Only the first vertex of each asphalt strip has UV (0,0).
            if (v.m == Road && abs(v.p.y - 1.08f) < .00001f && v.uv == vec2(0))
                ++strips;
            if (!island && !v.bone && v.p.y > 1.21 && v.p.y < 2.88 && inTraffic(xz(v.p), -.10f)) {
                if (++blocked < 5)
                    std::cerr << "Lane conflict at " << v.p.x << " " << v.p.z << " y " << v.p.y
                              << " material " << v.m << "\n";
            }
        }
    };
    w.build();
    std::cout << strips << " road strips for " << segments << " mapped segments\n";
    require(strips == segments, "Mapped road segments missing");
    if (!island)
        require(stones > 0, "Soli stonework missing");
    size_t stacks = 0;
    for (const auto &[key, tile] : w.apartments) {
        stacks += tile.stacks.size();
        if (length(ApartmentTile::center(key) - vec2(1156, -778)) < 235) {
            Mesh detail;
            tile.build(detail);
            w.submit(detail, {});
        }
    }
    require(stacks > (island ? 0u : 10000u), "Missing apartment coverage");
    std::cout << stacks << " balcony stacks in " << w.apartments.size() << " tiles\n";
    require(w.wakes.size() == (island ? 2 : 1), "Wrong number of boat trails");
    if (!island) {
        vec3 eye = xyz(towerOrigin, 300);
        vec3 stop = w.slide(eye, vec3(0, -290, 0));
        require(stop.y > 167 && stop.y < 179, "Flew through Mertim");

        // Follow the pedestrian bridge, turn across the landing and enter on both levels.
        auto forumPoint = [](float x, float y, float z) {
            return xyz(forumOrigin) + vec3(rot(PI / 4) * vec4(x, y, z, 1));
        };
        vec3 position = forumPoint(-34, 8, 7);
        auto flyTo = [&](vec3 target) {
            position = w.slide(position, target - position);
            require(length(position - target) < .02f, "Blocked Forum access");
        };
        flyTo(forumPoint(-23, 8, -53));
        flyTo(forumPoint(-22, 8, -80));
        flyTo(forumPoint(-16, 8, -81));
        flyTo(forumPoint(-16, 8, -98));
        position = forumPoint(-16, 3, -45);
        flyTo(forumPoint(-16, 3, -98));
        require(w.slide(position, {0, 35, 0}).y < 22, "Open atrium roof");

        auto saya = [](float x, float y, float z) { return xyz(sayaOrigin) + sayaPoint({x, y, z}); };
        position = saya(62, 3, 30);
        auto enter = [&](vec3 target) {
            position = w.slide(position, target - position);
            require(length(position - target) < .02f, "Blocked Sayapark passage");
        };
        enter(saya(15, 3, 30));
        enter(saya(15, 3, 0));
        enter(saya(15, 13, 0));
        enter(saya(15, 13, -11));
        require(w.slide(position, {0, 20, 0}).y < 19, "Missing Sayapark roof");
        position = saya(-23, 3, 50);
        enter(saya(-23, 3, 7));
        enter(saya(-23, 8, 7));
        enter(saya(-23, 8, 14));
    }
    std::cout << file << "  " << triangles << " triangles, " << w.vehicles.size() << " cars, "
              << w.pedestrians << " people, " << blocked << " obstacles\n";
    require(triangles > 10000 && !blocked, "Invalid scene or occupied lanes");
    require(island ? w.vehicles.empty() : w.vehicles.size() >= 70, "Traffic count");
    w.sea.target = 1.65f;
    for (int i = 0; i < 180; ++i) {
        w.tick(1.f / 30);
        if (i % 15)
            continue;
        for (auto &fn : w.anim) {
            auto m = fn(w.clock);
            for (int j = 0; j < 4; j++)
                if (!std::isfinite(dot(m[j], m[j])))
                    throw std::runtime_error("Invalid pose");
        }
    }
    require(abs(w.clock - 6.) < .001, "Clock drift");
    bool rejected = false;
    try {
        Data bad;
        Ocean o;
        bad.load(std::span(bytes).first(n - 1), o);
    } catch (const std::runtime_error &) {
        rejected = true;
    }
    require(rejected, "Accepted truncated map");

    // Verify the compact phone profile keeps valid geometry, collision and landmarks.
    World c;
    c.compact = true;
    c.data.load(bytes, c.sea);
    size_t compactTris = 0, compactBlocked = 0, compactStones = 0;
    c.submit = [&](const Mesh &mesh, Bounds bounds) {
        bool forum = !island && bounds.center == forumOrigin;
        bool soli = !island && bounds.center == ruinsOrigin;
        for (auto idx : mesh.idx)
            if (idx >= mesh.v.size())
                throw std::runtime_error("Missing compact vertex");
        compactTris += mesh.idx.size() / 3;
        for (const auto &v : mesh.v) {
            if (!std::isfinite(dot(v.p, v.p) + dot(v.n, v.n) + dot(v.uv, v.uv)) ||
                v.bone >= mesh.anim.size())
                throw std::runtime_error("Invalid compact vertex");
            if (forum && !v.bone && v.p.y > 16.5f && v.m == CarGlass)
                throw std::runtime_error("Parked car on compact Forum roof");
            if (soli && v.m == Limestone)
                ++compactStones;
            if (!island && !v.bone && v.p.y > 1.21 && v.p.y < 2.88 && inTraffic(xz(v.p), -.10f))
                ++compactBlocked;
        }
    };
    c.build();
    size_t compactStacks = 0;
    for (const auto &[key, tile] : c.apartments) {
        compactStacks += tile.stacks.size();
        if (length(ApartmentTile::center(key) - vec2(1156, -778)) < 170) {
            Mesh detail;
            detail.compact = true;
            tile.build(detail);
            c.submit(detail, {});
        }
    }
    std::cout << file << " (compact)  " << compactTris << " triangles, " << c.vehicles.size() << " cars, "
              << c.pedestrians << " people, " << compactStacks << " stacks\n";
    require(compactTris > 10000 && !compactBlocked, "Invalid compact scene");
    require(compactTris < (island ? triangles * 3 / 4 : triangles / 2), "Compact scene too large");
    require(compactStacks > 0, "Missing compact apartment coverage");
    require(c.wakes.size() == (island ? 2 : 1), "Wrong compact boat trails");
    if (!island) {
        require(compactStones > 0, "Compact Soli stonework missing");
        vec3 stop = c.slide(xyz(towerOrigin, 300), vec3(0, -290, 0));
        require(stop.y > 167 && stop.y < 179, "Flew through compact Mertim");
        auto forumPoint = [](float x, float y, float z) {
            return xyz(forumOrigin) + vec3(rot(PI / 4) * vec4(x, y, z, 1));
        };
        vec3 position = forumPoint(-34, 8, 7);
        for (vec3 target : {forumPoint(-23, 8, -53), forumPoint(-22, 8, -80), forumPoint(-16, 8, -81),
                            forumPoint(-16, 8, -98)}) {
            position = c.slide(position, target - position);
            require(length(position - target) < .02f, "Blocked compact Forum access");
        }
        require(c.slide(position, {0, 35, 0}).y < 22, "Open compact atrium roof");
        auto saya = [](float x, float y, float z) { return xyz(sayaOrigin) + sayaPoint({x, y, z}); };
        position = saya(62, 3, 30);
        for (vec3 target : {saya(15, 3, 30), saya(15, 3, 0), saya(15, 13, 0), saya(15, 13, -11)}) {
            position = c.slide(position, target - position);
            require(length(position - target) < .02f, "Blocked compact Sayapark passage");
        }
        require(c.slide(position, {0, 20, 0}).y < 19, "Missing compact Sayapark roof");
    }
    c.tick(1.f / 30);
    for (auto &fn : c.anim) {
        auto m = fn(c.clock);
        for (int j = 0; j < 4; j++)
            if (!std::isfinite(dot(m[j], m[j])))
                throw std::runtime_error("Invalid compact pose");
    }
}

void apartments() {
    Lot lot{{{0, 0}, {20, 0}, {20, 14}, {0, 14}}, {0, 1, 2, 0, 2, 3}, 12.48f};
    Lot next{{{-1, -8}, {21, -8}, {21, -2}, {-1, -2}}, {}, 10};
    Footprints neighbours;
    neighbours.insert(lot);
    neighbours.insert(next);
    for (float area : {280.f, -280.f}) {
        World w;
        apartment(w, neighbours, lot, {10, 7}, area, 0xffffff, 0x999999, 5);
        TileKey key{0, 0};
        const auto &tile = w.apartments.at(key);
        int south = 0;
        for (const auto &s : tile.stacks) {
            vec2 outward = perp(normalize(s.b - s.a));
            require(dot(outward, s.a - vec2(10, 7)) > 0, "Inward balcony");
            require(outward.y >= 0, "Balcony in narrow gap");
            if (outward.y > .9f)
                ++south;
        }
        require(south == 2, "Missing paired balconies");
        Mesh first, second;
        tile.build(first);
        tile.build(second);
        require(first.idx == second.idx && first.v.size() == second.v.size(), "Unstable tile topology");
        int rail = 0;
        for (size_t i = 0; i < first.v.size(); i++) {
            const auto &v = first.v[i];
            require(v.p == second.v[i].p && v.c == second.v[i].c, "Tile changed after reloading");
            if (v.m == Railing && v.p.z > 15.f)
                ++rail;
        }
        require(rail >= 24, "Missing projecting balcony rails");
        vec3 eye(3, 6.3, 15);
        vec3 down(0, -3, 0);
        for (auto *detail : {&first, &second}) {
            World::collectBarriers(*detail, w.apartmentBarriers[key]);
            require(abs(w.slide(eye, down).y - 4.76f) < .01f, "Flew through balcony");
            w.apartmentBarriers.erase(key);
            require(w.slide(eye, down) == eye + down, "Unloaded balcony blocked camera");
        }
        std::reverse(lot.points.begin(), lot.points.end());
    }
}

void collision() {
    World w;
    w.box({0, 20, 0}, {100, 40, 4}, 0xffffff);
    w.addBarriers();
    auto stop = w.slide({-13, 10, 90}, {20, 1, -140});
    require(abs(stop.z - 2.58f) < .001f && abs(stop.x - 7) < .001f, "Wall slide");
    auto exit = w.slide(stop, {0, 0, 20});
    require(exit.z > 22, "Camera trapped");
}
void traffic() {
    World w;
    w.submit = [](const Mesh &, Bounds) {};
    w.traffic();
    vector<vec2> last(w.vehicles.size());
    for (int tick = 0; tick < 60 * 150; ++tick) {
        w.tick(1.f / 60);
        for (size_t i = 0; i < last.size(); ++i) {
            auto m = w.anim[w.vehicles[i]](w.clock);
            vec2 p = xz(vec3(m[3]));
            if (tick && !(length(p - last[i]) < .25f))
                throw std::runtime_error("Car discontinuity");
            for (size_t j = 0; j < i; j++) {
                vec2 d = p - last[j];
                if (dot(d, d) < 25)
                    throw std::runtime_error("Cars overlapping");
            }
            last[i] = p;
        }
    }
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc == 3)
            checkMap(argv[1], string(argv[2]) == "island");
        else {
            ocean();
            apartments();
            collision();
            traffic();
        }
    } catch (const std::exception &e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
