#pragma once
struct Spec {
    string name;
    float mass, maxSpeed, power, brake, turn, grip, spring, w, l, h, axle;
    V color;
};
// World units are metres, seconds and kilograms.
const Spec catalog[] = {{"Uno Escada", 830, 97.6, 14.4, 14, 1.84, 7.2, 8, .81, 1.84, 1.41, 1.15, white},
                        {"Astra R", 1290, 86, 13.8, 16, 1.55, 10, 13, .998, 2.25, 1.13, 1.39, rgb(0xff6509)},
                        {"Lume GT", 1230, 91, 14.8, 17, 1.75, 11, 14, .97, 2.18, 1.18, 1.3, rgb(0xeb1123)},
                        {"Vento S", 1420, 89, 13.7, 18, 1.62, 12, 12, 1.01, 2.28, 1.21, 1.38, rgb(0x1462ec)},
                        {"Brisa", 1090, 53, 7, 11, 1.5, 6, 7, .88, 2.09, 1.47, 1.26, rgb(0xb4c3cc)},
                        {"Táxi", 1210, 52, 7.2, 10, 1.42, 6.4, 6.5, .9, 2.11, 1.48, 1.27, rgb(0xffc132)},
                        {"Patrulha", 1460, 70, 10.9, 13, 1.66, 8.4, 9, .93, 2.23, 1.5, 1.32, rgb(0x253048)}};
struct Dent {
    V pt;
    float energy;
};
struct Car {
    P p{0}, v{0}, home{0};
    float a = 0, steer = 0, roll = 0, pitch = 0, spin = 0, flip = 0, omega = 0, bounce = 0;
    float motor = 0, alignment = 0, fuel = 100, glass = 0, axleDamage = 0;
    V color;
    int kind = 0;
    bool owned = false, stored = false, automatic = false, police = false;
    vector<Dent> dents;
    const Spec &spec() const { return catalog[kind]; }
    bool sport() const { return kind >= 1 && kind <= 3; }
    float wheelR() const { return kind == 0 ? .30f : sport() ? .35f : .33f; }
    float speed() const { return dot(v, dir(a)); }
    float kmh() const { return length(v) * 3.6f; }
    M base() const {
        return tr(pos(p, surface(p) + bounce + abs(sin(flip)) * .38f + (.5f - .5f * cosf(flip)) * .32f)) *
               ry(-a) * tr(Y * .68f) * rz(flip) * tr(-Y * .68f);
    }
    M body() const { return base() * tr(Y * .42f) * rz(roll) * rx(pitch) * tr(-Y * .42f); }
    void repair() {
        dents.clear();
        motor = alignment = glass = axleDamage = 0;
        flip = omega = 0;
    }
    void damage(P contact, float strength, bool scrape = false) {
        if (strength < .003f)
            return;
        auto s = spec();
        P k = contact - p;
        float x = clamp(dot(k, rightOf(a)), -s.w, s.w), z = clamp(-dot(k, dir(a)), -s.l, s.l);
        if (abs(x / s.w) > abs(z / s.l))
            x = copysignf(s.w, x);
        else
            z = copysignf(s.l, z);
        V point(x, .5f + .13f * sinf(z * 7), z);
        for (auto &d : dents)
            if (length(d.pt - point) < (scrape ? .18f : .35f)) {
                if (scrape)
                    return;
                d.energy = sat(d.energy + strength);
                point = d.pt;
                goto mechanical;
            }
        if (dents.size() < 64)
            dents.push_back({point, strength});
        else {
            auto &d =
                *min_element(dents.begin(), dents.end(), [](Dent a, Dent b) { return a.energy < b.energy; });
            if (strength > d.energy)
                d = {point, strength};
        }
    mechanical:
        if (z < -.68f * s.l)
            motor = sat(motor + strength * .86f);
        if (abs(x) > .44f && abs(abs(z) - s.axle) < .62f) {
            alignment = clamp(alignment + x * strength, -1.f, 1.f);
            axleDamage = sat(axleDamage + strength * .53f);
        }
        if (strength > .25f)
            glass = sat(glass + strength);
        bounce = min(.19f, strength * .25f);
    }
    void drive(float dt, float gas, float turn, bool hand, float wet) {
        auto s = spec();
        P forward = dir(a), right = rightOf(a);
        float longV = dot(v, forward), lat = dot(v, right);
        if (abs(flip) > 1.55f) {
            v *= max(0.f, 1 - 3 * dt);
            gas = turn = 0;
        }
        steer = mix(steer, turn, min(1.f, dt * 7));
        float accel = gas * (gas * longV < -.1 ? s.brake : s.power * (1 - .68f * motor) * (fuel > 0)) *
                      (1 - .36f * axleDamage);
        if (hand)
            accel = -copysignf(min(abs(longV) / dt, s.brake * .73f), longV);
        float limit = gas < 0 ? 14 : s.maxSpeed * (1 - .55f * motor);
        if (abs(gas) < .1f)
            longV = stepTo(longV, 0, dt * (1.05f + abs(longV) * .032f));
        else {
            if (accel * longV > 0 && abs(longV) > limit * .87f)
                accel *= sat((limit - abs(longV)) / (limit * .13f));
            longV += accel * dt;
            fuel = max(0.f, fuel - dt * (.025f + abs(longV) * .004f));
        }
        lat *= expf(-dt * s.grip * (hand ? .14f : 1.f) * (1 - .24f * wet) * (1 - .65f * axleDamage));
        float yaw = (steer + .12f * alignment) * s.turn * (hand ? 1.38f : 1.f) *
                    clamp(longV * .25f, -1.f, 1.f) / (1 + abs(longV) * .036f);
        v = forward * longV + right * lat;
        a += yaw * dt;
        float blend = min(1.f, s.spring * dt);
        roll = mix(roll, clamp(yaw * longV * .0052f, -.17f, .17f), blend);
        pitch = mix(pitch, accel * .0045f, blend);
        spin -= longV * dt / wheelR();
        bounce = mix(bounce, .009f * sinf(spin * .28f) * sat(abs(longV) * .071f), blend);
        if (omega) {
            flip += omega * dt;
            omega = stepTo(omega, 0, dt * 5);
            if (abs(flip) > pi) {
                flip = copysignf(pi, flip);
                omega = 0;
            }
        } else
            flip = stepTo(flip, abs(flip) > pi / 2 ? copysignf(pi, flip) : 0, dt * 3);
    }
};
Car makeCar(int k, P p, float a = 0) {
    Car c;
    c.kind = k;
    c.color = c.spec().color;
    c.home = c.p = p;
    c.a = a;
    return c;
}
void tire(Mesh &b, float radius, int s, bool close) {
    int sides = close ? 44 : 16;
    V u = X * float(s);
    b.rod(-u * .11f, u * .11f, radius, ink, TIRE, sides);
    b.tube(u * .11f, u * .124f, radius, radius * .84f, ink, TIRE, sides);
    b.rod(u * .124f, u * .13f, radius * .73f, coal, METAL, sides);
    if (!close)
        return;
    b.rod(u * .129f, u * .134f, radius * .61f, ink, TIRE, 20);
    b.rod(u * .13f, u * .152f, radius * .18f, silver, METAL, 12);
    for (int k = 0; k < 42; k++) {
        float a = tau * k / 42.f;
        V t = Y * sinf(a) + Z * cosf(a), t2 = Y * sinf(a + .145f) + Z * cosf(a + .145f);
        b.rod(u * .133f + t * radius * .7f, u * .133f + t2 * radius * .7f, .009, silver, METAL, 5);
        b.rod(-u * .1f + t * radius, u * .1f + t2 * radius, .006, coal, TIRE, 4);
    }
    for (int j = 0; j < 8; j++) {
        V t = V(0, sinf(tau * j / 8), cosf(tau * j / 8));
        b.tube(u * .14f + t * .025f, u * .144f + t * radius * .67f, .022, .014, silver, METAL, 5);
    }
}
void steering(Mesh &b, const Car &car) {
    auto s = car.spec();
    float y = s.h * .53f;
    V p(-s.w * .47f, y, -.38);
    b.box({0, y - .14f, -.72}, {s.w * 1.84f, .37, .44}, ink);
    b.box({0, y + .046f, -.71}, {s.w * 1.73f, .025, .38}, coal);
    b.box({0, y - .12f, -.504f}, {.36, .23, .04}, coal);
    b.box({0, y - .098f, -.48f}, {.28, .13, .015}, ink);
    b.label("VERO  FM", {0, y - .088f, -.47f}, .044, gold);
    for (int i : {-1, 1}) {
        V center = p + V(i * .093f, .062, -.13);
        b.rod(center, center + Z * .017f, .09, coal, METAL, 20);
        center += Z * .018f;
        b.rod(center, center + Z * .009f, .083, ink, STONE, 20);
        for (int j = 0; j < 12; j++) {
            float a = j * .42f - .71f;
            V d(-cosf(a), sinf(a), 0);
            b.rod(center + d * .069f + Z * .012f, center + d * .079f + Z * .012f, .0026, white, LIT, 4);
        }
        float angle = car.kmh() / (i == -1 ? 360 : 90) * 4.35f - .71f;
        b.rod(center + Z * .016f, center + Z * .016f + V(-cosf(angle), sinf(angle), 0) * .066f, .003, red,
              LIT, 4);
    }
    M save = b.m;
    b.m = save * tr(p) * rx(-.28f) * rz(-car.steer * 1.55f);
    for (int j = 0; j < 28; j++) {
        float a = tau * j / 28, u = a + tau / 28;
        b.rod(V(cosf(a), sinf(a), 0) * .19f, V(cosf(u), sinf(u), 0) * .19f, .017, ink, TIRE, 8);
        if (j % 7 == 0 && j != 7)
            b.rod(V(0), V(cosf(a), sinf(a), 0) * .184f, .023, coal);
    }
    for (float side : {-1.f, 1.f}) {
        V grip(.183f * side, .039, .021);
        b.ball(grip, {.038, .062, .046}, rgb(0xc18a68), SKIN, 10);
        for (int k = 0; k < 4; k++)
            b.rod(grip + V(-side * .025f, .036f - k * .019f, -.003),
                  grip + V(-side * .019f, .037f - k * .019f, .036), .0105, rgb(0xcf9371), SKIN);
        V wrist = grip + V(.064f * side, -.153, .17);
        b.tube(grip + Y * (-.028f), wrist, .041, .058, rgb(0xc18a68), SKIN, 12);
        if (side < 0)
            b.rod(mix(grip, wrist, .63f), mix(grip, wrist, .79f), .058, ink, METAL);
    }
    b.ball(V(0), {.081, .058, .028}, ink);
    b.label("V", {0, 0, .031}, .039, silver, INK);
    b.m = save;
}
void sportsBody(Mesh &b, const Car &car, bool close, float open) {
    const auto &mesh = gt[close ? 0 : 1];
    mesh.indices(b);
    V colors[] = {car.color,
                  car.kind == 3 ? gold : ink,
                  blueGlass * .42f,
                  red,
                  white,
                  gold,
                  silver,
                  ink,
                  coal,
                  red,
                  silver,
                  car.color * .6f,
                  ink};
    int materials[] = {PAINT, PAINT, 23, LIT, LIT, LIT, METAL, TIRE, METAL, PAINT, METAL, JEANS, STONE};
    const V scale(car.spec().w * .89f, car.spec().h * .87f, car.spec().l * .444f);
    M mat[6] = {b.m};
    for (int j = 1; j < 5; j++) {
        V v = scale * V(j % 2 ? -.98f : .98f, .387f, j > 2 ? 1.405f : -1.394f);
        mat[j] = b.m * tr(v - Y * car.bounce) * ry(j > 2 ? 0 : -car.steer * .49f) * rz(car.alignment * .17f) *
                 rx(car.spin) * tr(-v);
    }
    V pin = scale * V(1, .6, -.88);
    mat[5] = b.m * tr(pin) * ry(open) * tr(-pin);

    for (auto &v : mesh.verts) {
        V p = V(mat[v.a] * Q(scale * v.p, 1));
        b.v.push_back({p, V(mat[v.a] * Q(v.n / scale, 0)), colors[v.part], float(materials[v.part]), P(0)});
    }
}
void carMesh(Mesh &b, const Car &car, bool close, bool inside = false, float door = 0) {
    auto s = car.spec();
    float w = s.w, l = s.l, h = s.h;
    bool race = car.sport(), uno = car.kind == 0;
    int kind = car.kind;
    V c = car.color;
    auto old = b.m;
    M carM = old * car.body();
    b.m = carM;
    auto first = b.v.size();
    // Longitudinal sections with a rounded shoulder and sculpted arch edges.
    float belt = race ? .695f : .845f;
    float roofFront = uno ? -.44f : race ? -.38f : -.52f, baseFront = uno ? -.97f : race ? -1.36f : -1.15f;
    bool imported = race && !inside;
    if (imported)
        sportsBody(b, car, close, door);
    else {
        const int cuts = close ? 72 : 20;
        array<unsigned, 10> previous{};
        struct Strip {
            array<V, 10> row;
        };
        vector<Strip> rows;
        for (int j = 0; j <= cuts; j++) {
            float t = j * 2.f / cuts - 1, z = l * t;
            float tip = powf(abs(t), race ? 4 : 9);
            float width = w * (.99f - tip * (race ? .147f : .083f));
            float high = belt - (t < 0 ? (race ? .29f : .16f) : .064f) * tip;
            float gap = abs(abs(z) - s.axle), r = car.wheelR() + .034f;
            float arch = gap < r ? car.wheelR() + sqrtf(max(0.f, r * r - gap * gap)) : .165f;
            float edge = max(high - .043f, arch + .022f);
            array<V, 10> pts{V(-width * .93f, arch, z),
                             V(-width, edge * .69f + arch * .31f, z),
                             V(-width * .995f, edge, z),
                             V(-width * .87f, edge + .051f, z),
                             V(-width * .62f, high, z),
                             V(width * .62f, high, z),
                             V(width * .87f, edge + .051f, z),
                             V(width * .995f, edge, z),
                             V(width, edge * .69f + arch * .31f, z),
                             V(width * .93f, arch, z)};
            rows.push_back({pts});
            if (!j || j == cuts) {
                b.box({0, high * .5f + .081f, z * .99f}, {width * 1.87f, high - .16f, .05}, c, PAINT);
            }
        }
        for (int j = 0; j <= cuts; j++) {
            auto &row = rows[j].row;
            array<unsigned, 10> current{};
            for (int k = 0; k < 10; k++) {
                V tangent = row[min(9, k + 1)] - row[max(0, k - 1)];
                V along = rows[min(cuts, j + 1)].row[k] - rows[max(0, j - 1)].row[k];
                V n = normalize(cross(along, tangent));
                V p = row[k];
                if (k == 4 || k == 5)
                    p.y += .016f;
                if (k == 0 || k == 9)
                    p.x *= 1.023f;
                current[k] = b.add(p, n, c, PAINT);
                if (j && k && !(k >= 3 && k <= 7 && abs(p.z) < (.48 * l)) &&
                    !(door > .05f && k >= 8 && p.z > -.79 && p.z < .49))
                    b.face(previous[k - 1], previous[k], current[k], current[k - 1]);
            }
            previous = current;
        }
        b.box({0, .22, 0}, {w * 1.52f, .15, l * 1.86f}, ink);
        float roofBack = uno ? 1.39f : race ? .57f : .87f;
        float baseBack = uno ? 1.69f : race ? 1.45f : 1.54f;
        float tw = w * (race ? .64f : .828f), bw = w * .9f;
        b.box({0, h, (roofFront + roofBack) * .5f}, {tw * 2, .067, roofBack - roofFront}, kind == 1 ? ink : c,
              PAINT);
        for (int j : {-1, 1}) {
            float z = j < 0 ? roofFront : roofBack, bot = j < 0 ? baseFront : baseBack;
            V top(tw, h, z), base(bw, belt, bot);
            if (!inside)
                b.quad({-bw, belt, bot}, base, top, {-tw, h, z}, blueGlass * .42f, 23);
            b.rod({-tw, h, z}, top, .037, c, PAINT);
            for (float a : {-1.f, 1.f})
                b.rod({a * bw, belt, bot}, {tw * a, h, z}, .038, c, PAINT);
            float dx = j * w;
            if (!inside)
                b.quad({bw * j, belt, baseFront}, {bw * j, belt, baseBack}, {tw * j, h, roofBack},
                       {tw * j, h, roofFront}, ink, 23);
            b.rod({tw * j, h, roofFront}, {tw * j, h, roofBack}, .038, c, PAINT);
            b.rod({bw * j, belt, baseFront}, {bw * j, belt, baseBack}, .026, ink);
            b.rod({bw * j, belt, .38f}, {tw * j, h, .38f}, .042, coal);
            b.box({dx * .99f, .175, 0}, {.079, .092, s.axle * 1.48f}, ink, METAL);
            if (close) {
                b.ball({dx * 1.04f, belt + .071f, -.62f}, {.145, .068, .101}, uno ? ink : c, PAINT);
                b.box({dx * .997f, belt - .103f, .26f}, {.027, .039, .195}, ink, METAL);
                b.rod({dx * .999f, .215f, .47f}, {dx * .99f, belt, .47f}, .008, ink);
                if (uno)
                    b.box({dx * .996f, .37f, 0}, {.013, .067, 1.6}, coal);
                if (race) {
                    b.quad({dx, .29f, .75f}, {dx, .25f, -.58f}, {dx, .55f, .44f}, {dx, .66f, .77f}, ink);
                    b.rod({dx * .85f, belt + .017f, .94f}, {dx * .8f, belt + .029f, 1.86f}, .036, coal);
                }
            }
            // Bumpers, optical assemblies and number plates.
            float side = j * l, high = j > 0 ? belt - .19f : race ? .365f : .575f;
            b.box({0, .278f, side}, {w * 1.84f, .166, .096}, uno || j < 0 ? ink : coal);
            b.box({0, .165f, side}, {w * 1.86f, .073, .127}, race ? ink : c, PAINT);
            b.box({0, high, side}, {w * .89f, race ? .106f : .187f, .048}, ink);
            if (close) {
                b.box({0, .292f, side * 1.032f}, {.45, .127, .016}, white);
                b.label("VRC 4317", {0, .291f, side * 1.039f}, .082, ink, INK, X * float(j));
                for (int k = 0; k < 3; k++)
                    b.box({0, high + (k - 1) * .04f, side * 1.016f}, {w * .82f, .012, .012}, silver, METAL);
            }
            for (float a : {-1.f, 1.f}) {
                float cx = a * w * .64f;
                V light = j > 0 ? red : rgb(0xffefbf);
                V ctr(cx, high, side * 1.02f);
                if (race) {
                    b.rod(ctr - X * (a * .206f), ctr + X * (a * .182f) + Y * .062f, .034, light, LIT);
                    if (kind != 2)
                        b.rod(ctr - X * (a * .1f), ctr - X * (a * .163f) - Y * .082f, .022, light, LIT);
                    if (j < 0)
                        b.rod(ctr + X * (a * .188f), ctr + Z * .43f + Y * .248f + X * (a * .149f), .034,
                              white, LIT);
                } else {
                    if (j > 0 && close && !inside)
                        continue;
                    b.box(ctr, {.31, .174, .042}, light, LIT);
                    b.box(ctr + V(a * .132, .001, j * .025), {.063, .154, .019}, gold, LIT);
                }
                if (close && j > 0)
                    b.rod({cx, .155, l}, {cx, .155, l + .135f}, .053, silver, METAL);
            }
        }
        if (close && !inside) {
            b.box({0, .65, -.747}, {1.41, .28, .36}, ink);
            b.box({0, .648, .88}, {1.42, .318, .69}, coal, JEANS);
            for (float j : {-.41f, .41f}) {
                b.ball({j, .769, .38}, {.252, .375, .127}, coal, JEANS, 18, 11);
                b.ball({j, 1.127, .397}, {.168, .117, .082}, ink, JEANS, 15, 8);
            }
            b.rod({-.48, .899, -.966}, {.115, .917, -.906}, .013, ink, METAL);
            b.rod({.13, .897, -.961}, {.59, .921, -.906}, .013, ink, METAL);
            b.rod({.06, .89, 1.697}, {-.42, 1.09, 1.588}, .014, ink);
            b.box({0, .51, l + .016f}, {w * 1.63f, .17, .071}, coal);
            for (float j : {-1.f, 1.f}) {
                b.box({j * w * .76f, .635f, l + .031f}, {.179, .305, .066}, ink);
                b.box({j * w * .76f, .60f, l + .068f}, {.137, .163, .015}, red, LIT);
                b.box({j * w * .76f, .74f, l + .068f}, {.137, .073, .015}, gold, LIT);
                for (int k = 0; k < 6; k++)
                    b.box({j * w * .76f, .548f + k * .026f, l + .077f}, {.142, .008, .009}, red * .48f);
                for (int k = 0; k < 3; k++)
                    b.box({j * .524f, .549f + k * .035f, -l - .049f}, {.236, .006, .006}, silver);
                for (float end : {-1.f, 1.f}) {
                    for (int t = 0; t < 19; t++) {
                        float a = t * pi / 19, beta = (t + 1) * pi / 19;
                        V ctr(j * w * .976f, car.wheelR(), end * s.axle);
                        b.rod(ctr + (Y * sinf(a) + Z * cosf(a)) * .347f,
                              ctr + (Y * sinf(beta) + Z * cosf(beta)) * .347f, .018f, ink, TIRE, 6);
                    }
                }
            }
        }
        if (door > .05f) {
            M hold = b.m;
            V hinge(w, .7, -.78);
            b.m = hold * tr(hinge) * ry(door) * tr(-hinge);
            b.box({w, .535, -.15}, {.078, .647, 1.25}, c, PAINT);
            b.box({w, .98, -.12}, {.034, .34, 1.05}, blueGlass, 23);
            b.box({w, 1.18, -.1}, {.05, .06, 1.07}, c, PAINT);
            b.m = hold;
        }
    }
    if (kind == 1 || kind == 3) {
        float ht = kind == 1 ? .98f : .83f;
        for (float k : {-.59f, .59f})
            b.rod({k, .59, l - .29f}, {k, ht, l - .16f}, .035, ink);
        b.box({0, ht, l - .16f}, {1.84, .06, .23}, ink, METAL);
    }
    if (uno) {
        b.label("UNO", {-.48f, .798f, l * 1.005f}, .095, white, INK);
        b.label("UNO", {0, .581f, -l * 1.026f}, .084, white, INK, -X);
        for (float z : {-.21f, 1.12f}) {
            b.box({0, h + .107f, z}, {1.69, .061, .086}, ink, METAL);
            for (float x : {-.62f, .62f})
                b.rod({x, h, z}, {x, h + .1f, z}, .045, ink);
        }
        for (float x : {-.268f, .268f})
            b.box({x, h + .203f, .12}, {.074, .13, 3.54}, red, PAINT);
        for (int j = 0; j < 12; j++)
            b.box({0, h + .203f, -1.57f + .305f * j}, {.501, .049, .044}, silver, METAL);
    }
    if (kind == 5)
        b.box({0, h + .117f, 0}, {.55, .19, .25}, gold, LIT);
    if (kind == 6)
        for (float j : {-1.f, 1.f})
            b.box({j * .276f, h + .1f, 0}, {.54, .16, .242},
                  (sin(frame.t * 17) * j > 0) ? red : V(.12, .48, 1), LIT);
    if (inside) {
        steering(b, car);
        for (float j : {-1.f, 1.f})
            b.box({j * w * .47f, .61, .42}, {.46, .78, .18}, coal, JEANS);
        b.box({0, h - .09f, roofFront + .09f}, {.32, .086, .05}, ink, METAL);
    }
    M invCar = glm::inverse(carM);
    if (close)
        for (auto &d : car.dents) {
            float r = .24f + d.energy * .97f;
            for (size_t i = first; i < b.v.size(); i++) {
                Vertex &v = b.v[i];
                V p = V(invCar * Q(v.p, 1));
                float f = sat(1 - length(p - d.pt) / r);
                if (f <= 0)
                    continue;
                v.p -= V(carM *
                         Q(normalize(d.pt) * d.energy * f * (.55f + .06f * sinf(p.x * 75 + p.z * 46)), 0));
                v.c *= 1 - .62f * f;
            }
            bool side = abs(d.pt.x) > .97f * w;
            Rand rr{unsigned((d.pt.z + 3) * 902)};
            for (int k = 0; k < 5; k++) {
                V a = d.pt + Y * rr.f(-.103, .112), axis = side ? Z : X;
                if (side)
                    a.x = copysignf(w * 1.003f, a.x);
                else
                    a.z = copysignf(l * 1.029f, a.z);
                b.rod(a - axis * rr.f(.03, .17), a + axis * rr.f(.055, .24) + Y * .03f, .0065,
                      k % 2 ? silver : coal, METAL, 4);
            }
        }
    if (car.glass > 0 && close)
        for (int k = 0; k < 13; k++) {
            V a(.23, belt + (h - belt) * .4f, mix(baseFront, roofFront, .4f) - .006f);
            V d = X * sinf(k * 2.4f) * .21f + V(0, h - belt, roofFront - baseFront) * (.26f * cosf(k * 2.4f));
            b.rod(a, a + d, .0037, silver, STONE, 4);
        }
    if (!imported)
        for (int j : {-1, 1})
            for (int k : {-1, 1}) {
                b.m = old * car.base() * tr({(w - .105f) * j, car.wheelR() - car.bounce, k * s.axle}) *
                      ry(k < 0 ? -car.steer * .54f : 0) * rz(car.alignment * .19f) * rx(car.spin);
                tire(b, car.wheelR(), j, close);
            }
    b.m = old;
}
