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
const V dark = rgb(0x0a101c), muted = rgb(0xabbccc), lime = rgb(0xc9fa60);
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
    case Map:
        return {"Entrega expressa    +$850", "Circuito da Lua    +$1600", "Ronda do porto    +$1150",
                "Cancelar contrato"};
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
        if (i == 3) {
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
void mapView(P center, float w, float h, P focus, float zoom) {
    V sea = rgb(0x176075), base = rgb(0x253442);
    float l = center.x - w, r = center.x + w, t = center.y - h, b = center.y + h;
    auto project = [&](P p) { return center + (p - focus) * zoom; };
    auto rect = [&](P a, P size, V col) {
        P lo = glm::max(P(l, t), project(a)), hi = glm::min(P(r, b), project(a + size));
        if (lo.x < hi.x && lo.y < hi.y)
            ui.box(lo.x, lo.y, hi.x - lo.x, hi.y - lo.y, col);
    };
    ui.box(l - 3, t - 3, w * 2 + 6, h * 2 + 6, dark, .89);
    ui.box(l, t, w * 2, h * 2, base);
    rect({-330, -650}, {347, 1300}, rgb(0x798796));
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
    for (auto &s : shops) {
        P p = project({-13, s.z});
        if (p.x > l && p.x < r && p.y > t && p.y < b)
            ui.disk(p, 4, s.neon);
    }
    if (g.job >= 0) {
        P p = project(jobs[g.job].route[g.stage]);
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
    ui.text("N", l + 6, t + 3, 13);
}
void hud() {
    float w = ui.w, h = ui.h, m = w * .5f;
    ui.box(27, 26, 272, 61, dark, .84);
    ui.box(27, 26, 4, 61, lime);
    ui.text(district(g.p), 46, 32, 23);
    int min = int(60 * g.hour) % 60;
    ui.text(num(int(g.hour)) + "h" + (min < 10 ? "0" : "") + num(min) + "   /   M   Mapa e contratos", 46, 61,
            14, muted);
    if (g.job >= 0) {
        auto task = jobs[g.job];
        auto d = task.route[g.stage] - g.p;
        ui.box(27, 95, 272, 68, dark, .9);
        ui.text(task.name, 46, 103, 20, gold);
        ui.text(num(g.stage + 1) + " / " + num(task.route.size()) + "     " + num(length(d)) + " m      " +
                    num(g.timer, 1) + " s",
                46, 131, 16);
        float offset = clamp(wrap(heading(d) - g.yaw) * w * .5f, -m + 335, m - 282);
        ui.disk({m + offset, 87}, 9, gold);
    }
    ui.box(w - 212, 26, 185, 61, dark, .84);
    ui.text("$ " + to_string(g.money), w - 45, 32, 23, lime, 2);
    ui.text(g.heat ? "ALERTA   " + string(g.heat, '!') : "VERO   /   CITY", w - 45, 61, 14,
            g.heat ? pink : muted, 2);
    mapView({127, h - 126}, 96, 72, g.p, 1.14f);
    ui.box(28, h - 47, 198, 22, dark, .9);
    ui.box(35, h - 41, 88 * sat(g.hp / 100), 9, lime);
    ui.box(131, h - 41, 88 * sat(g.shield / 100), 9, aqua);
    string info = g.prompt();
    if (!info.empty()) {
        float size = widthOf(info, 19) + 42;
        ui.box(m - size / 2, h - 110, size, 42, dark, .9);
        ui.text(info, m, h - 100, 19, lime, 1);
    }
    string keys = g.driving >= 0 ? "WASD  Dirigir     ESPAÇO  Freio     C  Câmera     R  Recuperar"
                                 : "WASD  Andar     SHIFT  Correr     C  Câmera     H  Ajuda";
    ui.box(m - 268, h - 55, 536, 30, dark, .77);
    ui.text(keys, m, h - 50, 16, white, 1);
    ui.box(w - 240, h - 86, 212, 61, dark, .86);
    ui.text("Q   /   " + equipment[g.selected] + "    " +
                num(g.selected < 2    ? g.cells
                    : g.selected == 2 ? g.kits
                                      : g.nitro),
            w - 44, h - 80, 17, white, 2);
    ui.text("G   Usar      P   Pausa", w - 44, h - 55, 15, muted, 2);
    if (g.driving >= 0) {
        auto &c = g.ride();
        ui.box(w - 240, h - 203, 212, 112, dark, .86);
        ui.text(c.spec().name, w - 44, h - 195, 16, aqua, 2);
        ui.text(num(c.kmh()), w - 114, h - 175, 42, white, 2);
        ui.text("km/h", w - 44, h - 154, 17, muted, 2);
        ui.text("Tanque " + num(c.fuel) + "%   Motor " + num(100 * (1 - c.motor)) + "%", w - 44, h - 120, 14,
                c.motor > .4 ? pink : muted, 2);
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
        ui.text("VERO CITY     /     " + string(web ? "WEB" : "DESKTOP") + "     1.0", 69, 54, 16, lime);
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
