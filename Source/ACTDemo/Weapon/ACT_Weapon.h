// Fill out your copyright notice in the Description page of Project Settings.
#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "ACT_Weapon.generated.h"

class UACT_WeaponData;
class UStaticMeshComponent;

UCLASS(Blueprintable)
class ACTDEMO_API AACT_Weapon : public AActor
{
    GENERATED_BODY()

public:
    AACT_Weapon();
    virtual void Tick(float DeltaTime) override;
    void InitializeWeapon(UACT_WeaponData* InData);

    UFUNCTION(BlueprintPure, Category = "Weapon")
    UACT_WeaponData* GetWeaponData() const;

    UFUNCTION(BlueprintCallable, Category = "Weapon|Hit")
    void StartHitDetection();

    UFUNCTION(BlueprintCallable, Category = "Weapon|Hit")
    void StopHitDetection();

protected:
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
    TObjectPtr<UStaticMeshComponent> WeaponMesh;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Weapon")
    TObjectPtr<UACT_WeaponData> WeaponData;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Hit")
    FName TraceStartSocket = TEXT("WeaponTraceStart");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Hit")
    FName TraceEndSocket = TEXT("WeaponTraceEnd");

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Hit", meta = (ClampMin = "1.0"))
    float TraceRadius = 8.0f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Weapon|Hit", meta = (ClampMin = "2", ClampMax = "20"))
    int32 TracePointCount = 5;

private:
    void TraceWeapon();
    TArray<FVector> PreviousTracePoints;
    TSet<TWeakObjectPtr<AActor>> HitActors;
    uint32 TraceGeneration = 0;
    bool bHitDetectionActive = false;
};
