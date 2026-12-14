#include "Orla.h"
#include "OrlaCar.h"
#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/GameUserSettings.h"
#include "HAL/IConsoleManager.h"
#include "GameFramework/PlayerController.h"
#include "Kismet/GameplayStatics.h"

static const TCHAR *Profiles[] = {TEXT("Low"),     TEXT("Medium"),    TEXT("High"),  TEXT("Ultra"),
                                  TEXT("Extreme"), TEXT("Cinematic"), TEXT("Custom")};
static const TCHAR *Rows[] = {
    TEXT("Perfil"),         TEXT("Texturas"),   TEXT("Distância"), TEXT("Sombras"),
    TEXT("Reflexos"),       TEXT("Luz global"), TEXT("Vegetação"), TEXT("Efeitos"),
    TEXT("Antialiasing"),   TEXT("Pedestres"),  TEXT("Trânsito"),  TEXT("Motion blur"),
    TEXT("Campo de visão"), TEXT("Limite FPS"), TEXT("VSync"),     TEXT("Escala TSR %")};

FString AViajante::Option(int32 Index) const {
    int32 V = Quality[Index];
    FString Label = Index == 0                   ? FString(Profiles[V])
                    : Index == 11 || Index == 14 ? FString(V ? TEXT("Sim") : TEXT("Não"))
                                                 : FString::FromInt(V);
    return FString::Printf(TEXT("%s    %s"), Rows[Index], *Label);
}
void AViajante::Adjust(int Direction) {
    int Steps[] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 5, 15, 1, 5};
    int Upper[] = {6, 4, 4, 4, 4, 4, 4, 4, 4, 4, 4, 1, 115, 240, 1, 100};
    int Low = Row == 12 ? 60 : Row == 15 ? 50 : 0;
    Quality[Row] = FMath::Clamp(Quality[Row] + Steps[Row] * Direction, Low, Upper[Row]);
    if (!Row && Quality[0] < 6) {
        int Level = Quality[0];
        for (int i = 1; i <= 10; i++)
            Quality[i] = FMath::Min(Level, 4);
        Quality[15] = Level < 2 ? 60 : Level == 2 ? 75 : Level == 3 ? 85 : 100;
        Quality[11] = Level == 5 ? 1 : 0;
        Quality[13] = Level == 5 ? 0 : 60;
    } else
        Quality[0] = 6;
    Settings();
}
void AViajante::Settings() {
    auto *Config = UGameUserSettings::GetGameUserSettings();
    if (!Config)
        return;
    Config->SetTextureQuality(Quality[1]);
    Config->SetViewDistanceQuality(Quality[2]);
    Config->SetShadowQuality(Quality[3]);
    Config->SetReflectionQuality(Quality[4]);
    Config->SetGlobalIlluminationQuality(Quality[5]);
    Config->SetFoliageQuality(Quality[6]);
    Config->SetVisualEffectQuality(Quality[7]);
    Config->SetAntiAliasingQuality(Quality[8]);
    Config->SetFrameRateLimit(Quality[13]);
    Config->SetVSyncEnabled(Quality[14] != 0);
    Config->SetResolutionScaleValueEx(Quality[15]);
    Config->ApplyNonResolutionSettings();
    if (auto *Var = IConsoleManager::Get().FindConsoleVariable(TEXT("r.MotionBlurQuality")))
        Var->Set(Quality[11] ? 4 : 0, ECVF_SetByGameSetting);
    for (auto &Tree : Palms)
        Tree->SetCullDistance(3500.f + Quality[6] * 4400.f);
    for (int i = 0; i < Crowd.Num(); ++i)
        Crowd[i]->SetVisibility(i >= 18 || i < 2 + Quality[9] * 4);
    for (int i = 4; i < Cars.Num(); ++i) {
        bool Active = i - 4 < (Quality[10] * 6 + 3) / 4;
        auto *VehicleActor = Cars[i].Get();
        VehicleActor->SetActorTickEnabled(Active);
        VehicleActor->SetActorHiddenInGame(!Active);
        VehicleActor->SetActorEnableCollision(Active);
        VehicleActor->Hull->SetSimulatePhysics(Active);
    }
}
void AOrlaHUD::DrawHUD() {
    Super::DrawHUD();
    AViajante *Player = Cast<AViajante>(GetOwningPawn());
    if (!Player || !Canvas || (Player->CleanView && !Player->Options && !Player->Radial))
        return;
    const float S = FMath::Max(.45f, FMath::Min(Canvas->SizeX / 1600.f, Canvas->SizeY / 900.f));
    const float W = Canvas->SizeX / S, H = Canvas->SizeY / S;
    const FLinearColor Ink(.009, .012, .022, .91), Snow(.96, .95, .9), Lime(.69, .99, .16);
    auto Box = [&](float X, float Y, float A, float B, FLinearColor Color) {
        DrawRect(Color, X * S, Y * S, A * S, B * S);
    };
    auto Write = [&](const FString &T, float X, float Y, float Scale, FLinearColor Color) {
        DrawText(T, Color, X * S, Y * S, GEngine->GetMediumFont(), Scale * S, false);
    };
    Box(47, 43, 268, 68, Ink);
    Box(47, 43, 4, 68, Lime);
    Write(TEXT("ORLA DO SOL"), 68, 53, 1.37, Lime);
    Write(FString::Printf(TEXT("%02d:%02d    /    $ %d"), int(Player->Time), int(Player->Time * 60) % 60,
                          Player->State.cash),
          68, 81, 1.12, Snow);
    if (Player->State.heat > 0)
        Write(TEXT("VEÍCULO NÃO REGISTRADO"), 47, 125, 1.1, FLinearColor(1, .24, .13));
    if (Player->State.FerryActive()) {
        int StopIndex = Player->State.job - 3;
        const TCHAR *Labels[] = {TEXT("ÁGUA DE COCO"), TEXT("GELO"), TEXT("PÍER")};
        const auto &Target = Orla::FerryRoute[StopIndex];
        FVector Location = Player->GetActorLocation();
        FVector Screen = Project(FVector(Target.x, Target.y, Target.z + 247));
        float MarkerX = static_cast<float>(Screen.X / S);
        float MarkerY = static_cast<float>(Screen.Y / S);
        if (Screen.Z > 0 && MarkerX > 24 && MarkerX < W - 24 && MarkerY > 24 && MarkerY < H - 24) {
            Box(MarkerX - 5, MarkerY - 5, 10, 10, Lime);
        }
        Box(47, 159, 370, 61, Ink);
        Write(FString::Printf(TEXT("%d/3    %s    %.0f m    %.0f s"), StopIndex + 1, Labels[StopIndex],
                              Player->State.Range(Location.X, Location.Y) / 100., Player->State.remaining),
              59, 165, 1.08, Snow);
        Write(TEXT("M    Cancelar contrato"), 59, 190, 1.f, Lime);
    } else if (!Player->State.job) {
        Write(TEXT("M    Última barca   + $1200"), 47, 159, 1.05, Lime);
    } else
        Write(FString::Printf(TEXT("%s    %.0f s"),
                              Player->State.job == 1 ? TEXT("VERO MOTORS") : TEXT("GARAGEM SOL"),
                              Player->State.remaining),
              47, 171, 1.25, Snow);
    // Fixed north-up plan of the two avenues. World and HUD share the road centreline.
    if (Player->Inside || Player->State.job) {
        const float X0 = 199.f, Y0 = H - 105.f;
        constexpr float Scale = .0107f;
        auto Map = [&](double x, double y) { return FVector2D(X0 + Scale * (x + 3500.), Y0 + Scale * y); };
        auto Line = [&](FVector2D A, FVector2D B, FLinearColor Color, float Thickness) {
            DrawLine(float(A.X) * S, float(A.Y) * S, float(B.X) * S, float(B.Y) * S, Color, Thickness * S);
        };
        const FLinearColor Road(.27f, .32f, .4f), Sea(.03f, .19f, .245f), Gold(1.f, .52f, .14f);
        Box(47, Y0 - 95, 304, 156, Ink);
        Box(47, Y0 + 28, 304, 33, Sea);
        Line(Map(-12000, 0), Map(5000, 0), Road, 11);
        Line(Map(-12000, -6200), Map(5000, -6200), Road, 11);
        Line(Map(2000, 0), Map(2000, 4580), Snow, 3);
        for (int Side : {-1, 1}) {
            const double X = Side > 0 ? 5000. : -12000.;
            FVector2D Prev = Map(X, 0.);
            for (int i = 1; i <= 20; ++i) {
                const double Angle = UE_DOUBLE_PI * i / 20.;
                auto Next = Map(X + Side * 3100. * FMath::Sin(Angle), -3100. + 3100. * FMath::Cos(Angle));
                Line(Prev, Next, Road, 11);
                Prev = Next;
            }
        }
        auto Dot = [&](double X, double Y, bool Selected) {
            const auto Pt = Map(X, Y);
            const float Radius = Selected ? 6.f : 3.f;
            Box(float(Pt.X) - Radius, float(Pt.Y) - Radius, 2 * Radius, 2 * Radius, Selected ? Gold : Snow);
        };
        Dot(-5200, -1650, Player->State.job == 2);
        Dot(-2600, -1650, Player->State.job == 1);
        for (int j = 0; j < 3; ++j)
            Dot(Orla::FerryRoute[j].x, Orla::FerryRoute[j].y, Player->State.job == j + 3);
        const auto Here = Player->GetActorLocation();
        const auto P = Map(Here.X, Here.Y);
        const auto Ahead = Player->GetActorForwardVector();
        const FVector2D F(Ahead.X, Ahead.Y), R(-Ahead.Y, Ahead.X);
        for (double Sign : {-1., 1.})
            Line(P - F * 6. + R * (Sign * 6.), P + F * 8., Lime, 4);
    }
    if (Player->Inside && Player->Car) {
        Box(W - 292, H - 150, 244, 107, Ink);
        Write(FString::Printf(TEXT("%03d"), FMath::RoundToInt(Player->Car->Speed())), W - 275, H - 145, 4.1,
              Snow);
        Write(TEXT("KM/H"), W - 139, H - 95, 1.2, Lime);
        Box(W - 268, H - 59, 193 * (1 - Player->Car->Damage[0]), 4, Lime);
    }
    FString Banner = Player->NoticeTime > 0 ? Player->Notice : Player->Prompt;
    if (!Banner.IsEmpty()) {
        Box(W / 2 - 322, H - 104, 644, 51, Ink);
        Write(Banner, W / 2 - 297, H - 90, 1.21, Snow);
    }
    if (Player->Radial) {
        const FString Titles[] = {FString::Printf(TEXT("1   Kit   × %d"), Player->State.kits),
                                  TEXT("2   Rota"), TEXT("3   Salvar")};
        for (int i = 0; i < 3; i++) {
            float X = W * .5f + FMath::Sin(i * 2.0944f) * 151, Y = H * .5f - FMath::Cos(i * 2.0944f) * 136;
            Box(X - 81, Y - 23, 162, 46, i == Player->Item ? Lime : Ink);
            Write(Titles[i], X - 64, Y - 11, 1.1, i == Player->Item ? Ink : Snow);
        }
    }
    if (Player->Options) {
        Box(W - 575, 49, 520, 775, Ink);
        Write(TEXT("VÍDEO    /    ORLA"), W - 539, 79, 2, Lime);
        for (int i = 0; i < AViajante::Count; i++) {
            float Y = 149 + i * 37;
            if (Player->Row == i)
                Box(W - 550, Y - 5, 462, 35, Lime);
            Write(Player->Option(i), W - 539, Y, 1.3, Player->Row == i ? Ink : Snow);
        }
        Write(TEXT("Setas   ajustar         G   voltar"), W - 539, 768, 1.06, Snow);
    }
}
