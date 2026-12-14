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
    {
        Game race;
        race.init();
        race.saving = false;
        race.trafficStep(.1f);
        check(race.trafficCars[5].kind == 8 && race.trafficCars[5].color == race.trafficCars[5].fleetPaint,
              "Modelo e cor persistem no tráfego");
        race.startJob(sprint);
        race.p = jobs[sprint].route.front();
        race.tick(.1f);
        check(race.stage == 0 && race.timer == 38, "Sprint aguarda o veículo");
        race.driving = 0;
        race.ride().p = race.p;
        race.ride().p.x = 0;
        race.tick(.01f);
        check(race.stage == 0, "Sprint exige passagem dentro do arco");

        for (auto dest : jobs[sprint].route) {
            race.p = race.ride().p = dest;
            race.ride().v = P(0);
            race.tick(.02f);
        }
        check(race.job == -1 && race.completed == 1 && race.money == 4100 && race.bridgeRecord > 0,
              "Sprint e recompensa");
        Game reload;
        reload.init();
        auto record = race.data();
        check(reload.parse(record) && abs(reload.bridgeRecord - race.bridgeRecord) < .001f,
              "Recorde persistente");
        check(reload.parse(record.substr(0, record.rfind(' '))) && reload.bridgeRecord == 0,
              "Compatibilidade VC4 anterior");
        race.startJob(sprint);
        race.stage = 1;
        race.timer = .001f;
        race.tick(.02f);
        check(race.job == -1 && race.money == 4100, "Expiração sem prêmio");
        race.driving = -1;
        race.p = {17.6f, 39};
        race.hp = 80;
        tap['E'] = true;
        race.interaction();
        check(race.hp == 100 && race.money == 4080, "Lanche do quiosque");
        race.interaction();
        check(race.money == 4080, "Quiosque sem cobrança indevida");
        tap['E'] = false;
    }
    {
        // Drive the whole course from the original save-free spawn. On the isolated
        // track we use only steering and throttle inputs, without setting positions.
        Game pilot;
        pilot.init();
        pilot.saving = false;
        int originalTraffic = traffic;
        traffic = 0;
        pilot.startJob(sprint);
        tap['F'] = true;
        pilot.interaction();
        tap['F'] = false;
        for (int frame = 0; frame < 4800 && pilot.job == sprint; frame++) {
            float dx = jobs[sprint].route[pilot.stage].x - pilot.p.x;
            float aim = clamp(dx * .061f, -.22f, .22f);
            auto &car = pilot.ride();
            float error = aim - car.a - .154f * car.steer;
            held['W'] = car.kmh() < 95;
            held['A'] = error < -.009f;
            held['D'] = error > .009f;
            pilot.tick(1.f / 120);
        }
        held['W'] = held['A'] = held['D'] = false;
        traffic = originalTraffic;
        check(pilot.completed == 1 && pilot.bridgeRecord > 0 && pilot.money == 4100,
              "Sprint contínuo com direção e acelerador");
    }
    t.useGear();
    check(t.cells == 15 && t.heat == 1, "Pulso e alerta");
    for (int i = 0; i < 6; i++) {
        t.p = {-16, shops[i].z};
        check(t.nearby() == i, "Loja " + shops[i].name);
    }
    car.v = P(0);
    car.drive(.1, -1, 0, false, 0);
    check(car.speed() < 0, "Marcha a ré");
    Game walk;
    walk.init();
    walk.saving = false;
    auto advance = [&]() {
        for (int i = 0; i < 75; i++)
            walk.tick(1.f / 120);
    };
    auto press = [&](char key) {
        tap[int(key)] = true;
        walk.interaction();
        tap[int(key)] = false;
        advance();
    };
    walk.p = {14.5, -4};
    press('V');
    check(walk.restOnBench && seated > .97f, "Banco e pose sentada");
    press('V');
    held['Z'] = true;
    advance();
    check(crouch > .97f && seated == 0, "Agachar e levantar do banco");
    held['Z'] = false;
    press('J');
    check(phone > .97f && crouch == 0, "Celular");
    press('I');
    check(phone == 0 && weaponPose > .97f && inspect > .5f, "Inspeção do dispositivo");
    press('X');
    walk.p = {36, -55};
    advance();
    check(swim > .98f && weaponPose == 0, "Natação e guardar");
    walk.p = {36, -100};
    advance();
    check(swim == 0 && surface(walk.p) > .4, "Sair da água no pontão");
    check(surface({16.1, -109}) < surface({17.5, -109}) && surface({17.5, -109}) < surface({19.5, -109}),
          "Altura dos degraus");
    walk.p = walk.cars[16].p + P(.78f, .1f);
    press('F');
    check(walk.driving == 16 && walk.ride().kind == 12, "Montar na moto");
    held['W'] = true;
    advance();
    held['W'] = false;
    check(walk.ride().kmh() > 15, "Acelerar a moto");
    for (int kind = 7; kind < 12; kind++) {
        auto vehicle = makeCar(kind, {0, 0});
        for (int k = 0; k < 85; k++)
            vehicle.drive(.01, 1, .2, false, 0);
        check(vehicle.speed() > 2 && vehicle.a > 0 && vehicle.fuel < 100,
              vehicle.spec().name + " em movimento");
    }
    check(!walk.parse("VC4 incompleto"), "Recusar save incompleto");
    check(abs(swell(72, 2, .2) - swell(72, 2, 1.2)) > .001, "Onda varia com o tempo");
    Game deliveryTest;
    deliveryTest.init();
    deliveryTest.saving = false;
    deliveryTest.startJob(ferry);
    auto balance = deliveryTest.money;
    deliveryTest.p = jobs[ferry].route[1];
    deliveryTest.tick(.01f);
    check(deliveryTest.stage == 0 && !deliveryTest.handoff(), "Pedido fora de ordem não avança");
    for (P target : jobs[ferry].route) {
        deliveryTest.p = target;
        deliveryTest.driving = 0;
        check(!deliveryTest.handoff(), "Precisa descer do veículo");
        deliveryTest.driving = -1;
        deliveryTest.tick(.01f);
        check(deliveryTest.handoff(), "Entrega a pé na parada");
        tap['E'] = true;
        deliveryTest.interaction();
        tap['E'] = false;
    }
    check(deliveryTest.money == balance + 1200 && deliveryTest.completed == 1 && deliveryTest.job < 0,
          "Pagamento único da barca");
    deliveryTest.startJob(ferry);
    deliveryTest.timer = .01f;
    deliveryTest.tick(.02f);
    check(deliveryTest.money == balance + 1200 && deliveryTest.job < 0, "Tempo esgotado sem recompensa");
    return errors;
}
