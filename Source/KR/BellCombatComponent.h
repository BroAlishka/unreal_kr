#pragma once

#include "Components/ActorComponent.h"
#include "BellCombatComponent.generated.h"

class USphereComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FBellHit, int32, Kind, bool, Defeated);

UCLASS(ClassGroup = (Game), meta = (BlueprintSpawnableComponent))
class KR_API UBellCombatComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    UPROPERTY(BlueprintAssignable, Category = "Combat")
    FBellHit OnHit;

    UFUNCTION(BlueprintPure, Category = "Combat")
    float GetHealth() const { return Health; }

    UFUNCTION(BlueprintPure, Category = "Combat")
    bool IsAlive() const { return Health > 0.0f; }

    UFUNCTION(BlueprintCallable, Category = "Combat")
    void OpenClaw(USphereComponent* Shape);

    UFUNCTION(BlueprintCallable, Category = "Combat")
    void CloseClaw(USphereComponent* Shape);

    UFUNCTION(BlueprintCallable, Category = "Combat")
    void CheckClaw(USphereComponent* Shape, AActor* Target, float Damage);

    UFUNCTION(BlueprintPure, Category = "Combat")
    bool CanSee(AActor* Target) const;

    UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Combat")
    bool FindFireballNearMiss(FVector Start, FVector End, FVector& DetonationPoint) const;

    UFUNCTION(BlueprintCallable, Category = "Combat")
    void CheckFireball(FVector Origin, AActor* DirectHit);

    UFUNCTION(BlueprintCallable, Category = "Combat")
    void CheckFrost(FVector Origin, FVector Forward);

    UFUNCTION(BlueprintPure, Category = "Combat")
    FVector FindAimPoint(FVector From, FVector End) const;

    UFUNCTION(BlueprintPure, Category = "Combat")
    FVector ClipEffectRay(FVector From, FVector End) const;

private:
    enum class EHit { Claw, Fireball, Blast, Frost };

    void TakeHit(EHit Kind, float Damage);
    TArray<UBellCombatComponent*> FindTargets(FVector Origin, float Radius) const;
    bool HasClearPath(FVector From, FVector To) const;

    UPROPERTY(EditDefaultsOnly, Category = "Combat")
    int32 Team = 0;

    float Health = 100.0f;
    bool bClawOpen = false;
    bool bClawHit = false;
    FVector LastHand = FVector::ZeroVector;
};
