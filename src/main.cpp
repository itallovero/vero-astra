#include "base.hpp"
#include "render.hpp"
#include "assets.hpp"
#include "world.hpp"
#include "coast.hpp"
#include "vehicles.hpp"
#include "people.hpp"
#include "game.hpp"
#include "play.hpp"
#include "ui.hpp"
#include "../tests/check.hpp"

double before = 0;
int captureFrame = 0;
string shot;
bool autoBench = false, cleanView = false;
void audio() {
    float tone = 48 + abs(g.ride().speed()) * 2, volume = (mute || g.menu != Play) ? 0.f
                                                          : g.driving < 0          ? .0f
                                                                                   : .062f;
    bool quiet = mute || g.menu != Play;
    float effect = quiet ? 0 : g.sound;
    float surf = quiet ? 0 : sat((g.p.x + 12) / 44.f) * (.031f + .013f * sinf(g.time * 1.21f));
    float rain = quiet ? 0 : .023f * g.rain;
#ifdef __EMSCRIPTEN__
    EM_ASM(
        {
            if (window.citySound)
                window.citySound($0, $1, $2, $3, $4)
        },
        tone, volume, effect, surf, rain);
#elif defined(_WIN32)
    static HWAVEOUT device = nullptr;
    static WAVEHDR waves[5]{};
    static short samples[5][1536];
    static float phase = 0, wash = 0;
    static Rand rand{7852};
    static bool failed = false;
    if (failed)
        return;
    if (!device) {
        WAVEFORMATEX fmt{WAVE_FORMAT_PCM, 1, 24000, 48000, 2, 16, 0};
        if (waveOutOpen(&device, WAVE_MAPPER, &fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
            failed = true;
            return;
        }
    }
    for (int j = 0; j < 5; j++) {
        auto &h = waves[j];
        if (h.dwFlags & WHDR_INQUEUE)
            continue;
        if (!h.lpData) {
            h.lpData = (LPSTR)samples[j];
            h.dwBufferLength = sizeof(samples[j]);
            waveOutPrepareHeader(device, &h, sizeof(h));
        }
        for (auto &sample : samples[j]) {
            phase = fmodf(phase + tone * tau / 24000, tau);
            float noise = rand.f(-1, 1);
            wash += .138f * (noise - wash);
            sample = short(31000 * (volume * (sinf(phase) + .4f * sinf(2 * phase) + .18f * sinf(3 * phase)) +
                                    (.073f * effect + rain) * noise + surf * wash));
        }
        waveOutWrite(device, &h, sizeof(h));
    }
#else
    (void)tone;
    (void)volume;
    (void)effect;
    (void)surf;
    (void)rain;
#endif
}
void step() {
    glfwPollEvents();
#ifdef __EMSCRIPTEN__
    int w = EM_ASM_INT({return Math.max(320, innerWidth)}),
        h = EM_ASM_INT({return Math.max(180, innerHeight)});
    if (w != W || h != H) {
        W = w;
        H = h;
        glfwSetWindowSize(window, W, H);
    }
#else
    glfwGetFramebufferSize(window, &W, &H);
    if (!W || !H) {
        glfwWaitEventsTimeout(.12);
        return;
    }
#endif
    double now = glfwGetTime(), diff = max(.0001, now - before);
    if (!web && fpsCap && diff < 1. / fpsCap) {
        this_thread::sleep_for(chrono::duration<double>(1. / fpsCap - diff));
        now = glfwGetTime();
        diff = now - before;
    }
    before = now;
    float dt = captureFrame > 0 ? 1.f / 60 : min(.25, double(diff));
    static double elapsed = 0;
    static int ticks = 0;
    elapsed += diff;
    ticks++;
    if (elapsed > .83) {
        fps = ticks / elapsed;
        ticks = 0;
        elapsed = 0;
        if (adaptive && g.menu == Play && !bench.running && !autoBench) {
            if (fps < 37)
                scaleRes = max(.42f, scaleRes * .92f);
            else if (fps > 57)
                scaleRes = min(1.f, scaleRes + .03f);
        }
    }
    ui.begin();
    bool playing = g.menu == Play;
    mainKeys();
    bool want = g.menu == Play && !bench.running;
    if (!web)
        pointer(want);
    if (playing && g.menu != Play)
        g.save();
    if (g.menu == Play && !playing && !bench.running)
        g.save();
#ifdef __EMSCRIPTEN__
    if (!want && captured)
        pointer(false);
    if (want && !captured && click && playing) {
        pointer(true);
        click = false;
    }
#endif
    if (g.menu == Play) {
        if (playing && !bench.running && !captureFrame) {
            float turn =
                float(dx) * .00238f * sensitivity + (down(GLFW_KEY_RIGHT) - down(GLFW_KEY_LEFT)) * dt * 1.92f;
            if (g.driving >= 0) {
                g.orbit += turn;
                if (turn != 0)
                    g.autoCam = 1.28f;
            } else
                g.yaw += turn;
            g.tilt = clamp(g.tilt - float(dy) * .00212f * sensitivity +
                               (down(GLFW_KEY_UP) - down(GLFW_KEY_DOWN)) * dt,
                           -.93f, .72f);
        }
        int n = max(1, int(ceil(dt * 60 * physics)));
        for (int i = 0; i < n; i++)
            g.tick(dt / n);
    } else
        g.notifyT -= dt;
    if (bench.running)
        bench.update(now);
    if (hit(GLFW_KEY_F2))
        cleanView = !cleanView;
    if (g.menu == Play || !scene.col || bench.running)
        drawGame();
    else
        frame.present();
    if (!cleanView || g.menu != Play || bench.running)
        overlay();
    ui.finish();
    audio();
    if (!web && captureFrame > 0 && !--captureFrame) {
        vector<unsigned char> a(W * H * 4);
        glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, a.data());
        ofstream out(shot + ".ppm", ios::binary);
        out << "P6\n" << W << " " << H << "\n255\n";
        for (int y = H - 1; y >= 0; y--)
            for (int x = 0; x < W; x++)
                out.write((char *)a.data() + 4 * (x + y * W), 3);
        glfwSetWindowShouldClose(window, true);
    }
    glfwSwapBuffers(window);
#ifdef __EMSCRIPTEN__
    EM_ASM({
        if (window.cityReady)
            window.cityReady();
    });
#endif
    if (autoBench && !bench.running)
        glfwSetWindowShouldClose(window, true);
    fill(begin(tap), end(tap), false);
    click = false;
    dx = dy = 0;
}
void keys(GLFWwindow *, int key, int, int action, int) {
    if (key >= 0 && key < 512) {
        held[key] = action != GLFW_RELEASE;
        if (action == GLFW_PRESS)
            tap[key] = true;
    }
}
void mouse(GLFWwindow *, double x, double y) {
    if (!web || !captured) {
        dx += x - mx;
        dy += y - my;
    }
    mx = x;
    my = y;
}
void button(GLFWwindow *, int k, int action, int) {
    if (k == 0 && action == GLFW_PRESS) {
        if (web && g.menu == Play && !captured) {
            pointer(true);
            return;
        }
        click = true;
    }
}
// Lossless, fixed-timestep capture of a scripted playthrough for FFmpeg.
#ifndef __EMSCRIPTEN__
void replay() {
    applyPreset(3);
    g.wetLock = true;
    g.saving = false;
    vector<unsigned char> raw(W * H * 4);
    ofstream out("replay.rgba", ios::binary);
    for (int tick = 0; tick < 432; tick++) {
        int k = tick - 72;
        if (tick == 0) {
            g.p = {10.14, 51.15};
            g.yaw = -.038f;
            held['W'] = true;
        }
        if (k == 0) {
            held['W'] = false;
            g = Game();
            g.init();
            g.saving = false;
            g.wetLock = true;
        }
        ui.begin();
        float dt = 1.f / 24;
        if (k == 6) {
            tap['F'] = true;
            g.interaction();
            tap['F'] = false;
        }
        if (k == 24)
            held['W'] = true;
        if (k == 95) {
            g.first = true;
            g.tilt = -.18f;
        }
        if (k == 160) {
            held['W'] = false;
            g = Game();
            g.init();
            g.saving = false;
            g.wetLock = true;
            g.p = {10, -37};
            g.yaw = .61;
            g.tilt = -.035;
        }
        if (k >= 160 && k < 215)
            g.yaw -= .009f;
        if (k == 215) {
            g.p = {-15, 25};
            g.yaw = -1.38;
            g.tilt = -.079;
        }
        if (k >= 215 && k < 265)
            g.yaw -= .007f;
        if (k == 265) {
            g.p = {5.8, 39};
            g.driving = g.last = 1;
            g.cars[1].p = g.p;
            g.cars[1].a = 0;
            g.hour = 18.11;
            g.rain = g.wet = 1;
            g.yaw = 0;
            held['W'] = true;
        }
        for (int i = 0; i < 8; i++)
            g.tick(dt / 8);
        drawGame();
        overlay();
        ui.finish();
        glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, raw.data());
        out.write((char *)raw.data(), raw.size());
        glfwSwapBuffers(window);
    }
}
#endif

int main(int argc, char **argv) {
    string mode = argc > 1 ? argv[1] : "";
    if (mode == "--test") { /* Collision walls used by the headless tests. */
        walls.push_back({{33, 0}, {1, 665}, true});
        wall(-150, -648, 370, 4);
        return runTests();
    }
    if (!glfwInit())
        return 1;
#ifndef __EMSCRIPTEN__
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#else
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
    W = EM_ASM_INT({return innerWidth});
    H = EM_ASM_INT({return innerHeight});
#endif
    if (mode == "--replay") {
        W = 1024;
        H = 576;
    }
    if (mode == "--shot" && argc > 2) {
        shot = argv[2];
        captureFrame = 10;
        W = 1600;
        H = 900;
    }
    window = glfwCreateWindow(W, H, "VERO CITY    /    ASTRA", nullptr, nullptr);
    if (!window) {
#ifdef _WIN32
        MessageBoxA(nullptr, "OpenGL 3.3 indisponivel. Verifique o driver de video.", "VERO CITY", MB_OK);
#endif
        return 1;
    }
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetKeyCallback(window, keys);
    glfwSetCursorPosCallback(window, mouse);
    glfwSetMouseButtonCallback(window, button);
    glfwSetWindowFocusCallback(window, [](GLFWwindow *, int focused) {
        if (!focused && !bench.running && !captureFrame) {
            fill(begin(held), end(held), false);
            if (g.menu == Play)
                g.panel(Pause);
            g.save();
        }
    });
    initGL();
    hardware();
#ifdef __EMSCRIPTEN__
    EM_ASM({window.progressVC(.71)});
    emscripten_set_mousemove_callback(EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, 0,
                                      [](int, const EmscriptenMouseEvent *e, void *) -> bool {
                                          if (captured) {
                                              dx += e->movementX;
                                              dy += e->movementY;
                                          }
                                          return false;
                                      });
    emscripten_set_pointerlockchange_callback(
        EMSCRIPTEN_EVENT_TARGET_DOCUMENT, nullptr, 0,
        [](int, const EmscriptenPointerlockChangeEvent *e, void *) -> bool {
            if (!e->isActive && captured) {
                captured = false;
                if (g.menu == Play && !bench.running)
                    g.panel(Pause);
            }
            return false;
        });
#endif
    loadArt();
    buildWorld();
    g.init();
    if (mode.empty()) {
        g.load();
        if (!web) {
            if (recommend >= 3 &&
                ((screenW == 1920 && screenH == 1080) || (screenW > 1920 && screenH > 1080))) {
                displaySize = 2;
                windowMode = screenW == 1920 ? 2 : 0;
                windowSettings();
            }
            glfwSwapInterval(vsync ? 1 : 0);
        }
    } else
        g.saving = false;
#ifndef __EMSCRIPTEN__
    if (mode == "--percurso") {
        // Drive the menu and walk the whole delivery with the production collision geometry.
        auto press = [](int k) {
            tap[k] = true;
            mainKeys();
            tap[k] = false;
        };
        press('M');
        for (int i = 0; i < ferry; ++i)
            press('S');
        press(GLFW_KEY_ENTER);
        const int initial = g.money;
        held['W'] = held[GLFW_KEY_LEFT_SHIFT] = true;
        for (int i = 0; i < 3; i++) {
            const P target = jobs[ferry].route[i];
            for (int frameIndex = 0; frameIndex < 3600 && length(target - g.p) > .5f; frameIndex++) {
                g.yaw = heading(target - g.p);
                g.tick(1.f / 120);
            }
            printf("Stops %d: %.2f, %.2f at %.2fs\n", i + 1, g.p.x, g.p.y, g.time);
            if (g.job != ferry || i != g.stage || !g.handoff())
                return 2;
            press('E');
        }
        if (g.job != -1 || g.money != initial + jobs[ferry].prize || g.completed != 1)
            return 3;
        printf("OK reward %d\n", g.money - initial);
        glfwTerminate();
        return 0;
    }
#endif
    if (mode == "--bench" && argc > 2) {
        applyPreset(clamp(atoi(argv[2]), 0, int(levels.size()) - 1));
        autoBench = true;
        bench.startRun();
    }
    if (mode == "--shot") {
        applyPreset(3);
        g.wetLock = true;
        if (shot == "cast" || shot == "portrait" || shot == "walk") {
            cleanView = true;
            g.first = true;
            g.p = {11.1f, 49.f};
            g.tilt = -.195f;
            g.yaw = 0;
            people = shot == "portrait" ? 1 : 4;
            for (int i = 0; i < people; i++) {
                Walker &actor = g.crowd[i];
                actor.p = actor.route = P(11.1f + (i - 1.5f) * 1.04f, 46.2f);
                if (shot == "portrait")
                    actor.p = actor.route = P(11.1f, 47.6f);
                actor.a = pi;
                actor.id = i + 1;
                actor.speed = shot == "walk" ? 1.18f : 0;
                if (shot != "walk")
                    actor.stun = 10;
            }
        }
        if (shot == "barca") {
            g.startJob(ferry);
            g.stage = 2;
            g.timer = 42.5f;
            g.notifyT = 0;
            g.time = 39.1f;
            g.p = {38.2, -110.9};
            g.yaw = g.face = 2.32f;
            g.tilt = -.144f;
        }
        if (shot == "travessia") {
            g.p = {12.5, 47};
            g.yaw = -.66;
            g.tilt = -.13;
            g.face = -.67;
            g.hour = 16.91;
            held['W'] = true;
        }
        if (shot == "cockpit") {
            g.first = true;
            g.p = g.ride().p;
            g.driving = 0;
            g.tilt = -.24;
        }
        if (shot == "sprint") {
            g.driving = g.last = 0;
            g.p = g.cars[0].p = {5.67, 49.2};
            g.cars[0].v = {0, -6};
            g.startJob(sprint);
            g.notifyT = 0;
        }
        if (shot == "drive") {
            g.p = g.cars[1].p = {5.7, 39};
            g.cars[1].a = 0;
            g.driving = g.last = 1;
            g.cars[1].v = {0, -19};
            g.hour = 17.8;
        }
        if (shot == "rain") {
            g.wet = g.rain = 1;
            g.hour = 19;
            g.p = {-5, 38};
            g.yaw = -.26;
        }
        if (shot == "inside") {
            g.p = {-15, 25};
            g.yaw = -1.38;
            g.tilt = -.079;
        }
        if (shot == "pier") {
            g.p = {10, -37};
            g.yaw = .64;
            g.tilt = -.035;
        }
        if (shot == "hero") {
            cleanView = true;
            g.p = {7.57, 50.54};
            g.yaw = -.42;
            g.face = -.028;
            g.tilt = -.056;
            g.cars[0].p = {5.12, 48.62};
            g.cars[0].a = -.35;
            g.hour = 17.52;
        }
        if (shot == "marina") {
            g.p = {31.3, -90};
            g.yaw = 1.63;
            g.tilt = -.13;
            g.hour = 16.6;
        }
        if (shot == "moto") {
            g.driving = g.last = 16;
            g.p = g.cars[16].p;
            g.yaw = .53;
            g.hour = 16.68;
        }
        if (shot == "terminal") {
            g.p = {-318, 337};
            g.yaw = 1.17;
            g.hour = 15.2;
        }
        if (shot == "fleet") {
            g.p = {-71, -180};
            g.yaw = -.54;
            g.tilt = -.19;
            g.hour = 15;
        }
        if (shot == "bridge") {
            g.p = {4, -418};
            g.yaw = -.05;
            g.tilt = .06;
            g.hour = 16;
        }
        if (shot == "swim") {
            g.p = {39, -68};
            g.hour = 14;
            g.tilt = -.23;
            g.yaw = .87;
            swim = 1;
        }
        if (shot == "beach") {
            g.p = {29, -57};
            g.hour = 14;
            g.tilt = -.22;
            g.yaw = 1.13;
        }
        if (shot == "pulse") {
            g.first = true;
            g.wear = true;
            g.examine = 1.64f;
            weaponPose = 1;
        }
        if (shot == "bench") {
            g.p = {14.38, -4};
            g.face = -pi / 2;
            g.restOnBench = true;
            g.yaw = 1.86f;
            seated = 1;
        }
        if (shot == "front") {
            g.p = {9.33, 43.7};
            g.yaw = -2.61;
            g.tilt = -.18;
            g.first = true;
        }
    }
    dx = dy = 0;
    before = glfwGetTime();
    printf("READY\n");
    fflush(stdout);
#ifdef __EMSCRIPTEN__
    EM_ASM({window.progressVC(.94)});
    emscripten_set_main_loop(step, 0, true);
#else
    if (mode == "--replay")
        replay();
    else
        while (!glfwWindowShouldClose(window))
            step();
    g.save();
    glfwTerminate();
#endif
    return 0;
}
