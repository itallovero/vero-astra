#pragma once
#include <glm/gtc/quaternion.hpp>
#include <cstring>
#define STBI_ONLY_JPEG
#define STBI_NO_STDIO
#define STB_IMAGE_IMPLEMENTATION
#include "../third_party/stb_image.h"
struct Bind {
    V p, n;
    int part, a, b;
    float weight;
    P uv{0};
};
struct Shape {
    vector<Bind> verts;
    vector<unsigned> triangles;
    void indices(Mesh &b) const {
        unsigned base = b.v.size();
        if (b.ix.capacity() < b.ix.size() + triangles.size())
            b.ix.reserve(max(b.ix.size() * 2, b.ix.size() + triangles.size()));
        for (unsigned i : triangles)
            b.ix.push_back(i + base);
    }
};
struct Stream {
    const unsigned char *p;
    size_t left;
    void read(void *dst, size_t n) {
        if (n > left)
            throw runtime_error("Pacote incompleto");
        memcpy(dst, p, n);
        p += n;
        left -= n;
    }
    void shape(Shape &s, int parts, bool textured = false) {
        uint32_t nv, ni;
        read(&nv, 4);
        read(&ni, 4);
        if (nv > 200000 || ni > 800000)
            throw runtime_error("Malha inválida");
        s.verts.resize(nv);
        s.triangles.resize(ni);
        for (auto &v : s.verts) {
            int16_t x[3];
            int8_t n[3];
            uint8_t c[4];
            read(x, 6);
            read(n, 3);
            read(c, 4);
            v = {V(x[0], x[1], x[2]) * .0001f,
                 V(n[0], n[1], n[2]) / 126.f,
                 c[0],
                 c[1],
                 c[2],
                 float(c[3]) / 255};
            if (textured) {
                uint16_t uv[2];
                read(uv, 4);
                v.uv = P(uv[0], uv[1]) / 65535.f;
            }
            if (v.a >= 15 || v.b >= 15 || v.part >= parts)
                throw runtime_error("Atributo inválido");
        }
        read(s.triangles.data(), ni * 4);
        for (auto i : s.triangles)
            if (i >= nv)
                throw runtime_error("Índice inválido");
    }
};
Shape gt[2], hatch[4], cast[7][3];
V pivots[7][15];
GLuint wardrobe, materials;
GLuint loadLayers(Stream &r, int count) {
    uint32_t size, n;
    r.read(&size, 4);
    r.read(&n, 4);
    if (size < 128 || size > 1024 || n != unsigned(count))
        throw runtime_error("Camadas inválidas");
    GLuint gl;
    glGenTextures(1, &gl);
    glBindTexture(GL_TEXTURE_2D_ARRAY, gl);
    glTexImage3D(GL_TEXTURE_2D_ARRAY, 0, GL_RGBA8, size, size, n, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    auto decode = [&](int channels) {
        uint32_t len;
        r.read(&len, 4);
        if (len > r.left || len > 16000000)
            throw runtime_error("Textura incompleta");
        if (!len && channels == 1)
            return (unsigned char *)nullptr;
        int w, h, c;
        if (!stbi_info_from_memory(r.p, len, &w, &h, &c) || w != int(size) || h != int(size))
            throw runtime_error("Dimensão inválida");
        auto *v = stbi_load_from_memory(r.p, len, &w, &h, &c, channels);
        if (!v)
            throw runtime_error("JPEG inválido");
        r.p += len;
        r.left -= len;
        return v;
    };
    for (unsigned i = 0; i < n; i++) {
        auto *rgba = decode(4), *mask = decode(1);
        if (mask)
            for (unsigned j = 0; j < size * size; j++)
                rgba[4 * j + 3] = mask[j];
        glTexSubImage3D(GL_TEXTURE_2D_ARRAY, 0, 0, 0, i, size, size, 1, GL_RGBA, GL_UNSIGNED_BYTE, rgba);
        stbi_image_free(mask);
        stbi_image_free(rgba);
    }
    glGenerateMipmap(GL_TEXTURE_2D_ARRAY);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D_ARRAY, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    return gl;
}

GLuint panorama;
void loadArt() {
    vector<unsigned char> data;
#ifdef __EMSCRIPTEN__
    data.resize(EM_ASM_INT({ return window.meshPack.length; }));
    EM_ASM(
        {
            HEAPU8.set(window.meshPack, $0);
            window.meshPack = null;
        },
        data.data());
#elif defined(_WIN32)
    auto entry = FindResourceW(nullptr, MAKEINTRESOURCEW(97), MAKEINTRESOURCEW(10));
    if (entry) {
        auto src = (unsigned char *)LockResource(LoadResource(nullptr, entry));
        data.assign(src, src + SizeofResource(nullptr, entry));
    }
#else
    ifstream f("build/orla.bin", ios::binary);
    if (!f)
        f.open("orla.bin", ios::binary);
    data.assign(istreambuf_iterator<char>(f), istreambuf_iterator<char>());
#endif
    Stream r{data.data(), data.size()};
    char header[4];
    r.read(header, 4);
    if (memcmp(header, "VC08", 4))
        throw runtime_error("Pacote incompatível");
    for (auto &shape : gt)
        r.shape(shape, 13);
    for (auto &shape : hatch)
        r.shape(shape, 16);
    for (int i = 0; i < 7; i++) {
        r.read(pivots[i], sizeof(pivots[i]));
        r.shape(cast[i][0], 26, true);
    }
    for (auto &actor : cast)
        for (int level = 1; level < 3; level++)
            r.shape(actor[level], 26, true);
    wardrobe = loadLayers(r, 26);
    materials = loadLayers(r, 15);
    int w = web ? 512 : 1024;
    if (r.left != size_t(w * w * 2))
        throw runtime_error("HDR inválido");
    panorama = tex2d(w, w / 2, false, (unsigned char *)r.p, 4, true);
}
M alignLink(V a, V b, V x, V y) {
    V v = normalize(b - a), w = normalize(y - x);
    auto q = glm::quat(1.f + dot(v, w), cross(v, w));
    if (dot(q, q) < 1e-6f)
        q = glm::angleAxis(pi, X);
    return tr(x) * glm::mat4_cast(normalize(q)) * tr(-a);
}
