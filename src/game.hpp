#pragma once
enum Menu { Play, Pause, Shop, Options, Wheel, Map, Reset, Report, Help };
struct Walker {
    P p, route;
    float a, phase, speed, panic = 0, stun = 0;
    int id;
    float fall = 0, angular = 0, gait = .52f;
};
struct Particle {
    V p, v, c;
    float life;
};
struct Job {
    string name;
    int prize;
    float time;
    vector<P> route;
};
const Job jobs[] = {
    {"Entrega expressa", 850, 100, {{6, -114}, {-80, -158}, {-158, -80}, {-7, 52}}},
    {"Circuito da Lua", 1600, 68, {{2, -310}, {-158, -320}, {-160, 0}, {-240, 78}, {-80, 160}, {2, 80}}},
    {"Ronda do porto", 1150, 90, {{-80, 198}, {-236, 240}, {-240, 400}, {-8, 320}, {-9, 108}}},
    {"Sprint da Ponte",
     1300,
     38,
     {{3, 23}, {3, -61}, {-3, -147}, {3, -216}, {-3, -316}, {3, -425}, {3, -502}, {3, -570}}},
    {"Última barca", 1200, 85, {{17.14, 39}, {17.14, -39}, {38.5, -109}}}};
constexpr int sprint = 3, ferry = 4;
const char *delivery[] = {"Retirar o pedido", "Buscar o gelo", "Entregar à tripulação"};
const char *stops[] = {"Água de Coco", "Quiosque ao norte", "Píer da roda-gigante"};
const vector<string> equipment = {"Pulso", "Escudo", "Kit médico", "Turbo"};
struct Game {
    P p{8.32, 51.15}, start = p;
    float yaw = -.14f, face = 0, tilt = -.127f, jump = 0, vy = 0, stride = 0, phase = 0, action = 0;
    float time = 0, hour = 17.58f, wet = .95f, rain = 0, weather = 0, alert = 0, hp = 100, shield = 50,
          hitFlash = 0, cool = 0, boost = 0;
    int money = 2800, outfit = 0, kits = 1, cells = 8, nitro = 1, selected = 0, heat = 0, completed = 0;
    int driving = -1, last = 0, shop = -1, cursor = 0, job = -1, stage = 0, transition = 0;
    bool restOnBench = false, call = false, wear = false;
    float examine = 0, recoil = 0;
    bool first = false, wetLock = false, saving = true;
    float bridgeRecord = 0;
    float timer = 0, notifyT = 0, transT = 0, orbit = 0, autoCam = 0, saveT = 0, sound = 0;
    string toast;
    vector<Car> cars, trafficCars;
    vector<Walker> crowd;
    vector<Particle> particles;
    Rand rng{122};
    Menu menu = Play;
    void say(string s, float duration = 3) {
        toast = s;
        notifyT = duration;
    }
    void panel(Menu m) {
        menu = m;
        cursor = 0;
    }
    void init() {
        cars = {makeCar(0, {6.04, 49.2}),   makeCar(1, {-5.8, 13}, .16), makeCar(2, {-5.7, 22}, pi),
                makeCar(3, {-5.7, 33}, pi), makeCar(4, {-6, -34}),       makeCar(5, {-6, 61}, pi)};
        cars[0].owned = true;
        for (int i = 0; i < 18; i++)
            cars.push_back(makeCar(i == 10  ? 12
                                   : i < 10 ? 7 + i % 5
                                            : 1 + i % 5,
                                   {-74.f - 80 * (i % 3), -185.f + 69 * (i / 3) + i * 6}, 0));
        cars[16] = makeCar(12, {-5.8, -17}, 0);
        for (int i = 0; i < 48; i++) {
            float x = -(i % 5) * 80.f;
            bool s = i % 2;
            Car c = makeCar(i >= 5 && i % 4 == 1 ? 7 + (i / 4) % 5 : 4 + (i % 6 == 0),
                            {x + (s ? 1.88f : -1.88f), rng.f(-320, 320)}, s ? 0 : pi);
            if (i % 3 == 2) {
                c.p = {rng.f(-302, -18), float(-158 + (i % 5) * 80)};
                c.a = pi / 2;
            }
            if (i < 4) {
                c.p = {i % 2 ? -1.88f : 1.88f, 32.f - i * 21};
                c.a = i % 2 ? pi : 0;
                c.kind = i % 4 + 1;
                c.color = c.spec().color;
            }
            if (i > 3 && i % 3)
                c.color = mix(ink, c.color, rng.f(.08, .88));
            c.home = c.p;
            c.fleetKind = c.kind;
            c.fleetPaint = c.color;
            c.automatic = true;
            trafficCars.push_back(c);
        }
        for (int i = 0; i < 90; i++) {
            float x = i % 2 ? 9.68f + i % 3 * .64f : -9.15f - i % 3 * .61f;
            float z = i < 10 ? 45 - i * 5 : rng.f(-177, 145);
            if (i % 9 == 3)
                x = 13.39f;
            if (i % 11 == 7) {
                x = 24.9f;
                z = 36 - 7.f * i;
            }
            if (i % 7 == 4)
                x = 16.7f;
            if (i == 3)
                z = 30;
            if (i == 19)
                z = 17;
            P loc{x, z};
            crowd.push_back({loc, loc, i % 4 < 2 ? 0 : pi, float(i), rng.f(.67, 1.62), 0, 0, i + 1});
        }
    }
    Car &ride() { return cars[driving >= 0 ? driving : last]; }
    int nearCar() {
        int index = -1;
        float d = 4.4;
        for (int i = 0; i < int(cars.size()); i++)
            if (!cars[i].stored && length(p - cars[i].p) < d) {
                d = length(p - cars[i].p);
                index = i;
            }
        return index;
    }
    int nearby() {
        for (int i = 0; i < 6; i++)
            if (p.x < -9.6f && p.x > -30 && fabs(p.y - shops[i].z) < 9.6)
                return i;
        return -1;
    }
    int pedestrian() {
        for (int i = 0; i < people; i++)
            if (length(crowd[i].p - p) < 2.4f)
                return i;
        return -1;
    }
    bool besideKiosk() const {
        if (driving >= 0 || p.x < 15.6f || p.x > 19.f)
            return false;
        for (float z : kiosks)
            if (abs(p.y - z) < 3.5f)
                return true;
        return false;
    }
    bool handoff() const {
        return job == ferry && stage >= 0 && stage < 3 && driving < 0 && !transition && jump < .1f &&
               length(p - jobs[ferry].route[stage]) < 2.7f;
    }
    string prompt() {
        int i = nearby(), c = nearCar();
        if (transition)
            return "";
        if (handoff())
            return string("[E]   ") + delivery[stage];
        if (besideKiosk())
            return hp < 100 ? "[E]   Lanche   $20   +25 de vida" : "[E]   Quiosque";
        if (i >= 0)
            return "[E]   " + shops[i].name;
        if (driving >= 0)
            return ride().kmh() < 16 ? (ride().kind == 12 ? "[F]   Descer da moto" : "[F]   Sair do carro")
                                     : "";
        if (c >= 0)
            return "[F]   Dirigir " + cars[c].spec().name;
        return pedestrian() >= 0 ? "[E]   Conversar" : "";
    }
    void spark(V p, int n, V color) {
        sound = 1;
        while (n-- && particles.size() < 240)
            particles.push_back({p, {rng.f(-4, 4), rng.f(1, 6), rng.f(-4, 4)}, color, rng.f(.23, .74)});
    }
    void wanted() {
        alert = 16;
        heat = min(5, heat + 1);
    }
    void hurt(float h) {
        hitFlash = .39f;
        float loss = min(shield, h);
        shield -= loss;
        hp -= h - loss;
        if (hp <= 0) {
            hp = 100;
            heat = 0;
            money = max(0, money - 140);
            p = start;
            driving = -1;
            transition = 0;
            jump = 0;
            job = -1;
            say("Resgate na orla   /   -$140");
        }
    }
    void useGear() {
        if (cool > 0)
            return;
        if (selected == 0) {
            if (!cells) {
                say("Sem carga. Visite Pulso.");
                return;
            }
            --cells;
            recoil = .49f;
            cool = .6f;
            action = .42;
            wanted();
            spark(pos(p, 1.23), 28, aqua);
            for (int i = 0; i < people; i++)
                if (length(crowd[i].p - p) < 10)
                    crowd[i].stun = 3;
            for (auto &c : trafficCars)
                if (length(c.p - p) < 15) {
                    c.v *= .01f;
                    c.bounce = .19f;
                    c.motor = 1;
                }
            say("Pulso   /   área de 10 m");
        } else if (selected == 1) {
            if (cells < 2 || shield >= 100) {
                say("Precisa de 2 cargas e proteção abaixo de 100");
                return;
            }
            cells -= 2;
            shield = min(100.f, shield + 40);
            say("Escudo recarregado");
        } else if (selected == 2) {
            if (!kits || hp >= 100) {
                say("Sem kit ou vida cheia");
                return;
            }
            --kits;
            hp = min(100.f, hp + 60);
            say("Vida restaurada");
        } else {
            if (driving < 0 || !nitro) {
                say("Use no carro com um turbo disponível");
                return;
            }
            --nitro;
            boost = 4;
            say("Turbo ativo");
        }
    }
    void startJob(int i) {
        job = i;
        stage = 0;
        timer = jobs[i].time;
        panel(Play);
        say(i == ferry    ? "Lia   /   A barca sai em breve! Busque o pedido na Água de Coco."
            : i == sprint ? "Passe pelo primeiro arco de carro ou moto para largar"
                          : jobs[i].name + "   /   siga os arcos amarelos");
    }
    vector<pair<string, int>> goods() {
        switch (shop) {
        case 0:
            return {{"Reparo completo", 180},
                    {"Pintura  /  Coral", 95},
                    {"Pintura  /  Gelo", 95},
                    {"Pintura  /  Azul", 95}};
        case 1:
            return {{"Astra R", 2400}, {"Lume GT", 3200}, {"Vento S", 3900}};
        case 2:
            return {{"8 cargas de pulso", 90}, {"Proteção máxima", 160}, {"Turbo", 130}};
        case 3:
            return {{"Preto", 0}, {"Terracota", 75}, {"Petróleo", 75}, {"Marfim", 75}};
        case 4:
            return {{"Completar tanque", 80}, {"Kit médico", 60}, {"Lanche  /  +30 vida", 25}};
        default: {
            vector<pair<string, int>> list = {{"Guardar veículo atual", 0}};
            for (auto &c : cars)
                if (c.owned)
                    list.push_back({"Retirar  /  " + c.spec().name, 0});
            return list;
        }
        }
    }
    void trade(int i) {
        auto list = goods();
        if (i < 0 || i >= int(list.size()))
            return;
        int price = list[i].second;
        if (money < price) {
            say("Saldo insuficiente");
            return;
        }
        Car &c = ride();
        if (shop == 0) {
            if (i == 0)
                c.repair();
            else
                c.color = i == 1 ? pink : i == 2 ? white : catalog[3].color;
        }
        if (shop == 1) {
            if (cars[i + 1].owned) {
                say("Já está na sua coleção");
                return;
            }
            cars[i + 1].owned = true;
            last = i + 1;
            cars[last].p = {5.8f, 22.f + i * 5};
            cars[last].v = P(0);
            cars[last].stored = false;
        }
        if (shop == 2) {
            if (i == 0)
                cells += 8;
            if (i == 1)
                shield = 100;
            if (i == 2)
                nitro++;
        }
        if (shop == 3)
            outfit = i;
        if (shop == 4) {
            if (i == 0)
                c.fuel = 100;
            if (i == 1)
                kits++;
            if (i == 2)
                hp = min(100.f, hp + 30);
        }
        if (shop == 5) {
            if (!i) {
                if (!c.owned || c.stored) {
                    say("Selecione um veículo próprio disponível");
                    return;
                }
                c.stored = true;
                driving = -1;
                p = {-14, 134};
            } else
                for (int j = 0; j < int(cars.size()); j++)
                    if (cars[j].owned && !--i) {
                        driving = -1;
                        last = j;
                        cars[j].stored = false;
                        cars[j].p = {-6, 134};
                        cars[j].a = pi;
                        cars[j].v = P(0);
                        break;
                    }
        }
        money -= price;
        action = .42f;
        panel(Play);
        say(shop == 5   ? (c.stored && last == int(&c - cars.data()) ? "Veículo guardado"
                                                                     : "Veículo na saída da garagem")
            : shop == 1 ? "Comprado. Veículo junto à orla."
                        : "Concluído   /   -$" + to_string(price));
        save();
    }
    string data() {
        ostringstream s;
        s << setprecision(8) << "VC4 " << money << ' ' << hp << ' ' << shield << ' ' << kits << ' ' << cells
          << ' ' << nitro << ' ' << outfit << ' ' << completed << ' ' << last << ' ' << p.x << ' ' << p.y
          << ' ' << driving << ' ' << yaw << ' ' << hour << ' ' << preset << ' ' << sensitivity << ' ' << fov
          << ' ' << mute << ' ';
        s << scaleRes << ' ' << viewDist << ' ' << shadows << ' ' << reflectQ << ' ' << trees << ' '
          << traffic << ' ' << people << ' ' << physics << ' ' << aa << ' ' << showFPS << ' ' << vsync << ' '
          << fpsCap << ' ' << quality << ' ';
        for (auto &c : cars) {
            s << c.owned << ' ' << c.stored << ' ' << c.p.x << ' ' << c.p.y << ' ' << c.a << ' ' << c.motor
              << ' ' << c.axleDamage << ' ' << c.alignment << ' ' << c.glass << ' ' << c.fuel << ' '
              << c.color.x << ' ' << c.color.y << ' ' << c.color.z << ' ' << c.dents.size() << ' ';
            for (auto &d : c.dents)
                s << d.pt.x << ' ' << d.pt.y << ' ' << d.pt.z << ' ' << d.energy << ' ';
        }
        s << bridgeRecord;
        return s.str();
    }
    bool parse(string text) {
        istringstream s(text);
        string ver;
        int k;
        s >> ver;
        if (ver != "VC4")
            return false;
        s >> money >> hp >> shield >> kits >> cells >> nitro >> outfit >> completed >> last >> p.x >> p.y >>
            driving >> yaw >> hour >> k >> sensitivity >> fov >> mute;
        if (!s || last < 0 || last >= int(cars.size()) || driving < -1 || driving >= int(cars.size()) ||
            outfit < 0 || outfit > 3 || k < -2 || k >= int(levels.size()) || fov < 48 || fov > 105)
            return false;
        float rs, dist;
        int sh, refl, tr, tc, peds, phys, cap, profile;
        bool smooth, show, sync;
        s >> rs >> dist >> sh >> refl >> tr >> tc >> peds >> phys >> smooth >> show >> sync >> cap >> profile;
        if (!s || rs < .39 || rs > 1.61 || dist < 100 || dist > 1000 || sh < 0 || sh > 3 || refl < 0 ||
            refl > 3 || tr < 0 || tr > 3 || tc < 1 || tc > 46 || peds < 0 || peds > 88 || phys < 1 ||
            phys > 4 || cap < 0 || cap > 150 || profile < 0 || profile > 5)
            return false;
        for (auto &c : cars) {
            int n = 0;
            s >> c.owned >> c.stored >> c.p.x >> c.p.y >> c.a >> c.motor >> c.axleDamage >> c.alignment >>
                c.glass >> c.fuel >> c.color.x >> c.color.y >> c.color.z >> n;
            if (!s || n < 0 || n > 64)
                return false;
            c.dents.resize(n);
            for (auto &d : c.dents)
                s >> d.pt.x >> d.pt.y >> d.pt.z >> d.energy;
        }
        if (!s)
            return false;
        if (k >= -1)
            applyPreset(k);
        else {
            quality = profile;
            preset = k;
            adaptive = false;
            scaleRes = rs;
            viewDist = dist;
            shadows = sh;
            reflectQ = refl;
            trees = tr;
            traffic = tc;
            people = peds;
            physics = phys;
            aa = smooth;
        }
        showFPS = show;
        vsync = sync;
        fpsCap = cap;
        // Optional suffix keeps pre-sprint VC4 saves readable.
        float best;
        bridgeRecord = (s >> best) && best > 0 && best <= jobs[sprint].time ? best : 0;
        return true;
    }
    static string path() {
#ifdef _WIN32
        const char *home = getenv("LOCALAPPDATA");
        if (home)
            return string(home) + "\\VeroCity-v4.sav";
#endif
        return "vero-city.sav";
    }
    void save() {
        if (!saving || transition)
            return;
#ifdef __EMSCRIPTEN__
        string s = data();
        EM_ASM(
            {
                try {
                    localStorage.setItem("vero-city.v4", UTF8ToString($0))
                } catch (e) {
                    console.warn(e)
                }
            },
            s.c_str());
#else
        ofstream(path()) << data();
#endif
    }
    void load() {
        string text;
#ifdef __EMSCRIPTEN__
        char *buf = (char *)EM_ASM_PTR({
            try {
                return stringToNewUTF8(localStorage.getItem("vero-city.v4") || "")
            } catch (e) {
                return 0
            }
        });
        if (buf) {
            text = buf;
            free(buf);
        }
#else
        ifstream f(path());
        getline(f, text);
#endif
        Game tmp = *this;
        if (tmp.parse(text))
            *this = tmp;
    }
    void interaction() {
        if (transition)
            return;
        if (driving < 0) {
            if (hit('V')) {
                P bench(14.38f, clamp(roundf((p.y + 616) / 34), 0.f, 36.f) * 34 - 616);
                if (restOnBench)
                    restOnBench = false;
                else if (length(bench - p) < 2.15f) {
                    p = bench;
                    face = -pi / 2;
                    restOnBench = true;
                } else
                    say("Aproxime-se de um banco da orla");
            }
            if (hit('J')) {
                call = !call;
                wear = false;
            }
            if (hit('I')) {
                examine = 2.18f;
                call = false;
                wear = true;
            }
            if (hit('X')) {
                call = wear = false;
                examine = 0;
            }
        }
        if (hit('F')) {
            restOnBench = call = wear = false;
            if (driving >= 0) {
                if (ride().kmh() > 16) {
                    say("Reduza para sair");
                    return;
                }
                transition = -1;
                transT = .46;
                ride().v = P(0);
            } else if (nearCar() >= 0) {
                last = nearCar();
                transition = 1;
                transT = .46;
                ride().v = P(0);
            }
        }
        if (hit('E')) {
            if (handoff()) {
                action = .52f;
                spark(pos(p, 1), 17, aqua);
                if (++stage == 1)
                    say("Lia   /   Pegue gelo no próximo quiosque, ao norte.", 3.35f);
                else if (stage == 2)
                    say("Lia   /   O Davi está no píer. Procure a roda-gigante!", 3.35f);
                else {
                    job = -1;
                    money += jobs[ferry].prize;
                    completed++;
                    say("Davi   /   Chegou a tempo! Valeu!      +$1200", 4);
                    save();
                }
                return;
            }
            shop = nearby();
            if (besideKiosk()) {
                if (hp >= 100)
                    say("Você já está com a vida cheia.");
                else if (money < 20)
                    say("Você precisa de $20 para o lanche.");
                else {
                    hp = min(100.f, hp + 25);
                    money -= 20;
                    action = .44f;
                    say("Lanche na praia   /   Vida " + to_string(int(hp)) + "%");
                    save();
                }
            } else if (shop >= 0) {
                panel(Shop);
                action = .44;
            } else if (pedestrian() >= 0) {
                auto &n = crowd[pedestrian()];
                n.a = heading(p - n.p);
                n.stun = 3;
                action = .53;
                if (job < 0)
                    startJob(n.id % 3);
                else
                    say("A gente se vê no píer!");
            }
        }
        if (hit('R')) {
            if (driving >= 0) {
                auto &c = ride();
                c.flip = c.omega = c.roll = c.pitch = 0;
                c.v = P(0);
                c.p = {clamp(roundf(p.x / 80) * 80.f, -320.f, 0.f) + 5.8f, clamp(p.y, -620.f, 620.f)};
                p = c.p;
                c.a = yaw = 0;
            } else if (ride().owned && !ride().stored) {
                ride().p = {clamp(roundf(p.x / 80) * 80.f, -320.f, 0.f) + 5.8f,
                            clamp(p.y - 2, -620.f, 620.f)};
                ride().a = 0;
                ride().v = P(0);
                say("Veículo chamado para a via mais próxima");
            } else
                say("Retire seu veículo na garagem");
        }
        if (hit('C'))
            first = !first;
        if (hit('T')) {
            hour = fmodf(hour + 6, 24);
            say("Relógio   /   +6 h");
        }
        if (hit('Y')) {
            weather = rain > .4 ? 0 : 1;
            wetLock = true;
            rain = wet = weather;
            say(rain ? "Chuva" : "Céu aberto");
        }
        if (hit('G') || click) {
            wear = true;
            call = false;
            useGear();
        }
        for (int i = 0; i < 4; i++)
            if (hit('1' + i)) {
                selected = i;
                call = false;
                wear = true;
            }
    }
    // Capsule against solid walls. Three samples avoid tunnelling at high speeds.
    void constrain(P &point, float radius, Car *c = nullptr) {
        for (const Wall &w : walls) {
            if (w.shore && !c)
                continue;
            if (abs(point.x - w.p.x) > w.r.x + 3 || abs(point.y - w.p.y) > w.r.y + 3)
                continue;
            for (int j = c ? -1 : 0; j <= (c ? 1 : 0); j++) {
                P mid = point + (c ? dir(c->a) * (j * (c->spec().l - radius)) : P(0));
                P q = w.p + glm::clamp(mid - w.p, -w.r, w.r), diff = mid - q;
                float d = length(diff);
                if (d >= radius || d < .00001f)
                    continue;
                P n = diff / d;
                point += n * (radius - d + .0001f);
                if (c) {
                    float closing = -dot(c->v, n);
                    if (closing <= 0)
                        continue;
                    float speed = length(c->v);
                    bool scrape = closing < 3.9f && speed > 3;
                    if (scrape || closing > 1.4f) {
                        c->damage(q, scrape ? .041f : sat(closing / 42), scrape);
                        if (closing > 5 || rng.f() < .12)
                            spark(pos(q, .51), scrape ? 2 : 17, gold);
                        if (closing > 32 && abs(dot(dir(c->a), n)) < .89)
                            c->omega = copysignf(7.f, dot(rightOf(c->a), n));
                        if (closing > 18)
                            hurt((closing - 18) * .48f);
                    }
                    c->v += n * (closing * (scrape ? 1.01f : 1.29f));
                    c->v *= scrape ? .995f : .86f;
                }
            }
        }
    }
    void bump(Car &a, Car &b) {
        if (b.stored || &a == &b || length(a.p - b.p) > 5)
            return;
        for (int j = -1; j < 2; j++)
            for (int k = -1; k < 2; k++) {
                P x = a.p + dir(a.a) * (float(j) * a.spec().axle),
                  y = b.p + dir(b.a) * (float(k) * b.spec().axle);
                float d = length(x - y), overlap = a.spec().w + b.spec().w - d;
                if (overlap <= 0)
                    continue;
                P n = d > .001f ? (x - y) / d : P(1, 0);
                a.p += n * (overlap * .66f);
                b.p -= n * (overlap * .34f);
                float impact = dot(b.v - a.v, n);
                if (impact <= 0)
                    continue;
                float f = b.spec().mass / (a.spec().mass + b.spec().mass);
                a.v += 1.34f * impact * f * n;
                b.v -= 1.34f * impact * (1 - f) * n;
                if (impact > 2) {
                    P contact = (x + y) * .5f;
                    a.damage(contact, sat(impact * f / 25));
                    b.damage(contact, sat(impact * (1 - f) / 25));
                    spark(pos(contact, .55), 16, gold);
                    if (impact > 12 && alert < 13)
                        wanted();
                    if (impact > 28)
                        hurt(impact * .21f);
                }
            }
    }
    void trafficStep(float dt) {
        for (int i = 0; i < traffic; i++) {
            Car &c = trafficCars[i];
            c.police = i < heat;
            c.kind = c.police ? 6 : c.fleetKind;
            float target = 8 + i % 6;
            if (c.police) {
                if (length(c.p - p) > 126) {
                    c.p = p - dir(yaw) * 59.f;
                    c.p.x = roundf(c.p.x / 80) * 80;
                }
                P goal = p;
                if (abs(c.p.x - p.x) > 12 && abs(c.p.y - p.y) > 12)
                    goal = {roundf(c.p.x / 80) * 80, roundf(p.y / 80) * 80};
                c.a += clamp(wrap(heading(goal - c.p) - c.a), -2.8f * dt, 2.8f * dt);
                target = clamp(length(p - c.p) * 1.55f, 4.f, 33.f);
                if (length(c.p - p) < 3 && cool <= 0) {
                    hurt(8);
                    cool = .97f;
                    alert = max(3.f, alert);
                }
            } else {
                bool lateral = i % 3 == 2 && i >= 4;
                float crosswalk = lateral ? c.p.x : c.p.y;
                float offset = remainderf(crosswalk, 80);
                if (abs(offset) > 9 && abs(offset) < 19 && ((int(time / 8) % 2 == 0) == lateral) &&
                    offset * (lateral ? dir(c.a).x : dir(c.a).y) < 0)
                    target = 0;
                if (!lateral) {
                    if (c.p.y > 629 || c.p.y < -629 || abs(c.p.x - c.home.x) > 7 || abs(c.p.y - p.y) > 342) {
                        c.p = c.home;
                        c.p.y = clamp(p.y + (i % 2 ? 180.f : -180.f) + float(i * 3), -623.f, 623.f);
                    }
                    c.a = (i < 4 ? (i % 2 ? pi : 0) : (i % 2 ? 0 : pi));
                    c.p.x = mix(c.p.x, c.home.x, dt * 1.4f);
                } else {
                    c.a = pi * .5f;
                    if (c.p.x > 4 || c.p.x < -326 || abs(c.p.y - c.home.y) > 8)
                        c.p = {-318, c.home.y};
                }
                for (int k = 0; k < traffic; k++)
                    if (k != i) {
                        P diff = trafficCars[k].p - c.p;
                        float ahead = dot(diff, dir(c.a));
                        if (ahead > 0 && ahead < 8 && abs(dot(diff, rightOf(c.a))) < 1.9)
                            target = 0;
                    }
            }
            c.color = c.police ? c.spec().color : c.fleetPaint;
            c.motor = max(0.f, c.motor - dt * .25f);
            c.v = mix(c.v, dir(c.a) * (target * (1 - c.motor)), min(1.f, dt * 2.7f));
            c.p += c.v * dt;
            c.spin -= length(c.v) * dt / c.wheelR();
            c.bounce *= expf(-dt * 6);
            if (c.police)
                constrain(c.p, c.spec().w);
            if (c.police && length(c.p - p) < 2.45f && c.kmh() < 5)
                c.a += .37f;
        }
        for (int i = 0; i < people; i++) {
            auto &w = crowd[i];
            float d = length(p - w.p);
            w.stun -= dt;
            w.panic -= dt;
            if (d > 136) {
                w.p = p + P(rng.f(-38, 38), rng.f(-84, 84));
                w.p.x = clamp(roundf(w.p.x / 80) * 80, -320.f, 0.f) + (i % 2 ? -9.7f : 10.5f);
                w.route = w.p;
            }
            if (w.angular || w.fall > 0) {
                w.angular += (w.stun > .64f ? 8.9f * sinf(max(.08f, w.fall)) : -27.f) * dt;
                w.fall += dt * w.angular;
                if (w.fall >= 1.49f) {
                    w.fall = 1.49f;
                    w.angular = -.18f * abs(w.angular);
                }
                if (w.fall < 0)
                    w.fall = w.angular = 0;
            }
            if (w.stun > 0)
                continue;
            if (d < 6 && (heat || (driving >= 0 && ride().kmh() > 20)))
                w.panic = 3;
            if (w.panic > 0)
                w.a = heading(w.p - p);
            else {
                w.a = cosf(w.a) > 0 ? 0 : pi;
                w.p.x = mix(w.p.x, w.route.x, dt * .65f);
            }
            if (abs(w.p.y) > 623)
                w.a = w.p.y > 0 ? 0 : pi;
            bool jogger = i % 7 == 4;
            bool pause = !jogger && fmodf(time + i * 7.63f, 23.f) < 4.3f;
            float speed = w.panic > 0 ? 4.4f : pause ? 0.f : jogger ? 2.93f : w.speed;
            if (w.panic <= 0 && d < 1.84f && driving < 0 && dot(dir(w.a), p - w.p) > 0) {
                speed *= .48f;
                w.p.x += copysignf(.94f, w.p.x - p.x) * dt;
            }
            if (w.panic <= 0 && !pause && d < 42.f) {
                // Look one stride ahead, pass on the right and match a slower walker.
                float avoid = 0;
                for (int k = 0; k < people; k++) {
                    if (i == k)
                        continue;
                    auto &other = crowd[k];
                    P gap = other.p - w.p;
                    float ahead = dot(gap, dir(w.a)), side = dot(gap, rightOf(w.a));
                    if (ahead <= 0 || ahead > 2.4f || abs(side) > .84f)
                        continue;
                    float urgency = (1 - ahead / 2.4f) * (1 - abs(side) / .84f);
                    avoid += (side > .06 ? -1 : 1) * urgency * 1.9f;
                    if (ahead < 1.15f && abs(side) < .56f)
                        speed *= .64f;
                }
                w.a += clamp(avoid, -.72f, .72f);
            }
            w.gait = stepTo(w.gait, min(1.f, speed * .397f), dt * 3.4f);
            if (pause && w.panic <= 0)
                w.a += .53f * sinf(time * 1.31f + i);
            w.p += dir(w.a) * (speed * dt);
            w.phase += dt * speed / max(.12f, w.gait * (w.gait > .75f ? .58f : .5f));
            constrain(w.p, .24);
            w.p.x = min(29.f, w.p.x);
            if (d < 1.53f && driving >= 0 && ride().kmh() > 24) {
                w.stun = 2;
                w.angular = 3.2f;
                w.p += rightOf(yaw) * 1.8f;
                if (alert < 14)
                    wanted();
            }
        }
    }
    void tick(float dt) {
        time += dt;
        hour = fmodf(hour + dt / 53, 24);
        cool -= dt;
        examine = max(0.f, examine - dt);
        recoil = max(0.f, recoil - dt);
        bool inWater = driving < 0 && p.x > 33.4f && surface(p) < .1f;
        bool free = driving < 0 && !transition && !inWater;
        swim = stepTo(swim, inWater ? 1 : 0, dt * 3.5f);
        crouch = stepTo(crouch, free && !restOnBench && (down(GLFW_KEY_LEFT_CONTROL) || down('Z')) ? 1 : 0,
                        dt * 5);
        seated = stepTo(seated, free && restOnBench ? 1 : 0, dt * 3.7f);
        phone = stepTo(phone, free && call ? 1 : 0, dt * 5);
        weaponPose = stepTo(weaponPose, free && wear && !call && selected == equipped ? 1 : 0, dt * 7);
        if (weaponPose < .01f)
            equipped = selected;
        inspect = sinf(pi * examine / 2.18f);
        if (inWater && swim < .05f)
            spark(pos(p, .06), 14, aqua);
        action = max(0.f, action - dt);
        boost -= dt;
        notifyT -= dt;
        hitFlash -= dt;
        sound = max(0.f, sound - dt * 4);
        if (!wetLock) {
            rain = sat(sinf(time * .032f - 1.4f) * 1.8f);
            wet = stepTo(wet, rain, dt * (rain > wet ? .23f : .012f));
        }
        if (heat && (alert -= dt) < 0) {
            heat--;
            alert = 6;
            if (!heat)
                say("Patrulha despistada");
        }
        if (transition) {
            transT -= dt;
            action = .52f;
            auto &c = ride();
            P side = c.p + rightOf(c.a) * 1.55f;
            if (transition > 0)
                p = mix(p, side, min(1.f, dt * 10));
            else
                p = mix(c.p, side, sat(1 - transT / .46f));
            if (transT <= 0) {
                driving = transition > 0 ? last : -1;
                transition = 0;
                yaw = c.a;
                orbit = 0;
                tilt = -.117;
                if (driving < 0) {
                    p = side;
                    constrain(p, .32);
                } else
                    p = c.p;
            }
        } else if (driving < 0) {
            P move = dir(yaw) * float(down('W') - down('S')) + rightOf(yaw) * float(down('D') - down('A'));
            bool run = down(GLFW_KEY_LEFT_SHIFT) || down(GLFW_KEY_RIGHT_SHIFT);
            float speed = inWater                   ? (run ? 3.55f : 2.33f)
                          : crouch > .2             ? 1.45f
                          : run                     ? 6.9f
                          : down(GLFW_KEY_LEFT_ALT) ? 1.74f
                                                    : 2.47f;
            if (length(move) > .1 || down(' '))
                restOnBench = false;
            if (inWater)
                phase += dt * 2.7f;
            if (length(move) > .1) {
                p += normalize(move) * dt * speed;
                face += wrap(heading(move) - face) * min(1.f, dt * 14);
                phase += dt * (inWater ? 1.9f : run ? 12.32f : speed > 2 ? 8.03f : 6.02f);
            }
            stride = stepTo(stride, length(move) > .1 ? (run ? 1 : .62f) : 0.f, dt * 6);
            if (down(' ') && !inWater && crouch < .5f && jump <= 0)
                vy = 5.3;
            vy -= 14.5f * dt;
            jump = max(0.f, jump + vy * dt);
            if (!jump)
                vy = 0;
            constrain(p, .31);
            auto avoid = [&](Car &c) {
                if (c.stored || length(p - c.p) > 3)
                    return;
                P u = dir(c.a);
                P d = p - c.p - u * clamp(dot(u, p - c.p), -c.spec().axle, c.spec().axle);
                if (length(d) < c.spec().w + .28f && length(d) > .0001 && jump < .87) {
                    p += (c.spec().w + .28f - length(d)) * normalize(d);
                    if (c.automatic && c.kmh() > 23 && cool < 0) {
                        hurt(14);
                        cool = 1;
                    }
                }
            };
            for (auto &c : cars)
                avoid(c);
            for (int i = 0; i < traffic; i++)
                avoid(trafficCars[i]);
        } else {
            Car &c = ride();
            c.drive(dt, down('W') - down('S'), down('D') - down('A'), down(' '), wet);
            if (boost > 0 && c.kmh() < 395)
                c.v += dir(c.a) * dt * 19.f;
            c.p += c.v * dt;
            constrain(c.p, c.spec().w, &c);
            for (auto &o : cars)
                bump(c, o);
            for (int i = 0; i < traffic; i++)
                bump(c, trafficCars[i]);
            if (driving >= 0)
                p = c.p;
            if (autoCam > 0)
                autoCam -= dt;
            else
                orbit *= expf(-dt * 4);
            yaw = c.a + orbit;
        }
        for (auto &o : cars)
            if (&o != &ride() && length(o.v) > .1) {
                o.p += o.v * dt;
                o.v *= expf(-dt * 2);
                constrain(o.p, o.spec().w, &o);
            }
        trafficStep(dt);
        if (job >= 0) {
            if (job != sprint || stage > 0)
                timer -= dt;
            auto &task = jobs[job];
            if (timer < 0) {
                job = -1;
                say("Tempo esgotado. Use M para tentar de novo.");
            } else if (job != ferry &&
                       (job == sprint ? (driving >= 0 && abs(p.x - task.route[stage].x) < 2.94f &&
                                         abs(p.y - task.route[stage].y) < 2.25f)
                                      : length(p - task.route[stage]) < 7)) {
                if (job == sprint && stage == 0)
                    say("Valendo! Alterne as faixas até a ponte.", 1.7);
                spark(pos(p, 1), 38, gold);
                if (++stage == int(task.route.size())) {
                    money += task.prize;
                    completed++;
                    string result = "Concluído";
                    if (job == sprint) {
                        float elapsed = task.time - timer;
                        bool record = bridgeRecord <= 0 || elapsed < bridgeRecord;
                        if (record)
                            bridgeRecord = elapsed;
                        ostringstream msg;
                        msg << (record ? "Novo recorde" : "Sprint") << "   " << fixed << setprecision(2)
                            << elapsed << " s";
                        result = msg.str();
                    }
                    job = -1;
                    say(result + "   /   +$" + to_string(task.prize));
                    save();
                }
            }
        }
        for (auto &a : particles) {
            a.life -= dt;
            a.v.y -= dt * 10;
            a.p += dt * a.v;
        }
        particles.erase(remove_if(particles.begin(), particles.end(), [](Particle a) { return a.life < 0; }),
                        particles.end());
        if ((saveT += dt) > 6) {
            saveT = 0;
            save();
        }
    }
};
