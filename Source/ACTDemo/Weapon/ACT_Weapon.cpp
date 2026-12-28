#include "Weapon/ACT_Weapon.h"
#include "Weapon/ACT_WeaponData.h"
#include "Combat/ACT_DamageComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/World.h"
#include "CollisionShape.h"
#include "Debug/ACT_Debug.h"

AACT_Weapon::AACT_Weapon()
{
    PrimaryActorTick.bCanEverTick = true;
    PrimaryActorTick.bStartWithTickEnabled = false;
    WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));
    SetRootComponent(WeaponMesh);
    WeaponMesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AACT_Weapon::InitializeWeapon(UACT_WeaponData* InData)
{
    WeaponData = InData;
    WeaponMesh->SetStaticMesh(InData ? InData->WeaponMesh.Get() : nullptr);
}

UACT_WeaponData* AACT_Weapon::GetWeaponData() const
{
    return WeaponData;
}

void AACT_Weapon::StartHitDetection()
{
    if (bHitDetectionActive || !HasAuthority() || !IsValid(GetOwner()) || !IsValid(WeaponData))
    {
        return;
    }

    if (!WeaponMesh->DoesSocketExist(TraceStartSocket) || !WeaponMesh->DoesSocketExist(TraceEndSocket))
    {
        UE_LOG(LogTemp, Warning, TEXT("%s: weapon trace sockets are missing."), *GetNameSafe(this));
        return;
    }

    HitActors.Reset();
    PreviousTracePoints.Reset();
    const FVector Start = WeaponMesh->GetSocketLocation(TraceStartSocket);
    const FVector End = WeaponMesh->GetSocketLocation(TraceEndSocket);
    const int32 Count = FMath::Clamp(TracePointCount, 2, 20);
    for (int32 Index = 0; Index < Count; ++Index)
    {
        PreviousTracePoints.Add(FMath::Lerp(Start, End, static_cast<float>(Index) / (Count - 1)));
    }

    bHitDetectionActive = true;
    SetActorTickEnabled(true);
    TraceWeapon();
}

void AACT_Weapon::StopHitDetection()
{
    ++TraceGeneration;
    bHitDetectionActive = false;
    SetActorTickEnabled(false);
    PreviousTracePoints.Reset();
    HitActors.Reset();
}

void AACT_Weapon::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);
    if (bHitDetectionActive)
    {
        TraceWeapon();
    }
}

void AACT_Weapon::TraceWeapon()
{
    if (!GetWorld() || !IsValid(GetOwner()) || !IsValid(WeaponData))
    {
        StopHitDetection();
        return;
    }

    const FVector Start = WeaponMesh->GetSocketLocation(TraceStartSocket);
    const FVector End = WeaponMesh->GetSocketLocation(TraceEndSocket);
    FCollisionObjectQueryParams ObjectParams;
    ObjectParams.AddObjectTypesToQuery(ECC_Pawn);
    FCollisionQueryParams QueryParams(SCENE_QUERY_STAT(WeaponHitTrace), false, this);
    QueryParams.AddIgnoredActor(GetOwner());
    const uint32 Generation = TraceGeneration;
    const int32 Count = PreviousTracePoints.Num();
    for (int32 Index = 0; Index < Count; ++Index)
    {
        const FVector Current = FMath::Lerp(Start, End, static_cast<float>(Index) / (Count - 1));
        TArray<FHitResult> Hits;
        GetWorld()->SweepMultiByObjectType(Hits, PreviousTracePoints[Index], Current, FQuat::Identity, ObjectParams, FCollisionShape::MakeSphere(FMath::Max(1.0f, TraceRadius)), QueryParams);
        PreviousTracePoints[Index] = Current;
        for (const FHitResult& Hit : Hits)
        {
            AActor* Target = Hit.GetActor();
            if (!IsValid(Target) || HitActors.Contains(Target))
            {
                continue;
            }

            UACT_DamageComponent* Reaction = Target->FindComponentByClass<UACT_DamageComponent>();
            if (!Reaction)
            {
                continue;
            }

            FACT_HitInfo Info;
            Info.Attacker = GetOwner();
            Info.Weapon = this;
            Info.HitResult = Hit;
            Info.Damage = FMath::Max(0.0f, WeaponData->AttackPower);
            const bool bAccepted = Reaction->ReceiveHit(Info);
            // A parry can synchronously cancel the combo and empty PreviousTracePoints.
            if (Generation != TraceGeneration || !bHitDetectionActive)
            {
                return;
            }
            if (bAccepted)
            {
                HitActors.Add(Target);
            }
        }
    }
}
