#pragma once
const V shirts[] = {rgb(0x292932), rgb(0xc04837), rgb(0x107182), rgb(0xede7de),
                    rgb(0x9d314b), rgb(0x263453), rgb(0xffab34), rgb(0x78a496)};
float crouch = 0, swim = 0, seated = 0, phone = 0, weaponPose = 0, inspect = 0;
int equipped = 0;
V transform(const M &m, V v) {
    return V(m * Q(v, 1));
}
// Analytic two-link IK in the plane defined by the pole and the end effector.
void solve(const V *rest, M *palette, int i, V start, V target, V pole, M tip) {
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
    // Cast members have separate rest skeletons, fitted clothes and textured faces.
    int role = hero ? 0 : (id - 1) % 6 + 1;
    bool detailed = hero || d < (web || quality < 2 ? 10.f : 16.f);
    const V *rest = pivots[role];
    const Shape &shape = cast[role][detailed ? 0 : nearView || d < (web ? 22.f : 33.f) ? 1 : 2];
    const V garment[] = {rgb(0x183549), rgb(0xc85136), rgb(0x14858a), rgb(0xfffffa)};
    V upper = hero ? garment[shirt] : V(.98f);
    if (!hero && id > 6)
        upper = mix(V(1), shirts[(id + 3) % 8], .5f);
    bool woman = role == 2 || role == 4 || role == 6;
    float size = hero ? 1.022f : (woman ? .911f : .964f) + .011f * (id % 6);
    float bulk = hero ? 1.01f : .927f + .026f * (id % 6);
    float swing = sinf(phase) * stride;
    float run = sat((stride - .65f) * 3.f);
    float sit = hero ? seated : 0, low = hero ? crouch : 0, water = hero ? swim : 0;
    float bob = -.006f - .102f * stride + (.082f + .041f * run) * cosf(2 * phase) * stride - .307f * low -
                .45f * sit + .004f * sinf(frame.t * 2 + id);
    float bend = .036f * stride + .18f * run + .24f * low + .15f * interact;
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
    V shift(.029f * cosf(phase) * stride + .014f * sinf(frame.t * 1.18f + id) * (1 - stride), bob, 0);
    joints[0] = tr(shift) * tr(rest[0]) * ry(swing * .22f) * rz(-.059f * stride * cosf(phase)) * tr(-rest[0]);
    joints[1] = tr(shift) * tr(rest[0]) * rx(-bend) * rz(.027f * swing) * ry(-swing * .20f) * tr(-rest[0]);
    joints[2] = joints[1] * tr(rest[2]) * ry(.18f * sinf(frame.t * .93f + id) + swing * .12f) *
                rx(bend * .71f - .036f * sinf(frame.t * 3)) * tr(-rest[2]);
    for (int leg : {3, 9}) {
        float s = leg == 3 ? 1.f : -1.f;
        float lift = max(0.f, s * cosf(phase)) * stride *
                     (p.x >= 16 && p.x < 19.2 && abs(p.y + 109) < 7.5 ? 1.65f : 1.f);
        V hip = transform(joints[0], rest[leg]);
        float plant = 1.f - sat(stride * 2);
        // Linear stance travel follows world speed. Feet recover while airborne.
        float side = wrap(phase + (leg == 3 ? pi : 0.f));
        float contact = 1.32f - .49f * run;
        float amplitude = stride * (.66f - .096f * run);
        float forward = side / contact;
        if (abs(side) > contact) {
            float t = (abs(side) - contact) / (pi - contact);
            forward = copysignf(1.f - t * t * (1.62f - .62f * t), side);
        }
        V foot((.103f + .038f * plant) * s, rest[leg + 2].y + .151f * lift + .16f * lift * run,
               forward * amplitude - .018f - sit * .436f + s * plant * .063f);
        if (riding)
            foot = {s * .226f, .452, -.166};
        if (height > .05f)
            foot += V(0, .22f + .095f * s, -.13f * s);
        solve(rest, joints, leg, hip, foot, {.065f * s, 0, -1}, ry(s * .056f) * rx(-lift * .57f));
        int arm = leg + 3;
        V shoulder = transform(joints[1], rest[arm]);
        float reach = interact * .35f;
        float armSpan = length(rest[arm + 1] - rest[arm]) + length(rest[arm + 2] - rest[arm + 1]);
        float sweep = .403f * s * swing - .064f - .202f * run - reach + .022f * sinf(frame.t * 1.8f + id + s);
        float hang = sqrtf(max(.012f, armSpan * armSpan - sweep * sweep - .019f));
        V hand =
            shoulder + V(s * (.062f + .016f * sinf(frame.t + .35f * id)), -hang + .187f * run + reach, sweep);
        if (!hero)
            hand += V(.009f * s, -.006f, .026f * s * cosf(id * 2.f));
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
        solve(rest, joints, arm, shoulder, hand, V(.26f * s, 0, 1),
              rx(-.96f + .24f * run - reach) * rz(-s * .53f));
        // Follow the elbow instead of leaving fingers in the bind pose.
        V wrist = transform(joints[arm + 2], rest[arm + 2]);
        M wristTurn =
            alignLink(rest[arm + 1], rest[arm + 2], transform(joints[arm + 1], rest[arm + 1]), wrist);
        joints[arm + 2] = tr(wrist) * M(glm::mat3(wristTurn)) * ry(-.24f * s) * tr(-rest[arm + 2]);
    }

    shape.indices(b);
    M bones[15];
    for (int i = 0; i < 15; i++)
        bones[i] = root * joints[i];
    for (auto &v : shape.verts) {
        V pt = mix(transform(bones[v.b], v.p), transform(bones[v.a], v.p), v.weight);
        V n = mix(V(bones[v.b] * Q(v.n, 0)), V(bones[v.a] * Q(v.n, 0)), v.weight);

        float fade = glm::smoothstep(.91f, 1.04f, v.p.y);
        bool shirtPanel = v.part == 16 || v.part == 14 || v.part == 10 || v.part == 11 || v.part == 15;
        V tone = shirtPanel ? mix(V(1), upper, fade) : V(1);
        if (hero && v.part == 20)
            tone = V(1.52f);
        // A two-stripe woven sleeve cuff.
        if (hero && v.part == 16 && abs(v.p.x) > .234f && v.p.y > 1.25 && v.p.y < 1.306f)
            tone = mix(tone, rgb(0xe49a50), .89f);
        b.v.push_back({pt, n, tone, float(30 + v.part), v.uv});
    }
    if (hero) {
        b.m = bones[1];
        const V leather = rgb(0x7e3820), trim = rgb(0xd1843d), body = rgb(0x352e2b);
        // Waxed canvas day pack with two leather closures and a roll top.
        for (float side : {-1.f, 1.f}) {
            V strap[] = {{side * .121f, 1.31, .221},   {side * .141f, 1.483, .087},
                         {side * .156f, 1.516, -.017}, {side * .161f, 1.496, -.081},
                         {side * .161f, 1.398, -.15},  {side * .15f, 1.268, -.145},
                         {side * .169f, 1.138, -.031}, {side * .125f, 1.138, .202}};
            for (int i = 0; i < 7; i++)
                b.rod(strap[i], strap[i + 1], .025, body, JEANS, 12);
        }
        b.ball({0, 1.29, .185}, {.192, .255, .122}, body, JEANS, 28, 16);
        b.ball({0, 1.176, .253}, {.169, .134, .073}, leather, JEANS, 26, 12);
        b.ball({0, 1.38, .246}, {.185, .113, .069}, rgb(0x9a542b), JEANS, 26, 14);
        b.rod({-.165, 1.465, .201}, {.165, 1.465, .201}, .052, leather, JEANS, 20);
        for (float side : {-1.f, 1.f}) {
            float x = side * .097f;
            V ends[] = {{x, 1.497, .225}, {x, 1.42, .294},  {x, 1.32, .298},
                        {x, 1.237, .30},  {x, 1.154, .311}, {x, 1.078, .277}};
            for (int j = 0; j < 5; j++)
                b.rod(ends[j], ends[j + 1], .012, trim, JEANS, 12);
            b.box({x, 1.285, .307}, {.038, .041, .012}, gold, METAL);
            b.box({x, 1.285, .314}, {.023, .022, .003}, ink);
        }
        b.box({0, 1.373, .317}, {.09, .043, .009}, rgb(0xdeac6a));
        b.label("VERO", {0, 1.373, .325}, .022, ink, INK);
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
