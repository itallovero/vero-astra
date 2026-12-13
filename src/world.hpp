#pragma once
struct Wall {
    P p, r;
};
vector<Wall> walls;
void wall(float x, float z, float w, float d) {
    walls.push_back({{x, z}, {w * .5f, d * .5f}});
}
float surface(P p) {
    float x = abs(remainderf(p.x, 80)), z = abs(remainderf(p.y, 80));
    return ((p.x > 7.8f && p.x < 18) || (p.x < 0 && min(x, z) > 7.8f)) ? .12f : 0.f;
}
struct Store {
    string name, tag;
    float z;
    V neon;
};
const Store shops[] = {{"OFICINA VERO", "REPAROS  /  PINTURA", 52, gold},
                       {"ASTRA MOTORS", "ALTA PERFORMANCE", 26, aqua},
                       {"PULSO", "EQUIPAMENTOS", -26, rgb(0x7e97ff)},
                       {"MARÉ", "ROUPAS  /  ACESSÓRIOS", -52, pink},
                       {"VERO +", "POSTO  /  CONVENIÊNCIA", 108, rgb(0xffd33b)},
                       {"GARAGEM 06", "COLEÇÃO PARTICULAR", 134, white}};
const V pavement = rgb(0xa6a1a1), asphalt = rgb(0x414353), blueGlass = rgb(0x344968);
string district(P p) {
    if (p.x > 17)
        return "Praia da Lua";
    if (p.x > -35)
        return p.y < -210 ? "Via Atlântica" : "Orla do Sol";
    if (p.y > 180)
        return "Porto Sul";
    if (p.x < -215)
        return "Jardins";
    return "Centro";
}
void storeMesh(Mesh &b, int i) {
    auto s = shops[i];
    float z = s.z;
    V color = s.neon;
    auto block = [&](float x, float y, float k, float w, float h, float d, V c, int t = STONE) {
        b.box({x, y, z + k}, {w, h, d}, c, t);
        if (y - h * .5f < 1.6f && y > .14f)
            wall(x, z + k, w, d);
    };
    block(-21, .12, 0, 18, .06, 22, silver, FLOOR);
    block(-30, 3, 0, .4, 6, 22, coal);
    block(-21, 5.6, 0, 18, .5, 22, ink);
    for (int j : {-1, 1}) {
        block(-21, 3, j * 10.9f, 18, 6, .35, pavement);
        block(-12, 2, j * 7.2f, .32, 4, 7.4, blueGlass, GLASS);
        for (int k : {4, 7, 10})
            block(-11.74, 2, j * k, .24, 4, .23, ink);
        block(-11.66, 2, j * 3.67, .1, 4, .09, color, LIT);
        block(-20, 5.32, j * 5, 14, .09, .19, white, LIT);
        block(-21, 5.32, j * 8, .15, .09, 13, white, LIT);
        block(-12, .23, j * 7, .6, .38, 7, ink);
    }
    block(-11.75, 5.05, 0, 1.2, 2.2, 22.3, ink);
    block(-11.1, 4, 0, .1, .08, 22, color, LIT);
    b.label(s.name, {-11.08, 5.13, z}, 1.64, color, SIGN, -Z);
    b.label(s.name, {-29.72, 3.47, z}, 1.42, color, SIGN, -Z);
    b.label(s.tag, {-29.71, 2.15, z}, .51, white, SIGN, -Z);
    block(-25, .7, 0, 1.2, 1.13, 6, ink);
    block(-24.34, .89, 0, .08, .06, 6, color, LIT);
    block(-25, 1.45, -1, .26, .4, .64, coal);
    for (int j = 0; j < 3; j++) {
        block(-21, 1.3 + j * .56, 9.6, 13, .08, .98, coal);
        for (int k = 0; k < 17; k++) {
            V c = k % 3 ? color * .8f : ink;
            if (i == 0 || i == 5)
                b.rod({-27 + k * .74f, 1.61f + j * .56f, z + 9.3f},
                      {-27 + k * .74f, 1.61f + j * .56f, z + 9.85f}, .29, ink, TIRE, 12);
            else
                b.box({-27 + k * .74f, 1.57f + j * .56f, z + 9.56f}, {.4, .49, .38}, k % 4 ? c : white,
                      i == 2 ? METAL : STONE);
        }
    }
    wall(-21, z + 9.6, 13, 1);
    if (i == 3) {
        b.rod({-26, 2.2, z - 6}, {-16, 2.2, z - 6}, .043, silver, METAL);
        for (int j = 0; j < 13; j++)
            b.tube({-25 + j * .71f, 1, z - 6}, {-25 + j * .71f, 2.2, z - 6}, .37, .27,
                   j % 3 == 2 ? pink
                   : j % 3    ? coal
                              : white,
                   JEANS);
        wall(-21, z - 6, 11, .7);
    } else if (i == 4) {
        for (int j : {-1, 1}) {
            block(-9.7, 1, z * 0 + j * 6, 1, 2, 1.3, gold);
            block(-9.1, 1.4, j * 6, .22, .53, 1, ink);
            block(-9.6, 4.1, j * 6, 4.4, .36, 8, blueGlass);
        }
    } else if (i == 0) {
        for (int j : {-1, 1})
            block(-20, 1.7, -5 + j * 1.65, .47, 3.15, .36, red);
    }
}
struct Block {
    float x, z;
    Batch base, detail;
    bool ready = false;
};
vector<Block> blocks;
Batch ocean, palmMesh, streetlamp, wheelRide, backdrop;
vector<V> palms, lamps;
const char *signs[] = {"LITORAL",   "AZUL",     "MIRANTE", "VERO CITY", "HOTEL  27", "SOLAR",
                       "ATLÂNTICO", "CLUB  77", "OCEANO",  "MARINA",    "CAFÉ",      "BOA VIDA"};
void chunk(Block &g, bool detail) {
    Mesh b;
    float x = g.x, z = g.z;
    Rand r{unsigned((x + 843) * 2123 + z + 929)};
    bool seaside = x == -40, industrial = z >= 200, residential = x < -200;
    auto c = rgb(0xbab6b0);
    if (!detail) {
        b.box({x, .035, z}, {64.4, .17, 64.4}, pavement, WALK);
        for (int k : {-1, 1}) {
            b.box({x + 32.23f * k, .08, z}, {.16, .14, 64.5}, white);
            b.box({x, .08, z + k * 32.23f}, {64.5, .14, .15}, white);
        }
    }
    for (int a : {-1, 1})
        for (int j : {-1, 1}) {
            float px = x + a * 14, pz = z + j * 14;
            float w = r.f(19, 27), d = r.f(19, 27), h = r.f(19, 84);
            if (residential)
                h = r.f(5, 13);
            else if (industrial)
                h = r.f(6, 19);
            else if (seaside && a > 0)
                h = r.f(7, 28);
            else if (z < 0 && z > -320)
                h *= 1.68f;
            int k = r.i(0, 12);
            V color = mix(blueGlass, c, r.f(.1, .94));
            if (seaside && a > 0 && (abs(z) < 50 || z == 120)) {
                if (!detail)
                    for (int i = 0; i < 6; i++)
                        if (abs(shops[i].z - pz) < 6)
                            storeMesh(b, i);
                continue;
            }
            if (!detail) {
                wall(px, pz, w, d);
                b.box({px, h * .5f, pz}, {w, h, d}, color, industrial ? STONE : FACADE);
                b.box({px, h + .22f, pz}, {w + .6f, .46, d + .6f}, c);
                b.box({px, h + 1, pz}, {w * .63f, 2.1, d * .64f}, coal);
                if (h > 70) {
                    b.rod({px, h, pz}, {px, h + 10, pz}, .13, ink);
                    b.ball({px, h + 10, pz}, V(.37), red, LIT, 6, 4);
                    if (k % 2)
                        b.box({px, h + 4, pz}, {w * .43f, 8, d * .44f}, color, FACADE);
                }
                if (!industrial)
                    b.box({px, 2.6, pz}, {w + .14f, 5, d + .14f}, blueGlass, GLASS);
                b.box({px, 5, pz}, {w + 1, .7, d + 1}, ink);
                V glow = k % 4 == 0 ? pink : k % 4 == 1 ? aqua : k % 4 == 2 ? gold : white;
                b.box({px, 5.15, pz}, {w + 1.08f, .12, d + 1.08f}, glow, LIT);
                if (industrial)
                    for (int l = 0; l < 4; l++)
                        b.box({px + 3 * l - 5, 2, pz + d * .5f}, {2.8, 4, .3}, silver);
            } else {
                V glow = k % 3 == 0 ? pink : k % 3 == 1 ? aqua : gold;
                for (float y = 8; y < h; y += k % 3 == 1 ? 3.3f : 10.f)
                    b.box({px, y, pz}, {w + .52f, .23, d + .52f}, color * .81f);
                for (int t : {-1, 1}) {
                    float side = px + t * (w * .5f + .13f), front = pz + t * (d * .5f + .13f);
                    for (float u = -.48; u < .51; u += .16) {
                        b.box({side, 2.45, pz + d * u}, {.31, 4.8, .22}, silver, METAL);
                        b.box({px + w * u, 2.45, front}, {.22, 4.8, .31}, silver, METAL);
                        if (k % 2 == 1)
                            b.box({side, h * .5f, pz + d * u}, {.2, h, .26}, color);
                    }
                    b.box({side, 3.8, pz}, {.64, 1.7, 16}, ink);
                    b.label(signs[k], {side + t * .34f, 3.83f, pz}, 1.44, glow, SIGN, -Z * float(t));
                    if (h > 17 && k % 3 == 1) {
                        b.box({px, 10, front}, {12, 8, .48}, pink, SUNSET);
                        b.label("ASTRA", {px, 10, front + t * .28f}, 2.3, white, SIGN, X * float(t));
                    }
                    if (h > 19)
                        b.box({side, h - .62f, pz}, {.21, .15, d}, glow, LIT);
                }
            }
        }
    if (!detail) {
        if (industrial) {
            for (int j : {-1, 1}) {
                float v = z + j * 27;
                b.box({x, 2, v}, {3.4, 4, 8}, j > 0 ? red : blueGlass);
                wall(x, v, 3.4, 8);
                for (int k = 0; k < 12; k++)
                    b.box({x + 1.73f, 2, v - 3.7f + .65f * k}, {.15, 3.8, .11}, silver, METAL);
            }
            if (x == -120 || x == -280) {
                b.rod({x, 0, z}, {x, 37, z}, .64, gold);
                b.box({x + 9, 34, z}, {53, 1.2, 1.75}, gold);
                b.box({x - 4, 32, z}, {4, 3, 3}, ink);
                for (int j : {-1, 1})
                    b.rod({x, 42, z}, {x + float(j > 0 ? 34 : -17), 34, z}, .11, coal);
                b.rod({x + 31, 34, z}, {x + 31, 20, z}, .085, coal);
            }
        }
        if (residential)
            for (int a : {-1, 1})
                for (int j : {-1, 1}) {
                    V p(x + a * 14, .55, z + j * 28.5f);
                    b.box(p, {18, 1.08, 1.15}, rgb(0x364933), LEAF);
                    wall(p.x, p.z, 18, 1.15);
                }
        for (int k = 0; k < 4; k++) {
            lamps.push_back({x + 31.4f, .12f, z - 30 + k * 20});
            palms.push_back({x + 30, .12f, z - 23 + 15 * k});
            if (seaside) {
                lamps.push_back({8.6, .12f, z - 23 + 20 * k});
                palms.push_back({12.1, .12f, z - 22 + 19 * k});
            }
        }
        g.base.upload(b);
    } else {
        g.detail.upload(b);
        g.ready = true;
    }
}
void treesAndLights() {
    Mesh b;
    Rand r{443};
    for (int j = 0; j < 11; j++) {
        V p(.003f * j * j, j * .83f, 0), end(.003f * (j + 1) * (j + 1), (j + 1) * .83f, 0);
        b.tube(p, end, .285 - .01 * j, .255 - .01 * j, rgb(0x735141), STONE, 10, false);
        b.tube(p, p + Y * .08f, .29 - .01 * j, .28 - .01 * j, rgb(0x473530), STONE, 10, false);
    }
    for (int j = 0; j < 18; j++) {
        float a = j * 2.4f, h = r.f(1.5, 5.3), w = r.f(2.4, 4.6);
        V u(cosf(a), 0, sinf(a)), side = cross(u, Y);
        V leaf = mix(rgb(0x18332a), rgb(0x819446), r.f(.01, .94));
        V last(.37, 9, 0);
        for (int k = 1; k <= 11; k++) {
            float t = k / 11.f;
            V p = V(.37, 9, 0) + u * w * t + Y * (h * t - 4.08f * t * t);
            b.tube(last, p, .048 * (1.1 - t), .035 * (1.1 - t), leaf, LEAF, 4, false);
            for (float s : {-1.f, 1.f}) {
                V off = (side * s * .61f - Y * .38f + u * .49f) * (sinf(t * 2.76f) * r.f(.75, 1.2));
                b.quad(last, p, p + off, last + off * .81f, leaf * r.f(.81, 1.18), LEAF);
            }
            last = p;
        }
    }
    palmMesh.upload(b);
    b.clear();
    b.tube(V(0), Y * 6.7f, .102, .057, coal, METAL);
    b.rod(Y * 6.65f, {0, 7, -1.4}, .067, coal, METAL);
    b.box({0, 7, -1.55}, {.41, .12, 1}, coal);
    b.box({0, 6.92, -1.55}, {.38, .055, .94}, white, LIT);
    b.rod(V(0), Y * .52f, .18, coal, METAL);
    streetlamp.upload(b);
}
void buildWorld() {
    Mesh b;
    wall(-332, 0, 4, 1330);
    wall(33, 0, 2, 1330);
    wall(-150, -648, 370, 4);
    wall(-150, 648, 370, 4);
    b.plane({-152, 0, 0}, X * 180.f, -Z * 659.f, asphalt, ROAD);
    b.box({13, .03, 0}, {10, .18, 1310}, pavement, WALK);
    b.plane({26, .032, 0}, X * 8.1f, -Z * 659.f, rgb(0xe4bd8d), SAND);
    for (int i = -4; i <= 0; i++)
        for (int j = -8; j <= 8; j++) {
            float x = i * 80, z = j * 80;
            for (int k = 0; k < 2; k++) {
                if (k && i == 0)
                    continue;
                b.m = tr({x, .023, z}) * (k ? ry(pi * .5f) : I);
                for (float l : {-1.f, 1.f}) {
                    b.plane({l * .135f, 0, 40}, X * .052f, -Z * 31.f, gold, MARK);
                    b.plane({l * 7.38f, 0, 40}, X * .065f, -Z * 31.f, white, MARK);
                    for (int v = 12; v < 70; v += 7)
                        b.plane({l * 3.7f, 0, float(v)}, X * .076f, -Z * 1.82f, white, MARK);
                }
                for (int l = -6; l <= 6; l++)
                    for (int a : {9, 71})
                        b.plane({l * 1.12f, 0, float(a)}, X * .28f, -Z * .94f, white * .9f, MARK);
            }
            if (i < 0 && j < 8)
                blocks.push_back({x + 40, z + 40, {}, {}});
        }
    b.m = I;
    for (int z = -632; z < 640; z += 80) {
        b.rod({-8.4, .1, z + 3.f}, {-8.4, 6, z + 3.f}, .1, coal);
        b.rod({-8.4, 6, z + 3.f}, {5, 6, z + 3.f}, .088, coal);
        b.box({4, 5.38, z + 3.f}, {.58, 1.3, .37}, ink);
        b.ball({4, 5.06, z + 3.21f}, V(.17), aqua, 22, 7, 4);
        b.box({-4, 5.34, z + 3.f}, {6, 1.27, .19}, rgb(0x126355));
        b.label(z < 0 ? "VIA NORTE   >" : "<   CENTRO", {-4, 5.34, z + 3.11f}, .61, white);
    }
    for (int z = -616; z < 632; z += 34) {
        for (float j : {-1.f, 1.f})
            b.box({14.5f, .41f, z + j * .86f}, {.58, .49, .13}, coal, METAL);
        for (int j = 0; j < 4; j++) {
            b.box({14.21f + .144f * j, .68f, float(z)}, {.135, .078, 2.3}, rgb(0xb96a39));
            if (j < 3)
                b.box({14.72f, .87f + j * .14f, float(z)}, {.08, .103, 2.3}, rgb(0xb96a39));
        }
        b.rod({15.8, .1, z + 2.f}, {15.8, 1, z + 2.f}, .31, coal, METAL);
        b.tube({15.8, .94, z + 2.f}, {15.8, 1.04, z + 2.f}, .36, .33, silver, METAL);
    }
    for (float z : {-643.f, 643.f}) {
        b.box({-150, .45, z}, {365, .98, .55}, silver);
        for (int x = -329; x < 30; x += 5)
            b.box({float(x), .51, z}, {2.3, .98, .6}, gold);
    }
    b.box({52, .33, -109}, {72, .65, 15}, rgb(0x885d45));
    for (float x = 22; x < 86; x += 6)
        for (float z : {-116.f, -102.f})
            b.rod({x, -4, z}, {x, 1, z}, .23, coal);
    for (int z = -620; z < 641; z += 23) {
        V a(22, .04, z);
        b.rod(a, a + Y * 2.15f, .03, white);
        b.tube(a + Y * 2.f, a + Y * 2.52f, 1.54, .07, z % 2 ? pink : gold, STONE, 12);
        b.box(a + V(1, .12, .7), {.8, .21, 2}, aqua);
    }
    ocean.upload(b);
    b.clear();
    b.plane({405, -.09, 0}, X * 372.f, -Z * 1300.f, rgb(0x226079), SEA);
    Rand r{123};
    for (int i = 0; i < 46; i++) {
        float a = -2.85f + i * .07f;
        b.ball({660 * sinf(a) - 102, -30, -811 * cosf(a)}, {r.f(82, 201), r.f(68, 173), r.f(96, 168)},
               rgb(0x51475d), 20, 13, 8);
    }
    b.label("V E R O   C I T Y", {-92, 118, -507}, 14, white);
    for (int k : {-1, 1})
        b.rod({76.f + k * 12, 0, -109}, {76, 24, -109}, .38, white);
    backdrop.upload(b);
    b.clear();
    for (int i = 0; i < 60; i++) {
        float a = i * tau / 60, da = tau / 60;
        V p(21 * cosf(a), 21 * sinf(a), 0), next(21 * cosf(a + da), 21 * sinf(a + da), 0);
        b.rod(p, next, .25, pink, LIT, 6);
        if (i % 2 == 0) {
            b.rod(V(0), p, .083, gold, LIT, 4);
            b.ball(p, {.88, .93, 1.17}, i % 4 ? gold : aqua, LIT, 7, 4);
        }
    }
    wheelRide.upload(b);
    treesAndLights();
    for (auto &g : blocks)
        chunk(g, false);
}
bool visible(P p, float rad) {
    P d = p - xz(frame.eye);
    float dist = length(d);
    if (dist > viewDist + rad)
        return false;
    P f = normalize(xz(frame.target - frame.eye));
    float along = dot(d, f);
    return along > -rad &&
           abs(d.x * f.y - d.y * f.x) < max(0.f, along) * tan(glm::radians(fov * .5f)) * W / H + rad * 1.8f;
}
void streamWorld() {
    Block *pick = nullptr;
    float best = min(viewDist, 215.f);
    for (auto &g : blocks) {
        float d = length(P(g.x, g.z) - xz(frame.eye));
        if (!g.ready && d < best) {
            pick = &g;
            best = d;
        }
        if (g.ready && d > 292) {
            g.detail.release();
            g.ready = false;
        }
    }
    if (pick)
        chunk(*pick, true);
    vector<V> pts;
    int i = 0;
    for (auto &p : palms)
        if (++i % (trees == 0   ? 3
                   : trees == 1 ? 2
                                : 1) ==
                0 &&
            length(xz(p - frame.eye)) < 85 + trees * 45 && visible(xz(p), 11))
            pts.push_back(p);
    palmMesh.instances(pts);
    pts.clear();
    for (auto &p : lamps)
        if (length(xz(p - frame.eye)) < 210 && visible(xz(p), 10))
            pts.push_back(p);
    streetlamp.instances(pts);
}
void drawWorld(int pass) {
    if (pass == 0)
        ocean.draw();
    if (pass != 2) {
        backdrop.draw();
        wheelRide.draw(tr({76, 24, -109}) * rz(frame.t * .067f));
    }
    for (auto &g : blocks) {
        float d = length(P(g.x, g.z) - xz(frame.eye));
        if (pass == 2 ? d > 116 : !visible({g.x, g.z}, 55))
            continue;
        g.base.draw();
        if (g.ready && d < (pass ? 110 : 186))
            g.detail.draw();
    }
    streetlamp.draw();
    palmMesh.draw();
}
