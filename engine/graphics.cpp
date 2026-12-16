#include "graphics.hpp"
#include "shaders.hpp"
#include <emscripten.h>
#include <GLES3/gl3.h>

namespace {
// Let the browser decode WebP files without shipping a second decoder.
// All GPU objects, materials, draw calls and simulation live in C++.
EM_JS(void, imageTexture, (int id, const char *name, int layers, bool srgb, int scaleDiv), {
    const gl = GLctx, img = Module.assets[UTF8ToString(name)];
    const fmt = srgb ? gl.SRGB8_ALPHA8 : gl.RGBA8;
    if (scaleDiv <= 1) {
        if (layers == 1) {
            gl.bindTexture(gl.TEXTURE_2D, GL.textures[id]);
            gl.texImage2D(gl.TEXTURE_2D, 0, fmt, gl.RGBA, gl.UNSIGNED_BYTE, img);
        } else {
            gl.bindTexture(gl.TEXTURE_2D_ARRAY, GL.textures[id]);
            gl.texImage3D(gl.TEXTURE_2D_ARRAY, 0, fmt, img.width, img.height / layers, layers, 0, gl.RGBA,
                          gl.UNSIGNED_BYTE, img);
        }
        return;
    }
    const canvas = document.createElement('canvas');
    const g = canvas.getContext('2d');
    if (layers == 1) {
        const w = Math.max(1, Math.round(img.width / scaleDiv));
        const h = Math.max(1, Math.round(img.height / scaleDiv));
        canvas.width = w;
        canvas.height = h;
        g.clearRect(0, 0, w, h);
        g.drawImage(img, 0, 0, w, h);
        gl.bindTexture(gl.TEXTURE_2D, GL.textures[id]);
        gl.texImage2D(gl.TEXTURE_2D, 0, fmt, gl.RGBA, gl.UNSIGNED_BYTE, canvas);
    } else {
        const srcW = img.width, srcH = img.height / layers;
        const w = Math.max(1, Math.round(srcW / scaleDiv));
        const h = Math.max(1, Math.round(srcH / scaleDiv));
        canvas.width = w;
        canvas.height = h;
        gl.bindTexture(gl.TEXTURE_2D_ARRAY, GL.textures[id]);
        gl.texImage3D(gl.TEXTURE_2D_ARRAY, 0, fmt, w, h, layers, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
        for (let k = 0; k < layers; k++) {
            g.clearRect(0, 0, w, h);
            g.drawImage(img, 0, k * srcH, srcW, srcH, 0, 0, w, h);
            gl.texSubImage3D(gl.TEXTURE_2D_ARRAY, 0, 0, 0, k, w, h, 1, gl.RGBA, gl.UNSIGNED_BYTE, canvas);
        }
    }
    canvas.width = canvas.height = 0;
});
EM_JS(void, lettering, (int layer, const char *str, int w, int h), {
    let canvas = Module._signCanvas;
    if (!canvas)
        canvas = Module._signCanvas = document.createElement('canvas');
    if (canvas.width !== w || canvas.height !== h) {
        canvas.width = w;
        canvas.height = h;
    }
    const g = canvas.getContext('2d');
    g.setTransform(1, 0, 0, 1, 0, 0);
    g.clearRect(0, 0, w, h);
    g.font = "600 " + Math.round(79 * h / 96) + "px Inter, sans-serif";
    g.textAlign = "center";
    g.fillStyle = "white";
    g.textBaseline = "middle";
    const s = UTF8ToString(str);
    g.translate(w * .5, h * .5);
    g.scale((459 * w / 512) / g.measureText(s).width, 1);
    g.fillText(s, 0, 2 * h / 96);
    GLctx.texSubImage3D(GLctx.TEXTURE_2D_ARRAY, 0, 0, 0, layer, w, h, 1, GLctx.RGBA, GLctx.UNSIGNED_BYTE,
                        canvas);
});
EM_JS(void, releaseSignCanvas, (), {
    if (Module._signCanvas) {
        Module._signCanvas.width = Module._signCanvas.height = 0;
        Module._signCanvas = null;
    }
});

struct Program {
    GLuint id = 0;
    std::map<string, int> locations;
    int loc(const char *name) {
        auto it = locations.find(name);
        if (it != locations.end())
            return it->second;
        return locations[name] = glGetUniformLocation(id, name);
    }
    void use() { glUseProgram(id); }
    void set(const char *n, float x) { glUniform1f(loc(n), x); }
    void set(const char *n, int x) { glUniform1i(loc(n), x); }
    void set(const char *n, vec2 x) { glUniform2fv(loc(n), 1, glm::value_ptr(x)); }
    void set(const char *n, vec3 x) { glUniform3fv(loc(n), 1, glm::value_ptr(x)); }
    void set(const char *n, mat4 x) { glUniformMatrix4fv(loc(n), 1, GL_FALSE, glm::value_ptr(x)); }
    void create(const char *vert, const char *frag) {
        id = glCreateProgram();
        GLchar err[4096];
        GLint ok;
        for (auto src : {vert, frag}) {
            auto s = glCreateShader(src == vert ? GL_VERTEX_SHADER : GL_FRAGMENT_SHADER);
            glShaderSource(s, 1, &src, nullptr);
            glCompileShader(s);
            glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
            if (!ok) {
                glGetShaderInfoLog(s, sizeof(err), nullptr, err);
                std::cerr << err << '\n';
                throw std::runtime_error(err);
            }
            glAttachShader(id, s);
            glDeleteShader(s);
        }
        glLinkProgram(id);
        glGetProgramiv(id, GL_LINK_STATUS, &ok);
        if (!ok) {
            glGetProgramInfoLog(id, sizeof(err), nullptr, err);
            std::cerr << err << '\n';
            throw std::runtime_error(err);
        }
        use();
        int slot = 0;
        for (auto name : {"skyDay", "skyGold", "skyDusk", "surface", "normals", "props", "sentinel",
                          "leaves", "signs", "bones", "shore", "depthMap", "reflection"})
            set(name, slot++);
    }
} scene, sky, shadow, sea;

struct Batch {
    GLuint vao = 0, vbo = 0, ibo = 0;
    int count = 0;
    GLenum indexType = GL_UNSIGNED_INT;
    Bounds bounds{};
    void init(const void *ptr, size_t size, const vector<unsigned> &indices, bool shortIndex = false) {
        glGenVertexArrays(1, &vao);
        glBindVertexArray(vao);
        glGenBuffers(1, &vbo);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, size, ptr, GL_STATIC_DRAW);
        glGenBuffers(1, &ibo);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ibo);
        if (shortIndex) {
            vector<uint16_t> small(indices.begin(), indices.end());
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, small.size() * sizeof(uint16_t), small.data(),
                         GL_STATIC_DRAW);
            indexType = GL_UNSIGNED_SHORT;
        } else {
            glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned), indices.data(),
                         GL_STATIC_DRAW);
            indexType = GL_UNSIGNED_INT;
        }
        count = indices.size();
    }
    void render() const {
        glBindVertexArray(vao);
        glDrawElements(GL_TRIANGLES, count, indexType, nullptr);
    }
    void release() {
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ibo);
        glDeleteVertexArrays(1, &vao);
    }
} waves;
vector<Batch> batches;
std::map<TileKey, Batch> apartmentBatches;
vector<mat4> palette;
GLuint textures[13], lightBuffer, mirrorBuffer, mirrorDepth;
int mirrorW = 0, mirrorH = 0;
// 0 = Full (desktop), 1 = High (powerful phone), 2 = Standard (default phone)
int qualityTier = 0;
int shadowSize = 2048;
void bind(int i, GLenum target = GL_TEXTURE_2D) {
    glActiveTexture(GL_TEXTURE0 + i);
    glBindTexture(target, textures[i]);
}
void filter(GLenum target, bool mip, bool repeat = false) {
    glTexParameteri(target, GL_TEXTURE_MIN_FILTER, mip ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);
    glTexParameteri(target, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    for (auto axis : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T})
        glTexParameteri(target, axis, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    if (mip)
        glGenerateMipmap(target);
}
void resizeReflection(int w, int h) {
    if (w == mirrorW && h == mirrorH)
        return;
    mirrorW = w;
    mirrorH = h;
    bind(12);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    filter(GL_TEXTURE_2D, false);
    glBindFramebuffer(GL_FRAMEBUFFER, mirrorBuffer);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, textures[12], 0);
    glBindRenderbuffer(GL_RENDERBUFFER, mirrorDepth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, mirrorDepth);
    require(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
            "Reflection target unavailable");
}
struct Lighting {
    vec3 sun, ambient, direct, haze, sky;
    float dark;
};
const Lighting days[] = {
    {{.91, .21, .31}, {.36, .36, .45}, {2.45, 1.46, .85}, {.91, .80, .69}, {.48, .52, 0}, 0},
    {{-.58, .78, .55}, {.26, .34, .46}, {1.48, 1.37, 1.22}, {.46, .65, .86}, {1, 0, 0}, 0},
    {{-.86, .082, .49}, {.205, .174, .254}, {2.67, 1.08, .38}, {.93, .494, .307}, {0, .60, .40}, .12},
    {{.83, .26, .42}, {.034, .052, .105}, {.065, .082, .145}, {.044, .061, .119}, {0, 0, 1}, 1}};
Lighting light = days[1];
int chosen = 1;
void illumination(Program &p) {
    p.use();
    p.set("sun", normalize(light.sun));
    p.set("directColor", light.direct);
    p.set("horizon", light.haze);
    p.set("skyWeights", light.sky);
    p.set("dark", light.dark);
}
void apply(Program &p, vec3 eye, float time) {
    illumination(p);
    p.set("eye", eye);
    p.set("time", time);
    p.set("ambientColor", light.ambient);
    p.set("haze", .000153f + .000135f * light.dark);
}
struct Packed {
    vec3 p;
    vec2 uv;
    uint32_t color;
    int8_t n[4];
    uint16_t m, b;
};
void fillBatch(Batch &b, const Mesh &mesh, Bounds bounds) {
    vector<Packed> packed;
    packed.reserve(mesh.v.size());
    for (auto &v : mesh.v)
        packed.push_back({v.p,
                          v.uv,
                          v.c,
                          {int8_t(v.n.x * 127), int8_t(v.n.y * 127), int8_t(v.n.z * 127), 0},
                          v.m,
                          v.bone});
    b.bounds = bounds;
    b.init(packed.data(), packed.size() * sizeof(Packed), mesh.idx,
           qualityTier > 0 && packed.size() <= 65535);
    for (int i = 0; i < 5; i++)
        glEnableVertexAttribArray(i);
    glVertexAttribPointer(0, 3, GL_FLOAT, false, sizeof(Packed), nullptr);
    glVertexAttribPointer(1, 3, GL_BYTE, true, sizeof(Packed), (void *)offsetof(Packed, n));
    glVertexAttribPointer(2, 2, GL_FLOAT, false, sizeof(Packed), (void *)offsetof(Packed, uv));
    glVertexAttribPointer(3, 4, GL_UNSIGNED_BYTE, true, sizeof(Packed), (void *)offsetof(Packed, color));
    glVertexAttribIPointer(4, 2, GL_UNSIGNED_SHORT, sizeof(Packed), (void *)offsetof(Packed, m));
}
// Retain a guard band outside the load radius so a turn or a small movement
// across a tile boundary doesn't keep allocating and deleting GPU buffers.
void updateApartments(World &world, vec3 eye) {
    float reach = qualityTier == 2 ? 155.f : qualityTier == 1 ? 260.f : 355.f;
    auto distance = [&](TileKey k) { return length(eye - xyz(ApartmentTile::center(k), 28)); };
    for (auto it = apartmentBatches.begin(); it != apartmentBatches.end();) {
        if (distance(it->first) > reach + 65) {
            world.apartmentBarriers.erase(it->first);
            it->second.release();
            it = apartmentBatches.erase(it);
        } else
            ++it;
    }
    auto lo = glm::floor((xz(eye) - reach) / ApartmentTile::size);
    auto hi = glm::floor((xz(eye) + reach) / ApartmentTile::size);
    static Mesh mesh;
    mesh.compact = qualityTier > 0;
    for (int x = int(lo.x); x <= hi.x; x++)
        for (int z = int(lo.y); z <= hi.y; z++) {
            TileKey k{x, z};
            if (distance(k) > reach || apartmentBatches.contains(k))
                continue;
            auto it = world.apartments.find(k);
            if (it == world.apartments.end())
                continue;
            mesh.v.clear();
            mesh.idx.clear();
            it->second.build(mesh);
            if (mesh.idx.empty())
                continue;
            World::collectBarriers(mesh, world.apartmentBarriers[k]);
            fillBatch(apartmentBatches[k], mesh, {ApartmentTile::center(k), 140, reach});
        }
}

void visible(mat4 vp, vec3 eye, bool depthOnly = false) {
    // Cull by tile, keeping tall buildings in the bounding sphere.
    mat4 t = glm::transpose(vp);
    std::array<vec4, 5> planes = {t[3] + t[0], t[3] - t[0], t[3] + t[1], t[3] - t[1], t[3] + t[2]};
    for (auto &p : planes)
        p /= length(vec3(p));
    float reachScale = qualityTier == 2 ? .7f : qualityTier == 1 ? .9f : 1.f;
    auto render = [&](const Batch &b) {
        auto [center, r, reach] = b.bounds;
        if (length(xz(eye) - center) > reach * reachScale + r)
            return;
        if (depthOnly && r >= 30000)
            return;
        vec4 c(xyz(center, 35), 1);
        bool clipped = false;
        for (auto &p : planes)
            if (dot(c, p) < -r) {
                clipped = true;
                break;
            }
        if (!clipped)
            b.render();
    };
    for (const auto &b : batches)
        render(b);
    for (const auto &[key, b] : apartmentBatches)
        render(b);
}
} // namespace
void loadTexture(int i) {
    constexpr const char *names[8] = {"day", "gold", "dusk", "Diffuse", "nor_gl", "arm", "terrain",
                                      "jacaranda"};
    require(i >= 0 && i < 8, "Unknown texture");
    // Material layers match tools/pack.py. Only the normals include wave detail.
    int layers = i == 4 ? 8 : (i == 3 || i == 5) ? 7 : 1;
    GLenum target = layers > 1 ? GL_TEXTURE_2D_ARRAY : GL_TEXTURE_2D;
    int scaleDiv = qualityTier == 0 ? 1 : qualityTier == 1 ? (i < 3 ? 2 : 1) : (i < 3 ? 4 : 2);
    bool mip = !(qualityTier > 0 && i < 3);
    bind(i, target);
    imageTexture(textures[i], names[i], layers, i == 3 || i == 6 || i == 7, scaleDiv);
    filter(target, mip, i <= 5);
}
void setup(int tier, bool deferTextures) {
    qualityTier = clamp(tier, 0, 2);
    shadowSize = qualityTier == 2 ? 1024 : 2048;
    scene.create(scene_vert, scene_frag);
    sky.create(screen_vert, sky_frag);
    shadow.create(scene_vert, depth_frag);
    sea.create(sea_vert, sea_frag);
    glGenTextures(13, textures);
    if (!deferTextures)
        for (int i = 0; i < 8; i++)
            loadTexture(i);
    if (qualityTier < 2) {
        glGenFramebuffers(1, &mirrorBuffer);
        glGenRenderbuffers(1, &mirrorDepth);
    } else {
        const uint8_t px[4] = {0, 0, 0, 255};
        bind(12);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, 1, 1, 0, GL_RGBA, GL_UNSIGNED_BYTE, px);
        filter(GL_TEXTURE_2D, false);
    }
    glGenFramebuffers(1, &lightBuffer);
    glBindFramebuffer(GL_FRAMEBUFFER, lightBuffer);
    bind(11);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, shadowSize, shadowSize, 0, GL_DEPTH_COMPONENT,
                 GL_UNSIGNED_INT, nullptr);
    filter(GL_TEXTURE_2D, false);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_COMPARE_MODE, GL_COMPARE_REF_TO_TEXTURE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, textures[11], 0);
    GLenum none = GL_NONE;
    glDrawBuffers(1, &none);
    glReadBuffer(GL_NONE);
    require(glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE,
            "Shadow target unavailable");
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    vector<vec2> points;
    vector<unsigned> indices;
    // A camera-centred stretched grid has sub-metre cells nearby and
    // covers the horizon without storing a coastline-sized ocean mesh.
    int r = qualityTier == 2 ? 88 : qualityTier == 1 ? 124 : 158, w = r * 2 + 1;
    auto axis = [r](float x) {
        float t = abs(x) / r;
        return x * (158.f / r) * .43f + glm::sign(x) * (1910 * powf(t, 3.25f) + 22100 * powf(t, 18.f));
    };
    for (int j = -r; j <= r; j++)
        for (int i = -r; i <= r; i++) {
            unsigned k = points.size();
            points.push_back({axis(i), axis(j)});
            if (i > -r && j > -r)
                indices.insert(indices.end(), {k - w - 1, k - w, k, k, k - 1, k - w - 1});
        }
    waves.init(points.data(), points.size() * sizeof(vec2), indices,
               qualityTier > 0 && points.size() <= 65535);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, false, sizeof(vec2), nullptr);
    glBindVertexArray(0);
}
void upload(World &world) {
    for (auto &b : batches)
        b.release();
    batches.clear();
    for (auto &[key, b] : apartmentBatches)
        b.release();
    apartmentBatches.clear();
    world.submit = [](const Mesh &mesh, Bounds bounds) { fillBatch(batches.emplace_back(), mesh, bounds); };
    world.build();
    auto &water = world.sea;
    bind(10);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_R8, water.width, water.height, 0, GL_RED, GL_UNSIGNED_BYTE,
                 water.distance.data());
    filter(GL_TEXTURE_2D, false);
    bind(8, GL_TEXTURE_2D_ARRAY);
    int signW = qualityTier == 2 ? 256 : 512, signH = qualityTier == 2 ? 48 : 96;
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, signW, signH, max(1, int(world.signs.size())), 0,
                 GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    for (unsigned i = 0; i < world.signs.size(); ++i)
        lettering(i, world.signs[i].c_str(), signW, signH);
    releaseSignCanvas();
    filter(GL_TEXTURE_2D_ARRAY, true);
    bind(9);
    int rows = (world.anim.size() + 63) / 64;
    palette.resize(rows * 64);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, 256, rows, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    require(glGetError() == GL_NO_ERROR, "Could not upload region");
}
void setDay(int i) {
    chosen = clamp(i, 0, 3);
}
void draw(World &w, const Camera &c, int width, int height, float dt) {
    const auto &goal = days[chosen];
    float a = 1 - expf(-dt * 4);
    light = {mix(light.sun, goal.sun, a),       mix(light.ambient, goal.ambient, a),
             mix(light.direct, goal.direct, a), mix(light.haze, goal.haze, a),
             mix(light.sky, goal.sky, a),       mix(light.dark, goal.dark, a)};
    vec3 sun = normalize(light.sun), eye = c.eye, dir = c.forward();
    updateApartments(w, eye);
    float t = float(w.clock), aspect = float(width) / height;
    mat4 view = glm::lookAt(vec3(0), dir, vec3(0, 1, 0)) * tr(-eye);
    mat4 projection =
        glm::perspective(glm::radians(c.fov * (aspect < 1.f ? 1.38f : 1.f)), aspect, .31f, 32500.f);
    mat4 vp = projection * view;
    mat4 reflected = vp * size3({1, -1, 1});
    for (unsigned i = 0; i < w.anim.size(); i++)
        palette[i] = w.anim[i](t);
    bind(9);
    glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 256, palette.size() / 64, GL_RGBA, GL_FLOAT, palette.data());
    if (qualityTier < 2) {
        int div = qualityTier == 1 ? 3 : 2;
        resizeReflection(max(1, width / div), max(1, height / div));
    }
    float radius = qualityTier == 2 ? clamp(96 + eye.y * 2.8f, 130.f, 900.f)
                                    : clamp(128 + eye.y * 3.7f, 182.f, 1700.f);
    vec3 center = eye + dir * (radius * .51f);
    center.y = 22;
    float step = 2 * radius / shadowSize;
    mat4 lightView = glm::lookAt(sun * (radius + 500), vec3(0), vec3(0, 1, 0));
    vec3 shifted = vec3(lightView * vec4(center, 0));
    mat4 lightVP = glm::ortho(-radius, radius, -radius, radius, .1f, 2 * radius + 1000) *
                   tr(-glm::round(shifted / step) * step) * lightView;
    glEnable(GL_DEPTH_TEST);
    glDepthFunc(GL_LESS);
    glBindFramebuffer(GL_FRAMEBUFFER, lightBuffer);
    glViewport(0, 0, shadowSize, shadowSize);
    glClear(GL_DEPTH_BUFFER_BIT);
    shadow.use();
    shadow.set("vp", lightVP);
    shadow.set("time", t);
    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(1.8, 2);
    visible(lightVP, eye, true);
    glDisable(GL_POLYGON_OFFSET_FILL);
    auto pass = [&](bool mirror) {
        mat4 matrix = mirror ? reflected : vp;
        vec3 from = mirror ? eye * vec3(1, -1, 1) : eye;
        glBindFramebuffer(GL_FRAMEBUFFER, mirror ? mirrorBuffer : 0);
        glViewport(0, 0, mirror ? mirrorW : width, mirror ? mirrorH : height);
        glClear(GL_DEPTH_BUFFER_BIT);
        glDisable(GL_DEPTH_TEST);
        illumination(sky);
        // Reconstruct directions without subtracting two kilometre-scale
        // positions in the sky shader, especially on long lenses.
        mat4 skyView = projection * mat4(glm::mat3(view));
        if (mirror)
            skyView *= size3({1, -1, 1});
        sky.set("inv", glm::inverse(skyView));
        glBindVertexArray(0);
        glDrawArrays(GL_TRIANGLES, 0, 3);
        glEnable(GL_DEPTH_TEST);
        apply(scene, from, t);
        scene.set("vp", matrix);
        // The camera has no roll. At a given pixel row every horizontal
        // face uses the same world-space ray, including in the reflection.
        float slope = view[1][1] / projection[1][1];
        float rows = mirror ? mirrorH : height;
        scene.set("rayY", (mirror ? -1.f : 1.f) * vec2(2 * slope / rows, -slope - view[1][2]));
        scene.set("lightVP", lightVP);
        scene.set("mirror", int(mirror));
        scene.set("island", int(w.sea.island));
        scene.set("compact", int(qualityTier == 2));
        scene.set("bias", radius * .00072f);
        visible(matrix, eye);
    };
    if (qualityTier < 2)
        pass(true);
    pass(false);
    apply(sea, eye, t);
    sea.set("vp", vp);
    sea.set("mirrorVP", reflected);
    auto &o = w.sea;
    sea.set("strength", o.strength);
    sea.set("island", int(o.island));
    sea.set("compact", int(qualityTier == 2));
    glUniform4fv(sea.loc("bands[0]"), Ocean::count, glm::value_ptr(o.bands[0]));
    glUniform4fv(sea.loc("phases[0]"), Ocean::count, glm::value_ptr(o.phase[0]));
    glUniform4f(sea.loc("shoreRect"), o.origin.x, o.origin.y, 1.f / (o.width * o.spacing),
                1.f / (o.height * o.spacing));
    std::array<vec4, 4> tracks{};
    require(w.wakes.size() <= tracks.size() / 2, "Too many moving boats");
    for (unsigned i = 0; i < w.wakes.size(); i++) {
        const auto &wake = w.wakes[i];
        float angle = t * wake.speed / wake.turnRadius;
        tracks[2 * i] = vec4(wake.center, wake.turnRadius, wake.speed);
        tracks[2 * i + 1] = vec4(-cosf(angle), sinf(angle), wake.length, wake.halfBeam);
    }
    glUniform4fv(sea.loc("tracks[0]"), tracks.size(), glm::value_ptr(tracks[0]));
    waves.render();
}
