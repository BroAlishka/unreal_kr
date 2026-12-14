#include "BellAIController.h"

#include "BehaviorTree/BlackboardComponent.h"
#include "Kismet/GameplayStatics.h"

void ABellAIController::OnPossess(APawn* InPawn)
{
    Super::OnPossess(InPawn);
    if (Behavior && RunBehaviorTree(Behavior))
    {
        GetBlackboardComponent()->SetValueAsObject(TEXT("Target"), UGameplayStatics::GetPlayerPawn(this, 0));
    }
}
