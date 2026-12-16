#pragma once
#include "world.hpp"
struct Camera {
    vec3 eye{}, velocity{}, axis{};
    float fov = 54, yaw = 0, pitch = 0, zoom = 0;
    bool fast = false, atWaterline = false;
    vec3 forward() const { return {sinf(yaw) * cosf(pitch), sinf(pitch), -cosf(yaw) * cosf(pitch)}; }
    void look(float dx, float dy);
    void update(float dt, const World &region);
    void place(int index, float t);
};
void setup(int qualityTier, bool deferTextures);
void loadTexture(int slot);
void upload(World &region);
void draw(World &region, const Camera &camera, int w, int h, float dt);
void setDay(int index);
