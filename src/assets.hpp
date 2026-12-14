#pragma once
#include <glm/gtc/quaternion.hpp>
#include <cstring>
struct Bind {
    V p, n;
    int part, a, b;
    float weight;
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
    void shape(Shape &s, int parts) {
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
            if (v.a >= 15 || v.b >= 15 || v.part >= parts)
                throw runtime_error("Atributo inválido");
        }
        read(s.triangles.data(), ni * 4);
        for (auto i : s.triangles)
            if (i >= nv)
                throw runtime_error("Índice inválido");
    }
};
Shape human[3], gt[2], hatch[4], viajante;
V rest[15];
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
    if (memcmp(header, "VC06", 4))
        throw runtime_error("Pacote incompatível");
    r.read(rest, sizeof rest);
    for (auto &shape : human)
        r.shape(shape, 7);
    for (auto &shape : gt)
        r.shape(shape, 13);
    for (auto &shape : hatch)
        r.shape(shape, 16);
    r.shape(viajante, 11);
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
