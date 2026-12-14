#pragma once
#define GLFW_INCLUDE_NONE
#ifdef _WIN32
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <dxgi.h>
#include <intrin.h>
#include <psapi.h>
#endif
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#include <GLES3/gl3.h>
const bool web = true;
#else
#ifndef _WIN32
#define GL_GLEXT_PROTOTYPES
#endif
#include <GL/gl.h>
#include <GL/glext.h>
const bool web = false;
#endif
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <array>
#include <vector>
#include <string>
#include <algorithm>
#include <numeric>
#include <cmath>
#include <cstdlib>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <thread>
#include "atlas.inc"
using namespace std;
using V = glm::vec3;
using P = glm::vec2;
using M = glm::mat4;
using Q = glm::vec4;
using glm::cross;
using glm::dot;
using glm::length;
using glm::mix;
using glm::normalize;
constexpr float pi = 3.14159265f, tau = pi * 2;
const V X(1, 0, 0), Y(0, 1, 0), Z(0, 0, 1);
const M I(1);
M tr(V p) {
    return glm::translate(I, p);
}
M rx(float a) {
    return glm::rotate(I, a, X);
}
M ry(float a) {
    return glm::rotate(I, a, Y);
}
M rz(float a) {
    return glm::rotate(I, a, Z);
}
M sc(V s) {
    return glm::scale(I, s);
}
V pos(P p, float h = 0) {
    return V(p.x, h, p.y);
}
P xz(V p) {
    return P(p.x, p.z);
}
P dir(float a) {
    return {sinf(a), -cosf(a)};
}
P rightOf(float a) {
    return {cosf(a), sinf(a)};
}
float heading(P p) {
    return atan2f(p.x, -p.y);
}
float wrap(float a) {
    return remainderf(a, tau);
}
float sat(float x) {
    return clamp(x, 0.f, 1.f);
}
float sq(float x) {
    return x * x;
}
float stepTo(float x, float y, float n) {
    return x + clamp(y - x, -n, n);
}
V rgb(int x) {
    return V(x >> 16 & 255, x >> 8 & 255, x & 255) / 255.f;
}
string num(float f, int d = 0) {
    ostringstream s;
    s << fixed << setprecision(d) << f;
    return s.str();
}
struct Rand {
    unsigned seed;
    float f(float a = 0, float b = 1) {
        seed = seed * 1664525 + 1013904223;
        return a + (b - a) * (seed >> 8) / 16777216.f;
    }
    int i(int a, int b) { return a + int(f() * (b - a)); }
};
int glyph(const string &s, int &i) {
    int c = (unsigned char)s[i++];
    if ((c == 194 || c == 195) && i < int(s.size()))
        c = (c - 192) * 64 + (s[i++] & 63);
    return clamp(c - 32, 0, 223);
}
float widthOf(const string &s, float h) {
    float w = 0;
    for (int i = 0; i < int(s.size());)
        w += advances[glyph(s, i)];
    return w * h / 34;
}
enum Mat {
    STONE,
    PAINT,
    METAL,
    GLASS,
    ROAD,
    WALK,
    FACADE,
    LIT,
    SIGN,
    SEA,
    SAND,
    LEAF,
    TIRE,
    INK,
    FLOOR,
    SKIN,
    JEANS,
    WINDOW,
    MARK,
    SUNSET,
    TIMBER = 24,
    CONCRETE,
    BRICK
};
struct Vertex {
    V p, n, c;
    float mat;
    P uv;
};
struct Mesh {
    vector<Vertex> v;
    vector<unsigned> ix;
    M m = I;
    V at(V p) const { return V(m * Q(p, 1)); }
    V normal(V n) const { return normalize(V(m * Q(n, 0))); }
    unsigned add(V p, V n, V c, int t, P u = P(0)) {
        v.push_back({at(p), normal(n), c, float(t), u});
        return v.size() - 1;
    }
    void face(unsigned a, unsigned b, unsigned c, unsigned d) { ix.insert(ix.end(), {a, b, c, a, c, d}); }
    void quad(V a, V b, V c, V d, V col, int t = STONE, P u = P(0), P w = P(1)) {
        V n = cross(b - a, d - a);
        if (dot(n, n) < 1e-12f)
            n = cross(c - b, a - b);
        n = dot(n, n) > 0 ? normalize(n) : Y;
        unsigned k = add(a, n, col, t, {u.x, w.y});
        add(b, n, col, t, w);
        add(c, n, col, t, {w.x, u.y});
        add(d, n, col, t, u);
        face(k, k + 1, k + 2, k + 3);
    }
    void plane(V p, V a, V b, V c, int t = STONE) { quad(p - a - b, p + a - b, p + a + b, p - a + b, c, t); }
    void box(V p, V size, V c, int t = STONE) {
        V a = X * size.x * .5f, b = Y * size.y * .5f, d = Z * size.z * .5f;
        for (float s : {-1.f, 1.f}) {
            plane(p + d * s, a * s, b, c, t);
            plane(p + a * s, -d * s, b, c, t);
            plane(p + b * s, a, -d * s, c, t);
        }
    }
    void tube(V a, V b, float l, float r, V c, int t = STONE, int sides = 9, bool caps = true) {
        if (length(b - a) < 1e-5f)
            return;
        V n = normalize(b - a), u = normalize(cross(n, abs(n.y) > .94 ? Z : Y)), w = cross(n, u);
        auto start = v.size();
        for (int i = 0; i < sides; i++) {
            float x = tau * i / sides;
            V d = u * cosf(x) + w * sinf(x);
            V h = normalize(d + n * ((l - r) / length(b - a)));
            add(a + d * l, h, c, t);
            add(b + d * r, h, c, t);
            if (caps) {
                add(a + d * l, -n, c, t);
                add(b + d * r, n, c, t);
            }
        }
        for (int i = 0; i < sides; i++) {
            unsigned j = start + i * (caps ? 4 : 2), k = start + (i + 1) % sides * (caps ? 4 : 2);
            face(j, k, k + 1, j + 1);
            if (caps && i > 0 && i < sides - 1)
                ix.insert(ix.end(), {unsigned(start + 2), k + 2, j + 2, unsigned(start + 3), j + 3, k + 3});
        }
    }
    void rod(V a, V b, float r, V c, int t = STONE, int n = 8) { tube(a, b, r, r, c, t, n); }
    void ball(V p, V radii, V c, int t = STONE, int n = 10, int rings = 7) {
        for (int j = 0; j <= rings; j++) {
            float a = pi * (float(j) / rings - .5f);
            int k = v.size();
            for (int i = 0; i < n; i++) {
                float b = tau * i / n;
                V d(cosf(a) * sinf(b), sinf(a), cosf(a) * cosf(b));
                add(p + radii * d, normalize(d / radii), c, t);
                if (j) {
                    int l = (i + 1) % n;
                    face(k - n + i, k - n + l, k + l, k + i);
                }
            }
        }
    }
    void label(string s, V p, float h, V c, int t = SIGN, V axis = X) {
        float x = -widthOf(s, h) * .5f;
        for (int i = 0; i < int(s.size());) {
            int g = glyph(s, i);
            P uv((g % 16) / 16.f, (g / 16) / 14.f);
            V a = p + axis * (x - 3 * h / 34) - Y * h * .5f, b = a + axis * (48 * h / 34);
            quad(a, b, b + Y * h * 1.17f, a + Y * h * 1.17f, c, t, uv, uv + P(1.f / 16, 1.f / 14));
            x += advances[g] * h / 34;
        }
    }
    void clear() {
        v.clear();
        ix.clear();
        m = I;
    }
};
const V ink = rgb(0x141620), silver = rgb(0xa6aeba), white = rgb(0xf8f7ed), coal = rgb(0x292935),
        red = rgb(0xf32628), aqua = rgb(0x41f9df), gold = rgb(0xffad50), pink = rgb(0xff5381);
GLFWwindow *window;
bool held[512] = {}, tap[512] = {}, click = false, fireDown = false, captured = false;
double mx = 0, my = 0, dx = 0, dy = 0;
int cores = 0;
int W = 1280, H = 720, threads = 0, ram = 0, vram = 0, hz = 0, screenW = 0, screenH = 0;
string gpu, cpu, api;
bool hit(int k) {
    return tap[k];
}
bool down(int k) {
    return held[k];
}
void pointer(bool lock) {
    if (lock == captured)
        return;
    captured = lock;
    glfwSetInputMode(window, GLFW_CURSOR, lock ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
    dx = dy = 0;
}
int preset = 2, quality = 2, shadows = 1, reflectQ = 1, traffic = 12, people = 24, fpsCap = 0, windowMode = 0,
    physics = 2, displaySize = 0, trees = 2;
bool adaptive = true, vsync = true, aa = true, showFPS = false, mute = false;
float scaleRes = 1, viewDist = 340, sensitivity = 1, fov = 68;
const vector<string> levels = web ? vector<string>{"Muito baixo", "Baixo", "Médio", "Alto", "Ultra"}
                                  : vector<string>{"Low", "Medium", "High", "Ultra", "Extreme", "Cinematic"};
int recommend = 2;
void applyPreset(int k) {
    preset = k;
    adaptive = k < 0;
    quality = k < 0 ? recommend : k;
    int q = quality;
    shadows = q == 0 ? 0 : (q + 1) / 2;
    reflectQ = min(q, 3);
    traffic = 4 + q * (web ? 4 : 7);
    people = 8 + q * (web ? 9 : 14);
    scaleRes = q == 0 ? .56f : q == 1 ? .75f : q == 2 ? .9f : q == 5 ? 1.35f : 1.f;
    viewDist = 190 + q * (web ? 80 : 125);
    aa = q > 0;
    physics = q >= 3 ? 3 : 2;
    trees = min(q, 3);
}
