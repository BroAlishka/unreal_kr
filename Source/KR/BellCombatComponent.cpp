#include "BellCombatComponent.h"

#include "Components/SphereComponent.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

namespace
{
    constexpr float BlastRadius = 315.0f;
}

void UBellCombatComponent::OpenClaw(USphereComponent* Shape)
{
    if (Shape && IsAlive())
    {
        Shape->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        LastHand = Shape->GetComponentLocation();
        bClawHit = false;
        bClawOpen = true;
    }
}

void UBellCombatComponent::CloseClaw(USphereComponent* Shape)
{
    if (Shape)
    {
        Shape->SetCollisionEnabled(ECollisionEnabled::NoCollision);
    }
    bClawOpen = false;
}

void UBellCombatComponent::CheckClaw(USphereComponent* Shape, AActor* Target, float Damage)
{
    if (!Shape || !Target || !bClawOpen || bClawHit || !IsAlive())
    {
        return;
    }

    UBellCombatComponent* Other = Target->FindComponentByClass<UBellCombatComponent>();
    const FVector Hand = Shape->GetComponentLocation();
    if (Other && Other->Team != Team && Other->IsAlive() && CanSee(Target))
    {
        TArray<FHitResult> Hits;
        GetWorld()->SweepMultiByObjectType(Hits, LastHand, Hand, FQuat::Identity,
            FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Shape->GetScaledSphereRadius()),
            FCollisionQueryParams(SCENE_QUERY_STAT(Claw), false, GetOwner()));
        for (const FHitResult& Hit : Hits)
        {
            if (Hit.GetActor() == Target)
            {
                bClawHit = true;
                Other->TakeHit(EHit::Claw, Damage);
                break;
            }
        }
    }
    LastHand = Hand;
}

bool UBellCombatComponent::CanSee(AActor* Target) const
{
    return Target && HasClearPath(GetOwner()->GetActorLocation(), Target->GetActorLocation());
}

bool UBellCombatComponent::FindFireballNearMiss(FVector Start, FVector End, FVector& DetonationPoint) const
{
    DetonationPoint = End;
    const FVector Travel = End - Start;
    const double LengthSquared = Travel.SizeSquared();
    if (LengthSquared <= UE_SMALL_NUMBER)
    {
        return false;
    }

    const float SearchRadius = BlastRadius + Travel.Size() * 0.5;
    double FirstPass = 2.0;
    for (const UBellCombatComponent* Other : FindTargets((Start + End) * 0.5, SearchRadius))
    {
        const FVector Center = Other->GetOwner()->GetActorLocation();
        const double Along = FVector::DotProduct(Center - Start, Travel) / LengthSquared;
        if (Along < 0.0 || Along > 1.0 || Along >= FirstPass)
        {
            continue;
        }

        const FVector Closest = Start + Travel * Along;
        if (FVector::DistSquared(Center, Closest) < FMath::Square(BlastRadius) && HasClearPath(Closest, Center))
        {
            FirstPass = Along;
            DetonationPoint = Closest;
        }
    }
    return FirstPass <= 1.0;
}

void UBellCombatComponent::CheckFireball(FVector Origin, AActor* DirectHit)
{
    UBellCombatComponent* Direct = DirectHit ? DirectHit->FindComponentByClass<UBellCombatComponent>() : nullptr;
    if (Direct && Direct->Team != Team)
    {
        Direct->TakeHit(EHit::Fireball, Direct->Health);
    }

    for (UBellCombatComponent* Other : FindTargets(Origin, BlastRadius))
    {
        const FVector Center = Other->GetOwner()->GetActorLocation();
        const float Distance = FVector::Dist(Center, Origin);
        if (Other != Direct && Distance < BlastRadius && HasClearPath(Origin, Center))
        {
            Other->TakeHit(EHit::Blast, 72.0f * (1.0f - Distance / BlastRadius));
        }
    }
}

void UBellCombatComponent::CheckFrost(FVector Origin, FVector Forward)
{
    const float Radius = 650.0f;
    const float Edge = FMath::Cos(FMath::DegreesToRadians(39.0f));
    for (UBellCombatComponent* Other : FindTargets(Origin, Radius))
    {
        const FVector Center = Other->GetOwner()->GetActorLocation();
        const FVector Offset = Center - Origin;
        if (Offset.SizeSquared2D() <= FMath::Square(Radius) &&
            FVector::DotProduct(Forward, Offset.GetSafeNormal2D()) >= Edge &&
            HasClearPath(Origin, Center))
        {
            Other->TakeHit(EHit::Frost, 35.0f);
        }
    }
}

FVector UBellCombatComponent::FindAimPoint(FVector From, FVector End) const
{
    FHitResult Hit;
    const FCollisionQueryParams Query(SCENE_QUERY_STAT(Aim), false, GetOwner());
    return GetWorld()->LineTraceSingleByChannel(Hit, From, End, ECC_Visibility, Query) ? Hit.ImpactPoint : End;
}

FVector UBellCombatComponent::ClipEffectRay(FVector From, FVector End) const
{
    FHitResult Hit;
    return GetWorld()->LineTraceSingleByObjectType(Hit, From, End, FCollisionObjectQueryParams(ECC_WorldStatic))
        ? Hit.ImpactPoint : End;
}

void UBellCombatComponent::TakeHit(EHit Kind, float Damage)
{
    if (!IsAlive() || Damage <= 0.0f)
    {
        return;
    }
    Health = FMath::Max(Kind == EHit::Blast ? 1.0f : 0.0f, Health - Damage);
    OnHit.Broadcast(static_cast<int32>(Kind), !IsAlive());
}

TArray<UBellCombatComponent*> UBellCombatComponent::FindTargets(FVector Origin, float Radius) const
{
    TArray<FOverlapResult> Overlaps;
    GetWorld()->OverlapMultiByObjectType(Overlaps, Origin, FQuat::Identity,
        FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeSphere(Radius),
        FCollisionQueryParams(SCENE_QUERY_STAT(SpellArea), false, GetOwner()));

    TArray<UBellCombatComponent*> Targets;
    for (const FOverlapResult& Overlap : Overlaps)
    {
        AActor* Actor = Overlap.GetActor();
        UBellCombatComponent* Other = Actor ? Actor->FindComponentByClass<UBellCombatComponent>() : nullptr;
        if (Other && Other->Team != Team && Other->IsAlive())
        {
            Targets.AddUnique(Other);
        }
    }
    return Targets;
}

bool UBellCombatComponent::HasClearPath(FVector From, FVector To) const
{
    FHitResult BlockingHit;
    return !GetWorld()->LineTraceSingleByObjectType(BlockingHit, From, To,
        FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(Sight), false, GetOwner()));
}
