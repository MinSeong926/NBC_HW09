// BBGameModeBase.cpp


#include "Game/BBGameModeBase.h"
#include "BBGameStateBase.h"
#include "Player/BBPlayerController.h"
#include "Player/BBPlayerState.h"
#include "EngineUtils.h"

void ABBGameModeBase::OnPostLogin(AController* NewPlayer)
{
	Super::OnPostLogin(NewPlayer);

	ABBPlayerController* BBPlayerController = Cast<ABBPlayerController>(NewPlayer);
	if (IsValid(BBPlayerController) == true)
	{
		BBPlayerController->NotificationText = FText::FromString(TEXT("Connected to the game server."));

		AllPlayerControllers.Add(BBPlayerController);

		ABBPlayerState* BBPS = BBPlayerController->GetPlayerState<ABBPlayerState>();
		if (IsValid(BBPS) == true)
		{
			BBPS->PlayerNameString = TEXT("Player") + FString::FromInt(AllPlayerControllers.Num());
		}

		ABBGameStateBase* BBGameStateBase = GetGameState<ABBGameStateBase>();
		if (IsValid(BBGameStateBase) == true)
		{
			BBGameStateBase->MulticastRPCBroadcastLoginMessage(BBPS->PlayerNameString);
		}
	}

	// 첫 번째 플레이어가 들어오면 턴 시작
	if (AllPlayerControllers.Num() == 1)
	{
		StartNextTurn();
	}
}

FString ABBGameModeBase::GenerateSecretNumber()
{
	TArray<int32> Numbers;
	for (int32 i = 1; i <= 9; ++i)
	{
		Numbers.Add(i);
	}

	FMath::RandInit(FDateTime::Now().GetTicks());
	Numbers = Numbers.FilterByPredicate([](int32 Num) { return Num > 0; });

	FString Result;
	for (int32 i = 0; i < 3; ++i)
	{
		int32 Index = FMath::RandRange(0, Numbers.Num() - 1);
		Result.Append(FString::FromInt(Numbers[Index]));
		Numbers.RemoveAt(Index);
	}

	return Result;
}

bool ABBGameModeBase::IsGuessNumberString(const FString& InNumberString)
{
	if (InNumberString.Len() != 3)
	{
		return false;
	}

	TSet<TCHAR> UniqueDigits;
	for (TCHAR C : InNumberString)
	{
		if (FChar::IsDigit(C) == false || C == '0')
		{
			return false;
		}
		UniqueDigits.Add(C);
	}

	if (UniqueDigits.Num() != 3)
	{
		return false;
	}

	return true;
}

FString ABBGameModeBase::JudgeResult(const FString& InSecretNumberString, const FString& InGuessNumberString)
{
	int32 StrikeCount = 0, BallCount = 0;

	for (int32 i = 0; i < 3; ++i)
	{
		if (InSecretNumberString[i] == InGuessNumberString[i])
		{
			StrikeCount++;
		}
		else
		{
			FString PlayerGuessChar = FString::Printf(TEXT("%c"), InGuessNumberString[i]);
			if (InSecretNumberString.Contains(PlayerGuessChar))
			{
				BallCount++;
			}
		}
	}

	if (StrikeCount == 0 && BallCount == 0)
	{
		return TEXT("OUT");
	}

	return FString::Printf(TEXT("%dS%dB"), StrikeCount, BallCount);
}

void ABBGameModeBase::BeginPlay()
{
	Super::BeginPlay();

	SecretNumberString = GenerateSecretNumber();
	UE_LOG(LogTemp, Error, TEXT("%s"), *SecretNumberString);
}

void ABBGameModeBase::PrintChatMessageString(ABBPlayerController* InChattingPlayerController, const FString& InChatMessageString)
{
	ABBGameStateBase* GS = GetGameState<ABBGameStateBase>();
	ABBPlayerState* ChattingPS = InChattingPlayerController->GetPlayerState<ABBPlayerState>();

	// 내 턴이 아니면 숫자 입력을 무시
	if (IsValid(GS) && GS->CurrentTurnPlayer != ChattingPS)
	{
		InChattingPlayerController->ClientRPCPrintChatMessageString(TEXT("[System] 현재 당신의 턴이 아닙니다."));
		return;
	}

	if (InChatMessageString.Len() < 3)
	{
		for (TActorIterator<ABBPlayerController> It(GetWorld()); It; ++It)
		{
			ABBPlayerController* BBPlayerController = *It;
			if (IsValid(BBPlayerController) == true)
			{
				BBPlayerController->ClientRPCPrintChatMessageString(InChatMessageString);
			}
		}
		return;
	}

	FString GuessNumberString = InChatMessageString.Right(3);

	if (IsGuessNumberString(GuessNumberString) == true)
	{
		FString JudgeResultString = JudgeResult(SecretNumberString, GuessNumberString);
		IncreaseGuessCount(InChattingPlayerController);

		FString CombinedMessageString = InChatMessageString + TEXT(" -> ") + JudgeResultString;
		for (TActorIterator<ABBPlayerController> It(GetWorld()); It; ++It)
		{
			ABBPlayerController* BBPlayerController = *It;
			if (IsValid(BBPlayerController) == true)
			{
				BBPlayerController->ClientRPCPrintChatMessageString(CombinedMessageString);
			}
		}

		int32 StrikeCount = FCString::Atoi(*JudgeResultString.Left(1));
		JudgeGame(InChattingPlayerController, StrikeCount);

		// 플레이어가 숫자를 입력했으므로 턴 종료 (승리하지 않았을 경우)
		if (StrikeCount != 3)
		{
			EndTurn(true);
		}
	}
	else
	{
		for (TActorIterator<ABBPlayerController> It(GetWorld()); It; ++It)
		{
			ABBPlayerController* BBPlayerController = *It;
			if (IsValid(BBPlayerController) == true)
			{
				BBPlayerController->ClientRPCPrintChatMessageString(InChatMessageString);
			}
		}
	}
}

void ABBGameModeBase::IncreaseGuessCount(ABBPlayerController* InChattingPlayerController)
{
	ABBPlayerState* BBPS = InChattingPlayerController->GetPlayerState<ABBPlayerState>();
	if (IsValid(BBPS) == true)
	{
		BBPS->CurrentGuessCount++;
	}
}

void ABBGameModeBase::ResetGame()
{
	SecretNumberString = GenerateSecretNumber();

	for (const auto& BBPlayerController : AllPlayerControllers)
	{
		ABBPlayerState* BBPS = BBPlayerController->GetPlayerState<ABBPlayerState>();
		if (IsValid(BBPS) == true)
		{
			BBPS->CurrentGuessCount = 0;
		}
	}
}

void ABBGameModeBase::JudgeGame(ABBPlayerController* InChattingPlayerController, int InStrikeCount)
{
	if (3 == InStrikeCount)
	{
		ABBPlayerState* BBPS = InChattingPlayerController->GetPlayerState<ABBPlayerState>();
		if (IsValid(BBPS) == true)
		{
			FString CombinedMessageString = BBPS->PlayerNameString + TEXT(" has won the game.");
			for (const auto& BBPlayerController : AllPlayerControllers)
			{
				BBPlayerController->NotificationText = FText::FromString(CombinedMessageString);
			}
			ResetGame();
		}
	}
	else
	{
		bool bIsDraw = true;
		for (const auto& BBPlayerController : AllPlayerControllers)
		{
			ABBPlayerState* BBPS = BBPlayerController->GetPlayerState<ABBPlayerState>();
			if (IsValid(BBPS) == true)
			{
				if (BBPS->CurrentGuessCount < BBPS->MaxGuessCount)
				{
					bIsDraw = false;
					break;
				}
			}
		}

		if (true == bIsDraw)
		{
			for (const auto& BBPlayerController : AllPlayerControllers)
			{
				BBPlayerController->NotificationText = FText::FromString(TEXT("Draw..."));
			}
			ResetGame();
		}
	}
}

void ABBGameModeBase::StartNextTurn()
{
	if (AllPlayerControllers.Num() == 0) return;

	// 다음 플레이어로 인덱스 전환
	CurrentPlayerIndex = (CurrentPlayerIndex + 1) % AllPlayerControllers.Num();
	ABBPlayerController* NextPC = AllPlayerControllers[CurrentPlayerIndex];

	ABBGameStateBase* GS = GetGameState<ABBGameStateBase>();
	if (IsValid(GS) && IsValid(NextPC))
	{
		GS->CurrentTurnPlayer = NextPC->GetPlayerState<ABBPlayerState>();
		GS->RemainingTurnTime = TurnTimeLimit;
	}

	// 1초마다 OnTurnTimerTick 함수 실행
	GetWorldTimerManager().SetTimer(TurnTimerHandle, this, &ABBGameModeBase::OnTurnTimerTick, 1.0f, true);
}

void ABBGameModeBase::EndTurn(bool bHasGuessed)
{
	// 타이머 중지
	GetWorldTimerManager().ClearTimer(TurnTimerHandle);

	ABBPlayerController* CurrentPC = AllPlayerControllers[CurrentPlayerIndex];

	// 숫자 야구를 입력하지 않고 턴이 종료된 경우
	if (!bHasGuessed && IsValid(CurrentPC))
	{
		IncreaseGuessCount(CurrentPC); // 기회 1회 차감 (시도 횟수 증가)
		JudgeGame(CurrentPC, 0); // 기회 소진 후 패배/무승부 조건 체크
	}

	StartNextTurn();
}

void ABBGameModeBase::OnTurnTimerTick()
{
	ABBGameStateBase* GS = GetGameState<ABBGameStateBase>();
	if (IsValid(GS))
	{
		GS->RemainingTurnTime--;

		// 남은 시간이 0초가 되면 입력 없이 턴 종료
		if (GS->RemainingTurnTime <= 0)
		{
			EndTurn(false);
		}
	}
}
