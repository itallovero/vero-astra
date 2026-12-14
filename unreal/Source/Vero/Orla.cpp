#include "Orla.h"
#include "OrlaCar.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraTypes.h"
#include "Components/CapsuleComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/DirectionalLight.h"
#include "Engine/PointLight.h"
#include "Components/PointLightComponent.h"
#include "Engine/ExponentialHeightFog.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/CommandLine.h"
#include "Misc/Paths.h"
#include "HAL/FileManager.h"
#include "HAL/PlatformMemory.h"
#include "HAL/PlatformTime.h"
#include "HAL/PlatformMisc.h"
#include "Misc/FileHelper.h"
#include "Misc/DateTime.h"
#include "UnrealClient.h"

AOrlaMode::AOrlaMode() {
    DefaultPawnClass = AViajante::StaticClass();
    HUDClass = AOrlaHUD::StaticClass();
}
AViajante::AViajante() {
    PrimaryActorTick.bCanEverTick = true;
    bUseControllerRotationYaw = false;
    GetCapsuleComponent()->InitCapsuleSize(32, 94);
    GetMesh()->SetRelativeLocation(FVector(0, 0, -94));
    GetMesh()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    auto *Move = GetCharacterMovement();
    Move->GetNavAgentPropertiesRef().bCanCrouch = true;
    Move->bOrientRotationToMovement = true;
    Move->RotationRate = FRotator(0, 495, 0);
    Move->JumpZVelocity = 436;
    Move->MaxStepHeight = 36;
}
static constexpr auto Slot = TEXT("AstraOrlaUE_01");
void AViajante::BeginPlay() {
    Super::BeginPlay();
    if (auto *PC = Cast<APlayerController>(Controller)) {
        PC->SetInputMode(FInputModeGameOnly());
        PC->bShowMouseCursor = false;
    }
    // Each figure uses its own skeleton and animation imported together from one FBX.
    USkeletalMesh *CastMeshes[7] = {};
    UAnimSequence *Clips[7] = {};
    for (int32 Role = 0; Role < 7; Role++) {
        CastMeshes[Role] = LoadObject<USkeletalMesh>(
            nullptr, *FString::Printf(TEXT("/Game/Orla/Mesh/Morador%d.Morador%d"), Role, Role));
        Clips[Role] = LoadObject<UAnimSequence>(
            nullptr, *FString::Printf(TEXT("/Game/Orla/Mesh/Movimento%d.Movimento%d"), Role, Role));
        ensureAlwaysMsgf(CastMeshes[Role] && Clips[Role], TEXT("Falta o morador %d"), Role);
    }
    auto *Skin = CastMeshes[0];
    Motion = Clips[0];
    if (!Skin || !Motion) {
        Skin = LoadObject<USkeletalMesh>(nullptr, TEXT("/Game/Orla/Mesh/Viajante.Viajante"));
        Motion = LoadObject<UAnimSequence>(nullptr, TEXT("/Game/Orla/Mesh/Movimento.Movimento"));
    }
    ensureAlwaysMsgf(Skin && Motion, TEXT("Falta o conjunto de animação da Orla"));
    GetMesh()->SetSkeletalMesh(Skin);
    GetMesh()->SetAnimationMode(EAnimationMode::AnimationSingleNode);
    if (Motion)
        GetMesh()->SetAnimation(Motion);
    for (int i = 0; i < 21; ++i) {
        auto *Walker = NewObject<USkeletalMeshComponent>(this);
        Walker->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Walker->SetAbsolute(true, true, true);
        const int32 Role = 1 + i % 6;
        const bool Fitted = CastMeshes[Role] && Clips[Role];
        Walker->SetSkeletalMesh(Fitted ? CastMeshes[Role] : Skin);
        Walker->RegisterComponent();
        Walker->SetAnimationMode(EAnimationMode::AnimationSingleNode);
        if (Fitted)
            Walker->SetAnimation(Clips[Role]);
        else if (Motion)
            Walker->SetAnimation(Motion);
        Walker->SetWorldScale3D(FVector(.92 + (i % 6) * .028));
        auto Dye = [Walker](FName Material, FLinearColor Color) {
            int Index = Walker->GetMaterialIndex(Material);
            if (Index != INDEX_NONE)
                if (auto *MID = Walker->CreateDynamicMaterialInstance(Index))
                    MID->SetVectorParameterValue(TEXT("Tint"), Color);
        };
        if (i >= 6) {
            const FName Shirts[] = {TEXT("L15"), TEXT("L11"), TEXT("L14"),
                                    TEXT("L12"), TEXT("L17"), TEXT("L10")};
            Dye(Shirts[Role - 1], FLinearColor::MakeFromHSV8(uint8(i * 37), 95, 247));
        }
        Crowd.Add(Walker);
    }
    for (TActorIterator<ADirectionalLight> It(GetWorld()); It; ++It) {
        if (It->ActorHasTag(TEXT("Moon")))
            Moon = *It;
        else
            Sun = *It;
    }
    for (TActorIterator<AStaticMeshActor> It(GetWorld()); It; ++It) {
        UStaticMeshComponent *Mesh = It->GetStaticMeshComponent();
        if (!Mesh || !Mesh->GetStaticMesh())
            continue;
        const FName Id = Mesh->GetStaticMesh()->GetFName();
        if (Id == TEXT("Roda"))
            Wheel = Mesh;
        if (Id == TEXT("Cabine"))
            Cabins.Add(Mesh);
        if (Id == TEXT("Coqueiro"))
            Palms.Add(Mesh);
        if (Id != TEXT("Avenida") && Id != TEXT("Contorno") && Id != TEXT("Calcada"))
            continue;
        for (FName Name : {FName("Asphalt"), FName("Concrete"), FName("Basalt"), FName("Ceramic"),
                           FName("Lava"), FName("Calcario")}) {
            int Index = Mesh->GetMaterialIndex(Name);
            if (Index != INDEX_NONE)
                if (auto *Mid = Mesh->CreateDynamicMaterialInstance(Index))
                    Pavement.Add(Mid);
        }
    }
    if (Wheel) {
        for (const auto &Cabin : Cabins)
            Pivots.Add(Cabin->GetComponentLocation() - Wheel->GetComponentLocation());
    }
    for (TActorIterator<APointLight> It(GetWorld()); It; ++It) {
        if (It->ActorHasTag(TEXT("OrlaNight")))
            if (auto *Lamp = It->FindComponentByClass<UPointLightComponent>())
                NightLights.Add(Lamp);
    }
    for (TActorIterator<AExponentialHeightFog> It(GetWorld()); It; ++It) {
        Fog = It->GetComponent();
        break;
    }
    Record = Cast<UOrlaSave>(UGameplayStatics::LoadGameFromSlot(Slot, 0));
    if (FParse::Param(FCommandLine::Get(), TEXT("OrlaCapture"))) {
        Record = nullptr;
        CapturePath = FPaths::ConvertRelativePathToFull(FPaths::ProjectSavedDir() / TEXT("Orla") /
                                                        FDateTime::UtcNow().ToString(TEXT("%Y%m%d-%H%M%S")));
        IFileManager::Get().MakeDirectory(*CapturePath, true);
        Samples = TEXT("scene,frame_ms,km_h,width,height,preset,scale,ram_mib,limit,vsync\n");
        Quality[13] = 0;
    }
    if (!Record)
        Record = NewObject<UOrlaSave>(this);
    State.cash = Record->Cash;
    State.owned = Record->Owned;
    State.paint = Record->Paint;
    State.kits = Record->Kits;
    Time = Record->Clock;
    for (int i = 0; i < 10; ++i) {
        const bool Traffic = i >= 4;
        FVector At(-4920, 604, 63);
        float Heading = 0;
        if (i > 0 && !Traffic) {
            At = FVector(-3300 + (i - 1) * 900, -570, 54);
            Heading = 180;
        }
        if (Traffic) {
            At = FVector(-10700 + (i - 4) * 2650, i % 2 ? 218 : -218, 66);
            Heading = i % 2 ? 0 : 180;
        }
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto *VehicleActor = GetWorld()->SpawnActor<AOrlaCar>(At, FRotator(0, Heading, 0), Params);
        VehicleActor->Configure(Traffic ? (i % 4) : i, Traffic);
        if (!Traffic && Record->Wear.Num() == 20) {
            for (int j = 0; j < 5; j++)
                VehicleActor->Damage[j] = Record->Wear[5 * i + j];
            if (Record->Parked.IsValidIndex(i) && !Record->Parked[i].ContainsNaN())
                VehicleActor->SetActorTransform(Record->Parked[i], false, nullptr,
                                                ETeleportType::TeleportPhysics);
        }
        Cars.Add(VehicleActor);
    }
    for (int i = 0; i < Record->Scuffs.Num() && Record->ScuffCar.IsValidIndex(i); ++i) {
        int Id = Record->ScuffCar[i];
        if (Id >= 0 && Id < 4)
            Cars[Id]->ApplyMark(Record->Scuffs[i]);
    }
    // Separate, non-drivable showroom examples. Origin at the chassis centre.
    auto DisplayCar = [this](int Model, FVector Point, float Rotation) {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        auto *Show = GetWorld()->SpawnActor<AOrlaCar>(Point, FRotator(0, Rotation, 0), Params);
        Show->Configure(Model);
        Show->DisplayOnly();
    };
    DisplayCar(3, FVector(-3151, -1825, 72), 68);
    DisplayCar(1, FVector(-2049, -1825, 72), 112);
    DisplayCar(0, FVector(-5753, -1810, 98), 90);
    if (State.paint)
        Cars[0]->Respray(FLinearColor::MakeFromHSV8(State.paint, 148, 234));
    Settings();
    Say(TEXT("Orla do Sol   /   F entrar   C câmera   G gráficos"));
}
void AViajante::Save() {
    if (!Record || Cars.Num() < 4 || FParse::Param(FCommandLine::Get(), TEXT("OrlaCapture")))
        return;
    Record->Cash = State.cash;
    Record->Owned = State.owned;
    Record->Kits = State.kits;
    Record->Paint = State.paint;
    Record->Clock = Time;
    Record->Wear.Reset();
    Record->Parked.Reset();
    Record->Scuffs.Reset();
    Record->ScuffCar.Reset();
    for (int i = 0; i < 4; i++) {
        if (!IsValid(Cars[i]))
            return;
        for (auto Wear : Cars[i]->Damage)
            Record->Wear.Add(Wear);
        Record->Parked.Add(Cars[i]->GetActorTransform());
        for (const FTransform &Local : Cars[i]->Marks()) {
            Record->Scuffs.Add(Local);
            Record->ScuffCar.Add(i);
        }
    }
    if (!UGameplayStatics::SaveGameToSlot(Record, Slot, 0))
        Say(TEXT("Falha ao salvar progresso"));
}
void AViajante::EndPlay(const EEndPlayReason::Type Reason) {
    Save();
    Super::EndPlay(Reason);
}
void AViajante::Say(const FString &Text) {
    Notice = Text;
    NoticeTime = 3.3f;
}
void AViajante::Pose(USkeletalMeshComponent *Mesh, int Stance, float Position) {
    if (Motion)
        Mesh->SetPosition(Stance + FMath::Clamp(Position, .035f, .998f), false);
}
void AViajante::People(float Dt) {
    float T = GetWorld()->GetTimeSeconds();
    for (int i = 0; i < Crowd.Num(); ++i) {
        auto *Walker = Crowd[i].Get();
        if (!Walker->IsVisible())
            continue;
        if (i >= 18) {
            const auto &Spot = Orla::FerryRoute[i - 18];
            FVector StaffPoint(Spot.x + (i == 20 ? 78. : 0.), Spot.y + (i == 20 ? 115. : 245.),
                               i == 20 ? 36. : 8.);
            FVector Toward = GetActorLocation() - StaffPoint;
            float Facing = Toward.Size2D() < 450. ? Toward.Rotation().Yaw : -90.f;
            Walker->SetWorldLocationAndRotation(StaffPoint, FRotator(0, Facing, 0));
            Pose(Walker, 0, FMath::Fmod(.55f * T + i * .2f, 1.f));
            continue;
        }
        bool Staff = i < 2;
        const auto Step = Orla::Stroll(Staff ? 0 : i - 2, T);
        FVector At = Staff ? FVector(i == 0 ? -5200 : -2600, -2480, 12) : FVector(Step.x, Step.y, 13);
        Walker->SetWorldLocationAndRotation(At, FRotator(0, Staff ? 90. : Step.yaw, 0));
        Pose(Walker, Staff ? 0 : 1, FMath::Fmod(T * (Staff ? .55f : 1.02f + i * .021f) + i * .4f, 1.f));
    }
    float Speed = GetVelocity().Size2D();
    int Stance = Inside ? 3 : bIsCrouched ? 4 : Speed > 378 ? 2 : Speed > 6 ? 1 : 0;
    Phase = FMath::Fmod(Phase + Dt * (Stance == 2 ? 1.93f : Stance == 1 ? 1.36f : .68f), 1.f);
    Pose(GetMesh(), Stance, Phase);
    GetMesh()->SetVisibility(!First || Lookout);
}
void AViajante::Vehicle(float Dt, APlayerController *PC) {
    auto Axis = [PC](FKey A, FKey B) { return float(PC->IsInputKeyDown(A)) - float(PC->IsInputKeyDown(B)); };
    const bool Interact = PC->WasInputKeyJustPressed(EKeys::F);
    if (!Car) {
        float Distance = 365;
        AOrlaCar *Closest = nullptr;
        for (auto &Test : Cars) {
            float D = FVector::Dist(GetActorLocation(), Test->GetActorLocation());
            if (!Test->Auto && D < Distance && Test->Speed() < 6) {
                Closest = Test.Get();
                Distance = D;
            }
        }
        if (Closest) {
            Prompt = TEXT("[F]  Entrar");
            if (Interact) {
                Car = Closest;
                Car->DoorTarget = 1;
                DoorTimer = .72f;
                Leaving = false;
                GetCharacterMovement()->StopMovementImmediately();
                GetCharacterMovement()->DisableMovement();
                SetActorEnableCollision(false);
            }
        }
    } else if (Interact && Inside && DoorTimer <= 0 && Car->Speed() < 5) {
        FCollisionQueryParams Q(SCENE_QUERY_STAT(Exit), false, this);
        Q.AddIgnoredActor(Car);
        FVector Spot = Car->GetActorLocation() - Car->GetActorRightVector() * 169 + FVector(0, 0, 67);
        if (GetWorld()->OverlapBlockingTestByChannel(Spot, FQuat::Identity, ECC_Pawn,
                                                     FCollisionShape::MakeCapsule(34, 92), Q)) {
            Say(TEXT("Saída bloqueada"));
            return;
        }
        Leaving = true;
        DoorTimer = .66f;
        Car->DoorTarget = 1;
    }
    if (Car) {
        if (DoorTimer > 0) {
            DoorTimer -= Dt;
            if (DoorTimer <= 0) {
                Car->DoorTarget = 0;
                if (Leaving) {
                    SetActorLocation(Car->GetActorLocation() - Car->GetActorRightVector() * 169 +
                                     FVector(0, 0, 67));
                    SetActorEnableCollision(true);
                    GetCharacterMovement()->SetMovementMode(MOVE_Walking);
                    Car->Occupied = false;
                    Inside = false;
                    Car = nullptr;
                    Save();
                    return;
                }
                Inside = true;
                Car->Occupied = true;
                Yaw = Car->GetActorRotation().Yaw;
                if (!(State.owned & (1 << Car->Model)))
                    State.heat = 2;
            }
        }
        if (Inside) {
            SetActorLocationAndRotation(Car->Seat() - Car->GetActorUpVector() * double(Car->Model ? 17 : 22),
                                        Car->GetActorRotation());
            Car->Drive(Options || Leaving ? 0 : Axis(EKeys::W, EKeys::S),
                       Options ? 0 : Axis(EKeys::D, EKeys::A),
                       Options || Leaving || PC->IsInputKeyDown(EKeys::SpaceBar));
            if (!PC->IsInputKeyDown(EKeys::RightMouseButton))
                Yaw = FRotator::NormalizeAxis(
                    Yaw + FMath::FindDeltaAngleDegrees(Yaw, float(Car->GetActorRotation().Yaw)) *
                              FMath::Min(1.f, Dt * 5));
            if (Car->Speed() < 5)
                Prompt = TEXT("[F]  Sair");
        }
    } else if (!Options) {
        FRotator Aim(0, Yaw, 0);
        GetCharacterMovement()->MaxWalkSpeed = PC->IsInputKeyDown(EKeys::LeftShift) ? 558 : 207;
        AddMovementInput(Aim.Vector(), Axis(EKeys::W, EKeys::S));
        AddMovementInput(Aim.RotateVector(FVector::RightVector), Axis(EKeys::D, EKeys::A));
        if (PC->WasInputKeyJustPressed(EKeys::SpaceBar))
            Jump();
        if (PC->WasInputKeyJustPressed(EKeys::LeftControl)) {
            if (bIsCrouched)
                UnCrouch();
            else
                Crouch();
        }
    }
    if (PC->WasInputKeyJustPressed(EKeys::R))
        (Car ? Car.Get() : Cars[0].Get())->Restore();
}
void AViajante::Interaction(APlayerController *PC) {
    FVector Here = Inside ? Car->GetActorLocation() : GetActorLocation();
    bool Garage = FVector::Dist2D(Here, FVector(-5200, -1650, 0)) < 865;
    bool Shop = FVector::Dist2D(Here, FVector(-2600, -1650, 0)) < 865;
    if (PC->WasInputKeyJustPressed(EKeys::M)) {
        if (State.FerryActive()) {
            State.job = 0;
            State.remaining = 0;
            Say(TEXT("Última barca cancelada"));
        } else if (State.StartFerry()) {
            Say(TEXT("Lia   /   Passe nos dois quiosques e encontre Davi no píer."));
        } else
            Say(TEXT("Conclua a entrega da oficina antes de começar."));
    }
    bool FerryStop = State.FerryActive() && State.Range(Here.X, Here.Y) <= 265.;
    if (FerryStop) {
        Prompt = Inside           ? TEXT("Desça do carro")
                 : State.job == 3 ? TEXT("[E]  Retirar o pedido")
                 : State.job == 4 ? TEXT("[E]  Buscar o gelo")
                                  : TEXT("[E]  Entregar à tripulação");
        if (PC->WasInputKeyJustPressed(EKeys::E) && State.Exchange(Here.X, Here.Y, Inside)) {
            if (!State.job)
                Save();
            Say(State.job == 4   ? TEXT("Lia   /   O gelo fica no segundo quiosque.")
                : State.job == 5 ? TEXT("Lia   /   Davi espera no píer.")
                                 : TEXT("Davi   /   Chegou a tempo!  + $1200"));
        }
    }
    if (Garage)
        Prompt = TEXT("[E]  Entrega    [T]  Reparar $180    [P]  Cor $90");
    if (Shop)
        Prompt = TEXT("[1 / 2 / 3]  Comprar GT $2200    [E]  Coletar");
    if ((Garage || Shop) && PC->WasInputKeyJustPressed(EKeys::E) && State.Delivery(Shop, Garage, Inside))
        Say(State.job == 1   ? TEXT("Busque a encomenda na Vero Motors")
            : State.job == 2 ? TEXT("Volte para a oficina")
                             : TEXT("Entrega concluída   + $850"));
    if (Garage && Inside && PC->WasInputKeyJustPressed(EKeys::T) && State.Spend(180)) {
        Car->Repair();
        Say(TEXT("Revisão concluída"));
    }
    if (Garage && Inside && Car->Model == 0 && PC->WasInputKeyJustPressed(EKeys::P) && State.Spend(90)) {
        State.paint = 1 + (State.paint + 42) % 254;
        Car->Respray(FLinearColor::MakeFromHSV8(State.paint, 148, 234));
    }
    if (Shop && !PC->IsInputKeyDown(EKeys::Q)) {
        int Id = PC->WasInputKeyJustPressed(EKeys::One)     ? 1
                 : PC->WasInputKeyJustPressed(EKeys::Two)   ? 2
                 : PC->WasInputKeyJustPressed(EKeys::Three) ? 3
                                                            : 0;
        if (Id)
            Say(State.Buy(Id) ? TEXT("GT adquirido") : TEXT("Saldo insuficiente ou já adquirido"));
    }
    if (!Inside && PC->WasInputKeyJustPressed(EKeys::E) && !Garage && !Shop && !FerryStop) {
        for (auto &Person : Crowd)
            if (Person->IsVisible() && FVector::Dist(Person->GetComponentLocation(), Here) < 225) {
                Say(TEXT("A garagem fica ao sul da Vero Motors. Tem serviço por lá."));
                break;
            }
    }
    Radial = PC->IsInputKeyDown(EKeys::Q);
    if (Radial) {
        if (PC->WasInputKeyJustPressed(EKeys::One))
            Item = 0;
        if (PC->WasInputKeyJustPressed(EKeys::Two))
            Item = 1;
        if (PC->WasInputKeyJustPressed(EKeys::Three))
            Item = 2;
    }
    if (PC->WasInputKeyJustPressed(EKeys::LeftMouseButton) && !Radial) {
        if (Item == 0 && State.kits && Inside) {
            --State.kits;
            Car->Repair();
            Say(TEXT("Kit aplicado"));
        }
        if (Item == 1)
            Say(TEXT("Rota   /   Oficina ao sul   •   Loja ao norte"));
        if (Item == 2) {
            Save();
            Say(TEXT("Progresso local"));
        }
    }
}
void AViajante::Climate(float Dt) {
    Time = FMath::Fmod(Time + Dt / 210.f, 24.f);
    Weather = FMath::FInterpTo(Weather, Raining ? 1.f : 0.f, Dt, .68f);
    if (Wheel) {
        // Rotate the suspension points, keeping the floor in each cabin level.
        const FRotator Roll(0., 0., Orla::WheelRoll(GetWorld()->GetTimeSeconds()));
        Wheel->SetWorldRotation(Roll);
        for (int32 i = 0; i < Cabins.Num(); ++i)
            Cabins[i]->SetWorldLocation(Wheel->GetComponentLocation() + Roll.RotateVector(Pivots[i]));
    }
    const float Night = static_cast<float>(Orla::StreetLight(Time, Weather));
    for (auto &Light : NightLights)
        Light->SetIntensity(3600.f * Night);
    if (Sun) {
        const float A = (Time - 6) * 15;
        Sun->SetActorRotation(FRotator(-A, 23, 0));
        const float Warm =
            FMath::Clamp(1.f - 2.45f * float(Orla::Daylight(Time)), 0.f, 1.f) * (1.f - Weather);
        Sun->GetLightComponent()->SetLightColor(FLinearColor(1.f, 1.f - .28f * Warm, 1.f - .54f * Warm));
        Sun->GetLightComponent()->SetIntensity(
            95000.f * FMath::Clamp(float(Orla::Daylight(Time)) * 3.f, 0.f, 1.f) * (1 - .71f * Weather));
    }
    if (Moon) {
        Moon->SetActorRotation(FRotator(180 - (Time - 6) * 15, 23, 0));
        Moon->GetLightComponent()->SetIntensity(.38f *
                                                FMath::Clamp(float(-Orla::Daylight(Time)) * 4.f, 0.f, 1.f));
    }
    if (Fog)
        Fog->SetFogDensity(.014f + .093f * Weather);
    for (auto &V : Cars) {
        V->Rain = Weather;
        V->Dusk = Night;
    }
    for (auto &Mid : Pavement)
        Mid->SetScalarParameterValue(TEXT("Wet"), Weather);
}
void AViajante::Tick(float Dt) {
    Super::Tick(Dt);
    auto *PC = Cast<APlayerController>(Controller);
    if (!PC || Cars.IsEmpty())
        return;
    Prompt.Empty();
    NoticeTime -= Dt;
    float X = 0, Y = 0;
    PC->GetInputMouseDelta(X, Y);
    if (PC->WasInputKeyJustPressed(EKeys::H) && CapturePath.IsEmpty())
        CleanView = !CleanView;
    if (PC->WasInputKeyJustPressed(EKeys::G))
        Options = !Options;
    if (Options) {
        if (PC->WasInputKeyJustPressed(EKeys::Down))
            Row = (Row + 1) % Count;
        if (PC->WasInputKeyJustPressed(EKeys::Up))
            Row = (Row + Count - 1) % Count;
        if (PC->WasInputKeyJustPressed(EKeys::Left))
            Adjust(-1);
        if (PC->WasInputKeyJustPressed(EKeys::Right))
            Adjust(1);
    } else {
        const bool AtPier = !Car && Wheel && GetCharacterMovement()->IsMovingOnGround() &&
                            FVector::Dist2D(GetActorLocation(), FVector(2000, 4270, 36)) < 355.;
        if (PC->WasInputKeyJustPressed(EKeys::V) && (Lookout || AtPier)) {
            Lookout = !Lookout;
            Radial = false;
            LookYaw = -138.f;
            LookPitch = -18.f;
            GetCharacterMovement()->StopMovementImmediately();
        }
        if (Lookout) {
            LookYaw += X * .17f;
            LookPitch = FMath::Clamp(LookPitch + Y * .16f, -80.f, 42.f);
            Prompt = TEXT("[V]  Voltar ao píer     Mouse   Olhar");
        } else {
            Yaw += X * .20f;
            Pitch = FMath::Clamp(Pitch + Y * .18f, -76.f, 54.f);
            if (PC->WasInputKeyJustPressed(EKeys::C))
                First = !First;
            if (AtPier)
                Prompt = TEXT("[V]  Vista da roda-gigante");
        }
        if (PC->WasInputKeyJustPressed(EKeys::B))
            Time = FMath::Fmod(Time + 3.f, 24.f);
        if (PC->WasInputKeyJustPressed(EKeys::N))
            Raining = !Raining;
        if (PC->WasInputKeyJustPressed(EKeys::F5)) {
            Save();
            Say(TEXT("Partida local"));
        }
        if (!Lookout)
            Interaction(PC);
    }
    if (!Lookout)
        Vehicle(Dt, PC);
    People(Dt);
    Climate(Dt);
    const bool Delivering = State.FerryActive();
    State.Update(Dt);
    if (Delivering && !State.job)
        Say(TEXT("A barca já saiu. M para tentar de novo."));
    if (!Car && (GetActorLocation().Z < -147 || GetActorLocation().X < -16410 ||
                 GetActorLocation().X > 9410 || GetActorLocation().Y < -8150))
        SetActorLocation(FVector(-5115, 832, 114));
    Autosave += Dt;
    if (Autosave > 35) {
        Save();
        Autosave = 0;
    }
    Capture(Dt);
}
void AViajante::CalcCamera(float Dt, FMinimalViewInfo &View) {
    if (Lookout && Wheel) {
        View.FOV = 72.f;
        View.Rotation = FRotator(LookPitch, LookYaw, 0);
        View.Location = Wheel->GetComponentLocation() + FVector(-235, 0, 1130);
        return;
    }
    View.FOV = Quality[12];
    View.Rotation = FRotator(Pitch, Yaw, 0);
    FVector Origin = Inside && Car ? Car->Seat() : GetActorLocation() + FVector(0, 0, bIsCrouched ? 42 : 68);
    if (First) {
        View.Location = Origin;
        return;
    }
    Origin.Z += Inside ? 52 : 8;
    FVector Desired = Origin - View.Rotation.Vector() * (Inside ? 573 : 341) +
                      View.Rotation.RotateVector(FVector(0, Inside ? 0 : 52, 0));
    FHitResult Hit;
    FCollisionQueryParams Q(SCENE_QUERY_STAT(OrlaCamera), true, this);
    if (Car)
        Q.AddIgnoredActor(Car);
    View.Location = GetWorld()->SweepSingleByChannel(Hit, Origin, Desired, FQuat::Identity, ECC_Camera,
                                                     FCollisionShape::MakeSphere(12), Q)
                        ? Hit.Location
                        : Desired;
}
void AViajante::Capture(float Dt) {
    if (CapturePath.IsEmpty() || Stage >= 8)
        return;
    // Do not move the camera until the screenshot request has left the viewport.
    if (AwaitPhoto) {
        if (FScreenshotRequest::IsScreenshotRequested())
            return;
        ++Stage;
        AwaitPhoto = false;
        ExposureTime = 0;
        PreviousTick = 0;
        if (Stage == 8) {
            bool Ok = FFileHelper::SaveStringToFile(Samples, *(CapturePath / TEXT("frames.csv")),
                                                    FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
            Say(Ok ? TEXT("Percurso salvo em Saved/Orla") : TEXT("Falha ao gravar o percurso"));
            if (Ok)
                UE_LOG(LogTemp, Display, TEXT("ORLA_CAPTURE_END %s"), *CapturePath);
            if (FParse::Param(FCommandLine::Get(), TEXT("OrlaCaptureExit")) && !GIsEditor)
                FPlatformMisc::RequestExit(false);
            return;
        }
        if (Stage == 1) {
            Yaw = -134;
            Pitch = -8;
            SetActorLocation(FVector(-4620, 818, 120));
        }
        if (Stage == 2) {
            Yaw = -96;
            SetActorLocation(FVector(-2600, -870, 120));
        }
        if (Stage == 3) {
            Yaw = 47;
            Pitch = 13;
            SetActorLocation(FVector(-270, 2390, 108));
        }
        if (Stage == 4) {
            Yaw = -86;
            Pitch = -8;
            SetActorLocation(FVector(-5200, -800, 120));
        }
        if (Stage == 5) {
            Yaw = 0;
            Time = 22;
            Raining = true;
            SetActorLocation(FVector(-6900, 905, 120));
        }
        if (Stage == 6) {
            Time = 10;
            Raining = false;
            First = true;
            Pitch = -3;
            Car = Cars[0];
            Inside = true;
            Car->Occupied = true;
            GetCharacterMovement()->DisableMovement();
            SetActorEnableCollision(false);
        }
        if (Stage == 7) {
            First = false;
            Pitch = -12;
            Time = 17.5f;
        }
    }
    if (Stage == 7 && Car)
        Car->Drive(ExposureTime < 3.2f ? .62f : 0, 0, ExposureTime >= 3.2f);
    double Now = FPlatformTime::Seconds();
    ExposureTime += Dt;
    if (PreviousTick > 0 && ExposureTime >= 3.f) {
        int32 W = 0, H = 0;
        if (auto *PC = Cast<APlayerController>(Controller))
            PC->GetViewportSize(W, H);
        const double Memory = double(FPlatformMemory::GetStats().UsedPhysical) / 1048576.;
        Samples += FString::Printf(TEXT("%d,%.6f,%.3f,%d,%d,%d,%d,%.1f,%d,%d\n"), Stage,
                                   1000. * (Now - PreviousTick), Inside && Car ? Car->Speed() : 0.f, W, H,
                                   Quality[0], Quality[15], Memory, Quality[13], Quality[14]);
    }
    PreviousTick = Now;
    if (ExposureTime >= 8.f && !FScreenshotRequest::IsScreenshotRequested()) {
        FScreenshotRequest::RequestScreenshot(CapturePath / FString::Printf(TEXT("Orla_%02d.png"), Stage),
                                              true, false);
        AwaitPhoto = true;
    }
}
