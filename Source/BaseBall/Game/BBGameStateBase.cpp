// BBGameStateBase.cpp


#include "Game/BBGameStateBase.h"
#include "Kismet/GameplayStatics.h"
#include "Player/BBPlayerController.h"
#include "Net/UnrealNetwork.h"
#include "Player/BBPlayerState.h"

void ABBGameStateBase::MulticastRPCBroadcastLoginMessage_Implementation(const FString& InNameString)
{
	if (HasAuthority() == false)
	{
		APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
		if (IsValid(PC) == true)
		{
			ABBPlayerController* BBPC = Cast<ABBPlayerController>(PC);
			if (IsValid(BBPC) == true)
			{
				FString NotificationString = InNameString + TEXT(" has joined the game.");
				BBPC->PrintChatMessageString(NotificationString);
			}
		}
	}
}

ABBGameStateBase::ABBGameStateBase()
{
	bReplicates = true;

	RemainingTurnTime = 30; // 기본 턴 시간 30초
}

void ABBGameStateBase::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);

	// 변수 동기화 등록
	DOREPLIFETIME(ABBGameStateBase, RemainingTurnTime);
	DOREPLIFETIME(ABBGameStateBase, CurrentTurnPlayer);
}
