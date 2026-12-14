#pragma once
struct Pixel {
    P p;
    Q c;
    P uv;
};
struct Canvas {
    vector<Pixel> v;
    GLuint vao = 0, buf = 0;
    float w = 1280, h = 720;
    void begin() {
        v.clear();
        w = max(1280.f, 720.f * W / H);
        h = w * H / W;
    }
    void triangle(P a, P b, P d, V c, float opacity = 1) {
        for (P p : {a, b, d})
            v.push_back({p, Q(c, opacity), P(-1)});
    }
    void box(float x, float y, float width, float height, V c, float opacity = 1) {
        P a(x, y), b(x + width, y), d(x, y + height), e(x + width, y + height);
        triangle(a, b, d, c, opacity);
        triangle(d, b, e, c, opacity);
    }
    void line(P a, P b, float width, V col, float op = 1) {
        if (length(b - a) < .01)
            return;
        P d = normalize(b - a);
        d = P(d.y, -d.x) * width * .5f;
        triangle(a - d, a + d, b + d, col, op);
        triangle(b + d, a - d, b - d, col, op);
    }
    void disk(P p, float r, V c, float op = 1) {
        for (int i = 0; i < 42; i++)
            triangle(p, p + dir(tau * i / 42) * r, p + dir(tau * (i + 1) / 42) * r, c, op);
    }
    void pill(float x, float y, float width, float height, V color, float opacity = 1) {
        float r = height * .5f;
        box(x + r, y, width - height, height, color, opacity);
        for (float s : {-1.f, 1.f}) {
            P c(x + (s < 0 ? r : width - r), y + r);
            for (int k = 0; k < 18; k++)
                triangle(c, c + dir(pi * k / 18) * P(s * r, r), c + dir(pi * (k + 1) / 18) * P(s * r, r),
                         color, opacity);
        }
    }
    void arc(P p, float r, float start, float range, float thick, V color) {
        int count = 1 + int(range * 17);
        for (int i = 0; i < count; i++) {
            P a = dir(start + i * range / count), b = dir(start + (i + 1) * range / count);
            triangle(p + a * r, p + b * r, p + a * (r + thick), color);
            triangle(p + a * (r + thick), p + b * r, p + b * (r + thick), color);
        }
    }
    void text(string s, float x, float y, float size, V color = white, int align = 0) {
        if (align)
            x -= widthOf(s, size) * (align == 1 ? .5f : 1.f);
        Q c(color, 1);
        for (int i = 0; i < int(s.size());) {
            int k = glyph(s, i);
            P a{x - 3 * size / 34, y}, b = a + P(48, 40) * (size / 34.f), u = P(k % 16 / 16.f, k / 16 / 14.f),
                                       e = u + P(1.f / 16, 1.f / 14);
            Pixel l = {a, c, u}, r = {b, c, e};
            v.insert(v.end(), {l, {{b.x, a.y}, c, {e.x, u.y}}, r, l, r, {{a.x, b.y}, c, {u.x, e.y}}});
            x += advances[k] * size / 34;
        }
    }
    void finish() {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        use(uiProg);
        bindTex(0, "font", atlas);
        set("size", P(w, h));
        if (!vao) {
            glGenVertexArrays(1, &vao);
            glGenBuffers(1, &buf);
            glBindVertexArray(vao);
            glBindBuffer(GL_ARRAY_BUFFER, buf);
            attr(0, 2, sizeof(Pixel), 0);
            attr(1, 4, sizeof(Pixel), 2);
            attr(2, 2, sizeof(Pixel), 6);
        }
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, buf);
        glBufferData(GL_ARRAY_BUFFER, v.size() * sizeof(Pixel), v.data(), GL_STREAM_DRAW);
        glDrawArrays(GL_TRIANGLES, 0, v.size());
        glDisable(GL_BLEND);
    }
} ui;
const V dark = rgb(0x11152b), muted = rgb(0xc0c8dc), lime = rgb(0x69ffda);
string qualityName() {
    return preset == -2   ? "Personalizado"
           : preset == -1 ? "Automático  /  " + levels[recommend]
                          : levels[preset];
}
vector<string> options() {
    vector<string> list = {"Perfil      " + qualityName(),
                           "Escala 3D      " + num(scaleRes * 100) + "%",
                           "Sombras      " + (shadows ? num(512 << shadows) + " px" : "Off"),
                           "Reflexos      " + vector<string>{"Céu", "32%", "56%", "100%"}[reflectQ],
                           "Distância      " + num(viewDist) + " m",
                           "Pedestres      " + num(people),
                           "Tráfego      " + num(traffic),
                           "Vegetação      " + num(trees + 1),
                           "Física      " + num(60 * physics) + " Hz",
                           "Filtro de bordas      " + string(aa ? "Sim" : "Off"),
                           "Campo de visão      " + num(fov),
                           "Sensibilidade      " + num(sensitivity, 1),
                           "Som      " + string(mute ? "Off" : "Sim"),
                           "Contador de FPS      " + string(showFPS ? "Sim" : "Off")};
    if (!web) {
        list.push_back("Janela      " + vector<string>{"Normal", "Tela cheia", "Sem bordas"}[windowMode]);
        list.push_back("Resolução      " + (windowMode == 2
                                                ? num(screenW) + " × " + num(screenH)
                                                : vector<string>{"1280 × 720", "1600 × 900", "1920 × 1080",
                                                                 "2560 × 1440", "3840 × 2160"}[displaySize]));
        list.push_back("V-Sync      " + string(vsync ? "Sim" : "Off"));
        list.push_back("Limite de FPS      " + (fpsCap ? num(fpsCap) : "Livre"));
    }
    return list;
}
void adjust(int i, int step) {
    auto cycle = [&](int &k, int n) { k = (k + n + step) % n; };
    if (i > 0 && i < 10) {
        preset = -2;
        adaptive = false;
    }
    switch (i) {
    case 0: {
        int k = preset < 0 ? 0 : preset + 1;
        cycle(k, levels.size() + 1);
        applyPreset(k - 1);
        break;
    }
    case 1:
        scaleRes = clamp(scaleRes + step * .05f, .4f, web ? 1.15f : 1.6f);
        break;
    case 2:
        cycle(shadows, web ? 3 : 4);
        break;
    case 3:
        cycle(reflectQ, 4);
        break;
    case 4:
        viewDist = clamp(viewDist + step * 35, 120.f, web ? 570.f : 990.f);
        break;
    case 5:
        people = clamp(people + step * 3, 0, web ? 48 : 88);
        break;
    case 6:
        traffic = clamp(traffic + step * 2, 1, web ? 26 : 46);
        break;
    case 7:
        cycle(trees, 4);
        break;
    case 8:
        physics = clamp(physics + step, 1, 4);
        break;
    case 9:
        aa = !aa;
        break;
    case 10:
        fov = clamp(fov + step * 2, 48.f, 105.f);
        break;
    case 11:
        sensitivity = clamp(sensitivity + .1f * step, .2f, 3.f);
        break;
    case 12:
        mute = !mute;
        break;
    case 13:
        showFPS = !showFPS;
        break;
    case 14:
        cycle(windowMode, 3);
        windowSettings();
        break;
    case 15:
        cycle(displaySize, 5);
        windowSettings();
        break;
    case 16:
        vsync = !vsync;
        glfwSwapInterval(vsync ? 1 : 0);
        break;
    case 17:
        fpsCap = (fpsCap + 30 * step + 180) % 180;
        break;
    }
}
vector<string> menuItems() {
    switch (g.menu) {
    case Pause:
        return {"Continuar",
                "Mapa e contratos",
                "Gráficos e áudio",
                "Controles",
                "Benchmark",
                "Reiniciar progresso",
                web ? "Voltar ao site" : "Salvar e sair"};
    case Map: {
        vector<string> list;
        for (const Job &job : jobs)
            list.push_back(job.name + "    +$" + num(job.prize));
        list.push_back("Cancelar contrato");
        return list;
    }
    case Shop: {
        vector<string> out;
        for (auto &t : g.goods())
            out.push_back(t.first + "     $" + num(t.second));
        return out;
    }
    case Options:
        return options();
    case Reset:
        return {"Voltar", "Apagar e recomeçar"};
    case Wheel:
        return equipment;
    default:
        return {"Voltar"};
    }
}
void mainKeys() {
    bool esc = hit(GLFW_KEY_ESCAPE) || hit('P'), ok = hit(GLFW_KEY_ENTER) || hit(' ');
    int up = (hit('S') || hit(GLFW_KEY_DOWN)) - (hit('W') || hit(GLFW_KEY_UP));
    int side = (hit('D') || hit(GLFW_KEY_RIGHT)) - (hit('A') || hit(GLFW_KEY_LEFT));
    if (bench.running) {
        if (esc)
            bench.stop(false);
        return;
    }
    if (hit(GLFW_KEY_F3))
        showFPS = !showFPS;
    if (g.menu == Play) {
        if (esc)
            g.panel(Pause);
        else if (hit('M'))
            g.panel(Map);
        else if (hit('Q')) {
            g.panel(Wheel);
            g.cursor = g.selected;
        } else if (hit('B'))
            bench.startRun();
        else if (hit('H'))
            g.panel(Help);
        else
            g.interaction();
        return;
    }
    if (esc || hit('M') || hit(GLFW_KEY_BACKSPACE)) {
        g.panel(g.menu == Options || g.menu == Reset || g.menu == Help || g.menu == Report ? Pause : Play);
        return;
    }
    auto list = menuItems();
    int count = list.size();
    if (g.menu == Wheel) {
        if (abs(dx) + abs(dy) > 0 && length(P(mx - W / 2, my - H / 2)) > 32)
            g.cursor = (int(roundf(heading({mx - W / 2, my - H / 2}) / (pi / 2))) + 4) % 4;
        up += side;
        ok = ok || hit('Q') || click;
        for (int i = 0; i < 4; i++)
            if (hit('1' + i)) {
                g.cursor = i;
                ok = true;
            }
    } else {
        float x = mx * ui.w / W, y = my * ui.h / H;
        float space = g.menu == Options ? 26 : 45;
        float start = g.menu == Options ? 124 : 174;
        int i = floorf((y - start) / space);
        if ((abs(dx) + abs(dy) > 0 || click) && x >= 66 && x < 544 && i >= 0 && i < count) {
            g.cursor = i;
            if (click)
                ok = true;
        }
    }
    g.cursor = (g.cursor + count + up) % count;
    int i = g.cursor;
    if (g.menu == Options) {
        if (side || ok)
            adjust(i, side ? side : 1);
        return;
    }
    if (!ok)
        return;
    switch (g.menu) {
    case Pause:
        if (i == 4)
            bench.startRun();
        else if (i == 6) {
            g.save();
#ifdef __EMSCRIPTEN__
            EM_ASM({
                if (location.protocol != "file:")
                    location.href = "../";
                else
                    location.reload();
            });
#else
            glfwSetWindowShouldClose(window, true);
#endif
        } else
            g.panel(vector<Menu>{Play, Map, Options, Help, Report, Reset}[i]);
        break;
    case Wheel:
        g.selected = i;
        g.call = false;
        g.wear = true;
        g.panel(Play);
        break;
    case Shop:
        g.trade(i);
        break;
    case Map:
        if (i == int(size(jobs))) {
            g.job = -1;
            g.panel(Play);
        } else
            g.startJob(i);
        break;
    case Reset:
        if (i) {
            g = Game();
            g.init();
            g.save();
        } else
            g.panel(Pause);
        break;
    default:
        g.panel(Pause);
    }
}
void mapView(P center, float w, float h, P focus, float zoom, bool roundMap = false) {
    auto start = ui.v.size();
    V sea = rgb(0x126879), base = rgb(0x172334);
    float l = center.x - w, r = center.x + w, t = center.y - h, b = center.y + h;
    auto project = [&](P p) { return center + (p - focus) * zoom; };
    auto rect = [&](P a, P size, V col) {
        P lo = glm::max(P(l, t), project(a)), hi = glm::min(P(r, b), project(a + size));
        if (lo.x < hi.x && lo.y < hi.y)
            ui.box(lo.x, lo.y, hi.x - lo.x, hi.y - lo.y, col);
    };
    ui.box(l - 3, t - 3, w * 2 + 6, h * 2 + 6, dark, .89);
    ui.box(l, t, w * 2, h * 2, base);
    rect({-330, -650}, {347, 1300}, rgb(0x536677));
    rect({17, -650}, {16, 1300}, rgb(0xd1af89));
    rect({33, -820}, {980, 1700}, sea);
    for (auto &k : blocks)
        rect({k.x - 32, k.z - 32}, {64, 64}, base);
    rect({-312, 240}, {64, 320}, rgb(0x526575));
    rect({-280, 240}, {24, 320}, base);
    rect({17, -116}, {71, 15}, rgb(0xa58970));
    rect({30, -102}, {3, 43}, rgb(0xa58970));
    for (int i = 0; i < 3; i++)
        rect({32, -101.f + 14 * i}, {41, 2}, rgb(0xa58970));
    if (roundMap) {
        for (int i = -4; i <= 0; i++)
            for (int j = -8; j <= 8; j++) {
                float x = 80.f * i, z = 80.f * j;
                if (abs(x - focus.x) > 140 || abs(z - focus.y) > 140)
                    continue;
                rect({x - .62f, z - 33}, {1.24, 66}, rgb(0x95a1ae));
                if (i < 0) {
                    rect({x + 7, z - .62f}, {66, 1.24}, rgb(0x95a1ae));
                    for (int k = 0; k < 4; k++)
                        rect({x + 12 + 29.f * (k % 2), z + 12 + 29.f * (k / 2)}, {26, 26}, rgb(0x263749));
                }
            }
        rect({15, -652}, {2, 1304}, rgb(0xc7674c));
        for (float z : kiosks)
            rect({18, z - 3}, {5, 6}, rgb(0x8f5738));
        for (auto &car : g.cars)
            if (!car.stored && car.owned && length(car.p - g.p) > 5) {
                P point = project(car.p);
                if (length(point - center) < w - 5)
                    ui.disk(point, 2.8f, white);
            }
    }
    for (auto &s : shops) {
        P p = project({-13, s.z});
        if (p.x > l && p.x < r && p.y > t && p.y < b)
            ui.disk(p, 4, s.neon);
    }
    if (g.job >= 0) {
        P p = project(jobs[g.job].route[g.stage]);
        if (roundMap && length(p - center) > w - 8)
            p = center + normalize(p - center) * (w - 8);
        else
            p = glm::clamp(p, P(l + 3, t + 3), P(r - 3, b - 3));
        ui.disk(p, 6, gold);
    }
    for (int i = 0; i < g.heat; i++) {
        P p = project(g.trafficCars[i].p);
        if (p.x > l && p.x < r && p.y > t && p.y < b)
            ui.disk(p, 4, red);
    }
    P a = project(g.p), f = dir(g.yaw), u = rightOf(g.yaw);
    ui.triangle(a + f * 10.f, a - f * 7.f + u * 6.f, a - f * 7.f - u * 6.f, lime);
    if (roundMap) {
        // Store a normalized vector for every solid vertex of the radar.
        for (size_t i = start; i < ui.v.size(); i++)
            ui.v[i].uv = (ui.v[i].p - center) / w - P(5, 0);
    } else
        ui.text("N", l + 6, t + 3, 13);
}
void hud() {
    float w = ui.w, h = ui.h, m = w * .5f;
    const V panel = rgb(0x101723), cream = rgb(0xfff2d9), amber = rgb(0xffb557);
    int minute = int(g.hour * 60) % 60;
    string localTime = num(int(g.hour)) + "h" + (minute < 10 ? "0" : "") + num(minute);
    float ribbon = max(166.f, 76.f + widthOf(district(g.p), 19));
    ui.box(25, 25, ribbon, 49, panel, .74);
    ui.box(25, 25, 3, 49, amber);
    P icon(52, 49);
    ui.disk(icon, 13, rgb(0xf47862));
    ui.disk(icon - P(0, 2), 9, amber);
    for (int k = 0; k < 3; k++)
        ui.line(icon + P(-14, 2 + 4 * k), icon + P(14, 2 + 4 * k), 1.34f + k * .42f, panel);
    ui.text(district(g.p), 76, 27, 19, cream);
    ui.text(localTime + "     M   Mapa", 77, 51, 13, lime);
    if (g.job >= 0) {
        auto task = jobs[g.job];
        auto d = task.route[g.stage] - g.p;
        ui.box(27, 95, 272, 68, dark, .9);
        ui.text(g.job == ferry ? stops[g.stage] : task.name, 46, 103, 19, g.job == ferry ? lime : gold);
        if (g.job == ferry) {
            ui.box(27, 163, 272, 31, dark, .85);
            ui.text(g.driving >= 0 && length(d) < 13 ? "Desça do veículo" : delivery[g.stage], 46, 165, 15,
                    cream);
        }
        ui.text(num(g.stage + 1) + " / " + num(task.route.size()) + "     " + num(length(d)) + " m      " +
                    (g.job == sprint && g.stage == 0 ? "Largada" : num(g.timer, 1) + " s"),
                46, 131, 16);
        float offset = clamp(wrap(heading(d) - g.yaw) * w * .5f, -m + 335, m - 282);
        ui.disk({m + offset, 87}, 9, gold);
    }
    string amount = num(g.money);
    float cw = widthOf(amount, 23) + 52;
    ui.box(w - cw - 26, 25, cw, 39, panel, .76);
    ui.text("$", w - cw - 12, 29, 22, lime);
    ui.text(amount, w - 39, 29, 23, cream, 2);
    if (g.heat) {
        ui.pill(w - 192, 83, 164, 29, dark, .88);
        ui.text("ALERTA", w - 177, 88, 14, pink);
        for (int i = 0; i < 5; i++)
            ui.disk({w - 111 + 15.f * i, 98}, 5, i < g.heat ? pink : coal);
    }
    P origin(102, h - 101);
    ui.disk(origin, 78, panel, .85);
    mapView(origin, 68, 68, g.p, .99f, true);
    ui.arc(origin, 72, .35f, 2.54f, 4.2f, coal);
    ui.arc(origin, 72, .35f, 2.54f * sat(g.shield / 100), 4.2f, rgb(0x80caff));
    ui.arc(origin, 72, -2.89f, 2.54f, 4.2f, coal);
    ui.arc(origin, 72, -2.89f, 2.54f * sat(g.hp / 100), 4.2f, g.hp < 30 ? pink : lime);
    ui.text("N", origin.x, origin.y - 79, 12, white, 1);
    string info = g.prompt();
    if (!info.empty()) {
        bool key = info.size() > 3 && info[0] == '[';
        string label = key ? info.substr(6) : info;
        float size = widthOf(label, 17) + 60, left = m - size / 2;
        float y = h - (g.time < 9 ? 93 : 68);
        ui.box(left, y, size, 36, panel, .89);
        if (key) {
            ui.box(left + 5, y + 5, 26, 26, amber);
            ui.text(info.substr(1, 1), left + 18, y + 6, 18, panel, 1);
        }
        ui.text(label, left + 41, y + 7, 17, cream);
    }
    if (g.time < 9) {
        string keys = g.driving >= 0
                          ? "WASD    Dirigir        ESPAÇO    Freio        C    Câmera        R    Recuperar"
                          : "WASD    Andar        SHIFT    Correr        C    Câmera        H    Ajuda";
        float width = widthOf(keys, 13) + 34;
        ui.box(m - width * .5f, h - 48, width, 27, panel, .69);
        ui.text(keys, m, h - 44, 13, cream, 1);
    }
    string tool = equipment[g.selected] + "   " +
                  num(g.selected < 2    ? g.cells
                      : g.selected == 2 ? g.kits
                                        : g.nitro);
    float bw = widthOf(tool, 15) + 119;
    ui.box(w - bw - 26, h - 59, bw, 35, panel, .79);
    ui.text("Q", w - bw - 14, h - 52, 15, amber);
    ui.text(tool, w - bw + 10, h - 52, 15, cream);
    ui.text("G   Usar", w - 39, h - 52, 14, lime, 2);
    if (g.driving >= 0) {
        auto &c = g.ride();
        ui.pill(w - 241, h - 206, 213, 112, dark, .88);
        ui.text(c.spec().name, w - 134, h - 198, 16, lime, 1);
        ui.text(num(c.kmh()), w - 124, h - 181, 43, white, 2);
        ui.text("km/h", w - 112, h - 159, 16, muted);
        ui.text("Gas " + num(c.fuel) + "%    Motor " + num(100 * (1 - c.motor)) + "%", w - 134, h - 129, 13,
                c.motor > .4 ? pink : muted, 1);
        ui.pill(w - 194, h - 108, 120, 4, coal);
        ui.pill(w - 194, h - 108, 4 + 116 * sat(c.kmh() / 310), 4, gold);
    }
    if (g.hitFlash > 0)
        ui.box(0, 0, w, h, red, g.hitFlash * .49f);
    if (g.first && g.driving < 0)
        ui.disk({m, h / 2}, 2, white);
}
void overlay() {
    float w = ui.w, h = ui.h, m = w / 2;
    if (bench.running) {
        ui.box(30, 30, 450, 76, dark, .9);
        ui.text("BENCHMARK     /     " + num(bench.index + 1) + " DE 8", 50, 40, 16, lime);
        ui.text(scenes[bench.index], 50, 64, 24);
        ui.text("P   Encerrar", 48, 113, 16);
        return;
    }
    if (g.menu == Play)
        hud();
    else if (g.menu == Wheel) {
        ui.box(0, 0, w, h, dark, .54);
        P center(m, h / 2);
        ui.disk(center, 194, dark, .82);
        for (int i = 0; i < 4; i++) {
            P p = center + dir(i * pi / 2) * 132.f;
            ui.disk(p, 55, i == g.cursor ? lime : coal);
            ui.text(num(i + 1), p.x, p.y - 28, 20, i == g.cursor ? dark : lime, 1);
            ui.text(equipment[i], p.x, p.y + 4, 14, i == g.cursor ? dark : white, 1);
        }
        ui.text("EQUIPAR", m, h / 2 - 16, 19, white, 1);
        ui.text("Q   /   OK", m, h / 2 + 10, 14, muted, 1);
    } else {
        ui.box(0, 0, w, h, dark, .48);
        ui.box(34, 32, 540, h - 64, dark, .96);
        string titles[] = {"",
                           "Pausa",
                           g.shop < 0 ? "" : shops[g.shop].name,
                           "Gráficos e áudio",
                           "",
                           "Contratos",
                           "Reiniciar?",
                           "Benchmark",
                           "Controles"};
        ui.text("VERO CITY     /     " + string(web ? "WEB" : "COMPATÍVEL") + "     1.2", 69, 54, 16, lime);
        ui.text(titles[g.menu], 67, 78, 32);
        auto card = [&](string title, vector<string> lines) {
            ui.box(607, 32, w - 642, 126 + lines.size() * 30, dark, .93);
            ui.text(title, 635, 61, 22, aqua);
            int k = 0;
            for (auto &s : lines) {
                float fit = min(17.f, (w - 703) / max(1.f, widthOf(s, 1)));
                ui.text(s, 635, 103 + k++ * 30, fit);
            }
        };
        if (g.menu == Options)
            card("Sistema e renderização",
                 {gpu, api, cpu,
                  (cores ? num(cores) + " núcleos  /  " : "") + num(threads) + " threads   /   RAM " +
                      (ram ? num(ram) + " MiB" : "n/d") + "   /   VRAM " +
                      (vram ? num(vram) + " MiB" : "n/d"),
                  num(screenW) + " × " + num(screenH) + (hz ? "   /   " + num(hz) + " Hz" : ""),
                  "Recomendado   /   " + levels[recommend], "A e D ou setas ajustam cada opção.",
                  "Automático varia a escala 3D com o FPS.",
                  web            ? "Filtro espacial   /   Sem geração de quadros"
                  : quality >= 2 ? "Oclusão de ambiente ativa   /   Sem geração de quadros"
                                 : "Oclusão desligada   /   Sem geração de quadros"});
        if (g.menu == Map) {
            mapView({w - 207, 349}, 133, 286, {-148, 0}, .425);
            for (int i = 0; i < 6; i++)
                ui.text(shops[i].name + "   " + num(length(g.p - P(-13, shops[i].z))) + " m", 601,
                        156 + i * 41, 16, shops[i].neon);
            ui.text("Lojas na avenida da orla", 600, 104, 18);
            if (g.cursor == ferry) {
                ui.text("Última barca", 600, 441, 20, gold);
                ui.text("Pegue o pedido e o gelo", 600, 478, 16);
                ui.text("nos quiosques. Vá ao píer.", 600, 505, 16);
                ui.text("E   Interagir a pé    /    85 s", 600, 541, 16, lime);
            } else {
                ui.text("Sprint da Ponte", 600, 441, 20, gold);
                ui.text("Cruze a largada ao volante.", 600, 478, 16);
                ui.text("Passe pelos 7 arcos em 38 s.", 600, 505, 16);
                if (g.bridgeRecord > 0)
                    ui.text("Recorde    " + num(g.bridgeRecord, 2) + " s", 600, 541, 17, lime);
            }
        }
        if (g.menu == Shop)
            card("Conta   /   $" + num(g.money),
                 {g.ride().spec().name, "Motor   " + num(100 - 100 * g.ride().motor) + "%",
                  "Tanque   " + num(g.ride().fuel) + "%", "Compras são salvas localmente.",
                  "Reparos e combustível vão para o último carro."});
        if (g.menu == Help)
            card("Teclado e mouse",
                 {"WASD   Mover ou dirigir     /     Shift   Correr", "Espaço   Saltar ou freio de mão",
                  "Mouse ou setas   Olhar     /     C   Câmera",
                  "F   Entrar ou sair     /     E   Loja ou conversa",
                  "R   Recuperar ou chamar carro próprio", "M   Contratos     /     Q   Roda de equipamentos",
                  "1 a 4   Equipar     /     G ou clique   Usar",
                  "T   Avançar 6 h     /     Y   Alternar chuva",
                  "P ou Esc   Pausar     /     F2   HUD     /     F3   FPS     /     B   Benchmark",
                  "Z   Agachar     /     V   Sentar no banco     /     J   Celular",
                  "I   Inspecionar     /     X   Guardar     /     Mar   Nadar"});
        if (g.menu == Report) {
            auto lines = bench.lines;
            lines.push_back(qualityName() + "   /   " + num(scene.w) + " × " + num(scene.h) +
                            "   /   Escala " + num(scaleRes * 100) + "%");
            lines.push_back("FPS renderizados. Sem geração de quadros.");
            lines.push_back(bench.ramPeak > 0 ? "RAM do processo   " + num(bench.ramPeak, 1) +
                                                    " MiB   /   CPU   " + num(bench.busy, 1) + "%"
                                              : "CPU e RAM em uso   /   não medidos");
            lines.push_back("Uso de GPU e VRAM   /   não medido");
            card("Média   /   Mínimo   /   1% low   /   ms", lines);
        }
        if (g.menu == Pause)
            card("Orla do Sol   /   " + to_string(g.completed) + " entregas",
                 {"F   Dirigir o carro próximo", "E   Interagir em lojas e com pedestres",
                  "M   Escolher um contrato e seguir os arcos", "H   Todos os controles",
                  "Salvamento automático local"});
        auto list = menuItems();
        for (int i = 0; i < int(list.size()); i++) {
            float y = g.menu == Options ? 124 + 26 * i : 174 + 45 * i;
            bool active = i == g.cursor;
            if (active)
                ui.box(66, y, 474, g.menu == Options ? 25 : 40, lime);
            ui.text(list[i], 79, y + (g.menu == Options ? 2 : 8), g.menu == Options ? 17 : 19,
                    active ? dark : white);
        }
        ui.text("Setas   Navegar      Enter   Selecionar      P   Voltar", 70, h - 79, 16, muted);
    }
    if (g.notifyT > 0) {
        float d = widthOf(g.toast, 17) + 34;
        ui.box(m - d / 2, 27, d, 37, dark, .91);
        ui.text(g.toast, m, 35, 17, white, 1);
    }
    if (showFPS || bench.running)
        ui.text(num(fps, 1) + " FPS", w - 35, 98, 16, lime, 2);
}
