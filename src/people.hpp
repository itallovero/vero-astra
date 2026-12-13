#pragma once
// Articulated links in local space. The foot plants below the hip on stance.
const V shirts[] = {rgb(0x1b1b24), rgb(0xe77341), rgb(0x0b7082), rgb(0xf5eee6),
                    rgb(0x9d314b), rgb(0x263453), rgb(0xffab34), rgb(0x78a496)};
void person(Mesh &b, P p, float yaw, float phase, float stride, int id, float height = 0, int shirt = 0,
            float interact = 0, bool nearbyView = true) {
    M orig = b.m;
    bool hero = id == 0, fem = id % 3 == 1;
    V skin = hero ? rgb(0xc78a69) : id % 5 == 0 ? rgb(0x714530) : id % 5 < 3 ? rgb(0xa96543) : rgb(0xe6ad88);
    V cloth = shirts[hero ? shirt : id % 8], pants = hero     ? rgb(0x22232d)
                                                     : id % 2 ? rgb(0x30425d)
                                                              : rgb(0x473e46);
    V hair = id % 6 == 1 ? rgb(0x673d25) : id % 7 == 4 ? rgb(0xaca6a1) : rgb(0x17131a);
    float scale = hero ? 1.03f : .911f + .027f * (id % 6);
    float swing = sinf(phase) * stride;
    float bob = abs(cosf(phase)) * stride * .052f;
    int n = nearbyView ? 11 : 6;
    M root = tr(pos(p, surface(p) + height)) * ry(-yaw) * sc(V(scale));
    M trunk = root * tr(Y * (bob + .915f)) * rx(-.123f * stride - .23f * interact) * ry(swing * .13f);
    b.m = trunk;
    b.ball({0, .025, 0}, {.184, .14, .135}, pants, JEANS, n, 5);
    // Tailored torso.
    float width = fem ? .189f : .229f;
    for (int j = 0; j < 5; j++) {
        float y[] = {.034, .177, .282, .439, .52, .557};
        float w[] = {.177f, .158f, .178f, width, width * .95f, .098f};
        float d[] = {.124, .124, .136, .14, .113, .094};
        for (int k = 0; k < n; k++) {
            auto pt = [&](int i, int k) {
                return V(sinf(tau * k / n) * w[i], y[i], cosf(tau * k / n) * d[i]);
            };
            b.quad(pt(j, k), pt(j, k + 1), pt(j + 1, k + 1), pt(j + 1, k), cloth, JEANS);
        }
    }
    b.tube({0, .51, 0}, {0, .65, -.014}, .083, .064, skin, SKIN, n);
    b.m = trunk * tr({0, .714, -.017}) * ry(-swing * .13f + sin(frame.t * .96f + id) * .073f);
    b.ball({0, .001, 0}, {.108, .139, .114}, skin, SKIN, n, 8);
    b.ball({0, -.051, -.036}, {.088, .084, .093}, skin, SKIN, n, 6);
    b.ball({0, .081, .013}, {.119, .093, .126}, hair, JEANS, n, 6);
    b.ball({0, .026, .054}, {.114, .123, .085}, hair, JEANS, n, 7);
    if (hero || fem)
        for (int i = 0; i < 9; i++)
            b.ball({.084f * sinf(i * 2.4f), .054f + .025f * cosf(i * 3.1f), .084f * cosf(i * 2.4f)},
                   {.052, .067, .048}, hair, JEANS, 8, 6);
    if (fem)
        b.ball({0, -.024, .084}, {.121, .226, .078}, hair, JEANS, n, 6);
    if (nearbyView) {
        for (int i = 0; i < 11; i++)
            b.ball({.09f * sinf(i * 2.4f), .11f + .03f * cosf(i * 2.7f), .089f * cosf(i * 2.4f)},
                   {.049, .048, .047}, hair, JEANS, 7, 5);
        for (float s : {-1.f, 1.f}) {
            b.ball({s * .103f, -.006, 0}, {.019, .037, .019}, skin, SKIN, 6, 4);
            b.rod({s * .018f, .022, -.109}, {s * .077f, .023, -.089}, .008, hair);
            b.ball({s * .044f, .003, -.11}, {.016, .007, .006}, ink);
        }
        b.tube({0, -.047, -.126}, {0, .02, -.103}, .018, .012, skin, SKIN, 6);
        b.rod({-.029, -.078, -.122}, {.029, -.078, -.122}, .0045, skin * .44f);
    }
    if (id > 0 && id % 4 == 0) {
        b.ball({0, .117, 0}, {.148, .121, .158}, cloth);
        b.ball({0, .077, -.113}, {.11, .013, .108}, cloth);
    }
    b.m = trunk;
    if (hero) {
        b.ball({0, .305, .173}, {.186, .269, .123}, ink, JEANS, 16, 12);
        b.ball({0, .214, .245}, {.163, .166, .076}, coal, JEANS, 13, 8);
        b.ball({0, .204, .257}, {.153, .142, .077}, ink, JEANS, 13, 8);
        b.label("V", {0, .242, .335}, .052, silver, INK);
        b.rod({-.114, .36, .279}, {.114, .36, .279}, .009, coal);
        b.rod({0, .555, .178}, {.079, .488, .15}, .017, ink);
        for (float s : {-1.f, 1.f}) {
            b.rod({.159f * s, .127, .109}, {.173f * s, .47, .116}, .034, coal);
            b.rod({.173f * s, .47, .116}, {.167f * s, .529, -.074}, .03, coal);
            b.rod({.167f * s, .529, -.074}, {.148f * s, .157, -.091}, .03, coal);
        }
    } else if (id % 6 == 2)
        b.tube({0, .244, 0}, {0, .292, 0}, .169, .18, gold, LIT);
    for (float s : {-1.f, 1.f}) {
        b.m = trunk * tr({(width - .016f) * s, .442f, 0}) * rz(s * .15f) *
              rx(-s * swing * .64f + interact * .9f);
        b.ball(V(0), {.085, .093, .093}, cloth, JEANS, n, 5);
        b.tube(V(0), {0, -.183, 0}, .089, .074, cloth, JEANS, n);
        b.tube({0, -.151, 0}, {0, -.296, 0}, .063, .049, skin, SKIN, n);
        b.m = b.m * tr({0, -.295, 0}) * rx(.25f + .47f * stride + interact * .47f) * rz(-s * .13f);
        b.ball(V(0), V(.051), skin, SKIN, n, 5);
        b.tube(V(0), {0, -.25, 0}, .054, .033, skin, SKIN, n);
        b.ball({0, -.289, 0}, {.042, .077, .048}, skin, SKIN, n, 5);
        if (hero && s < 0)
            b.rod({0, -.207, 0}, {0, -.243, 0}, .044, ink, METAL);
        float thigh = s * swing * .69f + .125f * stride,
              bend = stride * (.22f + .87f * max(0.f, s * cosf(phase)));
        if (hero && height > .18f) {
            thigh += .52f * s;
            bend = .8;
        }
        b.m = root * tr({s * .112f, .92f + bob, 0}) * rx(thigh);
        b.tube(V(0), {0, -.423, 0}, .103, .085, pants, JEANS, n);
        if (hero) {
            b.box({s * .078f, -.238f, 0}, {.07, .18, .163}, pants * .81f, JEANS);
            b.box({s * .093f, -.178f, 0}, {.056, .058, .166}, pants * 1.28f, JEANS);
        }
        b.m = b.m * tr({0, -.417, 0}) * rx(-bend);
        b.ball(V(0), {.089, .101, .089}, pants, JEANS, n, 5);
        b.tube(V(0), {0, -.401, 0}, .088, .063, pants, JEANS, n);
        b.m = b.m * tr({0, -.41, 0}) * rx(bend - thigh - .2f * bend);
        b.ball({0, -.018, -.051}, {.081, .068, .146}, hero || id % 2 ? white : coal, JEANS, n, 5);
        if (nearbyView)
            b.ball({0, -.061, -.051}, {.082, .029, .155}, white, STONE, n, 5);
    }
    b.m = orig;
}
