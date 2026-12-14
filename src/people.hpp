#pragma once
const V shirts[] = {rgb(0x292932), rgb(0xc04837), rgb(0x107182), rgb(0xede7de),
                    rgb(0x9d314b), rgb(0x263453), rgb(0xffab34), rgb(0x78a496)};
float crouch = 0, swim = 0, seated = 0, phone = 0, weaponPose = 0, inspect = 0;
int equipped = 0;
V transform(const M &m, V v) {
    return V(m * Q(v, 1));
}
// Analytic two-link IK in the plane defined by the pole and the end effector.
void solve(M *palette, int i, V start, V target, V pole, M tip) {
    float a = length(rest[i] - rest[i + 1]), b = length(rest[i + 1] - rest[i + 2]);
    V axis = normalize(target - start);
    float c = clamp(length(target - start), abs(a - b) + .001f, a + b - .0004f);
    V crossAxis = normalize(pole - axis * dot(axis, pole));
    float along = (a * a + c * c - b * b) / (2 * c);
    V middle = start + axis * along + crossAxis * sqrtf(max(0.f, a * a - along * along));
    V end = start + axis * c;
    palette[i] = alignLink(rest[i], rest[i + 1], start, middle);
    palette[i + 1] = alignLink(rest[i + 1], rest[i + 2], middle, end);
    palette[i + 2] = tr(end) * tip * tr(-rest[i + 2]);
}
void gadget(Mesh &b, int kind, float time) {
    V accent[] = {aqua, rgb(0x5694ff), red, gold};
    V c = accent[kind];
    b.ball({0, 0, 0}, {.06, .037, .091}, ink, METAL, 16, 8);
    for (int i = 0; i < 5; i++)
        b.tube({0, 0, -.058f + i * .023f}, {0, 0, -.048f + i * .023f}, .048, .046, coal, METAL, 16);
    b.rod({0, .036, 0}, {0, .049, 0}, .045, silver, METAL, 24);
    b.rod({0, .049, 0}, {0, .054, 0}, .041, ink, STONE, 24);
    for (int k = 0; k < 15; k++) {
        float a = k * tau / 15 + time;
        V p(.034f * sinf(a), .055, .034f * cosf(a));
        b.rod(p, p + Y * .003f, .003, c, LIT, 6);
    }
    if (kind == 2) {
        b.box({0, .056, 0}, {.011, .004, .04}, red, LIT);
        b.box({0, .056, 0}, {.04, .004, .011}, red, LIT);
    } else
        b.ball({0, .054, 0}, {.018, .007, .018}, c, LIT, 12, 6);
}
void person(Mesh &b, P p, float yaw, float phase, float stride, int id, float height = 0, int shirt = 0,
            float interact = 0, bool nearView = true, float fall = 0, bool riding = false, float bank = 0) {
    M orig = b.m;
    bool hero = id == 0;
    float d = length(xz(frame.eye) - p);
    bool close = hero || d < (quality < 2 ? 5.f : quality == 2 ? 8.f : 11.f);
    V skin = hero ? rgb(0xc68862) : id % 5 == 0 ? rgb(0x814a36) : id % 5 < 3 ? rgb(0xaa6749) : rgb(0xe6ad88);
    V cloth = shirts[hero ? shirt : id % 8], pants = hero     ? rgb(0x292931)
                                                     : id % 2 ? rgb(0x30425d)
                                                              : rgb(0x473e46);
    V hair = id % 6 == 1 ? rgb(0x673d25) : id % 7 == 4 ? rgb(0x888183) : rgb(0x181419);
    float size = hero ? 1.024f : .91f + .025f * (id % 6), bulk = hero ? 1.064f : .86f + .049f * (id % 7);
    float swing = sinf(phase) * stride;
    float sit = hero ? seated : 0, low = hero ? crouch : 0, water = hero ? swim : 0;
    float bob = abs(cosf(phase)) * stride * .042f + .001f - stride * .076f - .307f * low - .45f * sit +
                .003f * sinf(frame.t * 2 + id);
    float bend = .15f * stride + .24f * low + .22f * interact;
    M root = tr(pos(p, surface(p) + height)) * ry(-yaw) * sc(V(size * bulk, size, size));
    if (riding) {
        root = root * tr({0, .35, .18}) * rz(bank) * tr({0, -.35, -.014});
        bob = -.038f;
        bend = .52f;
    }
    if (fall > 0)
        root = root * tr({0, .153f * (1 - cosf(fall)), .28f * sinf(fall)}) * rx(fall);
    if (water > 0)
        root = root * tr(Y * (-1.291f * water + .04f * sinf(frame.t * 5))) * tr(Y * 1.33f) *
               rx(-1.16f * water) * tr(-Y * 1.33f);
    M joints[15];
    joints[0] = tr(Y * bob) * tr(rest[0]) * ry(swing * .11f) * tr(-rest[0]);
    joints[1] = tr(Y * bob) * tr(rest[0]) * rx(-bend) * rz(.027f * swing) * ry(-swing * .20f) * tr(-rest[0]);
    joints[2] = joints[1] * tr(rest[2]) * ry(.18f * sinf(frame.t * .93f + id) + swing * .12f) *
                rx(bend * .71f - .036f * sinf(frame.t * 3)) * tr(-rest[2]);
    for (int leg : {3, 9}) {
        float s = leg == 3 ? 1.f : -1.f;
        float lift = max(0.f, s * cosf(phase)) * stride *
                     (p.x >= 16 && p.x < 19.2 && abs(p.y + 109) < 7.5 ? 1.65f : 1.f);
        V hip = transform(joints[0], rest[leg]);
        V foot(.141f * s, .087f + .204f * lift, -s * swing * .385f - .032f - sit * .436f);
        if (riding)
            foot = {s * .226f, .452, -.166};
        if (height > .05f)
            foot += V(0, .22f + .095f * s, -.13f * s);
        solve(joints, leg, hip, foot, {.105f * s, 0, -1}, ry(-s * .083f) * rx(-lift * .44f) * rz(s * .14f));
        int arm = leg + 3;
        V shoulder = transform(joints[1], rest[arm]);
        float reach = interact * .35f;
        V hand = shoulder + V(.063f * s, -.461f + stride * .095f + reach, .335f * s * swing - .135f - reach);
        if (hero && s > 0) {
            hand = mix(hand, V(.15f - .06f * inspect, 1.31f + bob + .1f * inspect, -.37),
                       max(phone, weaponPose));
        }
        if (riding)
            hand = {s * .262f, 1.039, -.507};
        if (fall > 0)
            hand = shoulder + V(.39f * s, -.272, -.132);
        if (water > .1)
            hand = shoulder + V(s * .13f, .39f * sinf(phase + s * 1.57f), .34f * cosf(phase + s * 1.57f));
        solve(joints, arm, shoulder, hand, V(.45f * s, 0, 1), rx(-.48f - reach) * rz(-s * .37f));
    }
    const Shape &shape = hero ? viajante
                              : human[(d < 5 && !web)                          ? 0
                                      : nearView && d < (quality < 2 ? 7 : 13) ? 1
                                                                               : 2];
    V colors[] = {skin,
                  cloth,
                  pants,
                  hero ? white : white * .91f,
                  hair,
                  hero ? rgb(0x37221e) : skin * .55f,
                  hero ? rgb(0x545a69) : skin * .62f,
                  ink,
                  silver,
                  white,
                  rgb(0x964336)};
    shape.indices(b);
    M bones[15];
    for (int i = 0; i < 15; i++)
        bones[i] = root * joints[i];
    for (auto &v : shape.verts) {
        V pt = mix(transform(bones[v.b], v.p), transform(bones[v.a], v.p), v.weight);
        V n = mix(V(bones[v.b] * Q(v.n, 0)), V(bones[v.a] * Q(v.n, 0)), v.weight);
        V fabric = colors[v.part];
        if (!hero && v.part == 1) {
            if (id % 3 == 1 && ((v.p.y > 1.236f && v.p.y < 1.289f) || (v.p.y > 1.31f && v.p.y < 1.338f)))
                fabric = mix(cloth, white, .83f);
            if (id % 4 == 2 && abs(v.p.x) > .19f)
                fabric = mix(cloth, ink, .72f);
        }
        b.v.push_back({pt, n, fabric, float(v.part == 1 || v.part == 2 || v.part == 4 ? JEANS : SKIN), P(0)});
    }
    if (close && !hero) {
        b.m = bones[2];
        Rand rng{unsigned(id * 34 + 651)};
        bool blink = fmodf(frame.t + id * .54f, 3.7f) < .09;
        for (float s : {-1.f, 1.f}) {
            V eye(s * .034f, 1.654, -.133f);
            b.ball(eye, {.013, blink ? .002f : .008f, .012}, white * .88f, SKIN, 10, 6);
            if (!blink)
                b.ball(eye - Z * .011f, {.006, .006, .003}, hair, SKIN, 8, 5);
            b.rod(eye + V(-s * .014f, .014, -.004), eye + V(s * .016f, .016, .002), .0037, hair, TIRE);
        }
        for (int j = 0; j < 37; j++) {
            float theta = rng.f(0, tau), e = rng.f(-.34f, .98f), v = sqrtf(1 - e * e);
            V pt(.083f * cosf(theta) * v, 1.732f + .079f * e - .031f * sinf(theta),
                 .098f * sinf(theta) * v - .01f);
            b.ball(pt, {.026f, rng.f(.023, .044), .026f}, hair * rng.f(.74f, 1.56f), JEANS, 7, 5);
        }
        if (id % 3 == 1 && id % 4 != 0)
            for (int i = 0; i < 17; i++) {
                float u = (i - 8) * .011f;
                b.tube({u, .0f + 1.451f + rng.f(-.061f, .064f), .121f - u * u * 6},
                       {u, 1.739, .054f - u * u * 5}, .008, .032, hair, JEANS, 7);
            }
        if (id && id % 4 == 0) {
            b.ball({0, 1.757, -.02}, {.12, .085, .136}, cloth, JEANS, 18, 9);
            b.ball({0, 1.705, -.145}, {.104, .009, .086}, cloth);
            b.box({0, 1.729, -.152}, {.051, .031, .004}, white);
        }
        if (id % 3 == 1 || id % 5 == 2) {
            b.rod({-.09, 1.66, -.147}, {.09, 1.66, -.147}, .005, ink);
            for (float s : {-1.f, 1.f}) {
                b.ball({s * .044f, 1.651, -.147}, {.039, .027, .012}, ink, GLASS, 12, 7);
                b.rod({s * .081f, 1.659, -.144}, {s * .103f, 1.66, .01}, .004, ink);
            }
        }
        if (id % 6 == 0) {
            for (float side : {-1.f, 1.f}) {
                b.ball({side * .108f, 1.64, 0}, {.033, .062, .049}, ink, METAL);
                b.ball({side * .13f, 1.64, 0}, {.016, .036, .032}, aqua);
            }
            for (int j = 0; j < 14; j++) {
                auto u = [](float t) { return V(cosf(t) * .115f, 1.65f + sinf(t) * .172f, 0); };
                b.rod(u(j * pi / 14), u((j + 1) * pi / 14), .014, coal);
            }
        }
        for (int j : {3, 9}) {
            b.m = bones[j + 2];
            V foot = rest[j + 2];
            b.ball(foot + V(0, -.052, -.047), {.077, .028, .149}, white, JEANS, 15, 8);
            for (int t = 0; t < 5; t++)
                b.rod(foot + V(-.039, .043f - t * .008f, -t * .017f),
                      foot + V(.039, .043f - t * .008f, -t * .017f - .014f), .004, pavement, STONE, 5);
        }
    }
    if (hero) {
        b.m = bones[1];
        // Double piping, woven identity patch and contrast tabs on the FBX pack.
        b.box({0, 1.265, .353}, {.092, .035, .006}, rgb(0xe67542), JEANS);
        b.label("VERO", {0, 1.265, .358}, .022, ink, INK);
        for (float side : {-1.f, 1.f}) {
            b.rod({side * .115f, 1.148, .341}, {side * .115f, 1.282, .341}, .004, coal, JEANS);
            b.rod({side * .121f, 1.27, .341}, {side * .11f, 1.306, .341}, .003, silver, METAL);
        }
        if (phone > .1 || weaponPose > .1) {
            b.m = tr(transform(bones[8], rest[8])) * ry(-yaw);
            if (phone > .1) {
                b.box({0, .04, -.043}, {.091, .164, .016}, ink);
                b.box({0, .041, -.034}, {.077, .145, .002}, aqua, LIT);
            } else {
                b.m = b.m * rx(.3f + .54f * inspect);
                gadget(b, equipped, frame.t);
            }
        }
    }
    b.m = orig;
}
