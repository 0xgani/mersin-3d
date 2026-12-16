#include "graphics.hpp"
#include <emscripten.h>
#include <emscripten/html5.h>
namespace {
Camera camera;
std::unique_ptr<World> world;
float wave = 1.f;
} // namespace
void Camera::place(int index, float t) {
    struct View {
        vec2 base;
        vec3 origin, aim;
    };
    const View views[] = {{{}, {1224, 44, -650}, {1484, 3, -821}},
                          {{}, {101, 14, 144}, {-76, 10, -45}},
                          {{}, {1790, 30, 46}, {2990, 40, -1610}},
                          {towerOrigin, {-22, 21, 188}, {0, 79, 0}},
                          {forumOrigin, {19, 39, 17}, {-47, 11, -44}},
                          {sayaOrigin, sayaPoint({96, 36, 104}), sayaPoint({36, 12, 34})},
                          {mosqueOrigin, {118, 78, -103}, {-6, 32, 1}},
                          {ruinsOrigin, {3.15, 2.85, 12.83}, {-4.07, 2.32, -.99}},
                          {{}, {}, {}},
                          {{}, {-100, 19, -148}, {-7, 5, -4}},
                          {{}, {77, 117, -74}, {-4, 1, 0}},
                          {forumOrigin, {15.56, 3.25, 55.15}, {-8.48, 6.85, 33.94}},
                          {{}, {-83, 2.45, -121}, {-7, 7, -4}},
                          {forumOrigin, {-80.61, 8.9, -54.45}, {-95.46, 8.5, -73.54}},
                          {forumOrigin, {224.15, 33, 140.71}, {86.27, 6, 103.24}},
                          {sayaOrigin, sayaPoint({64, 4.2, -17}), sayaPoint({68, 5.7, 22})},
                          {sayaOrigin, sayaPoint({37, 3.14, 27.6}), sayaPoint({10, 3.18, 27.6})},
                          {sayaOrigin, sayaPoint({-22, 8.35, 10}), sayaPoint({-5, 8.75, -3})},
                          {sayaOrigin, sayaPoint({-23, 12.99, -11.8}), sayaPoint({-10, 13.5, -13.3})},
                          {{}, {1156, 16, -778}, {1191, 15, -831}}};
    require(index >= 0 && size_t(index) < std::size(views), "Unknown place");
    auto view = views[index];
    atWaterline = index == 8 || index == 12;
    fov = index == 2 ? 22.f : 54.f;
    if (index == 8) {
        auto yacht = sailCourse(t);
        view.origin = xyz(vec2(yacht) + vec2(-42, 32), 2.1f);
        view.aim = xyz(vec2(yacht) + vec2(-5, -5), 6.f);
    }
    eye = view.origin + xyz(view.base);
    auto d = norm(view.aim - view.origin);
    yaw = atan2f(d.x, -d.z);
    pitch = asinf(d.y);
    velocity = {};
    axis = {};
    zoom = 0;
}
void Camera::look(float dx, float dy) {
    yaw += dx;
    pitch = clamp(pitch - dy, -1.53f, 1.53f);
}
void Camera::update(float dt, const World &region) {
    float speed = clamp(10 + eye.y * .54f, 11.f, 78.f) * (fast ? 5.f : 1.f);
    vec3 wish = axis.z * forward() + axis.x * vec3(cosf(yaw), 0, sinf(yaw)) + vec3(0, axis.y, 0);
    if (length(wish) > 1)
        wish = normalize(wish);
    velocity = mix(velocity, wish * speed, 1 - expf(-dt * 9));
    float dolly = zoom * (1 - expf(-dt * 10));
    zoom -= dolly;
    vec3 step = velocity * dt + forward() * dolly;
    eye = region.slide(eye, step);
    vec2 lower = region.sea.island ? vec2(-1100, -1150) : vec2(-4210, -6050);
    vec2 upper = region.sea.island ? vec2(1100, 1050) : vec2(7720, 4520);
    eye.x = clamp(eye.x, lower.x, upper.x);
    eye.z = clamp(eye.z, lower.y, upper.y);
    // A water-level view rides the swell until the pilot climbs away.
    // Use the same displaced surface as the hull probes, even in a trough.
    float d = region.sea.shore(xz(eye));
    float floor = region.ground(xz(eye)) + 1.76f;
    if (d > 1.f) {
        float water = region.sea.surface(xz(eye), float(region.clock));
        floor = mix(floor, water + 1.15f, smooth(1.f, 14.f, d));
        if (axis.y > 0.f || step.y > .01f)
            atWaterline = false;
        else if (eye.y <= floor)
            atWaterline = true;
        if (atWaterline && d > 14.f && axis.y == 0)
            eye.y = mix(eye.y, 2.05f + water * .72f, 1.f - expf(-dt * 4.2f));
    } else {
        atWaterline = false;
    }
    eye.y = clamp(eye.y, floor, region.sea.island ? 540.f : 1070.f);
}
extern "C" {
EMSCRIPTEN_KEEPALIVE void initEngine(int qualityTier, int deferTextures) {
    EmscriptenWebGLContextAttributes a;
    emscripten_webgl_init_context_attributes(&a);
    a.majorVersion = 2;
    a.antialias = qualityTier < 2;
    a.alpha = false;
    a.depth = true;
    auto ctx = emscripten_webgl_create_context("#world", &a);
    require(ctx > 0 && emscripten_webgl_make_context_current(ctx) == EMSCRIPTEN_RESULT_SUCCESS,
            "WebGL 2 unavailable");
    setup(qualityTier, deferTextures != 0);
}
EMSCRIPTEN_KEEPALIVE void uploadTexture(int slot) {
    loadTexture(slot);
}
EMSCRIPTEN_KEEPALIVE void region(const unsigned char *bytes, int size, int dest, int compactGeometry) {
    world.reset();
    auto next = std::make_unique<World>();
    next->compact = compactGeometry != 0;
    next->data.load({bytes, size_t(size)}, next->sea);
    next->sea.strength = next->sea.target = wave;
    upload(*next);
    world = std::move(next);
    camera.place(dest, float(world->clock));
}
EMSCRIPTEN_KEEPALIVE void visit(int dest) {
    camera.place(dest, float(world->clock));
}
EMSCRIPTEN_KEEPALIVE void day(int i) {
    setDay(i);
}
EMSCRIPTEN_KEEPALIVE void swell(float a) {
    wave = clamp(a, .25f, 1.65f);
    if (world)
        world->sea.target = wave;
}
EMSCRIPTEN_KEEPALIVE void turn(float x, float y) {
    camera.look(x, y);
}
EMSCRIPTEN_KEEPALIVE void moveCamera(float right, float up, float fwd, int boost) {
    camera.axis = {right, up, fwd};
    camera.fast = boost;
}
EMSCRIPTEN_KEEPALIVE void zoom(float direction) {
    camera.zoom += direction * clamp(camera.eye.y * .12f, 2.4f, 44.f);
}
EMSCRIPTEN_KEEPALIVE const float *frame(float elapsed, int w, int h) {
    static float report[4];
    if (!world)
        return report;
    float dt = clamp(elapsed, 0.f, .1f);
    world->tick(dt);
    camera.update(dt, *world);
    draw(*world, camera, w, h, dt);
    report[0] = camera.eye.x;
    report[1] = camera.eye.y;
    report[2] = camera.eye.z;
    report[3] = camera.yaw * 180 / PI;
    return report;
}
}
