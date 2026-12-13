#pragma once
int runTests() {
    int errors = 0;
    auto check = [&](bool ok, string title) {
        printf("%s  %s\n", ok ? "OK" : "FAIL", title.c_str());
        errors += !ok;
    };
    Game t;
    t.init();
    t.saving = false;
    check(t.nearCar() == 0, "Uno em alcance");
    tap['F'] = true;
    t.interaction();
    tap['F'] = false;
    for (int i = 0; i < 64; i++)
        t.tick(1.f / 120);
    check(t.driving == 0, "Embarque");
    Car &car = t.ride();
    held['W'] = true;
    float peak = 0;
    for (int i = 0; i < 1190; i++) {
        t.tick(1.f / 120);
        peak = max(peak, car.kmh());
    }
    printf("Pico %.3f km/h, z=%.1f m\n", peak, car.p.y);
    check(peak > 300 && peak < 353, "Pico arcade na orla");
    held['W'] = false;
    car.p = {-16, -625};
    car.a = 0;
    car.v = {0, -38};
    car.repair();
    car.p = {0, -645.8};
    t.constrain(car.p, car.spec().w, &car);
    check(!car.dents.empty() && car.motor > .3 && car.glass > 0, "Contato frontal e trinca");
    auto old = car;
    old.repair();
    old.v = car.v = P(0);
    for (int i = 0; i < 100; i++) {
        car.drive(.01, 1, 0, false, 0);
        old.drive(.01, 1, 0, false, 0);
    }
    check(car.kmh() < old.kmh() * .85, "Aceleração reduzida");
    car.repair();
    car.a = 0;
    car.v = {1.2, -11};
    car.p = {31.3, 0};
    t.constrain(car.p, car.spec().w, &car);
    check(!car.dents.empty() && car.dents[0].pt.x > 0 && car.motor == 0, "Raspagem à direita");
    car.v = P(0);
    t.p = car.p;
    auto enter = [&]() {
        tap['F'] = true;
        t.interaction();
        tap['F'] = false;
        for (int i = 0; i < 70; i++)
            t.tick(1.f / 120);
    };
    enter();
    check(t.driving == -1, "Saída");
    enter();
    check(t.driving == 0 && !t.ride().dents.empty(), "Reentrada com dano");
    t.shop = 0;
    t.trade(0);
    check(car.motor == 0 && car.dents.empty() && t.money == 2620, "Reparo e débito");
    t.shop = 2;
    t.trade(0);
    t.shop = 3;
    t.trade(2);
    car.fuel = 1;
    t.shop = 4;
    t.trade(0);
    check(t.cells == 16 && t.outfit == 2 && car.fuel == 100, "Carga, roupa e combustível");
    t.shop = 5;
    t.trade(0);
    check(car.stored && t.driving == -1, "Guardar");
    t.trade(1);
    check(!car.stored, "Retirar");
    t.money = 3000;
    t.shop = 1;
    t.trade(0);
    check(t.cars[1].owned && t.money == 600, "Comprar carro");
    t.trade(1);
    check(!t.cars[2].owned && t.money == 600, "Saldo insuficiente");
    t.ride().damage(t.ride().p + P(1, 0), .6);
    Game re;
    re.init();
    check(re.parse(t.data()) && re.money == 600 && re.outfit == 2 && re.ride().dents.size() == 1,
          "Serialização e leitura");
    t.startJob(0);
    for (auto dest : jobs[0].route) {
        t.p = dest;
        t.tick(.01f);
    }
    check(t.money == 1450 && t.completed == 1 && t.job == -1, "Contrato e prêmio");
    t.useGear();
    check(t.cells == 15 && t.heat == 1, "Pulso e alerta");
    for (int i = 0; i < 6; i++) {
        t.p = {-16, shops[i].z};
        check(t.nearby() == i, "Loja " + shops[i].name);
    }
    car.v = P(0);
    car.drive(.1, -1, 0, false, 0);
    check(car.speed() < 0, "Marcha a ré");
    return errors;
}
