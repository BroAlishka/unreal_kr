#pragma once

#include "AIController.h"
#include "BellAIController.generated.h"

class UBehaviorTree;

UCLASS()
class KR_API ABellAIController : public AAIController
{
    GENERATED_BODY()

protected:
    virtual void OnPossess(APawn* InPawn) override;

    UPROPERTY(EditDefaultsOnly, Category = "AI")
    TObjectPtr<UBehaviorTree> Behavior;
};
