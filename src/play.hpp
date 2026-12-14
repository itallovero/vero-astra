#pragma once
Game g;
Batch actors;
Mesh dynamicMesh;
bool testing = false;
float fps = 0;
void camera() {
    bool car = g.driving >= 0;
    auto &c = g.ride();
    float skyAngle = (18 - g.hour) * pi / 12;
    frame.day = sat(.67f + sinf(skyAngle) * 3.1f);
    frame.sun = normalize(V(.148f, max(.028f, sinf(skyAngle)), -cosf(skyAngle)));
    frame.wet = g.wet;
    frame.rain = g.rain;
    frame.t = g.time;
    frame.lights = car ? Q(c.p, dir(c.a)) : Q(0);
    V f = pos(dir(g.yaw) * cosf(g.tilt), sinf(g.tilt));
    V anchor = pos(g.p, surface(g.p) + g.jump +
                            (car ? 1.27f : 1.41f - .32f * crouch - .438f * seated - .98f * swim));
    if (g.first) {
        if (car && c.kind == 12) {
            frame.eye = pos(c.p, surface(c.p) + 1.48f);
        } else if (car) {
            frame.eye = V(c.body() * Q(-c.spec().w * .47f, c.spec().h * .78f, .17f, 1));
            f = pos(dir(g.yaw) * cosf(g.tilt * .84f), sinf(g.tilt * .84f));
        } else
            frame.eye = anchor + Y * (.282f + .041f * g.stride * sinf(g.phase));
    } else {
        V desired = anchor - f * (car ? 5.62f : 3.12f) + Y * (car ? .48f : .135f);
        if (!car)
            desired += pos(rightOf(g.yaw) * .42f);
        float t = 1;
        for (const auto &w : walls) {
            if (w.shore)
                continue;
            P ray = xz(desired - anchor);
            for (int i = 0; i < 2; i++)
                if (abs(ray[i]) < .0001f)
                    ray[i] = .0001;
            P a = (w.p - w.r - xz(anchor)) / ray, b = (w.p + w.r - xz(anchor)) / ray;
            float nearT = max(min(a.x, b.x), min(a.y, b.y)), farT = min(max(a.x, b.x), max(a.y, b.y));
            if (nearT > 0 && farT >= nearT)
                t = min(t, max(.08f, nearT - .048f));
        }
        frame.eye = mix(anchor, desired, t);
        frame.eye.y = max(.39f, frame.eye.y);
    }
    frame.target = frame.eye + f;
}
void drawGame() {
    camera();
    streamWorld();
    auto &b = dynamicMesh;
    b.clear();
    coastalTraffic(b);
    auto vehicle = [&](const Car &c, bool focus) {
        if (c.stored || !visible(c.p, 4))
            return;
        float d = length(c.p - g.p);
        if (!focus && (d > 148 || blocked(c.p, c.spec().l)))
            return;
        float door = (&c == &g.ride() && g.transition) ? sinf(pi * sat(g.transT / .46f)) * 1.12f : 0;
        carMesh(b, c,
                d < (quality <= 1   ? 10.f
                     : quality == 2 ? 19.f
                                    : 30.f) ||
                    focus,
                focus && g.first, door);
        if (focus && !g.first && c.kind == 12 && !g.transition)
            person(b, c.p, c.a, 0, 0, 0, 0, g.outfit, 0, true, 0, true, c.roll);
        V o = pos(c.p, surface(c.p) + .041f);
        b.plane(o, pos(rightOf(c.a)) * 1.38f, pos(dir(c.a)) * 2.62f, ink, 21);
    };
    for (int i = 0; i < int(g.cars.size()); i++)
        vehicle(g.cars[i], i == g.driving);
    for (int i = 0; i < traffic; i++)
        vehicle(g.trafficCars[i], false);
    for (int k : {0, 1, 5}) {
        P p(-20, shops[k].z - 5);
        if (length(g.p - p) < 56 && visible(p, 4)) {
            auto demo = makeCar(k == 0 ? 4 : k == 1 ? 1 : 3, p, 1.28f);
            vehicle(demo, false);
        }
    }
    if (!g.first && (g.driving < 0 || g.transition)) {
        person(b, g.p, g.face, g.phase, g.stride, 0, g.jump, g.outfit, g.action * 2);
        b.plane(pos(g.p, surface(g.p) + .022f), X * .43f, -Z * .4f, ink, 21);
    }
    if (g.first && g.driving < 0 && max(weaponPose, phone) > .015f) {
        M prev = b.m;
        float f = max(weaponPose, phone);
        float kick = sinf(pi * g.recoil / .49f);
        b.m = glm::inverse(glm::lookAt(frame.eye, frame.target, Y)) *
              tr({.21f - .132f * inspect + .015f * g.stride * cosf(g.phase),
                  -.176f - (1 - f) * .35f + .092f * inspect + .015f * g.stride * sinf(g.phase) + .03f * kick,
                  -.425f + .069f * inspect + .048f * kick}) *
              ry(inspect * .61f);
        V skin = rgb(0xc68862);
        b.tube({.12, -.158, .34}, {0, -.064, .042}, .084, .041, skin, SKIN, 22);
        b.tube({.036, -.096, .148}, {.021, -.083, .105}, .064, .058, ink, JEANS, 24);
        b.ball({0, -.061, .01}, {.06, .029, .087}, skin, SKIN, 16, 9);
        for (int k = 0; k < 4; k++) {
            V a(-.039f + .023f * k, -.042, -.051);
            b.ball(a, {.014, .018, .048}, skin, SKIN, 9, 6);
        }
        b.ball({.054, -.027, .017}, {.019, .022, .053}, skin, SKIN, 12, 8);
        if (phone > .1) {
            b.m = b.m * rx(-.24);
            b.box({0, .042, 0}, {.107, .21, .016}, ink, METAL);
            b.box({0, .04, .009}, {.097, .182, .003}, blueGlass, GLASS);
            b.label("VERO", {0, .092, .013}, .022, aqua, SIGN);
            for (int i = 0; i < 5; i++)
                b.box({0, .056f - i * .018f, .013}, {.069, .004, .001}, i == 1 ? gold : white, LIT);
        } else {
            b.m = b.m * rx(.51f + .28f * inspect + .24f * kick);
            gadget(b, equipped, g.time);
        }
        b.m = prev;
    }
    for (int i = 0; i < people; i++) {
        auto w = g.crowd[i];
        float d = length(w.p - g.p);
        if (d > 73 || !visible(w.p, 2) || blocked(w.p, .75f))
            continue;
        b.plane(pos(w.p, surface(w.p) + .025f), X * .44f, -Z * .39f, ink, 21);
        person(b, w.p, w.a, w.phase,
               w.stun > 0    ? 0
               : w.panic > 0 ? 1
                             : w.gait,
               w.id, 0, 0, w.stun > 0 && w.stun < 3 ? 1 : 0, d < 13, w.fall);
    }
    for (int i = 0; i < 6; i++)
        if (length(g.p - P(-26, shops[i].z)) < 40)
            person(b, {-26, shops[i].z}, pi / 2, 0, 0, i + 5);
    for (int i = 0; i < 3; i++) {
        P p(19.92f, kiosks[i]);
        if (length(g.p - p) < 37 && visible(p, 2))
            person(b, p, -pi / 2, g.time, 0, 11 + i, 0, 0, .32f + .12f * sinf(g.time));
    }
    for (auto &a : g.particles)
        b.rod(a.p, a.p + a.v * .044f, .018, a.c, LIT, 4);
    if (g.job == ferry) {
        P target = jobs[ferry].route[g.stage];
        V pivot = pos(target, surface(target));
        V beacon = pivot + Y * (2.53f + .096f * sinf(g.time * 3.f));
        for (float axis : {-1.f, 1.f})
            b.rod(beacon, beacon + Y * .26f + pos(rightOf(g.yaw)) * axis * .228f, .043,
                  g.handoff() ? aqua : gold, LIT);
        P crew = jobs[ferry].route[2] + P(1.29, 0);
        if (length(g.p - crew) < 61) {
            person(b, crew, heading(g.p - crew), 0, 0, 5, 0, 0, .21f + .13f * sinf(g.time));
            V dock = pos(crew, surface(crew));
            b.plane(dock + Y * .028f, X * .49f, -Z * .48f, ink, 21);
            for (int k = 0; k < 3; k++) {
                V crate = dock + V(k % 2 * .63f, .191f + .382f * (k / 2), -1.04);
                b.box(crate, {.586, .38, .372}, rgb(0x246579));
                b.box(crate + Y * .16f, {.611, .091, .394}, white);
                b.label("MARÉ", crate + Z * .19f, .098, white, INK);
            }
        }
    } else if (g.job >= 0) {
        V p = pos(jobs[g.job].route[g.stage]);
        float span = g.job == sprint ? 3.05f : 4.f;
        if (g.job == sprint) {
            const char *sign = g.stage == 0                   ? "LARGADA"
                               : g.stage == 7                 ? "CHEGADA"
                               : g.stage == 1 || g.stage == 3 ? "<   ESQUERDA"
                               : g.stage == 2 || g.stage == 4 ? "DIREITA   >"
                                                              : "PONTE";
            b.box(p + Y * 4.63f, {span * 2, 1.17, .14}, ink);
            b.label(sign, p + Y * 4.64f + Z * .085f, .74, aqua);
            b.box(p + Y * .033f, {span * 2, .032, .32}, gold, LIT);
        }
        for (float j : {-1.f, 1.f}) {
            b.rod(p + X * j * span, p + X * j * span + Y * 4.f, .094, gold, LIT);
            if (g.job != sprint)
                b.rod(p + Y * (4.5f + .21f * sinf(g.time * 5)), p + X * j * 1.42f + Y * 5.84f, .136, gold,
                      LIT);
        }
        b.rod(p - X * span + Y * 4.f, p + X * span + Y * 4.f, .09, gold, LIT);
    }
    actors.upload(b, true);
    frame.paint([](int pass) {
        drawWorld(pass);
        if (!pass) {
            glEnable(GL_BLEND);
            glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        }
        actors.draw();
        glDisable(GL_BLEND);
    });
}
const string scenes[] = {"Centro de dia",   "Orla à noite", "Tráfego intenso",  "Alta velocidade",
                         "Impacto frontal", "Calçadão",     "Chuva e reflexos", "Astra Motors"};
struct Benchmark {
    bool running = false;
    Game backup;
    int index = 0, oldPeople = 0, oldTraffic = 0;
    double cpu0 = 0, real0 = 0;
    float ramPeak = 0, busy = 0;
    double start = 0, previous = 0;
    float seconds = 3;
    vector<double> samples;
    vector<string> lines;
    double cpuTime() {
#ifdef _WIN32
        FILETIME create, exit, kernel, user;
        if (GetProcessTimes(GetCurrentProcess(), &create, &exit, &kernel, &user)) {
            auto ticks = [](FILETIME f) {
                return (double(f.dwHighDateTime) * 4294967296. + f.dwLowDateTime) * 1e-7;
            };
            return ticks(kernel) + ticks(user);
        }
#endif
        return 0;
    }
    void startRun() {
        cpu0 = cpuTime();
        real0 = glfwGetTime();
        busy = ramPeak = 0;

        oldPeople = people;
        oldTraffic = traffic;
        backup = g;
        running = true;
        index = -1;
        lines.clear();
        samples.clear();
        next();
    }
    void next() {
        ++index;
        g = Game();
        g.init();
        g.saving = false;
        g.wetLock = true;
        people = oldPeople;
        traffic = oldTraffic;
        if (index == 2)
            traffic = web ? 24 : 39;
        if (index == 5)
            people = web ? 48 : 80;
        g.hour = index == 0 || index == 5 ? 12 : index == 1 ? 22 : 17.58;
        if (index == 0)
            g.p = {-80, 48};
        if (index == 2)
            for (int i = 0; i < traffic; i++) {
                auto &c = g.trafficCars[i];
                c.p = c.home = P((i % 2 ? 1.8f : -1.8f), float(44 - i * 5));
                c.a = i % 2 ? 0 : pi;
            }
        if (index == 3 || index == 4) {
            g.driving = 0;
            g.ride().p = g.p = index == 3 ? P(5.8, 120) : P(-2, -17);
            g.ride().a = g.yaw = index == 4 ? -pi / 2 : 0;
            g.ride().v = dir(g.yaw) * (index == 4 ? 0.f : 96.f);
        }
        if (index == 5)
            for (int i = 0; i < people; i++) {
                auto &w = g.crowd[i];
                w.p = w.route = P(9 + i % 5 * 1.33f, 47 - i * 1.13f);
            }
        if (index == 6)
            g.rain = g.wet = 1;
        if (index == 7) {
            g.p = {-15, 26};
            g.yaw = -pi / 2;
        }
        start = previous = 0;
    }
    void stop(bool complete) {
        g = backup;
        people = oldPeople;
        traffic = oldTraffic;
        running = false;
        g.panel(complete ? Report : Pause);
    }
    void update(double now) {
#ifdef _WIN32
        PROCESS_MEMORY_COUNTERS mem{};
        if (GetProcessMemoryInfo(GetCurrentProcess(), &mem, sizeof mem))
            ramPeak = max(ramPeak, float(mem.WorkingSetSize) / 1048576);
        if (threads > 0 && now - real0 > .5)
            busy = float((cpuTime() - cpu0) * 100 / ((now - real0) * threads));
#endif
        if (start == 0) {
            start = previous = now;
            return;
        }
        if (index == 4 && now - start > .66 && previous - start <= .66)
            g.ride().v = dir(g.yaw) * 33.f;
        if (now - start > .33)
            samples.push_back((now - previous) * 1000);
        previous = now;
        if (index == 0 || index == 1 || index == 5 || index == 7)
            g.yaw = (index == 7 ? -pi / 2 : -.14f) + .35f * sinf(float(now - start) * 1.26f);
        if (now - start < seconds + .33 || samples.size() < 4)
            return;
        double total = accumulate(samples.begin(), samples.end(), 0.);
        sort(samples.begin(), samples.end(), greater<double>());
        int n = samples.size(), slow = max(1, int(ceil(n * .01)));
        string row = scenes[index] + "    " + num(1000 * n / total, 1) + "   /   " +
                     num(1000 / samples[0], 1) + "   /   " +
                     num(1000 * slow / accumulate(samples.begin(), samples.begin() + slow, 0.), 1) +
                     "   /   " + num(total / n, 1);
        printf("BENCH %s   frames=%d   %dx%d\n", row.c_str(), n, scene.w, scene.h);
        fflush(stdout);
        lines.push_back(row);
        samples.clear();
        if (index == 7) {
            if (ramPeak > 0)
                printf("Working set peak %.1f MiB, CPU %.2f%%\n", ramPeak, busy);
            stop(true);
        } else
            next();
    }
} bench;
void hardware() {
    int mon = 0;
    GLFWmonitor **list = glfwGetMonitors(&mon);
    if (mon && list) {
        auto mode = glfwGetVideoMode(list[0]);
        if (mode) {
            screenW = mode->width;
            screenH = mode->height;
            hz = mode->refreshRate;
        }
    }
#ifdef __EMSCRIPTEN__
    screenW = EM_ASM_INT({return screen.width});
    screenH = EM_ASM_INT({return screen.height});
    threads = EM_ASM_INT({ return navigator.hardwareConcurrency || 0; });
    ram = EM_ASM_INT({ return navigator.deviceMemory || 0; }) * 1024;
    char *device = (char *)EM_ASM_PTR({
        let gl = Module.canvas.getContext('webgl2');
        let ext = gl.getExtension('WEBGL_debug_renderer_info');
        return stringToNewUTF8(ext ? gl.getParameter(ext.UNMASKED_RENDERER_WEBGL) : "WebGL2")
    });
    gpu = device;
    free(device);
    hz = 0;
#else
    threads = thread::hardware_concurrency();
#ifdef _WIN32
    DWORD count = 0;
    GetLogicalProcessorInformation(nullptr, &count);
    vector<SYSTEM_LOGICAL_PROCESSOR_INFORMATION> info(count / sizeof(SYSTEM_LOGICAL_PROCESSOR_INFORMATION));
    if (count && GetLogicalProcessorInformation(info.data(), &count)) {
        for (auto &record : info)
            if (record.Relationship == RelationProcessorCore)
                cores++;
    }
    MEMORYSTATUSEX status{};
    status.dwLength = sizeof(status);
    if (GlobalMemoryStatusEx(&status))
        ram = status.ullTotalPhys >> 20;
    int buf[4];
    char brand[49] = {};
    for (int i = 0; i < 3; i++) {
        __cpuid(buf, 0x80000002 + i);
        memcpy(brand + i * 16, buf, 16);
    }
    cpu = brand;
    IDXGIFactory *factory = nullptr;
    if (SUCCEEDED(CreateDXGIFactory(__uuidof(IDXGIFactory), (void **)&factory))) {
        IDXGIAdapter *ad = nullptr;
        for (int i = 0; factory->EnumAdapters(i, &ad) == S_OK; i++) {
            DXGI_ADAPTER_DESC d{};
            ad->GetDesc(&d);
            vram = max(vram, int(d.DedicatedVideoMemory >> 20));
            ad->Release();
        }
        factory->Release();
    }
#endif
#endif
    bool soft = gpu.find("llvmpipe") != string::npos || gpu.find("SwiftShader") != string::npos ||
                gpu.find("Basic Render") != string::npos;
    recommend = soft ? 0 : web ? (threads >= 8 ? 2 : 1) : vram >= 10500 ? 4 : vram >= 5800 ? 2 : 1;
    // Conservative 1080p target with adaptive resolution on a discrete 8 GiB card.
    if (!web && !soft && vram >= 7500 && ram >= 14200 && gpu.find("RTX 4060") != string::npos)
        recommend = 3;
    applyPreset(-1);
}
void windowSettings() {
#ifndef __EMSCRIPTEN__
    auto monitor = glfwGetPrimaryMonitor();
    auto mode = glfwGetVideoMode(monitor);
    int nx[] = {1280, 1600, 1920, 2560, 3840}, w = nx[displaySize], h = w * 9 / 16;
    if (windowMode == 2) {
        w = mode->width;
        h = mode->height;
    }
    glfwSetWindowAttrib(window, GLFW_DECORATED, windowMode != 2);
    glfwSetWindowMonitor(window, windowMode == 1 ? monitor : nullptr, max(0, (mode->width - w) / 2),
                         max(0, (mode->height - h) / 2), w, h, GLFW_DONT_CARE);
    glfwSwapInterval(vsync ? 1 : 0);
#endif
}
