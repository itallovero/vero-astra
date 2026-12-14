#pragma once
const float kiosks[] = {39, -39, 127};
// Curved balconies and a projecting neon blade on the beachfront hotels.
void hotel(Mesh &b, int lot) {
    const int floors[] = {3, 4, 2, 5, 2, 3};
    const unsigned tones[] = {0xff9876, 0x69d6ce, 0xf4ba65, 0xff90a6, 0x86b9dc, 0xe98667};
    const string names[] = {"SOL", "ASTRA", "LUZ", "HOTEL", "BAIA", "CLUB"};
    const float z = shops[lot].z;
    const V ice = rgb(0xffefd3), tint = rgb(tones[lot]), neon = shops[lot].neon;
    const float top = 6.3f + floors[lot] * 3.22f;
    const float blade = z + (lot % 2 ? 9.1f : -8.65f);
    const auto &name = names[lot];
    auto slab = [&](float y, float h, V c, float r, int mat = STONE) {
        b.box({-13.8, y, z}, {r * 2, h, 18.4}, c, mat);
        for (float s : {-1.f, 1.f}) {
            V p(-13.8, y, z + s * 9.2f);
            b.rod(p - Y * h * .5f, p + Y * h * .5f, r, c, mat, 24);
        }
    };
    b.box({-22, (top + 6) * .5f, z}, {16.6, top - 6, 21.7}, tint);
    b.box({-22, top + .2f, z}, {17, .43, 22.2}, ice);
    b.box({-22, top + 1.2f, z - 2}, {9, 2.2, 11}, tint);
    b.box({-22, top + 2.34f, z - 2}, {9.4, .29, 11.42}, ice);
    for (int i = 0; i < floors[lot]; ++i) {
        float y = 6.3f + i * 3.22f;
        slab(y, .31, ice, 2.78);
        slab(y - .13f, .083, neon, 2.8, LIT);
        slab(y + .46f, .76, tint, 2.32);
        slab(y + .9f, .13, ice, 2.43);
        b.box({-11.47, y + .5f, z}, {.2, .39, 18.26}, mix(tint, ink, .2f));
        for (int k = -3; k <= 3; k++) {
            float p = z + 2.78f * k;
            bool lamp = (i * 5 + k + lot * 2) % 6 == 0;
            b.box({-13.58, y + 1.56f, p}, {.26, 2.85, 2.47}, ink);
            b.box({-13.42, y + 1.57f, p}, {.13, 2.64, 2.31}, lamp ? rgb(0xffb461) : blueGlass,
                  lamp ? LIT : GLASS);
            b.box({-13.32, y + 1.57f, p}, {.09, 2.76, .065}, ice);
            b.box({-13.3, y + 2.36f, p}, {.09, .066, 2.39}, ice);
            if ((k + lot) % 2 == 0)
                b.box({-12.48, y + 1.61f, p - 1.31f}, {2.4, 3.21, .26}, tint);
        }
        for (float s : {-1.f, 1.f}) {
            for (int k = 0; k < 5; k++) {
                V p(-16 - k * 2.85f, y + 1.64f, z + s * 10.89f);
                b.box(p, {1.83, 1.98, .13}, blueGlass, GLASS);
                b.box(p + Y * 1.04f, {2.23, .17, .86}, ice);
                b.box(p + Z * s * .085f, {.07, 2, .12}, ice);
            }
            b.box({-12.14, y + 1.5f, z + s * 9.87f}, {1.33, 3.19, .6}, ice);
        }
    }
    slab(top, .48, ice, 2.74);
    slab(top - .15f, .09, neon, 2.76, LIT);
    for (int k = -1; k <= 1; k++) {
        float y = top + 3.92f - abs(k) * .89f;
        b.box({-11.31f, (y + 6) * .5f, blade + k * .64f}, {1.96, y - 6, .53}, ice);
        b.box({-10.29f, (y + 6) * .5f, blade + k * .64f}, {.1, y - 6, .118}, neon, LIT);
    }
    float h = name.size() * 1.66f + .82f;
    V pole(-9.12f, 6.32f + h * .5f, blade);
    b.box(pole, {2.44, h, .72}, ink);
    for (float s : {-1.f, 1.f}) {
        V face = pole + Z * s * .38f;
        for (float t : {-1.f, 1.f}) {
            b.box(face + X * t * 1.11f, {.079, h - .29, .082}, neon, LIT);
            b.box(face + Y * t * (h * .5f - .16f), {2.24, .082, .084}, neon, LIT);
        }
        for (size_t j = 0; j < name.size(); j++)
            b.label(name.substr(j, 1), face + Z * s * .086f + Y * (h * .5f - 1.18f - j * 1.66f), 1.84, neon,
                    SIGN, X * s);
    }
    V crown = pole + Y * (h * .5f + 1.27f);
    b.rod(crown - Z * .32f, crown + Z * .32f, 1.24, ink, STONE, 24);
    b.rod(crown - Z * .34f, crown + Z * .34f, .92, lot % 2 ? pink : neon, LIT, 24);
    for (int k = 0; k < 4; k++)
        b.box(crown - Y * (k * .2f), {1.99, .04f + .031f * k, .72}, ink);
    for (float side : {-1.f, 1.f}) {
        float u = z + side * 10.91f;
        b.box({-11.44, 2.14, u}, {1.32, 4.28, .66}, tint);
        b.box({-10.75, 2.11, u}, {.09, 3.86, .096}, neon, LIT);
        if (lot == 4)
            continue;
        for (int k = 0; k < 14; k++) {
            V p(-11.64, 3.98, z + side * 7.04f + (k - 7) * .51f), q = p + V(2.05, -.77, 0);
            V fabric = k % 2 ? ice : tint * .87f;
            b.quad(p, p + Z * .513f, q + Z * .513f, q, fabric);
            b.box(q + V(0, -.117, .255), {.066, .25, .516}, fabric);
        }
    }
}

void parasol(Mesh &b, V base, V tint) {
    b.rod(base, base + Y * 2.69f, .038, rgb(0xb78346));
    for (int k = 0; k < 14; k++) {
        float a = tau * k / 14.f, da = tau / 14.f;
        V u(cosf(a), 0, sinf(a)), v(cosf(a + da), 0, sinf(a + da));
        V p = base + Y * 2.62f, q = base + Y * 2.45f, r = base + Y * 2.08f;
        V col = k % 2 ? tint : rgb(0xfff3d6);
        b.quad(p + u * .028f, p + v * .028f, q + v * .89f, q + u * .89f, col);
        b.quad(q + u * .89f, q + v * .89f, r + v * 1.7f, r + u * 1.7f, col);
        b.quad(r + u * 1.7f, r + v * 1.7f, r + v * 1.7f - Y * .185f, r + u * 1.7f - Y * .185f, col);
    }
    for (float s : {-1.f, 1.f}) {
        V mat = base + Z * s * .92f;
        b.box(mat + Y * .19f, {1.48, .1, .69}, white);
        b.box(mat + Y * .26f, {1.39, .06, .65}, tint);
        b.quad(mat + V(-.71, .285, -.33), mat + V(-.71, .285, .33), mat + V(-1.16, .81, .33),
               mat + V(-1.16, .81, -.33), tint);
        for (float j : {-1.f, 1.f})
            b.box(mat + X * j * .62f + Y * .087f, {.11, .21, .64}, white);
    }
}
void barraca(Mesh &b, float z, int i) {
    V color = i == 0 ? rgb(0x16b6ac) : i == 1 ? rgb(0xff6257) : rgb(0xfda33b);
    V wood = rgb(0x87412b), cream = rgb(0xffefd6), p(20.23, .045, z);
    b.box(p + Y * .56f, {3.1, 1.12, 5.66}, color);
    wall(p.x, z, 3.33, 5.9);
    b.box(p + Y * 1.17f, {3.67, .16, 6.12}, wood,TIMBER);
    b.box(p + Y * 1.26f, {3.69, .05, 6.15}, cream);
    b.box(p + X * 1.48f + Y * 1.88f, {.27, 2.84, 5.62}, wood,TIMBER);
    for (int k = -11; k <= 11; k++) {
        b.box(p + V(-1.55, .57, k * .235f), {.08, 1.11, .18}, color * 1.22f);
        b.box(p + V(1.3, 2.22, k * .235f), {.11, 1.91, .19}, rgb(0xd7964e));
    }
    for (float s : {-1.f, 1.f}) {
        b.rod(p + V(-1.46, 0, s * 2.76f), p + V(-1.46, 3.29, s * 2.76f), .126, wood,TIMBER);
        b.box(p + V(1.06, 2.2, s * 1.46f), {.1, 1.49, 2.3}, ink);
        b.box(p + V(1.11, 1.44, s * 1.46f), {.42, .1, 2.39}, cream);
        for (int j = 0; j < 8; j++)
            b.tube(p + V(.96, 1.5, s * (.61f + j * .235f)), p + V(.96, 1.91, s * (.61f + j * .235f)), .081,
                   .049, j % 2 ? gold : red, GLASS);
        for (int j = 0; j < 17; j++) {
            V a = p + V(0, 3.99, (j - 8.5f) * .41f), c = a + V(s * 2.61f, -.96, 0);
            b.quad(a, a + Z * .413f, c + Z * .413f, c, j % 2 ? cream : color);
            b.box(c + V(0, -.11, .205), {.044, .26, .41}, j % 2 ? cream : color);
        }
        b.box(p + V(0, 2.83, s * 3.18f), {4.7, .83, .15}, color);
        b.label(i == 0   ? "COCO GELADO"
                : i == 1 ? "AÇAÍ DA LUA"
                         : "PRAIA  03",
                p + V(0, 2.83, s * 3.27f), .53, cream, SIGN, X * s);
    }
    b.box(p + V(-2.46, 3.58, 0), {.19, 1.14, 6.33}, ink);
    b.label(i == 0   ? "ÁGUA DE COCO"
            : i == 1 ? "AÇAÍ DA LUA"
                     : "SUCO NATURAL",
            p + V(-2.57, 3.57, 0), .68, color, SIGN, Z);
    b.box(p + V(-2.39, 2.79, 0), {.074, .073, 6.65}, gold, LIT);
    for (int j = 0; j < 17; j++) {
        b.ball(p + V(-1.36 + (j % 2) * .27, 1.45, .94 + j % 5 * .3f), {.167, .184, .164},
               j % 3 ? rgb(0x91b336) : gold, STONE, 8, 5);
        b.ball(p + V(-2.59, 2.68f - .26f * sinf(pi * j / 16.f), (j - 8) * .389f), V(.068), gold, LIT, 6, 4);
    }
    for (int k = 0; k < 3; k++) {
        V seat = p + V(-2.18, .07, -2.f + k * .87f);
        b.rod(seat, seat + Y * .7f, .055, ink, METAL);
        b.rod(seat + Y * .7f, seat + Y * .79f, .29, color);
    }
    V mast = p + V(0, 0, 2.62f);
    b.rod(mast, mast + Y * 6.64f, .054, cream);
    for (int k = 0; k < 5; k++) {
        V q = mast + Y * (6.48f - k * .262f);
        b.quad(q, q + X * 2.61f + Z * .38f, q + X * 2.61f + Z * .38f - Y * .27f, q - Y * .27f,
               k % 2 ? cream : color);
    }
}
