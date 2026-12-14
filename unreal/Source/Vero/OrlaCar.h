#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "OrlaCar.generated.h"

class UBoxComponent;
class USpotLightComponent;
class UAudioComponent;

UCLASS()
class AOrlaCar : public AActor {
    GENERATED_BODY()
  public:
    AOrlaCar();
    void Configure(int32 ModelId, bool Traffic = false);
    virtual void Tick(float Dt) override;
    void Drive(float Throttle, float Turn, bool Brake);
    void Respray(FLinearColor Color);
    void Repair();
    void DisplayOnly();
    TArray<FTransform> Marks() const;
    void ApplyMark(const FTransform &Local);
    void Restore();
    float Speed() const;
    FVector Seat() const;
    int32 Model = 0;
    bool Auto = false;
    bool Occupied = false;
    float DoorTarget = 0;
    float Damage[5] = {};
    float Rain = 0, Dusk = 0;
    UPROPERTY() TObjectPtr<UBoxComponent> Hull;

  private:
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Body;
    UPROPERTY() TObjectPtr<UStaticMeshComponent> Steering;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Wheels;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Doors;
    UPROPERTY() TArray<TObjectPtr<UStaticMeshComponent>> Scuffs;
    UPROPERTY() TArray<TObjectPtr<USpotLightComponent>> Lights;
    UPROPERTY() TObjectPtr<UAudioComponent> EngineAudio;
    float LastLight = -1, LastBrake = -1;
    float Gas = 0, TurnInput = 0, Steer = 0, Spin = 0, Door = 0;
    float Height = 57, Cooldown = 0;
    bool Handbrake = true;
    FTransform Home;
    UFUNCTION()
    void Impact(UPrimitiveComponent *Self, AActor *Other, UPrimitiveComponent *Part, FVector NormalImpulse,
                const FHitResult &Hit);
};
