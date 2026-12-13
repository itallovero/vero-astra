#pragma once
// Surface height shared with the offshore portion of mainVS.
float swell(float x, float z, float t) {
    return -.081f + .26f * sinf(x * .62f + z * .16f + t * 1.38f) +
           .105f * sinf(-x * .22f + z * .76f + t * 1.13f) + .046f * sinf(x * 1.37f - z * .32f + t * 1.85f);
}
void vessel(Mesh &b, P pos2, int type, float course, bool moving) {
    M prev = b.m;
    const float t = frame.t;
    float factor = type == 0 ? 1.35f : type == 1 ? .83f : type == 2 ? .68f : .34f;
    float h = swell(pos2.x, pos2.y, t);
    float pitch = atanf((swell(pos2.x, pos2.y - 2, t) - swell(pos2.x, pos2.y + 2, t)) * .25f);
    V paint = type == 0 ? white : type == 1 ? red : type == 2 ? rgb(0x4397c8) : gold;
    b.m = tr(pos(pos2, h)) * ry(course) * rx(pitch * cosf(course) + .035f) *
          rz(.052f * sinf(t * 1.4f + pos2.y)) * sc(V(factor));
    if ((web || quality < 3) && length(xz(frame.eye) - pos2) > 54 + quality * 12) {
        // Distant silhouettes retain the same waterline and rocking motion.
        b.tube({0, .28, -4.6}, {0, .28, -1.7}, .09, 1., paint, PAINT, 7);
        b.box({0, .34, 1.34}, {2.42, 1.1, 6.23}, paint, PAINT);
        b.box({0, .765, .1}, {2.48, .26, 8.34}, ink);
        if (type != 3) {
            b.box({0, 1.33, .34}, {2.18, .88, 4.27}, white, PAINT);
            b.box({0, 1.77, .34}, {2.22, .43, 4.28}, blueGlass, GLASS);
            b.box({0, 2.04, .41}, {2.39, .136, 4.32}, white, PAINT);
            if (type == 0) {
                b.box({0, 2.47, 1.1}, {1.71, .72, 2.57}, blueGlass, GLASS);
                b.box({0, 2.88, 1.1}, {1.95, .15, 3.16}, white, PAINT);
            }
            b.rod({0, 1, 1.38}, {0, 3.72, 1.38}, .06, white, METAL, 5);
        }
        b.m = prev;
        return;
    }
    // Keel, chines, rub rail, topsides and deck. A narrower bow rises through the water.
    auto rim = [](float u, float side) {
        float f = max(0.f, -u);
        float width = (1.45f - .17f * u * u) * sqrtf(1.001f - f * f);
        return V(side * width, .85f + f * f * .38f, 4.6f * u);
    };
    for (float s : {-1.f, 1.f}) {
        for (int i = 0; i < 24; i++) {
            float u = i / 12.f - 1;
            V p = rim(u, s), q = rim(u + 1 / 12.f, s);
            V bot(p.x * .88f, -.21, p.z * .92f), next(q.x * .88f, -.21, q.z * .92f);
            V a = bot * .27f + p * .73f, d = next * .27f + q * .73f;
            b.quad(bot, next, d, a, paint, PAINT);
            b.quad(a, d, q, p, ink, PAINT);
            b.quad(p, q, q * V(0, 1, 1), p * V(0, 1, 1), white);
            b.quad(bot, next, next * V(0, 1, 1) - Y * .47f, bot * V(0, 1, 1) - Y * .47f, coal);
            b.rod(p, q, .042, silver, METAL, 6);
            if (type == 0 || type == 2) {
                b.rod(p + Y * .52f, q + Y * .52f, .029, white, METAL, 5);
                if (i % 3 == 0)
                    b.rod(p, p + Y * .52f, .031, silver, METAL, 5);
            }
        }
        if (type == 2) {
            b.rod({1.04f * s, 1, 2}, {1.68f * s, 4, 4.3}, .031, coal);
            b.rod({1.68f * s, 4, 4.3}, {1.68f * s, -.08, 4.9}, .009, silver);
        }
        b.ball({1.36f * s, .81, 1.42}, {.078, .084, .095}, s > 0 ? aqua : red, LIT, 7, 5);
    }
    b.box({0, .37, 4.42}, {2.4, .99, .28}, paint, PAINT);
    b.m = b.m * tr({0, .27, 4.69}) * ry(.16f * sinf(t));
    b.ball({0, 0, 0}, {.376, .66, .49}, ink, METAL, 13, 7);
    b.rod({0, -.3, 0}, {0, -.75, 0}, .087, silver, METAL);
    b.m = b.m * tr({0, -.6, .09}) * rz(t * 15);
    b.ball({0, 0, 0}, {.33, .047, .043}, silver, METAL, 9, 5);
    b.m = b.m * rz(-t * 15) * tr({0, .6, -.09}) * ry(-.16f * sinf(t)) * tr({0, -.27, -4.69});
    if (type == 3) {
        b.ball({0, 1.16, .77}, {.81, .49, 2.41}, ink, JEANS);
        b.ball({0, 1.43, -1.61}, {.96, .61, 1.22}, paint, PAINT);
        b.rod({-.98, 1.97, -1.09}, {.98, 1.97, -1.09}, .138, ink, TIRE);
    } else {
        int decks = type == 0 ? 2 : 1;
        for (int j = 0; j < decks; j++) {
            float y = .91f + j * 1.18f, w = 1.25f - j * .34f, offset = j * .72f;
            b.box({0, y + .26f, offset}, {w * 2, .64, 4.88f - j * 1.55f}, white, PAINT);
            for (float s : {-1.f, 1.f}) {
                b.quad({s * w, y + .51f, -2.3f + j * 1.5f}, {s * w, y + .51f, 2.38},
                       {s * w * .79f, y + 1.26f, 1.93}, {s * w * .79f, y + 1.26f, -1.14f + j * 1.3f},
                       blueGlass, GLASS);
                for (int i = 0; i < 3; i++)
                    b.rod({s * w, y + .56f, .34f + i * .82f}, {s * w * .79f, y + 1.27f, .34f + i * .82f},
                          .047, white);
            }
            b.quad({-w, y + .51f, -2.3f + j * 1.5f}, {w, y + .51f, -2.3f + j * 1.5f},
                   {w * .79f, y + 1.26f, -1.14f + j * 1.3f}, {-w * .79f, y + 1.26f, -1.14f + j * 1.3f},
                   blueGlass, GLASS);
            b.ball({0, y + 1.25f, .59f + j * .51f}, {w * 1.19f, .14, 2.34f - j * .73f}, white, PAINT, 19, 6);
        }
        b.rod({0, 1.1, 1.28}, {0, 3.36f + (decks - 1), 1.28}, .047, silver, METAL);
        b.ball({0, 3.36f + (decks - 1), 1.28}, {.24, .21, .24}, white);
        b.rod({0, .88, 3.71}, {0, 2.16, 3.71}, .039, silver);
        b.quad({0, 2.15, 3.71}, {0, 1.73, 3.71}, {.08, 1.66, 4.44}, {.08, 2.07, 4.44}, red);
    }
    b.m = prev;
    if (moving) {
        Rand r{unsigned(type * 13 + 992)};
        for (int i = 0; i < 88; i++) {
            float z = fmodf(t * 7.f + r.f(0, 16), 16);
            float x = pos2.x + (i % 2 ? 1 : -1) * (factor + z * .32f + r.f(-.42, .62));
            float q = pos2.y + 3.42f * factor + z;
            b.ball({x, swell(x, q, t) + .062f + r.f(0, .13) * max(0.f, 1 - z * .24f), q},
                   {.175f, .026f, .38f}, mix(white, aqua * .34f, z * .049f), STONE, 5, 3);
        }
    }
}
void aircraft(Mesh &b, V loc, float yaw, int type) {
    M prev = b.m;
    float t = frame.t;
    bool rotor = type >= 3;
    V paint = type == 4 ? blueGlass : white, accent = type == 2 ? gold : type == 4 ? aqua : red;
    b.m = tr(loc) * ry(yaw) * rz(.053f * sinf(t * .33f)) * sc(V(type == 0 ? 1.85f : type == 1 ? .65f : 1.f));
    if (rotor) {
        b.ball({0, 0, 0}, {1.13, 1.32, 2.42}, paint, PAINT, 22, 13);
        b.ball({0, .22, -.79}, {1.116, 1.03, 1.76}, ink, GLASS, 21, 12);
        b.tube({0, .17, 1.2}, {0, .81, 7.81}, .71, .147, paint, PAINT, 13);
        b.rod({0, .8, 7.1}, {0, 2.21, 7.88}, .149, accent);
        b.rod({0, 1.2, 0}, {0, 1.9, 0}, .103, coal, METAL);
        for (float s : {-1.f, 1.f}) {
            b.rod({s * .9f, -1.6, -1.86}, {s * .9f, -1.6, 1.69}, .086, ink, METAL);
            for (float z : {-1.f, 1.f})
                b.rod({s * .9f, -1.6, z}, {s * .57f, -.7, z}, .078, ink, METAL);
            b.ball({s * .91f, -.59, 0}, {.13, .14, .33}, accent, LIT);
        }
        M model = b.m;
        b.m = model * tr({0, 1.94, 0}) * ry(t * 27);
        for (int i = 0; i < 2; i++) {
            b.box({0, 0, 0}, {12.94, .047, .24}, ink, METAL);
            b.m = b.m * ry(pi * .5f);
        }
        b.m = model * tr({.25, 1.23, 7.58}) * rx(t * 43);
        b.box(V(0), {.06, 1.94, .15}, ink);
    } else {
        b.ball({0, 0, 0}, {1.2, 1.22, 9.21}, paint, PAINT, 26, 16);
        b.ball({0, .38, -7.12}, {.693, .44, 1.39}, blueGlass, GLASS, 15, 7);
        for (float s : {-1.f, 1.f}) {
            for (int i = 0; i < 16; i++) {
                float z = -5.4f + i * .71f;
                b.ball({s * 1.18f * sqrtf(1 - z * z / 86), .22, z}, {.052, .166, .136}, blueGlass, GLASS, 7,
                       5);
            }
            b.quad({s, -.29, -2}, {s * 9.2f, .43, 1.9}, {s * 9.2f, .49, 3.09}, {s, -.24, 2.48}, white, PAINT);
            b.quad({s, .06, 5.75}, {s * 3.67f, .77, 7.34}, {s * 3.72f, .78, 8.29}, {s, .24, 7.43}, paint,
                   PAINT);
            b.rod({s * 4.12f, -.82, -.75}, {s * 4.12f, -.82, 1.81}, .59, white, PAINT, 15);
            b.rod({s * 4.12f, -.82, -.8}, {s * 4.12f, -.82, -.75}, .481, ink, METAL, 15);
            b.ball({s * 9.19f, .45, 2.54}, {.131, .115, .61}, s > 0 ? aqua : red, LIT);
            if (type == 1) {
                M hold = b.m;
                b.m = hold * tr({s * 4.12f, -.82, -.83}) * rz(t * 21);
                b.ball(V(0), {1.91, .084, .074}, ink);
                b.m = hold;
            }
        }
        b.quad({0, .4, 5.26}, {0, 3.51, 7.69}, {0, 3.74, 8.26}, {0, .12, 8.69}, accent, PAINT);
    }
    b.m = prev;
}
void coastalTraffic(Mesh &b) {
    if (visible({-295, 297}, 42)) {
        aircraft(b, {-294, 1.09, 288}, -.52, 1);
        aircraft(b, {-294, 1.69, 312}, -.76, 2);
    }
    if (visible({-268, 420}, 135))
        aircraft(b, {-268, 2.34, 448}, 0, 0);
    for (int j = 0; j < 9; j++) {
        P p(44.f + (j % 3) * 11.f, -94.f + (j / 3) * 14.f);
        if (visible(p, 10.f))
            vessel(b, p, j % 4, .17f * j, false);
    }
    for (int j = 0; j < 5; j++) {
        P p(93.f + j * 12, 83.f + 174.f * j - fmodf(frame.t * (5.1f + j * 1.43f) + 315 * j, 880.f));
        if (visible(p, 16))
            vessel(b, p, j % 4, 0, true);
    }
    for (int i = 0; i < 5; i++) {
        float u = frame.t * (i >= 3 ? .067f : .083f) + i * 2.05f;
        V p(72 + 138 * cosf(u), i >= 3 ? 37.f : 86 + i * 17.f, 49 - 245 * sinf(u));
        if (visible(xz(p), 36))
            aircraft(b, p, atan2f(138 * sinf(u), 245 * cosf(u)), i);
    }
}
