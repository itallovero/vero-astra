#pragma once
extern GLuint panorama, wardrobe, materials;
#include "shaders.hpp"
#ifdef _WIN32
#include "gl.inc"
#endif
GLuint shader(int type, string code) {
    string s = string(web ? "#version 300 es\nprecision highp float;\nprecision highp int;\nprecision highp "
                            "sampler2D;\nprecision highp sampler2DArray;\n"
                          : "#version 330 core\n") +
               code;
    auto id = glCreateShader(type);
    const char *p = s.c_str();
    glShaderSource(id, 1, &p, nullptr);
    glCompileShader(id);
    int ok;
    glGetShaderiv(id, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char msg[4096];
        glGetShaderInfoLog(id, sizeof msg, 0, msg);
        fprintf(stderr, "%s\n", msg);
        exit(2);
    }
    return id;
}
GLuint program(string vs, string fs) {
    auto a = shader(GL_VERTEX_SHADER, vs), b = shader(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p, a);
    glAttachShader(p, b);
    glLinkProgram(p);
    int ok;
    glGetProgramiv(p, GL_LINK_STATUS, &ok);
    if (!ok) {
        char msg[4096];
        glGetProgramInfoLog(p, sizeof msg, 0, msg);
        fprintf(stderr, "%s\n", msg);
        exit(3);
    }
    glDeleteShader(a);
    glDeleteShader(b);
    return p;
}
GLuint prog, skyProg, sceneProg, shadowProg, postProg, uiProg, emptyVao, atlas, noiseMap;
void use(GLuint p) {
    prog = p;
    glUseProgram(p);
}
int loc(const char *n) {
    return glGetUniformLocation(prog, n);
}
void set(const char *n, float x) {
    glUniform1f(loc(n), x);
}
void set(const char *n, int x) {
    glUniform1i(loc(n), x);
}
void set(const char *n, P x) {
    glUniform2f(loc(n), x.x, x.y);
}
void set(const char *n, V x) {
    glUniform3f(loc(n), x.x, x.y, x.z);
}
void set(const char *n, Q x) {
    glUniform4f(loc(n), x.x, x.y, x.z, x.w);
}
void set(const char *n, const M &x) {
    glUniformMatrix4fv(loc(n), 1, GL_FALSE, glm::value_ptr(x));
}
void bindTex(int i, const char *n, GLuint a) {
    glActiveTexture(GL_TEXTURE0 + i);
    glBindTexture(GL_TEXTURE_2D, a);
    set(n, i);
}
void attr(int n, int parts, int stride, int start) {
    glEnableVertexAttribArray(n);
    glVertexAttribPointer(n, parts, GL_FLOAT, GL_FALSE, stride, (void *)(size_t)(start * sizeof(float)));
}
GLuint tex2d(int w, int h, bool depth = false, unsigned char *data = nullptr, int channels = 4,
             bool repeat = false) {
    GLuint id;
    glGenTextures(1, &id);
    glBindTexture(GL_TEXTURE_2D, id);
    glTexImage2D(GL_TEXTURE_2D, 0,
                 depth           ? GL_DEPTH_COMPONENT24
                 : channels == 1 ? GL_R8
                                 : GL_RGBA8,
                 w, h, 0,
                 depth           ? GL_DEPTH_COMPONENT
                 : channels == 1 ? GL_RED
                                 : GL_RGBA,
                 depth ? GL_UNSIGNED_INT : GL_UNSIGNED_BYTE, data);
    for (auto a : {GL_TEXTURE_MIN_FILTER, GL_TEXTURE_MAG_FILTER})
        glTexParameteri(GL_TEXTURE_2D, a, depth ? GL_NEAREST : GL_LINEAR);
    for (auto a : {GL_TEXTURE_WRAP_S, GL_TEXTURE_WRAP_T})
        glTexParameteri(GL_TEXTURE_2D, a, repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE);
    if (data) {
        glGenerateMipmap(GL_TEXTURE_2D);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    }
    return id;
}
struct Target {
    GLuint fb = 0, col = 0, z = 0;
    int w = 0, h = 0;
    void start(int x, int y, bool depth = false) {
        if (!fb)
            glGenFramebuffers(1, &fb);
        glBindFramebuffer(GL_FRAMEBUFFER, fb);
        glViewport(0, 0, x, y);
        if (w == x && h == y)
            return;
        w = x;
        h = y;
        glDeleteTextures(1, &col);
        glDeleteTextures(1, &z);
        if (!depth) {
            col = tex2d(x, y);
            glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, col, 0);
        } else {
            GLenum mode = GL_NONE;
            glDrawBuffers(1, &mode);
            glReadBuffer(GL_NONE);
        }
        z = tex2d(x, y, true);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, z, 0);
        if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
            fprintf(stderr, "Framebuffer %dx%d falhou\n", x, y);
            exit(5);
        }
    }
} scene, mirror, depthMap;
struct Batch {
    GLuint vao = 0, vb = 0, eb = 0, inst = 0;
    int n = 0, count = 0;
    void release() {
        if (vao) {
            glDeleteVertexArrays(1, &vao);
            glDeleteBuffers(1, &vb);
            glDeleteBuffers(1, &eb);
            glDeleteBuffers(1, &inst);
        }
        *this = Batch();
    }
    void upload(const Mesh &mesh, bool stream = false) {
        if (!vao) {
            glGenVertexArrays(1, &vao);
            glGenBuffers(1, &vb);
            glGenBuffers(1, &eb);
            glBindVertexArray(vao);
            glBindBuffer(GL_ARRAY_BUFFER, vb);
            glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, eb);
            int s = sizeof(Vertex);
            attr(0, 3, s, 0);
            attr(1, 3, s, 3);
            attr(2, 3, s, 6);
            attr(3, 1, s, 9);
            attr(4, 2, s, 10);
        }
        n = mesh.ix.size();
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vb);
        glBufferData(GL_ARRAY_BUFFER, mesh.v.size() * sizeof(Vertex), mesh.v.data(),
                     stream ? GL_STREAM_DRAW : GL_STATIC_DRAW);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, n * sizeof(unsigned), mesh.ix.data(),
                     stream ? GL_STREAM_DRAW : GL_STATIC_DRAW);
        glBindVertexArray(0);
    }
    void instances(const vector<V> &pts) {
        if (!inst)
            glGenBuffers(1, &inst);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, inst);
        count = pts.size();
        glBufferData(GL_ARRAY_BUFFER, sizeof(V) * count, pts.data(), GL_STREAM_DRAW);
        attr(5, 3, sizeof(V), 0);
        glVertexAttribDivisor(5, 1);
        glBindVertexArray(0);
    }
    void draw(const M &model = I) {
        if (!n || (inst && !count))
            return;
        set("model", model);
        glBindVertexArray(vao);
        if (inst)
            glDrawElementsInstanced(GL_TRIANGLES, n, GL_UNSIGNED_INT, 0, count);
        else
            glDrawElements(GL_TRIANGLES, n, GL_UNSIGNED_INT, 0);
    }
};
void full() {
    glBindVertexArray(emptyVao);
    glDrawArrays(GL_TRIANGLES, 0, 3);
}
void initGL() {
#ifdef _WIN32
    loadGL();
#endif
    gpu = (const char *)glGetString(GL_RENDERER);
    api = (const char *)glGetString(GL_VERSION);
    printf("GPU %s / %s\n", gpu.c_str(), api.c_str());
    fflush(stdout);
    skyProg = program(fullVS, skyFS);
    sceneProg = program(mainVS, mainFS);
    shadowProg = program(mainVS, depthFS);
    postProg = program(fullVS, postFS);
    uiProg = program(uiVS, uiFS);
    glGenVertexArrays(1, &emptyVao);
    vector<unsigned char> tmp;
    for (size_t i = 0; i < sizeof(glyphs); i += 2)
        tmp.insert(tmp.end(), glyphs[i], glyphs[i + 1]);
    atlas = tex2d(768, 560, false, tmp.data(), 1);
    Rand rng{367};
    tmp.resize(256 * 256 * 4);
    for (auto &v : tmp)
        v = rng.i(0, 256);
    noiseMap = tex2d(256, 256, false, tmp.data(), 4, true);
}
struct Frame {
    V eye, target, sun;
    Q lights;
    float day, t, wet, rain;
    M vp, light;
    void common() {
        set("daylight", day);
        set("clockT", t);
        set("wet", wet);
        set("sun", sun);
        bindTex(0, "grain", noiseMap);
        bindTex(4, "panorama", panorama);
    }
    template <typename Draw> void paint(Draw draw) {
        int sw = max(64, int(W * scaleRes)), sh = max(64, int(H * scaleRes));
        M projection = glm::perspective(glm::radians(fov), float(W) / H, .045f, 1800.f);
        vp = projection * glm::lookAt(eye, target, Y);
        if (shadows) {
            int px = 512 << shadows;
            V p = eye + normalize(target - eye) * 18.f;
            p.y = 0;
            light = glm::ortho(-58.f, 58.f, -58.f, 58.f, .5f, 330.f) * glm::lookAt(p + sun * 175.f, p, Y);
            depthMap.start(px, px, true);
            glClear(GL_DEPTH_BUFFER_BIT);
            glEnable(GL_DEPTH_TEST);
            use(shadowProg);
            set("clockT", t);
            set("vp", light);
            draw(2);
        } else
            light = I;
        for (int pass = reflectQ > 0 ? 1 : 0; pass >= 0; --pass) {
            float q = reflectQ == 1 ? .32f : reflectQ == 2 ? .56f : 1;
            if (pass)
                mirror.start(max(32, int(sw * q)), max(32, int(sh * q)));
            else
                scene.start(sw, sh);
            glClear(GL_DEPTH_BUFFER_BIT);
            glDisable(GL_DEPTH_TEST);
            M cur = pass ? vp * sc({1, -1, 1}) : vp;
            V cam = pass ? eye * V(1, -1, 1) : eye;
            use(skyProg);
            common();
            set("invProj", glm::inverse(cur));
            set("eye", cam);
            full();
            glEnable(GL_DEPTH_TEST);
            use(sceneProg);
            common();
            set("eye", cam);
            set("vp", cur);
            set("pixels", P(sw, sh));
            set("lightVP", light);
            set("reflection", reflectQ);
            set("mirrorPass", pass);
            set("farD", viewDist);
            set("hasShadow", shadows);
            set("headlights", lights);
            bindTex(1, "font", atlas);
            bindTex(2, "mirrorTex", pass || !reflectQ ? noiseMap : mirror.col);
            bindTex(3, "depthTex", shadows ? depthMap.z : noiseMap);
            glActiveTexture(GL_TEXTURE5);
            glBindTexture(GL_TEXTURE_2D_ARRAY, wardrobe);
            set("wardrobe", 5);
            glActiveTexture(GL_TEXTURE6);
            glBindTexture(GL_TEXTURE_2D_ARRAY, materials);
            set("materials", 6);
            draw(pass);
        }
        present();
    }
    void present() {
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
        glViewport(0, 0, W, H);
        glDisable(GL_DEPTH_TEST);
        use(postProg);
        bindTex(0, "source", scene.col);
        bindTex(1, "sceneDepth", scene.z);
        set("occlusion", int(!web && quality >= 2));
        set("aa", int(aa));
        set("rain", rain);
        set("clockT", t);
        full();
    }
} frame;
