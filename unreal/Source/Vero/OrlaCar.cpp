#include "OrlaCar.h"
#include "Ride.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/AudioComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Sound/SoundWave.h"

static UStaticMesh *CarPart(const FString &Id) {
    return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Orla/Mesh/%s.%s"), *Id, *Id));
}
static void SetTint(UMeshComponent *Part, FName Slot, FLinearColor Color) {
    int32 Index = Part->GetMaterialIndex(Slot);
    if (Index == INDEX_NONE)
        return;
    UMaterialInstanceDynamic *Mat = Cast<UMaterialInstanceDynamic>(Part->GetMaterial(Index));
    if (!Mat)
        Mat = Part->CreateDynamicMaterialInstance(Index);
    if (Mat)
        Mat->SetVectorParameterValue(TEXT("Tint"), Color);
}
AOrlaCar::AOrlaCar() {
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.TickGroup = TG_PrePhysics;
    Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Chassis"));
    SetRootComponent(Hull);
    Hull->SetBoxExtent(FVector(174, 76, 34));
    Hull->SetCollisionProfileName(TEXT("PhysicsActor"));
    Hull->SetNotifyRigidBodyCollision(true);
    Hull->SetUseCCD(true);
    auto Panel = [this](FName Id) {
        auto *Part = CreateDefaultSubobject<UStaticMeshComponent>(Id);
        Part->SetupAttachment(Hull);
        Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        return Part;
    };
    Body = Panel(TEXT("Body"));
    Steering = Panel(TEXT("Wheel"));
    for (int i = 0; i < 4; ++i)
        Wheels.Add(Panel(*FString::Printf(TEXT("Rim%d"), i)));
    for (int i = 0; i < 2; ++i) {
        Doors.Add(Panel(*FString::Printf(TEXT("Door%d"), i)));
        auto *Lamp = CreateDefaultSubobject<USpotLightComponent>(*FString::Printf(TEXT("Lamp%d"), i));
        Lamp->SetupAttachment(Hull);
        Lamp->SetIntensity(0.f);
        Lamp->SetLightColor(FLinearColor(1.f, .89f, .73f));
        Lamp->SetOuterConeAngle(28);
        Lamp->SetAttenuationRadius(3150);
        Lamp->SetCastShadows(false);
        Lamp->SetRelativeRotation(FRotator(-6, 0, 0));
        Lights.Add(Lamp);
    }
    EngineAudio = CreateDefaultSubobject<UAudioComponent>(TEXT("Motor"));
    EngineAudio->SetupAttachment(Hull);
    EngineAudio->bAutoActivate = false;
}
void AOrlaCar::Configure(int32 ModelId, bool Traffic) {
    Model = ModelId;
    Auto = Traffic;
    Height = Model ? 48 : 57;
    Home = GetActorTransform();
    Home.SetTranslation(FVector(Home.GetLocation().X, Home.GetLocation().Y, Height + 6));
    FString Id = Model ? TEXT("GT") : TEXT("Uno");
    Hull->SetBoxExtent(Model ? FVector(209, 97, 32) : FVector(174, 76, 34));
    Body->SetStaticMesh(CarPart(Id));
    Body->SetRelativeLocation(FVector(0, 0, -Height));
    Steering->SetStaticMesh(CarPart(Id + TEXT("Steer")));
    Steering->SetRelativeLocation((Model ? FVector(93, 0, 64) : FVector(27, -35.4, 85)) -
                                  FVector(0, 0, Height));
    for (int i = 0; i < 2; ++i) {
        int s = i ? 1 : -1;
        Doors[i]->SetStaticMesh(CarPart(Id + (i ? TEXT("DoorR") : TEXT("DoorL"))));
        Doors[i]->SetRelativeLocation((Model ? FVector(100, 109 * s, 64) : FVector(74.7, 75.7 * s, 82)) -
                                      FVector(0, 0, Height));
        Lights[i]->SetRelativeLocation(
            FVector(Model ? 212 : 184, s * (Model ? 77 : 49), (Model ? 53 : 72) - Height));
    }
    for (auto *Wheel : {Wheels[0].Get(), Wheels[1].Get(), Wheels[2].Get(), Wheels[3].Get()})
        Wheel->SetStaticMesh(CarPart(Id + TEXT("Wheel")));
    if (Model)
        Respray(Model == 1   ? FLinearColor(1, .175, .014)
                : Model == 2 ? FLinearColor(.87, .011, .025)
                             : FLinearColor(.019, .091, .81));
    if (auto *Sound = LoadObject<USoundWave>(nullptr, TEXT("/Game/Orla/Audio/Motor.Motor")))
        EngineAudio->SetSound(Sound);
    Hull->OnComponentHit.AddDynamic(this, &AOrlaCar::Impact);
    Hull->SetSimulatePhysics(true);
    Hull->SetMassOverrideInKg(NAME_None, Orla::Fleet[Model].kg, true);
    Hull->SetCenterOfMass(FVector(4, 0, -17));
    Hull->SetAngularDamping(1.15);
    Hull->SetLinearDamping(0);
}
void AOrlaCar::Restore() {
    Hull->SetPhysicsLinearVelocity(FVector::ZeroVector);
    Hull->SetPhysicsAngularVelocityInDegrees(FVector::ZeroVector);
    SetActorTransform(Home, false, nullptr, ETeleportType::TeleportPhysics);
}
void AOrlaCar::Respray(FLinearColor Color) {
    SetTint(Body, TEXT("Enamel"), Color);
    for (auto &Panel : Doors)
        SetTint(Panel, TEXT("Enamel"), Color);
}
float AOrlaCar::Speed() const {
    return Hull->GetPhysicsLinearVelocity().Size() * .036;
}
FVector AOrlaCar::Seat() const {
    return GetActorTransform().TransformPosition((Model ? FVector(27, 0, 87) : FVector(-8, -35, 116)) -
                                                 FVector(0, 0, Height));
}
void AOrlaCar::Drive(float Throttle, float Turn, bool Brake) {
    Gas = Throttle;
    TurnInput = Turn;
    Handbrake = Brake;
}
void AOrlaCar::Tick(float Dt) {
    Super::Tick(Dt);
    Cooldown = FMath::Max(0.f, Cooldown - Dt);
    FVector P = GetActorLocation();
    if (P.X > 9410 || P.X < -16410 || P.Z < -360 || P.Y > 3250 || P.Y < -8150) {
        Restore();
        return;
    }
    if (Auto) {
        FHitResult Obstacle;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(Traffic), false, this);
        bool Blocked = GetWorld()->LineTraceSingleByChannel(Obstacle, P, P + GetActorForwardVector() * 815,
                                                            ECC_Visibility, Query);
        const auto Target = Orla::LaneGuide(P.X, P.Y, Home.GetLocation().Y > 0);
        const FVector Aim(Target.dx, Target.dy, 0);
        const float Heading =
            static_cast<float>(FVector::DotProduct(Aim.GetSafeNormal(), GetActorRightVector()));
        Drive(!Blocked && Speed() < 32 ? .28f : 0.f, FMath::Clamp(Heading * 2.1f, -1.f, 1.f), Blocked);
    } else if (!Occupied)
        Drive(0, 0, true);
    Steer = FMath::FInterpTo(Steer, TurnInput * 32 / (1 + Speed() * .015f), Dt, 9);
    Door = FMath::FInterpConstantTo(Door, DoorTarget, Dt, 2.9f);
    Doors[0]->SetRelativeRotation(FRotator(0, Door * 62, 0));
    Steering->SetRelativeRotation(FRotator(0, 0, Steer * 4));
    FVector Up = GetActorUpVector();
    float Radius = Model ? 38.4f : 29.2f;
    Spin = FMath::Fmod(
        Spin - Dt * float(FVector::DotProduct(Hull->GetPhysicsLinearVelocity(), GetActorForwardVector())) /
                   Radius * 57.29578f,
        360.f);
    for (int i = 0; i < 4; ++i) {
        bool Front = i < 2;
        int s = i % 2 ? 1 : -1;
        FVector Hub(Model ? (Front ? 149 : -131) : (Front ? 116 : -116), s * (Model ? 98 : 70.1),
                    Radius - Height);
        FVector Mount = GetActorTransform().TransformPosition(Hub) + Up * 35;
        FHitResult Hit;
        FCollisionQueryParams Query(SCENE_QUERY_STAT(Springs), true, this);
        float Delta = -13;
        if (GetWorld()->LineTraceSingleByChannel(Hit, Mount, Mount - Up * (Radius + 48), ECC_Visibility,
                                                 Query) &&
            FVector::DotProduct(Up, Hit.ImpactNormal) > .43) {
            Delta = FMath::Clamp(35.f + Radius - float(Hit.Distance), -13.f, 14.f);
            FVector Forward =
                FVector::VectorPlaneProject(GetActorForwardVector().RotateAngleAxis(Front ? Steer : 0, Up),
                                            Hit.ImpactNormal)
                    .GetSafeNormal();
            FVector Right = FVector::CrossProduct(Hit.ImpactNormal, Forward);
            FVector V = Hull->GetPhysicsLinearVelocityAtPoint(Hit.ImpactPoint) * .01;
            Orla::Load Force = Orla::Contact(Model, Delta * .01, FVector::DotProduct(V, Up),
                                             FVector::DotProduct(V, Forward), FVector::DotProduct(V, Right),
                                             Gas, Handbrake && (!Front || !Occupied), 1. - Damage[0], Rain);
            Hull->AddForceAtLocation((Up * Force.up + Forward * Force.forward + Right * Force.side) * 100,
                                     Hit.ImpactPoint);
        }
        Hub.Z += Delta;
        Wheels[i]->SetRelativeLocationAndRotation(
            Hub, FRotator(s > 0 ? -Spin : Spin, (Front ? Steer : 0) + (s > 0 ? 180 : 0), 0));
    }
    const bool Running = Occupied || Auto;
    const float Beam = Running ? FMath::Max(Dusk, Rain * .72f) : 0.f;
    if (FMath::Abs(Beam - LastLight) > .005f || (!Beam && LastLight > 0)) {
        for (const auto &Light : Lights)
            Light->SetIntensity(Beam * 17600.f);
        SetTint(Body, TEXT("Lens"), FLinearColor(1.f, .87f, .65f) * (.3f + 3.4f * Beam));
        LastLight = Beam;
    }
    const bool Slowing =
        Handbrake ||
        FVector::DotProduct(Hull->GetPhysicsLinearVelocity(), GetActorForwardVector()) * Gas < -20.;
    const float BrakeGlow = Running && Slowing ? 7.f : .4f + Beam * 1.24f;
    if (FMath::Abs(BrakeGlow - LastBrake) > .01f) {
        SetTint(Body, TEXT("Brake"), FLinearColor(1.f, .013f, .006f) * BrakeGlow);
        LastBrake = BrakeGlow;
    }
    if (Occupied && !EngineAudio->IsPlaying())
        EngineAudio->Play();
    if (!Occupied && EngineAudio->IsPlaying())
        EngineAudio->Stop();
    EngineAudio->SetPitchMultiplier(.83f + FMath::Fmod(Speed(), 56.f) / 46.f + FMath::Abs(Gas) * .35f);
    EngineAudio->SetVolumeMultiplier(.13f + .12f * FMath::Abs(Gas));
}
void AOrlaCar::Impact(UPrimitiveComponent *, AActor *Other, UPrimitiveComponent *, FVector Impulse,
                      const FHitResult &Hit) {
    if (Cooldown > 0 || !Other || Hit.ImpactNormal.Z > .66)
        return;
    float Harm = Orla::Severity(Impulse.Size() * .01, Speed() / 3.6, Orla::Fleet[Model].kg);
    if (Harm < .002f)
        return;
    Cooldown = .13f;
    FVector P = GetActorTransform().InverseTransformPosition(Hit.ImpactPoint);
    int Zone = Orla::Region(P.X * .01, P.Y * .01, (P.Z + Height) * .01);
    Damage[Zone] = FMath::Min(1.f, Damage[Zone] + Harm);
    if (Zone == 4)
        SetTint(Body, TEXT("Glass"), FLinearColor(.74, .78, .8));
    if (Scuffs.Num() >= 24)
        return;
    FVector Normal = GetActorTransform().InverseTransformVectorNoScale(-Hit.ImpactNormal);
    if (Zone == 2 || Zone == 3)
        P.Y = FMath::Sign(P.Y) * (Model ? 110 : 80);
    else if (Zone != 4)
        P.X = FMath::Sign(P.X) * (Model ? 216 : 182);
    ApplyMark(FTransform(Normal.Rotation(), P + Normal * .8, FVector(1, 1 + Harm * 4, 1 + Harm * 2)));
}
TArray<FTransform> AOrlaCar::Marks() const {
    TArray<FTransform> Out;
    for (const auto &Panel : Scuffs)
        Out.Add(Panel->GetRelativeTransform());
    return Out;
}
void AOrlaCar::ApplyMark(const FTransform &Local) {
    if (Local.ContainsNaN() || Scuffs.Num() >= 24)
        return;
    auto *Scar = NewObject<UStaticMeshComponent>(this);
    Scar->SetupAttachment(Hull);
    Scar->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    Scar->SetStaticMesh(CarPart(TEXT("Risco")));
    Scar->SetRelativeTransform(Local);
    if (Damage[4] > 0)
        SetTint(Body, TEXT("Glass"), FLinearColor(.74, .78, .8));
    Scar->RegisterComponent();
    Scuffs.Add(Scar);
}
void AOrlaCar::Repair() {
    for (float &Value : Damage)
        Value = 0;
    for (auto &Scar : Scuffs)
        Scar->DestroyComponent();
    Scuffs.Empty();
    SetTint(Body, TEXT("Glass"), FLinearColor(.035, .11, .14));
}

void AOrlaCar::DisplayOnly() {
    Hull->SetSimulatePhysics(false);
    Hull->SetCollisionProfileName(TEXT("BlockAll"));
    for (int i = 0; i < 4; ++i) {
        const int s = i % 2 ? 1 : -1;
        Wheels[i]->SetRelativeLocationAndRotation(FVector(Model ? (i < 2 ? 149 : -131) : (i < 2 ? 116 : -116),
                                                          s * (Model ? 98 : 70.1),
                                                          (Model ? 38.4 : 29.2) - Height),
                                                  FRotator(0, s > 0 ? 180 : 0, 0));
    }
    for (auto &Lamp : Lights)
        Lamp->SetVisibility(false);
    SetActorTickEnabled(false);
}
