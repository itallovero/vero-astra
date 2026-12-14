#pragma once
struct Wall {
    P p, r;
    bool shore = false;
};
vector<Wall> walls, occluders;
void wall(float x, float z, float w, float d) {
    walls.push_back({{x, z}, {w * .5f, d * .5f}});
}
float surface(P p) {
    if (p.x > 30 && p.x < 73 && p.y >= -102 && p.y <= -59) {
        if (p.x < 32.8f)
            return .49f;
        for (int j = 0; j < 3; j++)
            if (abs(p.y + 100 - 14 * j) < 1.06f)
                return .49f;
    }
    if (p.x >= 16 && p.x < 88 && abs(p.y + 109) < 7.5f)
        return min(.655f, .115f + floorf((p.x - 16) * 2.f) * .108f);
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
    if (p.x > 24 && abs(p.y + 88) < 30)
        return "Marina da Lua";
    if (p.x > 17)
        return "Praia da Lua";
    if (p.x > -35)
        return p.y < -210 ? "Via Atlântica" : "Orla do Sol";
    if (p.x < -242 && p.y > 250 && p.y < 555)
        return "Aeroporto da Costa";
    if (p.y > 180)
        return "Porto Sul";
    if (p.x < -215)
        return "Jardins";
    return "Centro";
}
#include "promenade.hpp"
void storeMesh(Mesh &b, int i) {
    hotel(b, i);
    auto s = shops[i];
    float z = s.z;
    V color = s.neon;
    auto block = [&](float x, float y, float k, float w, float h, float d, V c, int t = STONE) {
        b.box({x, y, z + k}, {w, h, d}, c, t);
        if (y - h * .5f < 1.6f && y > .14f)
            wall(x, z + k, w, d);
    };
    block(-21, .12, 0, 18, .06, 22, pavement * .86f, FLOOR);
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
    b.label(s.name, {-10.965, 5.13, z}, 1.64, color, SIGN, -Z);
    b.label(s.name, {-29.65, 3.47, z}, 1.42, color, SIGN, -Z);
    b.label(s.tag, {-29.65, 2.15, z}, .51, white, SIGN, -Z);
    V trim = i == 0 ? red : i == 3 ? rgb(0xb67849) : color;
    // Cladding, glazing reveals, service desk and display lighting.
    for (int k = -21; k <= 21; k++) {
        float u = k * .48f;
        b.box({-29.74, 2.8, z + u}, {.049, 5.2, .42}, k % 3 ? coal : mix(ink, trim, .17f), METAL);
        if (abs(k) > 7)
            b.box({-11.028, 5.08, z + u}, {.058, 1.95, .045}, silver * .52f, METAL);
    }
    for (int side : {-1, 1}) {
        float u = side * 10.68f;
        b.box({-21, 2.52, z + u}, {17, 4.94, .09}, mix(coal, trim, .16f));
        b.box({-21, 3.94, z + u - side * .06f}, {17, .14, .054}, trim, LIT);
        for (float k = -28; k <= -13; k += 1.5f)
            b.box({k, 2.12, z + u - side * .09f}, {.067, 3.67, .12}, ink, METAL);
        for (int j = 0; j < 5; j++) {
            float k = -27.f + j * 3;
            b.rod({k, 5.34, z + side * 3}, {k, 4.94, z + side * 3}, .034, coal, METAL);
            b.tube({k, 4.91, z + side * 3}, {k, 5.04, z + side * 3}, .189, .087, ink, METAL, 12);
            b.rod({k, 4.9, z + side * 3}, {k, 4.91, z + side * 3}, .142, white, LIT, 12);
        }
        b.box({-11.58, 4, z + side * 7.08f}, {1.64, .24, 7.4}, silver, METAL);
        for (int j = 0; j < 7; j++)
            b.box({-11.3, 3.84, z + side * (4.f + j * 1.04f)}, {1.6, .10, .105}, ink, METAL);
    }
    for (int j = 0; j < 4; j++) {
        b.box({-21, 5.28, z - 6 + j * 4.f}, {17, .16, .09}, coal, METAL);
        b.box({-21, 5.19, z - 6 + j * 4.f}, {16, .032, .04}, white, LIT);
    }
    if (i == 1 || i == 5) {
        V axis(-20, 0, z - 5);
        b.tube(axis + Y * .146f, axis + Y * .166f, 3.22, 3.22, ink, METAL, 64);
        for (int j = 0; j < 64; j++) {
            float a = j * tau / 64;
            V u = axis + V(3.25 * cosf(a), .168, 3.25 * sinf(a));
            b.rod(u, u + V(-.32f * sinf(a), 0, .32f * cosf(a)), .021, color, LIT, 5);
        }
        b.box({-26, .46, z + 5}, {1.38, .64, 4.5}, ink, JEANS);
        b.box({-26.64, .87, z + 5}, {.23, 1.07, 4.5}, ink, JEANS);
        for (int j = -1; j < 2; j++)
            b.box({-26, .81, z + 5 + 1.41f * j}, {.94, .18, 1.36}, coal, JEANS);
        b.rod({-24.1, .15, z + 5}, {-24.1, .69, z + 5}, .083, silver, METAL);
        b.rod({-24.1, .68, z + 5}, {-24.1, .72, z + 5}, .76, blueGlass, GLASS, 24);
        wall(-26, z + 5, 1.38, 4.5);
        wall(-24.1, z + 5, 1.22, 1.2);
    }
    if (i == 0 || i == 5) {
        for (int j = 0; j < 4; j++) {
            float x = -27.f + 2.6f * j;
            block(x, .81, -9.7, 2.51, 1.34, 1.36, red, METAL);
            for (int u = 0; u < 5; u++)
                b.box({x, .39f + u * .23f, z - 8.99f}, {2.33, .071, .05}, silver, METAL);
            b.box({x, 1.51, z - 9.7}, {2.54, .13, 1.41}, ink);
            b.box({x, 2.61, z - 10.38}, {2.43, 1.74, .15}, coal);
            for (int t = 0; t < 6; t++) {
                float f = x - 1 + t * .41f;
                b.rod({f, 2.12, z - 10.26f}, {f, 3.08f - t * .103f, z - 10.26f}, .039, silver, METAL);
                b.rod({f, 2.12, z - 10.26f}, {f, 2.34, z - 10.26f}, .055, red);
            }
        }
    }
    if (i == 4 || i == 2) {
        for (int j = 0; j < 4; j++) {
            float x = -27 + 3.f * j;
            block(x, 1.54, -9.62, 2.86, 2.72, 1.75, ink, METAL);
            for (int r = 0; r < 4; r++) {
                b.box({x, .58f + .56f * r, z - 8.63f}, {2.78, .06, .62}, white);
                for (int n = 0; n < 10; n++) {
                    V v(x - 1.17f + n * .26f, .612f + .56f * r, z - 8.61);
                    V col = (n + j + r) % 3 == 0 ? gold : n % 3 ? red : aqua;
                    b.rod(v, v + Y * .381f, .106, col, METAL, 10);
                    b.rod(v + Y * .19f, v + Y * .276f, .11, white, STONE, 10);
                }
            }
            b.label(i == 4 ? "GELADOS" : "ENERGIA", {x, 2.69, z - 8.72}, .354, color, SIGN);
        }
    }
    block(-25, .7, 0, 1.2, 1.13, 6, ink);
    b.box({-25, 1.26, z}, {1.36, .093, 6.11}, silver, METAL);
    b.box({-24.85, 1.51, z - 1}, {.079, .352, .608}, aqua, LIT);
    b.box({-24.63, 1.33, z - .87}, {.29, .041, .74}, ink);
    for (int j = 0; j < 31; j++)
        b.box({-24.37, .53, z - 2.91f + j * .194f}, {.062, .59, .11}, mix(ink, trim, .35f));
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
Batch water, ocean, palmMesh, palmFar, streetlamp, wheelRide, backdrop;
vector<V> palms, lamps;
const char *signs[] = {"LITORAL",   "AZUL",     "MIRANTE", "VERO CITY", "HOTEL  27", "SOLAR",
                       "ATLÂNTICO", "CLUB  77", "OCEANO",  "MARINA",    "CAFÉ",      "BOA VIDA"};
// Furnish the busy blocks, including the service lane, in their streamed batches.
void orlaGarden(Mesh &b, float z) {
    Rand rr{unsigned(1988 + int(z))};
    V sand = rgb(0xe5d4ae), green = rgb(0x184d40), iron = rgb(0x243038);
    auto bloom = [&](V p, float h, float hue) {
        for (int j = 0; j < 16; j++) {
            float a = j * 2.4f + rr.f(-.2, .2);
            V u(cosf(a), 0, sinf(a)), v = cross(Y, u);
            float s = rr.f(.32, .85) * h;
            V mid = p + u * s * .54f + Y * h * rr.f(.4, .78);
            V end = p + u * s + Y * h * rr.f(.24, .77);
            V pigment = mix(green, rgb(0x91b645), rr.f(.04, .85));
            V fold = mid + Y * h * .089f;
            b.quad(p, mid - v * h * .089f, end, fold, pigment, LEAF);
            b.quad(p, fold, end, mid + v * h * .089f, pigment * 1.22f, LEAF);
            if (j % 5)
                continue;
            V bud = p + u * s * .54f + Y * h * rr.f(.68, 1.02);
            b.rod(mid, bud, .008f, green, LEAF, 4);
            V petal = mix(rgb(0xf62951), rgb(0xffbc16), hue);
            for (int k = 0; k < 4; k++) {
                V tip = bud + u * rr.f(-.09, .11) + Y * rr.f(.045, .17) + v * rr.f(-.07, .093);
                V half = mix(bud, tip, .68f);
                b.quad(bud, half - v * .028f, tip, half + v * .027f, petal, k < 1 ? LIT : LEAF);
            }
        }
    };
    for (int k = 0; k < 40; k++) {
        float a = z - 39.f + 2 * k;
        b.box({8.065, .068, a}, {.272, .13, 1.985}, sand * rr.f(.8, .99), CONCRETE);
        if (k % 8)
            continue;
        b.box({7.786, .007, a}, {.287, .012, .74}, iron, METAL);
        for (int j = -6; j <= 6; j++)
            b.box({7.786, .016, a + j * .049f}, {.239, .012, .016}, silver, METAL);
    }
    for (int k = 0; k < 4; k++) {
        float a = z - 31 + 20 * k;
        if (abs(a + 109) < 10 || abs(abs(a) - 39) < 5 || abs(a - 127) < 5)
            continue;
        V bed(15.46, .117, a);
        b.box(bed + Y * .176f, {.79, .357, 3.67}, sand, CONCRETE);
        b.box(bed + Y * .34f, {.833, .124, 3.71}, rgb(0xb76e48), BRICK);
        b.box(bed + Y * .401f, {.739, .029, 3.54}, rgb(0x382321));
        for (int j = -3; j <= 3; j++)
            bloom(bed + V(rr.f(-.13, .13), .42, j * .48), rr.f(.68, 1.17), rr.f(.12, .94));
        for (float s : {-1.f, 1.f}) {
            V bollard = bed + Z * s * 2.21f;
            b.tube(bollard, bollard + Y * .74f, .101, .073, iron, METAL, 10);
            b.rod(bollard + Y * .71f, bollard + Y * .817f, .074, sand, LIT, 10);
            b.rod(bollard + Y * .813f, bollard + Y * .843f, .079, iron, METAL, 10);
        }
    }
    // Sliding shutters, bronze balcony rails and flower boxes.
    for (int i = 0; i < 6; i++) {
        float a = shops[i].z;
        if (a <= z - 40 || a > z + 40)
            continue;
        for (int j = -2; j <= 2; j++) {
            float y = 7.27f, p = a + j * 2.78f;
            V post(-10.98, y, p);
            b.box(post + Y * .186f, {.043, .391, 2.74}, blueGlass, 23);
            b.box(post + Y * .393f, {.073, .051, 2.79}, rgb(0xbe9561), METAL);
            for (int k = -2; k <= 2; k++)
                b.box(post + V(0, .21, .55 * k), {.065, .45, .043}, silver, METAL);
            if ((i + j) % 2)
                continue;
            b.box(post + V(.21, -.225, 0), {.52, .301, 2.34}, rgb(0x924734), TIMBER);
            for (int h = -2; h <= 2; h++)
                bloom(post + V(.276, -.09, h * .45), rr.f(.39, .74), .1f);
        }
    }
}

void chunk(Block &g, bool detail) {
    Mesh b;
    float x = g.x, z = g.z;
    Rand r{unsigned((x + 843) * 2123 + z + 929)};
    bool seaside = x == -40, industrial = z >= 200, residential = x < -200;
    if (detail && seaside && abs(z) < 201)
        orlaGarden(b, z);
    if (!detail && seaside && abs(z) < 201)
        for (int k = 0; k < 4; k++) {
            float a = z - 31 + 20 * k;
            if (abs(a + 109) >= 10 && abs(abs(a) - 39) >= 5 && abs(a - 127) >= 5)
                wall(15.46f, a, .76f, 3.65f);
        }
    auto c = rgb(0xbab6b0);
    if (x == -280 && z >= 280 && z <= 520) {
        if (detail) {
            g.ready = true;
            return;
        }
        b.box({x, .044, z}, {64, .09, 80}, pavement * .74f, WALK);
        b.box({x + 12, .1, z}, {26, .031, 80}, asphalt, ROAD);
        for (int i = 0; i < 8; i++) {
            b.box({x + 12, .121, z - 35 + i * 10}, {.31, .02, 5}, white);
            for (float side : {-1.f, 1.f}) {
                b.box({x + 12 + side * 12, .121, z - 35 + i * 10}, {.17, .03, 10}, white);
                b.ball({x + 12 + side * 12.4f, .21, z - 35 + i * 10}, V(.127), aqua, LIT, 6, 4);
            }
        }
        if (z == 360) {
            b.box({x - 18, 4, z}, {21, 8, 56}, blueGlass, GLASS);
            wall(x - 18, z, 21, 56);
            for (int i = 0; i < 15; i++)
                b.box({x - 18, 4, z - 28 + i * 4}, {22, 8, .18}, silver, METAL);
            b.box({x - 18, 8.21, z}, {26, .49, 60}, white);
            b.label("AEROPORTO   /   VERO CITY", {x - 29.3f, 6, z}, 2.71, white, SIGN, Z);
            b.tube({x - 11, 8, z}, {x - 11, 26, z}, 3.6, 2.1, white, STONE, 12);
            b.tube({x - 11, 25, z}, {x - 11, 29, z}, 4.25, 5.2, blueGlass, GLASS, 12);
            b.rod({x - 11, 29, z}, {x - 11, 29.41, z}, 5.43, white, STONE, 12);
            b.rod({x - 11, 29, z}, {x - 11, 36, z}, .116, coal);
            b.ball({x - 11, 36, z}, V(.23), red, LIT);
        }
        g.base.upload(b);
        return;
    }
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
                occluders.push_back({{px, pz}, {w * .5f, d * .5f}});
                if (residential) {
                    for (float side : {-1.f, 1.f}) {
                        V corner(px + side * (w * .5f + .82f), h + .38f, pz);
                        b.quad(corner - Z * (d * .5f + .86f), corner + Z * (d * .5f + .86f),
                               {px, h + 4.42f, pz + d * .36f}, {px, h + 4.42f, pz - d * .36f}, rgb(0x905345));
                        V edge(px, h + .38f, pz + side * (d * .5f + .85f));
                        b.quad(edge - X * (w * .5f + .82f), edge + X * (w * .5f + .82f),
                               {px + .01f, h + 4.42f, pz + side * d * .36f},
                               {px - .01f, h + 4.42f, pz + side * d * .36f}, rgb(0x814d46));
                    }
                }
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
                    if (!industrial) {
                        // Full-depth balconies face the street, with sliding doors and supports.
                        const float aw = (k % 2 ? .31f : 1.24f);
                        for (float y = 6.42; y < h - 2.4; y += k % 3 == 2 ? 6.56f : 3.28f) {
                            float len = min(d * .84f, 18.f);
                            V v(side + t * aw * .44f, y, pz);
                            b.box(v, {aw + .42f, .23, len}, k % 2 ? ink : pavement);
                            if (k % 2)
                                continue;
                            b.box(v + V(t * .681f, .69, 0), {.079, .935, len}, blueGlass, GLASS);
                            b.box(v + V(t * .681f, 1.2, 0), {.12, .066, len}, silver, METAL);
                            for (int q = -2; q <= 2; q++) {
                                V at(side, y, pz + len * .243f * q);
                                b.box(at + Y * 1.54f, {.3, 3.1, .19}, color);
                                b.box(at + V(t * 1.22f, .73, 0), {.108, 1.05, .091}, ink, METAL);
                            }
                        }
                        for (float s : {-1.f, 1.f}) {
                            b.box({side + t * .28f, 1.5, pz + s * 1.16f}, {.21, 3, .12}, coal, METAL);
                            b.rod({side + t * .45f, 1, pz + s * .22f}, {side + t * .45f, 1.85, pz + s * .22f},
                                  .038, silver, METAL);
                        }
                        b.box({side + t * .16f, 1.48, pz}, {.22, 2.97, 2.31}, ink, GLASS);
                        b.box({side + t * .97f, 3.06, pz}, {2.6, .13, 6.1}, color);
                        for (int q = 0; q < 6; q++)
                            b.box({side + t * .87f, 3.26, pz - 2.61f + q * .99f}, {2.5, .13, .12}, ink);
                    }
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
        if (seaside && z == -120) {
            // Café terrace facing the wheel.
            b.box({-12.4, 3.14, z + 12}, {4.3, .153, 14.8}, ink);
            b.label("CAFÉ   DA   LUA", {-10.18, 3.26, z + 12}, .74, gold, SIGN, -Z);
            for (int n = 0; n < 4; n++) {
                V table(-10.14, .11, z + 7 + n * 3.48f);
                b.rod(table, table + Y * .79f, .059, coal, METAL);
                b.rod(table + Y * .79f, table + Y * .84f, .627, rgb(0xb57344), TIMBER, 20);
                for (float j : {-1.f, 1.f}) {
                    V seat = table + Z * j * .984f;
                    b.box(seat + Y * .456f, {.6, .07, .56}, rgb(0xc18046));
                    for (float s : {-1.f, 1.f}) {
                        V at = seat + X * s * .242f;
                        b.rod(at, at + Y * .46f, .032, ink);
                        b.rod(at + Z * j * .25f, at + Z * j * .25f + Y * .968f, .034, ink);
                    }
                    b.box(seat + Y * .834f + Z * j * .25f, {.578, .235, .054}, rgb(0xb57741));
                    b.tube(table + Y * .84f + Z * j * .32f, table + Y * .994f + Z * j * .32f, .06, .074,
                           white);
                }
                wall(table.x, table.z, 1.04, 2.47);
            }
        }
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
    for (int j = 0; j < 21; j++) {
        float a = j * 2.4f, h = r.f(1.5, 5.3), w = r.f(2.4, 4.6);
        V u(cosf(a), 0, sinf(a)), side = cross(u, Y);
        V leaf = mix(rgb(0x18332a), rgb(0x819446), r.f(.01, .94));
        V last(.37, 9, 0);
        for (int k = 1; k <= 19; k++) {
            float t = k / 19.f;
            V p = V(.37, 9, 0) + u * w * t + Y * (h * t - 4.08f * t * t);
            b.tube(last, p, .048 * (1.1 - t), .035 * (1.1 - t), leaf, LEAF, 4, false);
            for (float s : {-1.f, 1.f}) {
                V off = (side * s * .61f - Y * .38f + u * .49f) * (sinf(t * 2.76f) * r.f(.75, 1.2));
                V reed = mix(last, p, .43f) + off * 1.16f - Y * t * .142f;
                V tone = leaf * r.f(.77f, 1.36f);
                b.quad(last, p, p + off * .49f, last + off * .52f, tone, LEAF);
                b.quad(last + off * .52f, p + off * .49f, reed, reed - u * .018f, tone * .89f, LEAF);
            }
            last = p;
        }
    }
    b.tube({0, 0, 0}, {0, .29, 0}, .84, .71, rgb(0x745b42), STONE, 15);
    for (int i = 0; i < 52; i++) {
        float a = i * 2.4f;
        V u(cosf(a), 0, sinf(a)), side = cross(u, Y);
        V root = u * r.f(.19, .59) + Y * .25f, tip = root + u * r.f(.27, .66) + Y * r.f(.13, .49);
        V mid = mix(root, tip, .56f) + Y * .13f;
        V green = mix(rgb(0x183928), rgb(0x81a940), r.f(.04, .92));
        b.quad(root, mid - side * .09f, tip, mid, green, LEAF);
        b.quad(root, mid, tip, mid + side * .09f, green * 1.27f, LEAF);
        if (i % 7 == 0)
            b.ball(mid, {.069, .06, .07}, i % 2 ? pink : gold, STONE, 6, 4);
    }
    palmMesh.upload(b);
    b.clear();
    b.tube(V(0), {.37, 9, 0}, .285, .15, rgb(0x735141), STONE, 8, false);
    for (int j = 0; j < 17; j++) {
        float a = j * 2.4f, h = r.f(1.5, 5.3), w = r.f(2.4, 4.6);
        V u(cosf(a), 0, sinf(a)), side = cross(u, Y), prev(.37, 9, 0);
        V leaf = mix(rgb(0x18332a), rgb(0x819446), r.f(.01, .81));
        for (int k = 1; k <= 7; k++) {
            float t = k / 7.f, spread = .62f * sinf(t * 2.83f);
            V p = V(.37, 9, 0) + u * w * t + Y * (h * t - 4.08f * t * t);
            for (float f : {-1.f, 1.f})
                b.quad(prev, p, p + side * (spread * f) - Y * .24f,
                       prev + side * (spread * f * .9f) - Y * .24f, leaf, LEAF);
            prev = p;
        }
    }
    palmFar.upload(b);
    b.clear();
    b.tube(V(0), Y * 6.7f, .102, .057, coal, METAL);
    b.rod(Y * 6.65f, {0, 7, -1.4}, .067, coal, METAL);
    b.box({0, 7, -1.55}, {.41, .12, 1}, coal, METAL);
    b.box({0, 6.92, -1.55}, {.38, .055, .94}, white, LIT);
    b.rod(V(0), Y * .52f, .18, coal, METAL);
    streetlamp.upload(b);
}
void buildWorld() {
    Mesh b;
    wall(-332, 0, 4, 1330);
    walls.push_back({{33, 0}, {1, 665}, true});
    wall(166, 0, 2, 1330);
    wall(-80, -648, 530, 4);
    wall(-80, 648, 530, 4);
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
            b.box({14.21f + .144f * j, .68f, float(z)}, {.135, .078, 2.3}, rgb(0xb96a39), TIMBER);
            if (j < 3)
                b.box({14.72f, .87f + j * .14f, float(z)}, {.08, .103, 2.3}, rgb(0xb96a39), TIMBER);
        }
        b.rod({15.8, .1, z + 2.f}, {15.8, 1, z + 2.f}, .31, coal, METAL);
        b.tube({15.8, .94, z + 2.f}, {15.8, 1.04, z + 2.f}, .36, .33, silver, METAL);
    }
    for (float z : {-643.f, 643.f}) {
        b.box({-150, .45, z}, {365, .98, .55}, silver);
        for (int x = -329; x < 30; x += 5)
            b.box({float(x), .51, z}, {2.3, .98, .6}, gold);
    }
    b.box({53.5, .33, -109}, {69, .65, 15}, rgb(0x885d45), TIMBER);
    for (int i = 0; i < 6; i++)
        b.box({16.25f + i * .5f, .062f + i * .054f, -109}, {.5, .122f + i * .108f, 15}, rgb(0xb97a55));
    for (float x = 19.5; x < 88; x += .36)
        b.box({x, .657, -109}, {.341, .029, 15}, rgb(0xb47a54) * (.90f + .1f * sinf(x * 131)), TIMBER);
    for (float z : {-116.f, -102.f})
        b.rod({22, 1, z}, {85, 1, z}, .06, silver, METAL);
    for (float x = 22; x < 86; x += 6)
        for (float z : {-116.f, -102.f})
            b.rod({x, -4, z}, {x, 1, z}, .23, coal);
    for (int z = -620; z < 641; z += 23) {
        if (abs(z + 109) < 11 || abs(z - 39) < 8 || abs(z + 39) < 8 || abs(z - 127) < 8)
            continue;
        parasol(b, V(23, .04, z), z % 2 ? pink : gold);
        if (abs(z) < 235)
            parasol(b, V(27, .04, z + 6), z % 2 ? aqua : red);
    }
    for (int i = 0; i < 3; i++)
        barraca(b, kiosks[i], i);
    // Pontoon, cleats and mooring posts.
    b.box({31.4, .22, -80.5}, {2.8, .54, 43}, rgb(0x916044), TIMBER);
    for (int j = 0; j < 3; j++) {
        float z = -100 + j * 14;
        b.box({52, .22, z}, {41.2, .54, 2.12}, rgb(0x80523b), TIMBER);
        for (int k = 0; k < 82; k++) {
            b.box({32.f + k * .49f, .49, z}, {.471, .034, 2.09}, rgb(0xc38a63) * (.9f + .1f * sinf(k * 45)));
            if (k % 9 == 0) {
                b.rod({32.f + k * .49f, -1.1, z + .93f}, {32.f + k * .49f, 1.33, z + .93f}, .122, coal);
                b.rod({32.f + k * .49f, 1.31, z + .93f}, {32.f + k * .49f, 1.48, z + .93f}, .14, white, LIT);
            }
        }
    }
    // A cable-stayed crossing and a short covered section on the express avenue.
    for (float z : {-466.f, -534.f}) {
        for (float side : {-1.f, 1.f}) {
            b.tube({side * 7.76f, .05, z}, {side * 4, 29, z}, .68, .43, pavement, STONE, 10);
            b.rod({side * 7.81f, 0, z + 1}, {side * 4, 29, z + .5f}, .069, aqua, LIT);
            for (int k = -5; k <= 5; k++) {
                if (k == 0)
                    continue;
                b.rod({side * 4.44f, 28 - 1.27f * abs(k), z}, {side * 7.69f, .75, z + k * 6.f}, .062, silver,
                      METAL);
            }
            wall(side * 7.76f, z, 1.27, 1.27);
        }
        b.box({0, 25, z}, {9.3, .87, 1.07}, silver);
        b.box({0, 13.7, z}, {12, .84, 1.12}, silver);
    }
    for (float s : {-1.f, 1.f}) {
        b.box({s * 7.89f, .42, -500}, {.34, .83, 133}, pavement);
        wall(s * 7.89f, -500, .34, 133);
        b.rod({s * 7.89f, .85, -436}, {s * 7.89f, .85, -566}, .067, aqua, LIT);
        b.box({s * 8.13f, 3.09, -600}, {.49, 6.18, 53}, coal);
        wall(s * 8.13f, -600, .49, 53);
        for (int k = 0; k < 12; k++) {
            b.box({s * 5.31f, 5.97, -625.f + k * 4.5f}, {3.5, .15, .26}, white, LIT);
            b.box({s * 7.828f, 1.17, -625.f + k * 4.5f}, {.14, .32, 2.11}, gold, LIT);
        }
    }
    b.box({0, 6.55, -600}, {17, 1, 53}, coal);
    for (int k = -7; k < 8; k++) {
        float z = k * 80.f + 23;
        V hydrant(8.42, .11, z);
        b.rod(hydrant, hydrant + Y * .68f, .138, red, PAINT, 13);
        b.ball(hydrant + Y * .71f, {.15, .14, .15}, red, PAINT, 14, 6);
        b.rod(hydrant + Y * .51f - X * .2f, hydrant + Y * .51f + X * .2f, .092, silver, METAL, 9);
        b.rod(hydrant + Y * .23f, hydrant + Y * .29f, .149, white);
    }
    ocean.upload(b);
    b.clear();
    // Indexed near-shore grid with increasingly large cells towards the horizon.
    int cols = web ? 125 : 193, rows = web ? 181 : 251;
    for (int j = 0; j < rows; j++) {
        float v = (2.f * j / (rows - 1) - 1);
        float z = v * 120.f + copysignf(powf(abs(v), 13) * 1120, v);
        for (int i = 0; i < cols; i++) {
            float u = float(i) / (cols - 1);
            unsigned k = b.add({30.f + u * 140.f + powf(u, 10) * 970.f, -.031f, z}, Y, rgb(0x226079), SEA);
            if (i && j)
                b.face(k, k - cols, k - cols - 1, k - 1);
        }
    }
    water.upload(b);
    b.clear();
    Rand r{123};
    for (int i = 0; i < 46; i++) {
        float a = -2.85f + i * .07f;
        b.ball({660 * sinf(a) - 102, -30, -811 * cosf(a)}, {r.f(82, 201), r.f(68, 173), r.f(96, 168)},
               rgb(0x51475d), 20, 13, 8);
    }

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
    for (auto &p : palms)
        if (p.x > 0)
            wall(p.x, p.z, .62, .62);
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
// Reject a small ground object only when its whole bounding circle lies behind
// the same solid building. Shrink the projected footprint by the radius.
bool blocked(P p, float radius) {
    if (frame.eye.y > 4.3f || length(p - xz(frame.eye)) < 12)
        return false;
    P start = xz(frame.eye), ray = p - start;
    if (start.x > 0 && p.x > 0)
        return false;
    for (int i = 0; i < 2; i++)
        if (abs(ray[i]) < .0001f)
            ray[i] = .0001f;
    P inv = 1.f / ray;
    for (const auto &wall : occluders) {
        P r = wall.r - radius;
        P a = (wall.p - start - r) * inv, b = (wall.p - start + r) * inv;
        float lo = max(min(a.x, b.x), min(a.y, b.y)), hi = min(max(a.x, b.x), max(a.y, b.y));
        if (hi >= lo && lo > .001f && hi < .999f)
            return true;
    }
    return false;
}
void streamWorld() {
    Block *pick = nullptr;
    float best = min(viewDist, quality < 2 ? 126.f : 215.f);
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
    vector<V> pts, distantTrees;
    int i = 0;
    for (auto &p : palms) {
        ++i;
        if ((p.x > 0 || i % max(1, 3 - trees) == 0) && length(xz(p - frame.eye)) < 85 + trees * 45 &&
            visible(xz(p), 11) && !blocked(xz(p), 4))
            ((web || quality < 3) && length(xz(p - frame.eye)) > 29 + quality * 9 ? distantTrees : pts)
                .push_back(p);
    }
    palmMesh.instances(pts);
    palmFar.instances(distantTrees);
    pts.clear();
    for (auto &p : lamps)
        if (length(xz(p - frame.eye)) < 210 && visible(xz(p), 10))
            pts.push_back(p);
    streetlamp.instances(pts);
}
void drawWorld(int pass) {
    if (pass == 0) {
        ocean.draw();
        float left = tan(glm::radians(fov * .5f)) * W / H;
        P f = normalize(xz(frame.target - frame.eye));
        if (frame.eye.x > -170 && (frame.eye.x > 29 || f.x + abs(f.y) * left > -.03f))
            water.draw(tr(Z * (8.f * roundf(frame.eye.z / 8.f))));
    }
    if (pass != 2) {
        backdrop.draw();
        wheelRide.draw(tr({76, 24, -109}) * rz(frame.t * .067f));
    }
    for (auto &g : blocks) {
        float d = length(P(g.x, g.z) - xz(frame.eye));
        if (pass == 2 ? d > 116 : !visible({g.x, g.z}, 55))
            continue;
        g.base.draw();
        if (g.ready && d < (pass ? 110 : quality < 2 ? 119 : 186))
            g.detail.draw();
    }
    streetlamp.draw();
    palmMesh.draw();
    palmFar.draw();
}
