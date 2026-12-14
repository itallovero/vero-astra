#pragma once
#include "CoreMinimal.h"
#include "Ride.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/SaveGame.h"
#include "Orla.generated.h"

class AOrlaCar;
class UAnimSequence;
class UStaticMeshComponent;
class UPointLightComponent;
class ADirectionalLight;
class UExponentialHeightFogComponent;
class UMaterialInstanceDynamic;

UCLASS()
class UOrlaSave : public USaveGame {
    GENERATED_BODY()
  public:
    UPROPERTY() int32 Cash = 2800;
    UPROPERTY() int32 Owned = 1;
    UPROPERTY() int32 Paint = 0;
    UPROPERTY() int32 Kits = 2;
    UPROPERTY() float Clock = 17.55f;
    UPROPERTY() TArray<float> Wear;
    UPROPERTY() TArray<FTransform> Parked;
    UPROPERTY() TArray<FTransform> Scuffs;
    UPROPERTY() TArray<int32> ScuffCar;
};

UCLASS()
class AOrlaMode : public AGameModeBase {
    GENERATED_BODY()
  public:
    AOrlaMode();
};
UCLASS()
class AOrlaHUD : public AHUD {
    GENERATED_BODY()
  public:
    virtual void DrawHUD() override;
};
UCLASS()
class AViajante : public ACharacter {
    GENERATED_BODY()
  public:
    AViajante();
    virtual void BeginPlay() override;
    virtual void Tick(float Dt) override;
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo &View) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    Orla::Progress State;
    UPROPERTY() TObjectPtr<AOrlaCar> Car;
    bool CleanView = false;
    bool Inside = false, Options = false, Radial = false, First = false;
    int32 Row = 0, Item = 0;
    float Time = 17.55f, NoticeTime = 0;
    FString Notice, Prompt;
    FString Option(int32 Index) const;
    static constexpr int32 Count = 16;

  private:
    void Adjust(int Direction);
    void Settings();
    void Save();
    void Say(const FString &Text);
    void People(float Dt);
    void Vehicle(float Dt, APlayerController *PC);
    void Interaction(APlayerController *PC);
    void Climate(float Dt);
    void Pose(USkeletalMeshComponent *Mesh, int Stance, float Phase);
    void Capture(float Dt);
    UPROPERTY() TArray<TObjectPtr<AOrlaCar>> Cars;
    UPROPERTY() TArray<TObjectPtr<USkeletalMeshComponent>> Crowd;
    UPROPERTY() TObjectPtr<UAnimSequence> Motion;
    UPROPERTY() TObjectPtr<ADirectionalLight> Sun;
    UPROPERTY() TObjectPtr<ADirectionalLight> Moon;
    UPROPERTY() TArray<TObjectPtr<UMaterialInstanceDynamic>> Pavement;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Palms;
    UPROPERTY() TObjectPtr<UExponentialHeightFogComponent> Fog;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Wheel;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Cabins;
    UPROPERTY() TArray<TObjectPtr<UPointLightComponent>> NightLights;
    TArray<FVector> Pivots;
    bool Lookout = false;
    float LookYaw = -138, LookPitch = -18;
    UPROPERTY() TObjectPtr<UOrlaSave> Record;
    float Phase = 0, Yaw = 0, Pitch = -10, DoorTimer = 0, Weather = 0, Autosave = 0, ExposureTime = 0;
    bool Leaving = false, Raining = false;
    int32 Quality[Count] = {2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 2, 0, 90, 60, 0, 75};
    int32 Stage = 0;
    double PreviousTick = 0;
    bool AwaitPhoto = false;
    FString CapturePath, Samples;
};
