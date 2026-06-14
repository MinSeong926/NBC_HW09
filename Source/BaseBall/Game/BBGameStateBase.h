// BBGameStateBase.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameStateBase.h"
#include "BBGameStateBase.generated.h"

UCLASS()
class BASEBALL_API ABBGameStateBase : public AGameStateBase
{
	GENERATED_BODY()
	
public:
	ABBGameStateBase();

	virtual void GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const override;

	// 실시간 타이머 시간
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Turn")
	int32 RemainingTurnTime;

	// 현재 턴인 플레이어 상태
	UPROPERTY(Replicated, BlueprintReadOnly, Category = "Turn")
	class ABBPlayerState* CurrentTurnPlayer;

	UFUNCTION(NetMulticast, Reliable)
	void MulticastRPCBroadcastLoginMessage(const FString& InNameString = FString(TEXT("XXXXXXX")));
};
