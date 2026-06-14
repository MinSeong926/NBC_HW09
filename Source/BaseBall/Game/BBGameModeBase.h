// BBGameModeBase.h

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "BBGameModeBase.generated.h"

class ABBPlayerController;

UCLASS()
class BASEBALL_API ABBGameModeBase : public AGameModeBase
{
	GENERATED_BODY()
	
public:
	virtual void OnPostLogin(AController* NewPlayer) override;

	FString GenerateSecretNumber();

	bool IsGuessNumberString(const FString& InNumberString);

	FString JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString);

	virtual void BeginPlay() override;

	void PrintChatMessageString(ABBPlayerController* InChattingPlayerController, const FString& InChatMessageString);

	void IncreaseGuessCount(ABBPlayerController* InChattingPlayerController);

	void ResetGame();

	void JudgeGame(ABBPlayerController* InChattingPlayerController, int InStrikeCount);

	// 턴 시작 및 종료 함수
	void StartNextTurn();
	void EndTurn(bool bHasGuessed);
	void OnTurnTimerTick();

protected:
	FString SecretNumberString;

	TArray<TObjectPtr<ABBPlayerController>> AllPlayerControllers;

	FTimerHandle TurnTimerHandle;
	int32 TurnTimeLimit = 30; // 턴 제한 시간
	int32 CurrentPlayerIndex = -1;

};
