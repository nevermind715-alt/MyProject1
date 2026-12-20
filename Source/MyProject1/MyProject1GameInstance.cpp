#include "MyProject1GameInstance.h"
#include "Kismet/GameplayStatics.h"
#include "Components/AudioComponent.h"
#include "GameFramework/Character.h"
#include "MyProject1Character.h"
#include "MyProject1SaveGame.h"
#include "InventoryComponent.h"
#include "QuestComponent.h"
#include "SkinOverlayComponent.h"
#include "AbilityComponent.h"
#include "ConfiscationComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "WallWarpLink.h"
#include "GameplayActionLibrary.h"
#include "RpgCharacterInterface.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "MusicControlComponent.h"
#include "AnimEventActor.h"
#include "QuestNPCBase.h"
#include "SleepPoint.h"
#include "AIController.h"
#include "BrainComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "DialogComponent.h"


void UMyProject1GameInstance::Init()
{
	Super::Init();

	// 現実の1秒ごとに UpdateInGameTime を呼ぶタイマーをセット
	GetTimerManager().SetTimer(TimeUpdateTimerHandle, this, &UMyProject1GameInstance::UpdateInGameTime, RealSecondsPerGameMinute, true);
}

void UMyProject1GameInstance::UpdateInGameTime()
{
	// 例：現実の1秒で、ゲーム内の1分が進む設計（倍率は自由に調整可）
	CurrentTimeInMinutes += 1;

	// 24時間（1440分）を超えたら0に戻す（翌日）
	if (CurrentTimeInMinutes >= 1440)
	{
		CurrentTimeInMinutes = 0;
		AdvanceDay();
	}

	// 「時」と「分」を計算
	int32 Hour = CurrentTimeInMinutes / 60;
	int32 Minute = CurrentTimeInMinutes % 60;

	// 「時」が変わった瞬間（分が0になった瞬間）だけExStats17を減少・欲求不満度を増加させる（動作を軽くするため、毎分ではなくここだけで計算する）
	if (Minute == 0)
	{
		APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
		if (AMyProject1Character* Character = PC ? Cast<AMyProject1Character>(PC->GetPawn()) : nullptr)
		{
			Character->ApplyExStats17DecayForElapsedMinutes(60);
			Character->ApplyFrustrationIncreaseForElapsedHours(1);
		}
	}

	// 午前1時になった瞬間に、妊娠抽選を1日1回行う（ExStats17の減少後の値で判定される）
	if (CurrentTimeInMinutes == 60)
	{
		RollConception();
	}

	// UIに向けて「時間が変わったよ！」とお知らせする
	if (OnInGameTimeChanged.IsBound())
	{
		OnInGameTimeChanged.Broadcast(CurrentYear, CurrentMonth, CurrentDay, Hour, Minute);
	}
}

// 待機/睡眠などで時間を一気に進める（分単位）
void UMyProject1GameInstance::AdvanceTimeBy(int32 MinutesToAdd)
{
	if (MinutesToAdd <= 0)
	{
		return;
	}

	// 日をまたぐ分だけAdvanceDayを個別に呼ぶ（複数日またぐ待機でも1日ずつ正しく進む）。
	// 1日ごとに区切って進めることで、途中で午前1時を通過した日の妊娠抽選も取りこぼさない
	int32 RemainingMinutes = MinutesToAdd;
	while (RemainingMinutes > 0)
	{
		const int32 StepMinutes = FMath::Min(RemainingMinutes, 1440 - CurrentTimeInMinutes);
		const int32 MinutesBefore = CurrentTimeInMinutes;
		CurrentTimeInMinutes += StepMinutes;
		RemainingMinutes -= StepMinutes;

		if (MinutesBefore < 60 && CurrentTimeInMinutes >= 60)
		{
			RollConception();
		}

		if (CurrentTimeInMinutes >= 1440)
		{
			CurrentTimeInMinutes -= 1440;
			AdvanceDay();
		}
	}

	int32 Hour = CurrentTimeInMinutes / 60;
	int32 Minute = CurrentTimeInMinutes % 60;

	if (OnInGameTimeChanged.IsBound())
	{
		OnInGameTimeChanged.Broadcast(CurrentYear, CurrentMonth, CurrentDay, Hour, Minute);
	}
}

// 日付を1日進める処理
void UMyProject1GameInstance::AdvanceDay()
{
	CurrentDay++;
	TotalElapsedDays++;

	// その月の最終日を超えたら、翌月の1日にする
	if (CurrentDay > GetDaysInMonth(CurrentYear, CurrentMonth))
	{
		CurrentDay = 1;
		CurrentMonth++;

		// 12月を超えたら、翌年の1月にする
		if (CurrentMonth > 12)
		{
			CurrentMonth = 1;
			CurrentYear++;
		}
	}

	// 妊娠中／産後の回復期の終了日に達したら次の段階へ進める（Broadcast前に行い、UpdateCycleStateが新しい段階で計算するようにする）
	if (CycleMode != ECycleMode::Normal && CycleModeEndDay >= 0 && TotalElapsedDays >= CycleModeEndDay)
	{
		if (CycleMode == ECycleMode::Pregnancy)
		{
			BeginPostpartum();
		}
		else
		{
			EndPostpartum();
		}
	}

	if (OnDayChangedDelegate.IsBound())
	{
		OnDayChangedDelegate.Broadcast();
	}

	OnCycleDisplayChanged.Broadcast();
}

int32 UMyProject1GameInstance::GetCurrentCycleDay() const
{
	const int32 ElapsedDays = FMath::Max(0, TotalElapsedDays - CycleStartDay);

	if (CycleMode != ECycleMode::Normal)
	{
		// 妊娠中／産後の回復期は繰り返さず、開始日を1日目とした経過日数をそのまま使う
		return ElapsedDays + 1;
	}

	// 💡全体のサイクル日数は、エディタ側で設定されたルールの一番大きい終了日から自動計算する
	int32 MaxCycleDays = 30; // ルールが空の時のための保険のデフォルト値
	if (CyclePhaseRules.Num() > 0)
	{
		// リストの最後の要素の MaxDay を全体のサイクル日数とする（例：最後の要素が「21〜30」なら30日サイクル）
		MaxCycleDays = CyclePhaseRules.Last().MaxDay;
	}

	return (ElapsedDays % MaxCycleDays) + 1;
}

FText UMyProject1GameInstance::GetCurrentCycleDisplayName() const
{
	const int32 CycleDay = GetCurrentCycleDay();
	ECycleState MatchedState = CurrentCycleState;

	for (const FCyclePhaseSettings& Rule : GetActiveCyclePhaseRules())
	{
		if (CycleDay >= Rule.MinDay && CycleDay <= Rule.MaxDay)
		{
			if (!Rule.PhaseDisplayName.IsEmpty())
			{
				return Rule.PhaseDisplayName;
			}
			MatchedState = Rule.TargetState;
			break;
		}
	}

	switch (CycleMode)
	{
	case ECycleMode::Pregnancy:
		return PregnancyModeDisplayName;
	case ECycleMode::Postpartum:
		return PostpartumModeDisplayName;
	default:
		return StaticEnum<ECycleState>()->GetDisplayNameTextByValue(static_cast<int64>(MatchedState));
	}
}

AMyProject1Character* UMyProject1GameInstance::FindPlayerCharacter() const
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	return PC ? Cast<AMyProject1Character>(PC->GetPawn()) : nullptr;
}

const TArray<FCyclePhaseSettings>& UMyProject1GameInstance::GetActiveCyclePhaseRules() const
{
	switch (CycleMode)
	{
	case ECycleMode::Pregnancy:
		return PregnancyPhaseRules;
	case ECycleMode::Postpartum:
		return PostpartumPhaseRules;
	default:
		return CyclePhaseRules;
	}
}

void UMyProject1GameInstance::SyncCycleModeFlags(AMyProject1Character* Character) const
{
	if (!Character) return;

	if (!PregnantFlagName.IsNone())
	{
		if (CycleMode == ECycleMode::Pregnancy) Character->AddFlag(PregnantFlagName);
		else Character->RemoveFlag(PregnantFlagName);
	}
	if (!PostpartumFlagName.IsNone())
	{
		if (CycleMode == ECycleMode::Postpartum) Character->AddFlag(PostpartumFlagName);
		else Character->RemoveFlag(PostpartumFlagName);
	}
}

// 午前1時に呼ばれる。状態A・通常段階・ExStats17が基準値以上の時だけ、設定確率で妊娠する
void UMyProject1GameInstance::RollConception()
{
	if (CycleMode != ECycleMode::Normal || CurrentCycleState != ECycleState::StateA) return;

	AMyProject1Character* Character = FindPlayerCharacter();
	if (!Character || Character->GetExtraStat(TEXT("ExStats17")) < ConceptionRequiredExStat17) return;

	// 妊娠無効の装備等を身に着けている間は抽選自体を行わない
	if (Character->IsConceptionPrevented()) return;

	if (FMath::FRand() >= ConceptionChance) return;

	BeginPregnancy();
	Character->UpdateCycleState(); // フラグ付与とステータス補正の再計算
	OnCycleDisplayChanged.Broadcast();
}

void UMyProject1GameInstance::BeginPregnancy()
{
	// 今日から妊娠期間（ゲーム内カレンダーでPregnancyDurationMonthsヶ月）の日数を、各月の実日数を足し合わせて求める
	int32 PregnancyDays = 0;
	int32 Year = CurrentYear;
	int32 Month = CurrentMonth;
	for (int32 i = 0; i < PregnancyDurationMonths; ++i)
	{
		PregnancyDays += GetDaysInMonth(Year, Month);
		if (++Month > 12)
		{
			Month = 1;
			Year++;
		}
	}

	CycleMode = ECycleMode::Pregnancy;
	CycleStartDay = TotalElapsedDays;
	CycleModeEndDay = TotalElapsedDays + PregnancyDays;
}

// 出産。産後の回復期へ移る（出産イベントを足すならここが起点）
void UMyProject1GameInstance::BeginPostpartum()
{
	CycleMode = ECycleMode::Postpartum;
	CycleStartDay = TotalElapsedDays;
	CycleModeEndDay = TotalElapsedDays + PostpartumRecoveryDays;
}

// 回復期の終了。月齢サイクルを今日から1日目として再開し、妊娠抽選も再開する
void UMyProject1GameInstance::EndPostpartum()
{
	CycleMode = ECycleMode::Normal;
	CycleStartDay = TotalElapsedDays;
	CycleModeEndDay = -1;
}

// 指定した「年・月」の日数を計算する処理
int32 UMyProject1GameInstance::GetDaysInMonth(int32 Year, int32 Month)
{
	// 1月〜12月までの各月の日数リスト（0番目は空っぽ）
	static const int32 DaysPerMonth[] = { 0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31 };

	if (Month == 2)
	{
		// 2月の場合：閏年（うるうどし）の計算を行う
		bool bIsLeapYear = (Year % 4 == 0 && Year % 100 != 0) || (Year % 400 == 0);
		return bIsLeapYear ? 29 : 28;
	}

	// 正しい月の範囲なら配列から日数を返し、エラー値なら安全のため31を返す
	return (Month >= 1 && Month <= 12) ? DaysPerMonth[Month] : 31;
}

// ----------------------------------------------------
// 1. ワープの「要求」と「暗転の開始」
// ----------------------------------------------------
void UMyProject1GameInstance::RequestWarp(FName WarpID, ACharacter* PlayerCharacter, bool bBypassRequiredFlag)
{
	if (!PlayerCharacter) { UE_LOG(LogTemp, Warning, TEXT("RequestWarp: PlayerCharacter is null")); return; }
	if (!WarpDataTable) { UE_LOG(LogTemp, Warning, TEXT("RequestWarp: WarpDataTable is not set on GameInstance")); return; }
	if (WarpID.IsNone()) { UE_LOG(LogTemp, Warning, TEXT("RequestWarp: WarpID is None")); return; }

	FWarpDestination* WarpData = WarpDataTable->FindRow<FWarpDestination>(WarpID, TEXT("WarpContext"));
	if (!WarpData)
	{
		UE_LOG(LogTemp, Warning, TEXT("WarpID: %s not found!"), *WarpID.ToString());
		return;
	}

	AMyProject1Character* MyChar = Cast<AMyProject1Character>(PlayerCharacter);
	if (!bBypassRequiredFlag && MyChar && !WarpData->RequiredFlag.IsNone())
	{
		if (!MyChar->HasFlag(WarpData->RequiredFlag))
		{
			const FString Msg = WarpData->RequiredFlagMessage.IsEmpty() ? TEXT("何か目に見えない力に阻まれて、先に進めない…。") : WarpData->RequiredFlagMessage;
			MyChar->OnReceiveLogMessage(Msg, ELogMessageType::System);
			return;
		}
	}

	// --- ★変更：ここから下を「暗転開始」の処理に書き換えます ---

	// 後で移動できるように情報を予約しておく
	ReservedWarpID = WarpID;
	ReservedPlayer = PlayerCharacter;

	// FWarpDestination::bShowFadeNarrationOnWarpが設定されていれば、実際の移動より先に暗転セリフを表示する。
	// 暗転完了後の処理はExecuteWarpProcess→BeginWarpDestinationNarrationへ続く（bPendingEventStartNarrationと同じパターン）
	if (WarpData->bShowFadeNarrationOnWarp && !WarpData->FadeNarrationText.IsEmpty())
	{
		bPendingWarpDestinationNarration = true;
	}

	// 同じ選択肢のGrantFlag（暗転して付与）が既にこのフレームで暗転を予約済みなら、そちらの暗転に相乗りする
	// （二重にOnWarpFadeOutRequestedを鳴らして暗転を壊さないため。RequestFadeThenRemoveFlagと同じ考え方）
	if (!ReservedFlagToGrant.IsNone() && !bWaitingForNarrationCompletion)
	{
		return;
	}

	BeginWarpFade(PlayerCharacter);
}

// ----------------------------------------------------
// 1.4.5. DT_WarpDestinationsを介さず、Transformを直接指定してのワープ要求
//        （FEventDefinition::bUseContextActorLocationInsteadOfWarp用）
// ----------------------------------------------------
void UMyProject1GameInstance::RequestWarpToTransform(const FTransform& DestinationTransform, ACharacter* PlayerCharacter, bool bIsEventContext)
{
	if (!PlayerCharacter) { UE_LOG(LogTemp, Warning, TEXT("RequestWarpToTransform: PlayerCharacter is null")); return; }

	ReservedDirectWarpTransform = DestinationTransform;
	ReservedDirectWarpCharacter = PlayerCharacter;
	bReservedDirectWarpIsEventContext = bIsEventContext;

	BeginWarpFade(PlayerCharacter);
}

void UMyProject1GameInstance::RestoreDirectWarpCameraCollisionTestIfNeeded(ACharacter* PlayerCharacter)
{
	if (!bReservedDirectWarpCameraCollisionOverrideActive) return;
	bReservedDirectWarpCameraCollisionOverrideActive = false;

	if (AMyProject1Character* MyPlayerChar = PlayerCharacter ? Cast<AMyProject1Character>(PlayerCharacter) : nullptr)
	{
		if (USpringArmComponent* Boom = MyPlayerChar->GetCameraBoom())
		{
			Boom->bDoCollisionTest = bReservedDirectWarpOriginalCameraCollisionTest;
		}
	}
}

// ----------------------------------------------------
// 1.5. ワープを伴わない「暗転を挟んだフラグ付与」の要求（NPCの表示切替など向け）
// ----------------------------------------------------
void UMyProject1GameInstance::RequestFadeThenGrantFlag(FName FlagName, AMyProject1Character* TargetCharacter)
{
	if (FlagName.IsNone() || !TargetCharacter) return;

	ReservedFlagToGrant = FlagName;
	ReservedFlagGrantTarget = TargetCharacter;

	BeginWarpFade(TargetCharacter);
}

// ----------------------------------------------------
// 1.5.5. ワープを伴わない「暗転を挟んだフラグ消去」の要求（NPCの表示切替など向け）
// ----------------------------------------------------
void UMyProject1GameInstance::RequestFadeThenRemoveFlag(FName FlagName, AMyProject1Character* TargetCharacter)
{
	if (FlagName.IsNone() || !TargetCharacter) return;

	ReservedFlagToRemove = FlagName;
	ReservedFlagRemoveTarget = TargetCharacter;

	// 同じ選択肢のActionType=Warp（またはWallWarp）が既にこのフレームで暗転を予約済みなら、
	// そちらの暗転にそのまま相乗りする（二重にOnWarpFadeOutRequestedを鳴らして暗転を壊さないため）。
	// フラグの消去自体はExecuteWarpProcessの先頭で必ず反映されるので、ここでreturnしても消え忘れない
	if (!ReservedWarpID.IsNone() || ReservedWallWarpLink.IsValid())
	{
		return;
	}

	BeginWarpFade(TargetCharacter);
}

// ----------------------------------------------------
// 1.5.6. 待機/睡眠による「暗転を挟んだ時間スキップ」の要求
// ----------------------------------------------------
void UMyProject1GameInstance::RequestFadeThenAdvanceTime(int32 MinutesToAdd, ACharacter* TargetCharacter, bool bIsSleep)
{
	if (MinutesToAdd <= 0 || !TargetCharacter) return;

	ReservedTimeSkipMinutes = MinutesToAdd;
	ReservedTimeSkipCharacter = TargetCharacter;
	ReservedTimeSkipIsSleep = bIsSleep;

	BeginWarpFade(TargetCharacter);
}

// ----------------------------------------------------
// 1.6. WallWarpLink用の「暗転を挟んだ軽量ワープ」の要求
// ----------------------------------------------------
void UMyProject1GameInstance::RequestFadeThenWallWarp(AWallWarpLink* SourceLink, ACharacter* TargetCharacter)
{
	if (!SourceLink || !TargetCharacter) return;

	ReservedWallWarpLink = SourceLink;
	ReservedWallWarpCharacter = TargetCharacter;

	BeginWarpFade(TargetCharacter);
}

// ----------------------------------------------------
// 1.6.5. UDialogComponent（ActionType=ShowTextDuringFade）用の「暗転を挟んだナレーション表示」の要求
// ----------------------------------------------------
void UMyProject1GameInstance::RequestFadeThenShowNarration(UDialogComponent* NarrationComponent, ACharacter* TargetCharacter)
{
	if (!NarrationComponent || !TargetCharacter) return;

	ReservedNarrationComponent = NarrationComponent;

	BeginWarpFade(TargetCharacter);
}

// ----------------------------------------------------
// 1.6.6. ナレーション全行読了後、UDialogComponentから呼ばれる明転再開の要求
// ----------------------------------------------------
void UMyProject1GameInstance::ResumeFadeInAfterNarration(UDialogComponent* NarrationComponent, FName NextDialogID)
{
	// 追加アクション（TriggerEvent等）が暗転を別の暗転セリフ（イベント開始ナレーション等）へ引き継いだ場合。
	// bWaitingForNarrationCompletionがtrueなのはその新しいセリフの待ちなので、ここで明転してはいけない
	// （してしまうと元の場所で明転した後、セリフ終了時に改めて暗転し直すことになる）。
	// 明転は新しいセリフの後続処理（ワープ→HandleWarpFadeInComplete）が行うので、会話の継続先だけ予約する。
	// 別マップ行きの場合は、その時のExecuteWarpProcessがこの予約をStashDialogForCrossLevelResumeへ移す
	if (bNarrationHandedOver)
	{
		bNarrationHandedOver = false;
		ReservedNarrationResumeComponent = NarrationComponent;
		ReservedNarrationResumeNextDialogID = NextDialogID;
		return;
	}

	// HandleWarpFadeOutCompleteが保留していたFadeInタイマーを、ここで初めて開始する
	if (!bWaitingForNarrationCompletion)
	{
		// 読了時に実行した追加アクション（ワープ等）のBeginWarpFadeが、既に暗転を引き継いで
		// 明転タイマーを開始済みの場合。明転完了後（HandleWarpFadeInComplete）に会話を終了／継続できるよう、
		// 継続先だけ登録する（登録しないと会話が閉じず、入力ロックされたまま固まる）
		if (GetTimerManager().IsTimerActive(WarpFadeInTimerHandle))
		{
			if (bHasPendingWarp)
			{
				// その追加アクションのワープが別マップ行き（OpenLevel待ち）なら、NarrationComponentはこの後
				// 破棄されるため、再開／終了に必要な情報をGameInstanceへ移して新しいレベルで会話を片付ける
				StashDialogForCrossLevelResume(NarrationComponent, NextDialogID);
			}
			else
			{
				ReservedNarrationResumeComponent = NarrationComponent;
				ReservedNarrationResumeNextDialogID = NextDialogID;
			}
		}
		return;
	}
	bWaitingForNarrationCompletion = false;

	ReservedNarrationResumeComponent = NarrationComponent;
	ReservedNarrationResumeNextDialogID = NextDialogID;

	// WBP_LoadingScreen側へ「暗転アニメーション終了時に止めていた自動明転を、今開始してよい」と合図する
	OnNarrationReadyToFadeIn.Broadcast();

	GetTimerManager().SetTimer(WarpFadeInTimerHandle, this,
		&UMyProject1GameInstance::HandleWarpFadeInComplete, WarpFadeInDuration, false);
}

void UMyProject1GameInstance::StashDialogForCrossLevelResume(UDialogComponent* DialogComponent, FName NextDialogID)
{
	bPendingCrossLevelDialogResume = true;
	PendingCrossLevelDialogTable = DialogComponent->GetCurrentTable();
	PendingCrossLevelDialogRowName = NextDialogID;
	PendingCrossLevelDialogSpeakerName = DialogComponent->GetCurrentSpeakerName();
	// 話しかけていたNPCは新しいレベルに存在しないため、TriggerEventの抽選に必要なプール情報も控えておく
	if (!DialogComponent->GetEventPoolSourceForResume(PendingCrossLevelEventPoolTable, PendingCrossLevelEventPoolID))
	{
		PendingCrossLevelEventPoolTable.Reset();
		PendingCrossLevelEventPoolID = NAME_None;
	}
}

bool UMyProject1GameInstance::ReserveDialogResumeAfterWarp(UDialogComponent* DialogComponent, FName NextDialogID)
{
	if (!DialogComponent || ReservedWarpID.IsNone()) return false;

	ReservedNarrationResumeComponent = DialogComponent;
	ReservedNarrationResumeNextDialogID = NextDialogID;
	return true;
}

// ----------------------------------------------------
// 1.6.7. ASleepPointの睡眠イベント専用の暗転セリフ（既存のUDialogComponent::OnFadeNarrationLine/
//        OnFadeNarrationClosed表示UIをそのまま流用する。UDialogComponentの内部状態・会話フローは経由しない）
// ----------------------------------------------------
void UMyProject1GameInstance::BeginSleepEventNarration(const FText& NarrationText, float DisplaySeconds, ASleepPoint* SleepPointContext, AMyProject1Character* PlayerCharacter)
{
	if (!SleepPointContext || !PlayerCharacter) return;

	UDialogComponent* PlayerDialogComp = PlayerCharacter->FindComponentByClass<UDialogComponent>();
	if (!PlayerDialogComp) return;

	SleepEventNarrationSource = SleepPointContext;
	SleepEventNarrationPlayer = PlayerCharacter;

	// 既存の暗転セリフUI（ActionType=ShowTextDuringFadeが使っているのと同じ表示）をそのまま鳴らすだけ。
	// TryStartDialog等は一切呼ばないため、UDialogComponent側の会話状態（CurrentDialogData等）には触れない
	PlayerDialogComp->OnFadeNarrationLine.Broadcast(NarrationText);

	GetTimerManager().SetTimer(SleepEventNarrationTimerHandle, this,
		&UMyProject1GameInstance::HandleSleepEventNarrationTimerComplete, FMath::Max(DisplaySeconds, 0.1f), false);
}

void UMyProject1GameInstance::HandleSleepEventNarrationTimerComplete()
{
	// 後片付けしてからASleepPoint側のイベント発動処理へつなぐ
	ASleepPoint* SleepPointContext = SleepEventNarrationSource.Get();
	AMyProject1Character* PlayerCharacter = SleepEventNarrationPlayer.Get();
	SleepEventNarrationSource.Reset();
	SleepEventNarrationPlayer.Reset();

	if (UDialogComponent* PlayerDialogComp = PlayerCharacter ? PlayerCharacter->FindComponentByClass<UDialogComponent>() : nullptr)
	{
		PlayerDialogComp->OnFadeNarrationClosed.Broadcast();
	}

	if (SleepPointContext && PlayerCharacter)
	{
		SleepPointContext->OnSleepEventNarrationFinished(PlayerCharacter);
	}
}

void UMyProject1GameInstance::ResumeFadeInAfterSleepEvent()
{
	// HandleWarpFadeOutCompleteが保留していたFadeInタイマーを、ここで初めて開始する
	if (!bWaitingForNarrationCompletion) return;
	bWaitingForNarrationCompletion = false;

	// WBP_LoadingScreen側へ「暗転アニメーション終了時に止めていた自動明転を、今開始してよい」と合図する
	OnNarrationReadyToFadeIn.Broadcast();

	// まだ画面が真っ暗な今のうちに、保留中の時間経過・疲労反映を確定させる（明転して時計が見える
	// 状態になってから急に時間が進むと違和感があるため、明転が始まる直前に反映する）
	ApplyPendingSleepTimeAdvanceIfNeeded();

	GetTimerManager().SetTimer(WarpFadeInTimerHandle, this,
		&UMyProject1GameInstance::HandleWarpFadeInComplete, WarpFadeInDuration, false);
}

// ----------------------------------------------------
// 1.7. 暗転演出の共通処理（入力停止→暗転タイマー予約→UIへ合図）
// ----------------------------------------------------
void UMyProject1GameInstance::BeginWarpFade(ACharacter* TargetCharacter)
{
	if (!TargetCharacter) return;

	if (APlayerController* PC = Cast<APlayerController>(TargetCharacter->GetController()))
	{
		TargetCharacter->DisableInput(PC);
	}
	InputDisabledCharacter = TargetCharacter;

	// 既に画面が真っ暗な状態を保持中（睡眠イベントの暗転セリフ終了直後にStartEventが新たなワープを
	// 要求した場合等）なら、二重に暗転アニメーションを要求せず、実移動だけ行って明転へ引き継ぐ。
	// ここでbWaitingForNarrationCompletionを解除しないと、この後のExecuteWarpProcessが完了しても
	// HandleWarpFadeOutCompleteが自動明転タイマーのセットを保留し続け、画面が真っ暗なまま
	// 入力不能（EnableInputが呼ばれない）で固まってしまう
	if (bWaitingForNarrationCompletion)
	{
		bWaitingForNarrationCompletion = false;
		ExecuteWarpProcess();

		// ExecuteWarpProcess内でさらに別の暗転セリフ（bPendingEventEndNarration等）が新規に予約され、
		// bWaitingForNarrationCompletionが再度trueに立て直された場合、まだ画面を明転させてはいけない
		// （HandleWarpFadeOutCompleteの「if (bWaitingForNarrationCompletion) return;」と同じガード）。
		// その新しい暗転セリフ側の表示完了処理が、改めてBeginWarpFadeを呼び直して明転へつなぐ
		if (bWaitingForNarrationCompletion)
		{
			// 会話の暗転セリフの読了時に実行した追加アクション（TriggerEvent等）が始めたイベント開始ナレーション等。
			// 続けて呼ばれるResumeFadeInAfterNarrationが、これを会話自身の待ちと取り違えて明転しないよう目印を残す
			bNarrationHandedOver = true;
			return;
		}

		// まだ画面が真っ暗な今のうちに、保留中の睡眠による時間経過を確定させる（HandleWarpFadeOutCompleteと同じ順序）。
		// 睡眠イベントの終了ナレーション経由（BeginEventEndNarration→ContinueEventAfterEndNarration）では
		// こちらの経路でしか明転に入らず、ここで確定しないと保留したまま時間が進まなくなる
		ApplyPendingSleepTimeAdvanceIfNeeded();

		// WBP_LoadingScreen側へ「暗転アニメーション終了時に止めていた自動明転を、今開始してよい」と合図する
		OnNarrationReadyToFadeIn.Broadcast();

		GetTimerManager().SetTimer(WarpFadeInTimerHandle, this,
			&UMyProject1GameInstance::HandleWarpFadeInComplete, WarpFadeInDuration, false);
		return;
	}

	// 同じフレームで複数のRequest系が呼ばれても（フラグ消去の相乗り等）、暗転タイマーは1本だけ動かす
	if (!GetTimerManager().IsTimerActive(WarpFadeOutTimerHandle))
	{
		GetTimerManager().SetTimer(WarpFadeOutTimerHandle, this,
			&UMyProject1GameInstance::HandleWarpFadeOutComplete, WarpFadeOutDuration, false);
	}

	// UI（Widget）へ「暗転開始アニメーションを再生して！」と合図を送る
	OnWarpFadeOutRequested.Broadcast();
}

// ----------------------------------------------------
// 1.8. 暗転が終わった（＝画面が真っ暗になった）タイミングで自動的に呼ばれる
// ----------------------------------------------------
void UMyProject1GameInstance::HandleWarpFadeOutComplete()
{
	ExecuteWarpProcess();

	// ShowTextDuringFadeのナレーション表示中は、プレイヤーが全行読み終えるまで明転させない。
	// ResumeFadeInAfterNarrationが呼ばれた時点で改めてこのタイマーをセットする
	if (bWaitingForNarrationCompletion)
	{
		return;
	}

	// まだ画面が真っ暗な今のうちに、保留中の時間経過・疲労反映を確定させる（bHasActiveEventが
	// 立っている＝これからAnimEvent等が始まる場合は、内部ガードで自動的にスキップされ持ち越される）
	ApplyPendingSleepTimeAdvanceIfNeeded();

	GetTimerManager().SetTimer(WarpFadeInTimerHandle, this,
		&UMyProject1GameInstance::HandleWarpFadeInComplete, WarpFadeInDuration, false);
}

// ----------------------------------------------------
// 1.9. 明転が終わったタイミングで自動的に呼ばれ、入力を戻す
// ----------------------------------------------------
void UMyProject1GameInstance::HandleWarpFadeInComplete()
{
	if (ACharacter* Character = InputDisabledCharacter.Get())
	{
		if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
		{
			Character->EnableInput(PC);
		}
	}
	InputDisabledCharacter.Reset();

	// ShowTextDuringFadeのナレーション読了後の明転であれば、通常のBeginAnimEventSequenceIfNeededではなく
	// DialogComponent側にNextDialogIDへの会話継続（またはCloseDialog）を委ねる
	if (UDialogComponent* NarrationComponent = ReservedNarrationResumeComponent.Get())
	{
		// 暗転セリフの追加アクション（TriggerEvent）で始まったAnimationSequenceのイベントが終わるまでは、会話を継続しない。
		// 継続すると次の行（NextDialogID）が表示されてログが出たまま、AnimEventが始まってしまう。
		// 予約は保持したままAnimEventだけを開始し、イベント終了後の明転完了（再びここ）でNextDialogIDへ継続する
		if (IsActiveEventPendingAnimationSequence())
		{
			BeginAnimEventSequenceIfNeeded();
			return;
		}

		FName NextDialogID = ReservedNarrationResumeNextDialogID;
		ReservedNarrationResumeComponent.Reset();
		ReservedNarrationResumeNextDialogID = NAME_None;

		NarrationComponent->ResumeAfterFadeNarration(NextDialogID);

		// 暗転セリフの追加アクション（TriggerEvent）で始まったイベントがClearCondition=AnimationSequenceの場合、
		// 通常のワープ明転後と同じくここでAnimEventを開始する。進行中イベントが無い／開始済みなら何もしない
		BeginAnimEventSequenceIfNeeded();
		return;
	}

	// 別マップへのワープ後：再開予約したDialogComponentは破棄済みのため、新しいレベルのプレイヤーで会話を再開する
	if (bPendingCrossLevelDialogResume)
	{
		ResumeDialogAfterCrossLevelWarp();
		return;
	}

	// 保留中の時間経過・疲労反映は、ここ（明転が終わって画面が見える状態）ではなく、暗転がまだ真っ暗な
	// うちに明転を始める直前（HandleWarpFadeOutComplete/ResumeFadeInAfterSleepEvent）で確定済み
	BeginAnimEventSequenceIfNeeded();

	// イベントのActionType=StartDialogで予約された会話は、戻り先への移動と明転が終わったここで始める
	StartPendingEventDialogIfNeeded();
}

void UMyProject1GameInstance::ResumeDialogAfterCrossLevelWarp()
{
	ACharacter* PlayerCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	UDialogComponent* DialogComponent = PlayerCharacter ? PlayerCharacter->FindComponentByClass<UDialogComponent>() : nullptr;
	if (!DialogComponent)
	{
		// ALoadingGameModeが待機中で、新しいレベルのプレイヤーがまだ生成されていない。生成されるまで待つ
		FTimerHandle RetryTimerHandle;
		GetTimerManager().SetTimer(RetryTimerHandle, this,
			&UMyProject1GameInstance::ResumeDialogAfterCrossLevelWarp, 0.1f, false);
		return;
	}

	// 別マップへ移った先でAnimationSequenceのイベントを行う場合も、イベントが終わるまで会話を再開しない（引き継ぎ情報は保持する）。
	// イベント終了後の明転完了（HandleWarpFadeInComplete）で再びここを通った時に再開する
	if (IsActiveEventPendingAnimationSequence())
	{
		BeginAnimEventSequenceIfNeeded();
		return;
	}

	UDataTable* DialogTable = PendingCrossLevelDialogTable.LoadSynchronous();
	const FName RowName = PendingCrossLevelDialogRowName;
	bPendingCrossLevelDialogResume = false;
	PendingCrossLevelDialogTable.Reset();
	PendingCrossLevelDialogRowName = NAME_None;

	// NPCがいなくてもログに「NPC名：セリフ」が出るよう、話者名だけ引き継ぐ
	DialogComponent->SetResumedSpeakerName(PendingCrossLevelDialogSpeakerName);
	PendingCrossLevelDialogSpeakerName.Empty();

	// 同様に、TriggerEventのイベント抽選に必要なNPCのプール情報も引き継ぐ
	DialogComponent->SetResumedEventPoolSource(PendingCrossLevelEventPoolTable, PendingCrossLevelEventPoolID);
	PendingCrossLevelEventPoolTable.Reset();
	PendingCrossLevelEventPoolID = NAME_None;

	// 話しかけていたNPCは元のマップにいたため、新しいレベルでは相手なし（nullptr）で続ける。
	// 続きの行が無い（暗転セリフの追加アクションで別マップへ移った等）場合や開始できなかった場合も、
	// 元のマップの会話中だった入力モード（UI操作・カーソル表示）がビューポートに残っているため、
	// CloseDialogで元に戻す
	if (RowName.IsNone() || !DialogTable || !DialogComponent->TryStartDialog(RowName, DialogTable, nullptr))
	{
		DialogComponent->CloseDialog();
	}

	// 暗転セリフの追加アクション（TriggerEvent）で始まったイベントが別マップ行きでClearCondition=AnimationSequenceの場合、
	// 通常のワープ明転後（HandleWarpFadeInComplete）と同じくここでAnimEventを開始する。進行中イベントが無い／開始済みなら何もしない
	BeginAnimEventSequenceIfNeeded();
}

void UMyProject1GameInstance::ResumeDialogAfterEventIfNeeded()
{
	if (IsActiveEventPendingAnimationSequence()) return;

	if (UDialogComponent* NarrationComponent = ReservedNarrationResumeComponent.Get())
	{
		const FName NextDialogID = ReservedNarrationResumeNextDialogID;
		ReservedNarrationResumeComponent.Reset();
		ReservedNarrationResumeNextDialogID = NAME_None;

		NarrationComponent->ResumeAfterFadeNarration(NextDialogID);
	}
	else if (bPendingCrossLevelDialogResume)
	{
		ResumeDialogAfterCrossLevelWarp();
	}
}

void UMyProject1GameInstance::StartPendingEventDialogIfNeeded()
{
	if (PendingEventDialogRowName.IsNone()) return;

	ACharacter* PlayerCharacter = UGameplayStatics::GetPlayerCharacter(this, 0);
	UDialogComponent* DialogComponent = PlayerCharacter ? PlayerCharacter->FindComponentByClass<UDialogComponent>() : nullptr;
	if (!DialogComponent)
	{
		// ALoadingGameModeが待機中で、別マップへ戻った先のプレイヤーがまだ生成されていない。生成されるまで待つ
		FTimerHandle RetryTimerHandle;
		GetTimerManager().SetTimer(RetryTimerHandle, this,
			&UMyProject1GameInstance::StartPendingEventDialogIfNeeded, 0.1f, false);
		return;
	}

	const FName RowName = PendingEventDialogRowName;
	PendingEventDialogRowName = NAME_None;

	// 進行中のイベントがある間（SuccessActionsでTriggerEventも実行した場合等）は、会話と重なってしまうため始めない
	if (bHasActiveEvent)
	{
		UE_LOG(LogTemp, Warning, TEXT("[Event] StartDialog '%s': 別のイベントが進行中のため会話を開始しない"), *RowName.ToString());
		return;
	}

	// 相手NPCは居ないため、TryStartDialogにはnullptrを渡す（別マップのワープ後に再開した会話と同じ）。
	// NPCがnullptrだとセリフがログに出ないため、別マップ再開と同じく話者名（空欄）を指定してログ出力を有効にする
	// （話者名は行のSpeakerNameがあればそれ、空欄ならセリフのみがログに出る）。フラグはCloseDialogで消える
	DialogComponent->SetResumedSpeakerName(FString());
	if (DialogComponent->TryStartDialog(RowName, DialogDataTable, nullptr))
	{
		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(PlayerCharacter))
		{
			RpgInterface->SetInputLocked(true);
		}
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("[Event] StartDialog '%s': DialogDataTable未設定、または行が見つからないため会話を開始できない"), *RowName.ToString());
	}
}

void UMyProject1GameInstance::ApplyPendingSleepTimeAdvanceIfNeeded()
{
	if (!bPendingSleepTimeAdvanceApply || bHasActiveEvent) return;
	bPendingSleepTimeAdvanceApply = false;

	const int32 Minutes = PendingSleepTimeAdvanceMinutes;
	const bool bIsSleep = PendingSleepTimeAdvanceIsSleep;
	AMyProject1Character* Character = Cast<AMyProject1Character>(PendingSleepTimeAdvanceCharacter.Get());
	PendingSleepTimeAdvanceCharacter.Reset();

	// スキップ中にまたいだ「時」の数（通常の時間経過が分0で1回ずつ処理するのと同じ数え方）。AdvanceTimeByで時刻が変わる前に開始時刻を控える
	const int32 StartMinutes = CurrentTimeInMinutes;
	const int32 HoursCrossed = (StartMinutes + Minutes) / 60 - StartMinutes / 60;

	AdvanceTimeBy(Minutes);

	// HandleFatigueTickは現実時間の経過にしか反応しないため、待機/睡眠でジャンプした分の疲労度は
	// ここで明示的に反映する（そうしないと待機による時間経過分の疲労上昇が抜け落ちる）
	if (Character)
	{
		Character->ApplyFatigueForSkippedMinutes(Minutes, bIsSleep);

		// ExStats17の自然減少も同様に、スキップした分数に応じてまとめて反映する（例：2時間スキップなら4減る）
		Character->ApplyExStats17DecayForElapsedMinutes(Minutes);

		// 欲求不満度も同様に、スキップ中にまたいだ「時」の数だけ増やす（例：2時間スキップなら4増える）
		Character->ApplyFrustrationIncreaseForElapsedHours(HoursCrossed);
	}
}

// ----------------------------------------------------
// 2. 暗転が終わった後に呼ばれる「実際の移動」
// ----------------------------------------------------
void UMyProject1GameInstance::ExecuteWarpProcess()
{
	// フラグ消去の予約は、Warp/WallWarp等の他の予約と同じ暗転に相乗りしている可能性があるため、
	// ここではreturnせず必ず先に消化してから、下の各分岐（Warp本来の移動など）へ続ける
	if (!ReservedFlagToRemove.IsNone())
	{
		if (AMyProject1Character* Character = ReservedFlagRemoveTarget.Get())
		{
			Character->RemoveFlag(ReservedFlagToRemove);
		}

		ReservedFlagToRemove = NAME_None;
		ReservedFlagRemoveTarget.Reset();
	}

	// 待機/睡眠による時間スキップの予約があれば、こちらで完結させる（RequestFadeThenAdvanceTime用）
	if (ReservedTimeSkipMinutes > 0)
	{
		// AdvanceTimeBy・疲労反映は、ここ（暗転が真っ暗になった直後）ではなく、実際に画面へ戻る最後の
		// 明転時まで保留する（ApplyPendingSleepTimeAdvanceIfNeeded参照）。イベントが当選した場合、
		// ここで先に時計を進めてしまうと、まだAnimEvent等の演出中なのに時計表示だけ起床時間になってしまうため
		bPendingSleepTimeAdvanceApply = true;
		PendingSleepTimeAdvanceMinutes = ReservedTimeSkipMinutes;
		PendingSleepTimeAdvanceCharacter = ReservedTimeSkipCharacter;
		PendingSleepTimeAdvanceIsSleep = ReservedTimeSkipIsSleep;

		if (AMyProject1Character* SkippedCharacter = Cast<AMyProject1Character>(ReservedTimeSkipCharacter.Get()))
		{
			// 睡眠（ASleepPoint::TryInteract経由）による時間スキップの場合、眠ったベッド自身の
			// bTriggerEventPoolOnSleepがtrueなら抽選を行う（金品を盗まれる等）。何かが起きる場合は、
			// まだ画面が真っ暗なこのタイミングで暗転セリフ→イベント発動まで進め、明転タイマーの自動開始は
			// 保留する（保留の解除＝明転再開はASleepPoint::StartPendingSleepEvent側が行う）
			if (ReservedTimeSkipIsSleep)
			{
				if (ASleepPoint* SleepPointContext = SkippedCharacter->GetPendingSleepPointContext())
				{
					if (SleepPointContext->TriggerSleepEventPoolIfEnabled(SkippedCharacter))
					{
						bWaitingForNarrationCompletion = true;
						SleepPointContext->BeginPendingSleepEvent(SkippedCharacter);
					}
				}
			}
		}

		ReservedTimeSkipMinutes = 0;
		ReservedTimeSkipCharacter.Reset();
		ReservedTimeSkipIsSleep = false;
		return;
	}

	// フラグ付与の予約（RequestFadeThenGrantFlag経由）を消化する。ActionType=Warp等が同じ暗転に相乗りしている
	// 場合があるため、ここではreturnせず、下の各分岐（Warp本来の移動など）へ続ける
	// （予約がフラグ付与だけなら、下の分岐はどれも予約なしで素通りする）
	if (!ReservedFlagToGrant.IsNone())
	{
		if (AMyProject1Character* Character = ReservedFlagGrantTarget.Get())
		{
			Character->AddFlag(ReservedFlagToGrant);
		}

		ReservedFlagToGrant = NAME_None;
		ReservedFlagGrantTarget.Reset();
	}

	// ShowTextDuringFadeのナレーション予約があれば、こちらで完結させる（RequestFadeThenShowNarration用）。
	// 通常のRequestFadeThen〇〇と異なり、ここではFadeInタイマーをまだ動かさない
	// （bWaitingForNarrationCompletionにより、HandleWarpFadeOutCompleteが自動セットを保留する）
	if (UDialogComponent* NarrationComponent = ReservedNarrationComponent.Get())
	{
		ReservedNarrationComponent.Reset();
		bWaitingForNarrationCompletion = true;
		bNarrationHandedOver = false;

		NarrationComponent->BeginFadeNarration();
		return;
	}

	// FEventDefinition::bShowNarrationOnStartの予約があれば、こちらで完結させる（StartEvent用）。
	// 上のReservedNarrationComponentと同じく、ここではFadeInタイマーをまだ動かさない
	// （bWaitingForNarrationCompletionにより、HandleWarpFadeOutCompleteが自動セットを保留する）
	if (bPendingEventStartNarration)
	{
		bPendingEventStartNarration = false;
		bWaitingForNarrationCompletion = true;

		BeginEventStartNarration();
		return;
	}

	// ClearCondition=Instantかつ bShowNarrationOnStart のイベントの予約があれば、こちらで完結させる（StartEvent用）。
	// bPendingEventStartNarrationと同じく、ここではFadeInタイマーをまだ動かさない
	if (bPendingInstantEventNarration)
	{
		bPendingInstantEventNarration = false;
		bWaitingForNarrationCompletion = true;

		BeginInstantEventNarration();
		return;
	}

	// FEventDefinition::bShowNarrationOnEndの予約があれば、こちらで完結させる（ResolveActiveEvent用）。
	// 上のbPendingEventStartNarrationと同じく、ここではFadeInタイマーをまだ動かさない
	// （bWaitingForNarrationCompletionにより、HandleWarpFadeOutCompleteが自動セットを保留する）
	if (bPendingEventEndNarration)
	{
		bPendingEventEndNarration = false;
		bWaitingForNarrationCompletion = true;

		BeginEventEndNarration();
		return;
	}

	// FWarpDestination::bShowFadeNarrationOnWarpの予約があれば、こちらで完結させる（RequestWarp用）。
	// 上のbPendingEventStartNarrationと同じく、ここではFadeInタイマーをまだ動かさない
	// （bWaitingForNarrationCompletionにより、HandleWarpFadeOutCompleteが自動セットを保留する）
	if (bPendingWarpDestinationNarration)
	{
		bPendingWarpDestinationNarration = false;
		bWaitingForNarrationCompletion = true;

		BeginWarpDestinationNarration();
		return;
	}

	// WallWarpLink経由の予約があれば、こちらで完結させる（RequestFadeThenWallWarp用）
	if (ReservedWallWarpLink.IsValid() && ReservedWallWarpCharacter.IsValid())
	{
		ReservedWallWarpLink->ExecuteWarpNow(ReservedWallWarpCharacter.Get());

		ReservedWallWarpLink.Reset();
		ReservedWallWarpCharacter.Reset();
		return;
	}

	// 直接指定のTransformへのワープ予約があれば、こちらで完結させる（RequestWarpToTransform用）
	if (ReservedDirectWarpCharacter.IsValid())
	{
		if (ACharacter* Character = ReservedDirectWarpCharacter.Get())
		{
			Character->SetActorTransform(ReservedDirectWarpTransform);

			if (APlayerController* PC = Cast<APlayerController>(Character->GetController()))
			{
				PC->SetControlRotation(ReservedDirectWarpTransform.GetRotation().Rotator());
			}

			// 以下の一時変更はイベント用（bIsEventContext）のテレポート専用。戦闘敗北時のPlayerStartへの復帰では
			// 元に戻す側（ResolveActiveEvent）が走らないため行わない
			if (bReservedDirectWarpIsEventContext)
			{
				// EventContextActor（BP_SleepPoint等）のTransformはベッド什器の寝る位置（床より高い）にあることが多く、
				// この後PlayAnimSequenceEventがMovementModeを止める（BeginAnimEventSequenceIfNeeded参照）までの間、
				// 床が近くに見つからずFalling状態になり重力で落下して見えてしまう。MovementMode自体は
				// PlayAnimSequenceEvent側の「元のモードを記憶して戻す」処理と衝突するため触らず、
				// GravityScaleだけ一時的に0にして視覚的な落下を止める（ResolveActiveEventで元に戻す）
				if (UCharacterMovementComponent* Movement = Character->GetCharacterMovement())
				{
					ReservedDirectWarpOriginalGravityScale = Movement->GravityScale;
					Movement->GravityScale = 0.0f;
				}

				// EventContextActorの座標が台のコリジョンに埋まっている（台の上面より低い）場合、ワープ後にCharacterMovementが
				// 押し出し・床判定で台の上へ持ち上げてくれるかは、周囲のコリジョン（ランドスケープ等との同時重なり）次第で
				// 成否が変わり、失敗するとその位置のままAnimEventの固定位置になって台に埋まる。
				// 移動コンポーネント任せにせず、座標の少し上から真下へカプセルをスイープして、立てる位置（台の上面）へ明示的に置き直す。
				// 何にも当たらなかった場合や、スイープ開始地点が既に埋まっていた場合は何もせず元の位置のままにする
				if (const UCapsuleComponent* WarpCapsule = Character->GetCapsuleComponent())
				{
					const FVector WarpLocation = Character->GetActorLocation();
					const FVector SweepStart = WarpLocation + FVector(0.0f, 0.0f, 150.0f);
					const FVector SweepEnd = WarpLocation - FVector(0.0f, 0.0f, 150.0f);

					FCollisionQueryParams SweepParams(SCENE_QUERY_STAT(EventWarpSnapToSurface), false, Character);
					if (const AActor* WarpContextActor = ActiveEventContextActor.Get())
					{
						SweepParams.AddIgnoredActor(WarpContextActor);
					}

					FHitResult SurfaceHit;
					const bool bHitSurface = GetWorld()->SweepSingleByChannel(SurfaceHit, SweepStart, SweepEnd, FQuat::Identity, ECC_Pawn,
						FCollisionShape::MakeCapsule(WarpCapsule->GetScaledCapsuleRadius(), WarpCapsule->GetScaledCapsuleHalfHeight()), SweepParams);
					if (bHitSurface && !SurfaceHit.bStartPenetrating)
					{
						Character->SetActorLocation(FVector(WarpLocation.X, WarpLocation.Y, SurfaceHit.Location.Z), false, nullptr, ETeleportType::TeleportPhysics);
					}
				}

				// EventContextActor（BP_SleepPoint等）やその周囲の壁等にCameraBoom（SpringArm）の衝突判定が
				// ヒットし、カメラが引き寄せられて（キャラに埋まって）見えるテレポート直後の一瞬だけを防ぎたいので、
				// ここでは無効化のみ行う。ずっと無効のままだとカメラ回転時に壁を素通しして裏が見えてしまうため、
				// AnimEvent再生開始時点（RestoreDirectWarpCameraCollisionTestIfNeeded）ですぐ元に戻す
				if (AMyProject1Character* MyCharacter = Cast<AMyProject1Character>(Character))
				{
					if (USpringArmComponent* Boom = MyCharacter->GetCameraBoom())
					{
						bReservedDirectWarpOriginalCameraCollisionTest = Boom->bDoCollisionTest;
						Boom->bDoCollisionTest = false;
						bReservedDirectWarpCameraCollisionOverrideActive = true;
					}
				}
			}
		}

		ReservedDirectWarpCharacter.Reset();
		return;
	}

	// 予約された情報がなければ何もしない
	if (!ReservedPlayer.IsValid() || ReservedWarpID.IsNone() || !WarpDataTable) return;

	FWarpDestination* WarpData = WarpDataTable->FindRow<FWarpDestination>(ReservedWarpID, TEXT("WarpContext"));
	if (!WarpData) return;

	FName CurrentLevelName = FName(*UGameplayStatics::GetCurrentLevelName(GetWorld()));
	FName TargetLevelName = WarpData->TargetLevelName;

	bool bIsSameLevel = TargetLevelName.IsNone() || (TargetLevelName == CurrentLevelName);

	if (bIsSameLevel)
	{
		// 【パターンA】同じマップの場合：暗転した画面の裏で座標を移動させる
		if (ReservedPlayer.IsValid())
		{
			ReservedPlayer->SetActorTransform(WarpData->DestinationTransform);

			// カメラの向きも合わせる
			if (APlayerController* PC = Cast<APlayerController>(ReservedPlayer->GetController()))
			{
				PC->SetControlRotation(WarpData->DestinationTransform.GetRotation().Rotator());
			}

			// イベント分岐で敗北→同一レベル内の施設へワープしてきた場合、HP・Staminaを全快させて復帰させる
			if (bHasActiveEvent)
			{
				if (AMyProject1Character* MyChar = Cast<AMyProject1Character>(ReservedPlayer.Get()))
				{
					MyChar->Revive(MyChar->MyStats.MaxHP);
					MyChar->MyStats.Stamina = MyChar->MyStats.MaxStamina;
					if (MyChar->OnStaminaChangedDelegate.IsBound())
					{
						MyChar->OnStaminaChangedDelegate.Broadcast(MyChar->MyStats.Stamina, MyChar->MyStats.MaxStamina);
					}
				}
			}
		}
		// 明転と入力復帰は、この関数の呼び出し元であるHandleWarpFadeOutCompleteが
		// WarpFadeInDuration秒後に自動的に処理する（同じマップ/別マップどちらの場合も共通）
	}
	else
	{
		// 【パターンB】別のマップの場合：座標を記憶して、マップを開く
		bHasPendingWarp = true;
		PendingWarpTransform = WarpData->DestinationTransform;

		// Warp+NextDialogIDで再開予約したDialogComponentは、この後のOpenLevelでキャラクターごと破棄される。
		// 再開に必要な情報だけをGameInstanceへ移し、新しいレベルのHandleWarpFadeInCompleteで再開する
		if (UDialogComponent* ResumeComponent = ReservedNarrationResumeComponent.Get())
		{
			StashDialogForCrossLevelResume(ResumeComponent, ReservedNarrationResumeNextDialogID);
			ReservedNarrationResumeComponent.Reset();
			ReservedNarrationResumeNextDialogID = NAME_None;
		}

		// クエスト・所持品・装備・ステータス（称号フラグ含む）は、レベル移動でキャラクターが
		// 再生成されると初期値に戻ってしまう。消える前の状態を一時スナップショットとして記憶しておき、
		// 新しいキャラクターのBeginPlay（ApplyPendingCharacterLoad）に読み戻させる。
		//
		// スナップショットとOpenLevelは次のTickまで遅らせる。暗転セリフの読了後（画面が既に真っ暗）に
		// 実行した追加アクションのWarpは、BeginWarpFadeがこの関数をその場で同期実行するため、
		// 同じ呼び出しの中でWarpより後に実行される処理（装備没収・返却、アイテム増減、ステータス変化、フラグ消去等）が
		// スナップショットに入らず、新しいレベルで消えてしまう。次のTickなら、それらが全て終わった状態を保存できる
		const TWeakObjectPtr<ACharacter> WeakTravelPlayer = ReservedPlayer;
		GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(this, [this, WeakTravelPlayer, TargetLevelName]()
		{
			if (AMyProject1Character* MyChar = Cast<AMyProject1Character>(WeakTravelPlayer.Get()))
			{
				if (UMyProject1SaveGame* Snapshot = CapturePlayerStateSnapshot(MyChar))
				{
					PendingLoadSaveGame = Snapshot;
				}

				// スナップショットのステータスには時限バフの加算分が含まれるため、期限管理も新しいキャラクターへ引き継ぐ
				MyChar->StashTimedBuffsForLevelTravel();
			}

			UGameplayStatics::OpenLevel(GetWorld(), TargetLevelName);
		}));
	}

	// 予約情報をリセットしておく
	ReservedWarpID = NAME_None;
	ReservedPlayer.Reset();
}

// ----------------------------------------------------
// 3. レベル移動後の座標適用（既存のまま）[cite: 10]
// ----------------------------------------------------
void UMyProject1GameInstance::ApplyPendingWarp(ACharacter* PlayerCharacter)
{
	if (!PlayerCharacter || !bHasPendingWarp) return;

	PlayerCharacter->SetActorTransform(PendingWarpTransform);

	if (APlayerController* PC = Cast<APlayerController>(PlayerCharacter->GetController()))
	{
		PC->SetControlRotation(PendingWarpTransform.GetRotation().Rotator());
		PC->SetViewTarget(PlayerCharacter);
	}

	bHasPendingWarp = false;
}

// ----------------------------------------------------
// デバッグワープメニュー等がBP側で一覧UIを組み立てるためのデータ取得
// ----------------------------------------------------
TArray<FWarpDestinationInfo> UMyProject1GameInstance::GetAllWarpDestinations() const
{
	TArray<FWarpDestinationInfo> Result;
	if (!WarpDataTable) return Result;

	for (const FName& RowName : WarpDataTable->GetRowNames())
	{
		const FWarpDestination* Row = WarpDataTable->FindRow<FWarpDestination>(RowName, TEXT("GetAllWarpDestinations"));
		if (!Row) continue;

		FWarpDestinationInfo Info;
		Info.WarpID = RowName;
		Info.DisplayName = Row->DisplayName.IsEmpty() ? FText::FromName(RowName) : Row->DisplayName;
		Result.Add(Info);
	}
	return Result;
}

// ----------------------------------------------------
// セーブ/ロード
// ----------------------------------------------------

const FString UMyProject1GameInstance::AutoSaveSlotName = TEXT("AutoSave");

FString UMyProject1GameInstance::GetManualSaveSlotName(int32 SlotIndex)
{
	// 呼び出し側のミスで範囲外が来ても安全なスロット名になるようクランプする
	SlotIndex = FMath::Clamp(SlotIndex, 1, NumManualSaveSlots);
	return FString::Printf(TEXT("SaveSlot%d"), SlotIndex);
}

UMyProject1SaveGame* UMyProject1GameInstance::CapturePlayerStateSnapshot(AMyProject1Character* Character)
{
	if (!Character) return nullptr;

	UMyProject1SaveGame* SaveObj = Cast<UMyProject1SaveGame>(UGameplayStatics::CreateSaveGameObject(UMyProject1SaveGame::StaticClass()));
	if (!SaveObj) return nullptr;

	// 位置と所属レベル
	SaveObj->PlayerLevelName = FName(*UGameplayStatics::GetCurrentLevelName(GetWorld()));
	SaveObj->PlayerTransform = Character->GetActorTransform();

	// ステータス（称号フラグ=UnlockedFlagsもMyStatsに含まれる）
	SaveObj->PlayerStats = Character->MyStats;

	// 装備
	SaveObj->EquippedItems = Character->CurrentEquippedItems;

	// 所持品
	if (UInventoryComponent* Inv = Character->FindComponentByClass<UInventoryComponent>())
	{
		SaveObj->InventoryContent = Inv->InventoryContent;
		SaveObj->Gil = Inv->Gil;
		SaveObj->ObtainedRareItemIDs = Inv->ObtainedRareItemIDs;
	}

	// 没収されて保管中の持ち物
	if (Character->ConfiscationComp)
	{
		SaveObj->ConfiscatedStashes = Character->ConfiscationComp->Stashes;
	}

	// クエスト進行
	if (UQuestComponent* Quest = Character->GetQuestComponent())
	{
		SaveObj->ActiveQuests = Quest->ActiveQuests;
		SaveObj->CompletedQuests = Quest->CompletedQuests;
		SaveObj->EverCompletedQuestIDs = Quest->EverCompletedQuestIDs;
	}

	// アビリティ（習得済み一覧とホットバー割り当て）
	if (Character->AbilityComp)
	{
		SaveObj->bHasAbilityData = true;
		SaveObj->LearnedAbilities = Character->AbilityComp->LearnedAbilities;
		SaveObj->HotbarSlots = Character->AbilityComp->HotbarSlots;
	}

	// 傷・タトゥー・ピアス・病気
	if (USkinOverlayComponent* Skin = Character->FindComponentByClass<USkinOverlayComponent>())
	{
		SaveObj->ActiveTattoos = Skin->GetActiveTattoos();
		SaveObj->ActiveScars = Skin->GetActiveScars();
		SaveObj->ActivePiercings = Skin->GetActivePiercings();
		SaveObj->ActiveDiseases = Skin->GetActiveDiseases();
	}

	// 暦・時間（GameInstance常駐データ）
	SaveObj->CurrentTimeInMinutes = CurrentTimeInMinutes;
	SaveObj->CurrentYear = CurrentYear;
	SaveObj->CurrentMonth = CurrentMonth;
	SaveObj->CurrentDay = CurrentDay;
	SaveObj->TotalElapsedDays = TotalElapsedDays;
	SaveObj->CurrentCycleState = CurrentCycleState;
	SaveObj->CycleMode = CycleMode;
	SaveObj->CycleStartDay = CycleStartDay;
	SaveObj->CycleModeEndDay = CycleModeEndDay;

	return SaveObj;
}

bool UMyProject1GameInstance::SaveCurrentGame(const FString& SlotName)
{
	APlayerController* PC = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	AMyProject1Character* Character = PC ? Cast<AMyProject1Character>(PC->GetPawn()) : nullptr;
	if (!Character) return false;

	UMyProject1SaveGame* SaveObj = CapturePlayerStateSnapshot(Character);
	if (!SaveObj) return false;

	// スロット一覧UIに出す見出し情報。ゲーム進行の復元には使わないので、ここ（明示セーブ）でのみ埋める。
	SaveObj->SavedAtRealTime = FDateTime::Now();
	SaveObj->PlayerDisplayName = SaveObj->PlayerStats.NPCName.IsEmpty() ? Character->CharacterName : SaveObj->PlayerStats.NPCName;

	return UGameplayStatics::SaveGameToSlot(SaveObj, SlotName, 0);
}

bool UMyProject1GameInstance::AutoSaveGame()
{
	return SaveCurrentGame(AutoSaveSlotName);
}

bool UMyProject1GameInstance::LoadSavedGame(const FString& SlotName)
{
	UMyProject1SaveGame* Loaded = Cast<UMyProject1SaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Loaded) return false;

	// レベル移動後、新しいキャラクターのBeginPlayから読み込まれるまで保持しておく
	PendingLoadSaveGame = Loaded;

	// 暦・時間はGameInstance常駐データなので即座に反映
	CurrentTimeInMinutes = Loaded->CurrentTimeInMinutes;
	CurrentYear = Loaded->CurrentYear;
	CurrentMonth = Loaded->CurrentMonth;
	CurrentDay = Loaded->CurrentDay;
	TotalElapsedDays = Loaded->TotalElapsedDays;
	CurrentCycleState = Loaded->CurrentCycleState;
	CycleMode = Loaded->CycleMode;
	CycleStartDay = Loaded->CycleStartDay;
	CycleModeEndDay = Loaded->CycleModeEndDay;

	// 傷・タトゥー・ピアス・病気の「箱」も先にGameInstance側へ反映しておく。
	// SkinOverlayComponent::BeginPlayがLoadOverlayStateFromGameInstance()で自動的に読みに来る。
	SavedActiveTattoos = Loaded->ActiveTattoos;
	SavedActiveScars = Loaded->ActiveScars;
	SavedActivePiercings = Loaded->ActivePiercings;
	SavedActiveDiseases = Loaded->ActiveDiseases;

	// 既存のワープ着地機構に相乗りして、保存された座標にキャラクターを出現させる
	bHasPendingWarp = true;
	PendingWarpTransform = Loaded->PlayerTransform;

	UGameplayStatics::OpenLevel(GetWorld(), Loaded->PlayerLevelName);
	return true;
}

bool UMyProject1GameInstance::DoesSaveGameExist(const FString& SlotName) const
{
	return UGameplayStatics::DoesSaveGameExist(SlotName, 0);
}

FSaveSlotDisplayInfo UMyProject1GameInstance::GetSaveSlotInfo(const FString& SlotName) const
{
	FSaveSlotDisplayInfo Info;
	Info.SlotName = SlotName;
	Info.bIsAutoSave = (SlotName == AutoSaveSlotName);

	// 手動スロット名（"SaveSlot3"等）から番号を取り出す。オートセーブは0のまま。
	if (!Info.bIsAutoSave && SlotName.StartsWith(TEXT("SaveSlot")))
	{
		Info.SlotIndex = FCString::Atoi(*SlotName.RightChop(8)); // "SaveSlot" は8文字
	}

	if (!UGameplayStatics::DoesSaveGameExist(SlotName, 0))
	{
		Info.bHasData = false;
		return Info;
	}

	const UMyProject1SaveGame* Loaded = Cast<UMyProject1SaveGame>(UGameplayStatics::LoadGameFromSlot(SlotName, 0));
	if (!Loaded)
	{
		// ファイルはあるが読めない（バージョン不整合など）。空き扱いにせず「壊れている」と分かる最低限だけ返す。
		Info.bHasData = false;
		return Info;
	}

	Info.bHasData = true;

	// 場所の表示名（対応表で引けなければレベル名そのまま）
	if (const FText* Mapped = LevelDisplayNameMap.Find(Loaded->PlayerLevelName))
	{
		Info.LocationName = *Mapped;
	}
	else
	{
		Info.LocationName = FText::FromName(Loaded->PlayerLevelName);
	}

	Info.PlayerName = Loaded->PlayerDisplayName;
	Info.PlayerLevel = Loaded->PlayerStats.Level;

	if (const UEnum* RankEnum = StaticEnum<EAdventurerRank>())
	{
		Info.RankText = RankEnum->GetDisplayNameTextByValue(static_cast<int64>(Loaded->PlayerStats.AdventurerRank));
	}

	Info.Gil = Loaded->Gil;
	Info.InGameYear = Loaded->CurrentYear;
	Info.InGameMonth = Loaded->CurrentMonth;
	Info.InGameDay = Loaded->CurrentDay;
	Info.TotalElapsedDays = Loaded->TotalElapsedDays;

	// 実時間のセーブ日時。旧セーブなど未設定（Ticks==0）の場合は空文字のままにしておく。
	if (Loaded->SavedAtRealTime.GetTicks() != 0)
	{
		Info.SavedAtText = Loaded->SavedAtRealTime.ToString(TEXT("%Y/%m/%d %H:%M"));
	}

	return Info;
}

TArray<FSaveSlotDisplayInfo> UMyProject1GameInstance::GetAllSaveSlotInfos() const
{
	TArray<FSaveSlotDisplayInfo> Result;
	Result.Reserve(NumManualSaveSlots + 1);

	// 先頭にオートセーブ、続いて手動スロット1〜5
	Result.Add(GetSaveSlotInfo(AutoSaveSlotName));
	for (int32 i = 1; i <= NumManualSaveSlots; ++i)
	{
		Result.Add(GetSaveSlotInfo(GetManualSaveSlotName(i)));
	}

	return Result;
}

bool UMyProject1GameInstance::ApplyPendingCharacterLoad(AMyProject1Character* Character)
{
	if (!Character || !PendingLoadSaveGame) return false;

	UMyProject1SaveGame* Loaded = PendingLoadSaveGame;

	// ステータス
	// ExtraStatDisplayNamesはゲームプレイで変化する値ではなく、Blueprint側で決める固定のログ表示ラベルなので、
	// セーブデータ（古いセーブには存在しない/未設定）で上書きせず、ロード前のキャラクター設定を維持する
	const TMap<FName, FString> PreservedExtraStatDisplayNames = Character->MyStats.ExtraStatDisplayNames;
	Character->MyStats = Loaded->PlayerStats;
	Character->MyStats.ExtraStatDisplayNames = PreservedExtraStatDisplayNames;

	// 所持品
	if (UInventoryComponent* Inv = Character->FindComponentByClass<UInventoryComponent>())
	{
		Inv->InventoryContent = Loaded->InventoryContent;
		Inv->Gil = Loaded->Gil;
		Inv->ObtainedRareItemIDs = Loaded->ObtainedRareItemIDs;
		Inv->OnInventoryUpdated.Broadcast();
	}

	// 没収されて保管中の持ち物
	if (Character->ConfiscationComp)
	{
		Character->ConfiscationComp->Stashes = Loaded->ConfiscatedStashes;
	}

	// クエスト進行
	if (UQuestComponent* Quest = Character->GetQuestComponent())
	{
		Quest->ActiveQuests = Loaded->ActiveQuests;
		Quest->CompletedQuests = Loaded->CompletedQuests;
		Quest->EverCompletedQuestIDs = Loaded->EverCompletedQuestIDs;
		Quest->OnQuestUpdated.Broadcast(NAME_None);
	}

	// アビリティ（アビリティ情報が書かれたセーブのみ。古いセーブでは現在の状態を維持する）
	if (Loaded->bHasAbilityData && Character->AbilityComp)
	{
		Character->AbilityComp->RestoreFromSave(Loaded->LearnedAbilities, Loaded->HotbarSlots);
	}

	// 装備（見た目・鎖・移動制限も含めて既存のEquipItemロジックで正しく再構築させる）
	if (Character->EquipmentDataTable)
	{
		for (const TPair<EEquipmentSlot, FName>& Pair : Loaded->EquippedItems)
		{
			if (FEquipmentData* Row = Character->EquipmentDataTable->FindRow<FEquipmentData>(Pair.Value, TEXT("LoadGameEquip")))
			{
				Character->EquipItem(Pair.Value, *Row);
			}
		}
	}

	// 装備が無い場合でも、所持している「だいじなもの」のステータス増減をロード後の所持品で再集計する
	Character->RefreshEquipmentStats();

	// サイクル状態はTotalElapsedDaysから再計算されるだけなので、明示的に呼んで最新化する
	Character->UpdateCycleState();

	Character->NotifyStatsChanged();

	PendingLoadSaveGame = nullptr;
	return true;
}

void UMyProject1GameInstance::AddLogHistoryEntry(const FString& Message, ELogMessageType InLogType)
{
	FLogHistoryEntry NewEntry;
	NewEntry.Message = Message;
	NewEntry.LogType = InLogType;
	LogHistory.Add(NewEntry);

	// 古いものから削除して上限件数を保つ
	while (LogHistory.Num() > MaxLogHistoryEntries)
	{
		LogHistory.RemoveAt(0);
	}
}

// ----------------------------------------------------
// イベント分岐システム
// ----------------------------------------------------
void UMyProject1GameInstance::StartEvent(FName EventID, ACharacter* PlayerCharacter, AActor* EventContextActor, TSoftObjectPtr<USkeletalMesh> ExtraParticipantMeshOverride, bool bHideContextActorDuringAnimEvent)
{
	if (!PlayerCharacter) { UE_LOG(LogTemp, Warning, TEXT("StartEvent: PlayerCharacter is null")); return; }
	if (!EventDefinitionDataTable) { UE_LOG(LogTemp, Warning, TEXT("StartEvent: EventDefinitionDataTable is not set on GameInstance")); return; }
	if (EventID.IsNone()) { UE_LOG(LogTemp, Warning, TEXT("StartEvent: EventID is None")); return; }
	if (bHasActiveEvent) { UE_LOG(LogTemp, Warning, TEXT("StartEvent: bHasActiveEvent is already true (ActiveEventID=%s)"), *ActiveEventID.ToString()); return; }

	// 前回イベントが異常終了した場合などに発動記録が残らないよう、開始時にもリセットしておく
	ActiveEventOGaugeTriggerCount = 0;

	FEventDefinition* Definition = EventDefinitionDataTable->FindRow<FEventDefinition>(EventID, TEXT("StartEvent"));
	if (!Definition) { UE_LOG(LogTemp, Warning, TEXT("StartEvent: EventID '%s' not found in EventDefinitionDataTable"), *EventID.ToString()); return; }

	// ClearCondition=Instantはワープを一切経由せず、その場でSuccessActionsだけを即時実行してすぐ終了する
	// （bHasActiveEventも立てない。睡眠中に金品を盗まれる等、施設への強制送致を伴わない即時イベント用）
	if (Definition->ClearCondition == EEventClearCondition::Instant)
	{
		// bShowNarrationOnStart/bShowNarrationOnEndなら、暗転を挟んでSuccessActionsの前後にセリフを表示する
		// （暗転後の処理はExecuteWarpProcess→BeginInstantEventNarration→HandleInstantEvent〜TimerComplete）
		const bool bInstantStartNarration = Definition->bShowNarrationOnStart && !Definition->EventStartNarrationText.IsEmpty();
		const bool bInstantEndNarration = Definition->bShowNarrationOnEnd && !Definition->EventEndNarrationText.IsEmpty();
		if (bInstantStartNarration || bInstantEndNarration)
		{
			bPendingInstantEventNarration = true;
			PendingInstantEventID = EventID;
			PendingInstantEventPlayer = PlayerCharacter;
			BeginWarpFade(PlayerCharacter);
			return;
		}

		ExecuteEventActionList(Definition->SuccessActions, PlayerCharacter);

		// 最後に呼ぶ会話を予約する（下のStartPendingEventDialogIfNeededで始まる）
		if (!Definition->ClearDialogRowName.IsNone())
		{
			PendingEventDialogRowName = Definition->ClearDialogRowName;
		}

		// 暗転を挟まない即時イベントなので、そのまま時間を進める
		const int32 AdvanceMinutes = FMath::RoundToInt(Definition->EventEndTimeAdvanceHours * 60.0f);
		if (AdvanceMinutes > 0)
		{
			bPendingSleepTimeAdvanceApply = true;
			PendingSleepTimeAdvanceMinutes = AdvanceMinutes;
			PendingSleepTimeAdvanceCharacter = PlayerCharacter;
			PendingSleepTimeAdvanceIsSleep = false;
			ApplyPendingSleepTimeAdvanceIfNeeded();
		}

		// 暗転を挟まないので、SuccessActionsのStartDialogで予約された会話もここで始める
		StartPendingEventDialogIfNeeded();
		return;
	}

	// bPlayAnimEventInPlaceはワープ先を使わないため、WarpID・EventContextActorの座標のどちらも検証しない
	const bool bPlayInPlace = Definition->bPlayAnimEventInPlace && Definition->ClearCondition == EEventClearCondition::AnimationSequence;
	if (!bPlayInPlace)
	{
		if (Definition->bUseContextActorLocationInsteadOfWarp)
		{
			if (!EventContextActor) { UE_LOG(LogTemp, Warning, TEXT("StartEvent: EventID '%s' has bUseContextActorLocationInsteadOfWarp but no EventContextActor"), *EventID.ToString()); return; }
		}
		else if (Definition->WarpID.IsNone())
		{
			UE_LOG(LogTemp, Warning, TEXT("StartEvent: EventID '%s' has no WarpID set"), *EventID.ToString());
			return;
		}
	}

	bHasActiveEvent = true;
	ActiveEventID = EventID;
	ActiveEventPlayer = PlayerCharacter;
	ActiveEventContextActor = EventContextActor;
	ActiveEventExtraMeshOverride = ExtraParticipantMeshOverride;
	bActiveEventHideContextActorDuringAnimEvent = bHideContextActorDuringAnimEvent;
	bAnimEventSequenceStarted = false;

	// ClearCondition=AnimationSequenceの場合、暗転明け後のPlayAnimSequenceEventでEventContextActor（NPC）の
	// 基準値をキャッシュするが、それより前（ワープの暗転待ち中）にAIの通常巡回で動いてしまうと、
	// キャッシュ時点で既に立ち位置がズレてしまう。ここで先んじてAIロジックを止めておく
	// （PlayAnimSequenceEvent側でも同じ処理をするため冪等、再開はResolveActiveEvent/PlayAnimEventStep完了時）
	if (Definition->ClearCondition == EEventClearCondition::AnimationSequence)
	{
		if (ACharacter* ContextCharacter = Cast<ACharacter>(EventContextActor))
		{
			if (AAIController* ContextAI = Cast<AAIController>(ContextCharacter->GetController()))
			{
				ContextAI->StopMovement();
				if (UBrainComponent* Brain = ContextAI->GetBrainComponent())
				{
					Brain->PauseLogic(TEXT("AnimSequenceEvent"));
				}
			}
		}
	}

	// bShowNarrationOnStartなら、実際のワープ要求より先に新規で暗転を要求する。暗転完了後の処理は
	// ExecuteWarpProcess→BeginEventStartNarrationへ続く（ReservedNarrationComponentと同じパターン）
	if (Definition->bShowNarrationOnStart && !Definition->EventStartNarrationText.IsEmpty())
	{
		bPendingEventStartNarration = true;
		BeginWarpFade(PlayerCharacter);
		return;
	}

	ContinueEventAfterStartNarration();
}

void UMyProject1GameInstance::BeginEventStartNarration()
{
	FEventDefinition* Definition = EventDefinitionDataTable
		? EventDefinitionDataTable->FindRow<FEventDefinition>(ActiveEventID, TEXT("BeginEventStartNarration"))
		: nullptr;
	ACharacter* PlayerChar = ActiveEventPlayer.Get();
	UDialogComponent* PlayerDialogComp = PlayerChar ? PlayerChar->FindComponentByClass<UDialogComponent>() : nullptr;

	if (!Definition || !PlayerDialogComp)
	{
		// 表示できない場合は演出なしでそのままワープへ進む。bWaitingForNarrationCompletionはtrueのまま
		// 渡すことで、この先のContinueEventAfterStartNarration→BeginWarpFadeが「既に暗転済み」として
		// 二重に暗転演出をせずそのまま続行できるようにする
		ContinueEventAfterStartNarration();
		return;
	}

	// 既存の暗転セリフUI（ActionType=ShowTextDuringFade/BeginSleepEventNarrationが使っているのと同じ表示）を
	// そのまま鳴らすだけ。TryStartDialog等は一切呼ばないため、UDialogComponent側の会話状態には触れない
	PlayerDialogComp->OnFadeNarrationLine.Broadcast(Definition->EventStartNarrationText);

	GetTimerManager().SetTimer(EventStartNarrationTimerHandle, this,
		&UMyProject1GameInstance::HandleEventStartNarrationTimerComplete, FMath::Max(Definition->EventStartNarrationDisplaySeconds, 0.1f), false);
}

void UMyProject1GameInstance::BeginInstantEventNarration()
{
	FEventDefinition* Definition = EventDefinitionDataTable
		? EventDefinitionDataTable->FindRow<FEventDefinition>(PendingInstantEventID, TEXT("BeginInstantEventNarration"))
		: nullptr;
	ACharacter* PlayerChar = PendingInstantEventPlayer.Get();
	UDialogComponent* PlayerDialogComp = PlayerChar ? PlayerChar->FindComponentByClass<UDialogComponent>() : nullptr;

	// 開始セリフが無い（終了セリフだけの）場合や表示できない異常系は、最短時間のタイマー経由でSuccessActions実行へ進む
	float DisplaySeconds = 0.1f;
	if (Definition && PlayerDialogComp && Definition->bShowNarrationOnStart && !Definition->EventStartNarrationText.IsEmpty())
	{
		PlayerDialogComp->OnFadeNarrationLine.Broadcast(Definition->EventStartNarrationText);
		DisplaySeconds = FMath::Max(Definition->EventStartNarrationDisplaySeconds, 0.1f);
	}

	// 表示できない異常系でも画面が真っ暗なまま固まらないよう、最短時間のタイマー経由で必ずHandle側（明転再開）へ進む
	GetTimerManager().SetTimer(InstantEventNarrationTimerHandle, this,
		&UMyProject1GameInstance::HandleInstantEventNarrationTimerComplete, DisplaySeconds, false);
}

void UMyProject1GameInstance::HandleInstantEventNarrationTimerComplete()
{
	ACharacter* PlayerChar = PendingInstantEventPlayer.Get();
	UDialogComponent* PlayerDialogComp = PlayerChar ? PlayerChar->FindComponentByClass<UDialogComponent>() : nullptr;

	if (PlayerDialogComp)
	{
		PlayerDialogComp->OnFadeNarrationClosed.Broadcast();
	}

	// まだ画面が真っ暗な今のうちにSuccessActions（フラグ発布など）を確定させる
	FEventDefinition* Definition = (PlayerChar && EventDefinitionDataTable)
		? EventDefinitionDataTable->FindRow<FEventDefinition>(PendingInstantEventID, TEXT("HandleInstantEventNarrationTimerComplete"))
		: nullptr;
	if (Definition)
	{
		ExecuteEventActionList(Definition->SuccessActions, PlayerChar);

		// 最後に呼ぶ会話を予約する（明転完了後のHandleWarpFadeInCompleteが始める）
		if (!Definition->ClearDialogRowName.IsNone())
		{
			PendingEventDialogRowName = Definition->ClearDialogRowName;
		}

		// 終了セリフの有無にかかわらず、まだ画面が真っ暗なこのタイミングでゲーム内時間を進める
		const int32 AdvanceMinutes = FMath::RoundToInt(Definition->EventEndTimeAdvanceHours * 60.0f);
		if (AdvanceMinutes > 0)
		{
			bPendingSleepTimeAdvanceApply = true;
			PendingSleepTimeAdvanceMinutes = AdvanceMinutes;
			PendingSleepTimeAdvanceCharacter = PlayerChar;
			PendingSleepTimeAdvanceIsSleep = false;
			ApplyPendingSleepTimeAdvanceIfNeeded();
		}
	}

	// 終了セリフがあれば、暗転したまま表示してから明転する
	if (Definition && PlayerDialogComp && Definition->bShowNarrationOnEnd && !Definition->EventEndNarrationText.IsEmpty())
	{
		PlayerDialogComp->OnFadeNarrationLine.Broadcast(Definition->EventEndNarrationText);
		GetTimerManager().SetTimer(InstantEventNarrationTimerHandle, this,
			&UMyProject1GameInstance::HandleInstantEventEndNarrationTimerComplete, FMath::Max(Definition->EventEndNarrationDisplaySeconds, 0.1f), false);
		return;
	}

	FinishInstantEventNarration();
}

void UMyProject1GameInstance::HandleInstantEventEndNarrationTimerComplete()
{
	if (ACharacter* PlayerChar = PendingInstantEventPlayer.Get())
	{
		if (UDialogComponent* PlayerDialogComp = PlayerChar->FindComponentByClass<UDialogComponent>())
		{
			PlayerDialogComp->OnFadeNarrationClosed.Broadcast();
		}
	}

	FinishInstantEventNarration();
}

void UMyProject1GameInstance::FinishInstantEventNarration()
{
	PendingInstantEventID = NAME_None;
	PendingInstantEventPlayer.Reset();

	bWaitingForNarrationCompletion = false;
	OnNarrationReadyToFadeIn.Broadcast();
	GetTimerManager().SetTimer(WarpFadeInTimerHandle, this,
		&UMyProject1GameInstance::HandleWarpFadeInComplete, WarpFadeInDuration, false);
}

void UMyProject1GameInstance::HandleEventStartNarrationTimerComplete()
{
	if (AMyProject1Character* MyChar = Cast<AMyProject1Character>(ActiveEventPlayer.Get()))
	{
		if (UDialogComponent* PlayerDialogComp = MyChar->FindComponentByClass<UDialogComponent>())
		{
			PlayerDialogComp->OnFadeNarrationClosed.Broadcast();
		}
	}

	// bWaitingForNarrationCompletionはここでは解除しない。ContinueEventAfterStartNarration内の
	// BeginWarpFadeが「既に暗転済み」として検知し、二重に暗転演出せず自分でtrueを解除して続行する
	ContinueEventAfterStartNarration();
}

void UMyProject1GameInstance::ContinueEventAfterStartNarration()
{
	FEventDefinition* Definition = EventDefinitionDataTable
		? EventDefinitionDataTable->FindRow<FEventDefinition>(ActiveEventID, TEXT("ContinueEventAfterStartNarration"))
		: nullptr;
	ACharacter* PlayerChar = ActiveEventPlayer.Get();

	// 暗転セリフ表示中にPlayerCharacterやEventDefinitionが失われた異常系はこれ以上進められないため、
	// イベント状態をクリアして諦める。bWaitingForNarrationCompletion中（画面が真っ暗なまま）だった場合は、
	// この先ワープが起きずBeginWarpFadeが呼ばれなくなるため、ここで明転を再開しないと画面が真っ暗なまま固まる
	if (!Definition || !PlayerChar || (Definition->bUseContextActorLocationInsteadOfWarp && !ActiveEventContextActor.IsValid()))
	{
		bHasActiveEvent = false;
		ActiveEventID = NAME_None;
		ActiveEventPlayer.Reset();
		ActiveEventContextActor.Reset();

		if (bWaitingForNarrationCompletion)
		{
			bWaitingForNarrationCompletion = false;
			OnNarrationReadyToFadeIn.Broadcast();
			GetTimerManager().SetTimer(WarpFadeInTimerHandle, this,
				&UMyProject1GameInstance::HandleWarpFadeInComplete, WarpFadeInDuration, false);
		}
		return;
	}

	// 成立条件に制限時間が絡む場合、ここで自動成立タイマーを仕掛けておく（Interact/AnimationSequenceの成立はこのタイマーを使わない）。
	// 開始ナレーション（bShowNarrationOnStart）の表示時間より短い制限時間だと、ワープ前にタイマーが切れて
	// イベントが成立扱いで終了してしまうため、StartEventではなく、ナレーションが終わった後のここで仕掛ける
	if ((Definition->ClearCondition == EEventClearCondition::TimeElapsed || Definition->ClearCondition == EEventClearCondition::Both)
		&& Definition->TimeLimitSeconds > 0.0f)
	{
		GetTimerManager().SetTimer(ActiveEventTimeLimitTimerHandle, this,
			&UMyProject1GameInstance::HandleActiveEventTimeUp, Definition->TimeLimitSeconds, false);
	}

	if (Definition->bPlayAnimEventInPlace && Definition->ClearCondition == EEventClearCondition::AnimationSequence)
	{
		// ワープ先が無いため、移動は行わず暗転→明転だけを挟む。開始ナレーションで既に暗転済みの場合も、
		// BeginWarpFadeが「既に暗転済み」として二重に暗転せず明転へ進む。ExecuteWarpProcessは予約が無いため何も移動せず、
		// 明転後のHandleWarpFadeInCompleteがBeginAnimEventSequenceIfNeededでAnimEventを始める
		BeginWarpFade(PlayerChar);
		return;
	}

	if (Definition->bUseContextActorLocationInsteadOfWarp)
	{
		AActor* ContextActor = ActiveEventContextActor.Get();

		// EventContextActor（BP_SleepPoint等）のScaleは什器側の見た目調整用であり、そのままプレイヤーに
		// 適用されると体格が変わってしまうため、Location/Rotationだけを使いScaleはプレイヤー自身の値を維持する
		const FTransform DestinationTransform(ContextActor->GetActorRotation(), ContextActor->GetActorLocation(), PlayerChar->GetActorScale3D());
		RequestWarpToTransform(DestinationTransform, PlayerChar);
	}
	else
	{
		// RequiredFlagのチェックは施設への強制送致には意味を持たないためバイパスする
		RequestWarp(Definition->WarpID, PlayerChar, true);
	}
}

void UMyProject1GameInstance::BeginWarpDestinationNarration()
{
	FWarpDestination* WarpData = WarpDataTable
		? WarpDataTable->FindRow<FWarpDestination>(ReservedWarpID, TEXT("BeginWarpDestinationNarration"))
		: nullptr;
	ACharacter* PlayerChar = ReservedPlayer.Get();
	UDialogComponent* PlayerDialogComp = PlayerChar ? PlayerChar->FindComponentByClass<UDialogComponent>() : nullptr;

	if (!WarpData || !PlayerDialogComp)
	{
		// 表示できない場合は演出なしでそのままワープへ進む。bWaitingForNarrationCompletionはtrueのまま
		// 渡すことで、この先のContinueWarpAfterDestinationNarration内のBeginWarpFadeが「既に暗転済み」として
		// 二重に暗転演出せずそのまま続行できるようにする
		ContinueWarpAfterDestinationNarration();
		return;
	}

	// 既存の暗転セリフUI（ASleepPoint::BeginSleepEventNarration/BeginEventStartNarrationと同じ表示）を
	// そのまま鳴らすだけ。TryStartDialog等は一切呼ばないため、UDialogComponent側の会話状態には触れない
	PlayerDialogComp->OnFadeNarrationLine.Broadcast(WarpData->FadeNarrationText);

	GetTimerManager().SetTimer(WarpDestinationNarrationTimerHandle, this,
		&UMyProject1GameInstance::HandleWarpDestinationNarrationTimerComplete, 3.0f, false);
}

void UMyProject1GameInstance::HandleWarpDestinationNarrationTimerComplete()
{
	if (ACharacter* PlayerChar = ReservedPlayer.Get())
	{
		if (UDialogComponent* PlayerDialogComp = PlayerChar->FindComponentByClass<UDialogComponent>())
		{
			PlayerDialogComp->OnFadeNarrationClosed.Broadcast();
		}
	}

	// bWaitingForNarrationCompletionはここでは解除しない。ContinueWarpAfterDestinationNarration内の
	// BeginWarpFadeが「既に暗転済み」として検知し、二重に暗転演出せず自分でtrueを解除して続行する
	ContinueWarpAfterDestinationNarration();
}

void UMyProject1GameInstance::ContinueWarpAfterDestinationNarration()
{
	ACharacter* PlayerChar = ReservedPlayer.Get();

	// 暗転セリフ表示中にPlayerCharacterが失われた異常系はこれ以上進められないため、予約情報を諦めて破棄する。
	// bWaitingForNarrationCompletion中（画面が真っ暗なまま）だった場合は、この先ワープが起きずBeginWarpFadeが
	// 呼ばれなくなるため、ここで明転を再開しないと画面が真っ暗なまま固まる
	if (!PlayerChar)
	{
		ReservedWarpID = NAME_None;
		ReservedPlayer.Reset();

		if (bWaitingForNarrationCompletion)
		{
			bWaitingForNarrationCompletion = false;
			OnNarrationReadyToFadeIn.Broadcast();
			GetTimerManager().SetTimer(WarpFadeInTimerHandle, this,
				&UMyProject1GameInstance::HandleWarpFadeInComplete, WarpFadeInDuration, false);
		}
		return;
	}

	// bWaitingForNarrationCompletionがtrueのままBeginWarpFadeへ渡すことで、「既に暗転済み」として
	// 二重に暗転演出せず、ExecuteWarpProcessを呼び直してReservedWarpIDの実移動へ進む
	BeginWarpFade(PlayerChar);
}

void UMyProject1GameInstance::HandleActiveEventTimeUp()
{
	ResolveActiveEvent(true);
}

void UMyProject1GameInstance::ExecuteEventActionList(const TArray<FEventAction>& Actions, ACharacter* PlayerChar)
{
	if (!PlayerChar) return;

	IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(PlayerChar);
	if (!RpgInterface) return;

	for (const FEventAction& Action : Actions)
	{
		// 会話は共通のExecuteActionにはなく、イベントの後始末（終了ナレーション・戻り先ワープ）が済んでから始めるため、
		// ここでは行名を予約するだけにする（StartPendingEventDialogIfNeeded参照）
		if (Action.ActionType == EDialogActionType::StartDialog)
		{
			PendingEventDialogRowName = FName(*Action.ActionPayload);
		}

		UGameplayActionLibrary::ExecuteAction(RpgInterface, PlayerChar, nullptr, GetWorld(),
			Action.ActionType, Action.ActionPayload, Action.ItemID, Action.ItemAmount);
		UGameplayActionLibrary::ApplyStatChange(RpgInterface, nullptr,
			Action.StatToChange, Action.StatTargetActor, Action.ExtraStatName, Action.StatChangeAmount);
	}
}

void UMyProject1GameInstance::ResolveActiveEvent(bool bSuccess)
{
	if (!bHasActiveEvent) return;

	GetTimerManager().ClearTimer(ActiveEventTimeLimitTimerHandle);

	// AnimEvent（ClearCondition=AnimationSequence）が全Step完了を待たずに強制終了された場合の保険。
	// PlayAnimEventStep側の後片付けが動かないため、ここで明示的に中断・後片付けする
	AbortCurrentAnimEventStepChain();

	FEventDefinition* Definition = EventDefinitionDataTable
		? EventDefinitionDataTable->FindRow<FEventDefinition>(ActiveEventID, TEXT("ResolveActiveEvent"))
		: nullptr;
	ACharacter* PlayerChar = ActiveEventPlayer.Get();

	// AnimEvent中にO・Gaugeが発動していればルート2（SuccessActions2・EventEndNarrationText2）、そうでなければルート1。
	// 発動の記録はここで消費してリセットする
	const bool bRoute2 = ActiveEventOGaugeTriggerCount > 0;
	ActiveEventOGaugeTriggerCount = 0;

	if (Definition && PlayerChar)
	{
		const TArray<FEventAction>& Actions = !bSuccess ? Definition->FailureActions
			: (bRoute2 ? Definition->SuccessActions2 : Definition->SuccessActions);
		ExecuteEventActionList(Actions, PlayerChar);

		// ルート2（SuccessActions2）を通った成立時は、SuccessActions2実行後のExStats17を3倍にする（SetExtraStat内で0〜100に丸められる）
		if (bSuccess && bRoute2)
		{
			if (AMyProject1Character* PlayerCharacter = Cast<AMyProject1Character>(PlayerChar))
			{
				PlayerCharacter->SetExtraStat(TEXT("ExStats17"), PlayerCharacter->GetExtraStat(TEXT("ExStats17")) * 3.0f);
			}
		}

		// 成立時のみ、最後に呼ぶ会話を予約する（戻り先への移動・明転後にStartPendingEventDialogIfNeededが始める）
		if (bSuccess && !Definition->ClearDialogRowName.IsNone())
		{
			PendingEventDialogRowName = Definition->ClearDialogRowName;
		}
	}

	const FName ReturnID = Definition ? Definition->ReturnWarpID : NAME_None;

	// bPlayAnimEventInPlaceが優先されワープしていないため、両方trueが残っていてもテレポート時の一時変更の復元対象にはしない
	const bool bUsedContextActorLocation = Definition && Definition->bUseContextActorLocationInsteadOfWarp && !Definition->bPlayAnimEventInPlace;
	AActor* UsedContextActor = ActiveEventContextActor.Get();

	// RequestWarpToTransformのテレポート時に変更していたGravityScale・CameraBoomの衝突判定を元に戻す
	if (bUsedContextActorLocation && PlayerChar)
	{
		if (UCharacterMovementComponent* Movement = PlayerChar->GetCharacterMovement())
		{
			Movement->GravityScale = ReservedDirectWarpOriginalGravityScale;
		}

		// ClearCondition=AnimationSequenceならBeginAnimEventSequenceIfNeededで既に復元済み（冪等なのでここでは何もしない）。
		// Interact/TimeElapsed/Both等、AnimEvent再生を経由しないケースの安全策としてここでも呼んでおく
		RestoreDirectWarpCameraCollisionTestIfNeeded(PlayerChar);
	}

	// bUseContextActorLocationInsteadOfWarpでASleepPoint自身へワープしていた場合、戻り先はReturnWarpIDではなく
	// プレイヤーがそのSleepPointにインタラクトした時点の座標にする（ActiveEventContextActor.Reset()前に取得しておく）
	ASleepPoint* ReturnToSleepPoint = bUsedContextActorLocation ? Cast<ASleepPoint>(UsedContextActor) : nullptr;

	// ルート2ならEventEndNarrationText2、そうでなければ（またはText2が空なら）Text1を使う
	const FText& EndNarrationText = (Definition && bRoute2 && !Definition->EventEndNarrationText2.IsEmpty())
		? Definition->EventEndNarrationText2
		: (Definition ? Definition->EventEndNarrationText : FText::GetEmpty());

	// bShowNarrationOnEnd用に、ActiveEventID等をクリアする前に戻り先情報を退避しておく
	// （ContinueEventAfterEndNarrationはこの後ActiveEventPlayer等ではなくこちらを参照する）
	PendingEventEndReturnPlayer = PlayerChar;
	PendingEventEndReturnWarpID = ReturnID;
	PendingEventEndReturnSleepPoint = ReturnToSleepPoint;

	bHasActiveEvent = false;
	ActiveEventID = NAME_None;
	ActiveEventPlayer.Reset();
	ActiveEventContextActor.Reset();
	ActiveEventExtraMeshOverride.Reset();

	// bShowNarrationOnEndなら、戻り先への実際のワープ要求より先に新規で暗転を要求する。暗転完了後の処理は
	// ExecuteWarpProcess→BeginEventEndNarrationへ続く（bPendingEventStartNarrationと同じパターン）
	if (Definition && Definition->bShowNarrationOnEnd && !EndNarrationText.IsEmpty() && PlayerChar)
	{
		PendingEventEndNarrationText = EndNarrationText;
		PendingEventEndNarrationDisplaySeconds = Definition->EventEndNarrationDisplaySeconds;
		PendingEventEndTimeAdvanceHours = Definition->EventEndTimeAdvanceHours;

		bPendingEventEndNarration = true;
		BeginWarpFade(PlayerChar);
		return;
	}

	// ナレーション無しの場合は、戻り先へのワープ（または保険の経路）の暗転中に、睡眠と同じ
	// 保留→確定の仕組み（ApplyPendingSleepTimeAdvanceIfNeeded）で時間を進める
	const int32 AdvanceMinutes = Definition ? FMath::RoundToInt(Definition->EventEndTimeAdvanceHours * 60.0f) : 0;
	if (AdvanceMinutes > 0 && PlayerChar)
	{
		// 睡眠由来の保留（睡眠分の時間）が残っている場合は上書きせず加算する
		PendingSleepTimeAdvanceMinutes = (bPendingSleepTimeAdvanceApply ? PendingSleepTimeAdvanceMinutes : 0) + AdvanceMinutes;
		if (!bPendingSleepTimeAdvanceApply)
		{
			PendingSleepTimeAdvanceIsSleep = false;
		}
		bPendingSleepTimeAdvanceApply = true;
		PendingSleepTimeAdvanceCharacter = PlayerChar;
	}

	ContinueEventAfterEndNarration();
}

void UMyProject1GameInstance::BeginEventEndNarration()
{
	ACharacter* PlayerChar = PendingEventEndReturnPlayer.Get();
	UDialogComponent* PlayerDialogComp = PlayerChar ? PlayerChar->FindComponentByClass<UDialogComponent>() : nullptr;

	// 終了ナレーションを出すこのタイミング（画面が真っ暗な間）でゲーム内時間を進める。
	// 睡眠と同じ経路（疲労・ExStats17自然減少の反映込み）を、保留せず即時に確定させて使う
	const int32 AdvanceMinutes = FMath::RoundToInt(PendingEventEndTimeAdvanceHours * 60.0f);
	PendingEventEndTimeAdvanceHours = 0.0f;
	if (AdvanceMinutes > 0)
	{
		// 睡眠由来の保留（睡眠分の時間）が残っている場合は上書きせず加算する
		PendingSleepTimeAdvanceMinutes = (bPendingSleepTimeAdvanceApply ? PendingSleepTimeAdvanceMinutes : 0) + AdvanceMinutes;
		if (!bPendingSleepTimeAdvanceApply)
		{
			PendingSleepTimeAdvanceIsSleep = false;
		}
		bPendingSleepTimeAdvanceApply = true;
		PendingSleepTimeAdvanceCharacter = PlayerChar;
		ApplyPendingSleepTimeAdvanceIfNeeded();
	}

	if (!PlayerDialogComp)
	{
		// 表示できない場合は演出なしでそのまま戻り先へ進む。bWaitingForNarrationCompletionはtrueのまま
		// 渡すことで、この先のContinueEventAfterEndNarration→BeginWarpFadeが「既に暗転済み」として
		// 二重に暗転演出をせずそのまま続行できるようにする
		ContinueEventAfterEndNarration();
		return;
	}

	// 既存の暗転セリフUI（ActionType=ShowTextDuringFade/BeginEventStartNarrationが使っているのと同じ表示）を
	// そのまま鳴らすだけ。TryStartDialog等は一切呼ばないため、UDialogComponent側の会話状態には触れない
	PlayerDialogComp->OnFadeNarrationLine.Broadcast(PendingEventEndNarrationText);

	GetTimerManager().SetTimer(EventEndNarrationTimerHandle, this,
		&UMyProject1GameInstance::HandleEventEndNarrationTimerComplete, FMath::Max(PendingEventEndNarrationDisplaySeconds, 0.1f), false);
}

void UMyProject1GameInstance::HandleEventEndNarrationTimerComplete()
{
	if (AMyProject1Character* MyChar = Cast<AMyProject1Character>(PendingEventEndReturnPlayer.Get()))
	{
		if (UDialogComponent* PlayerDialogComp = MyChar->FindComponentByClass<UDialogComponent>())
		{
			PlayerDialogComp->OnFadeNarrationClosed.Broadcast();
		}
	}

	// bWaitingForNarrationCompletionはここでは解除しない。ContinueEventAfterEndNarration内の
	// BeginWarpFadeが「既に暗転済み」として検知し、二重に暗転演出せず自分でtrueを解除して続行する
	ContinueEventAfterEndNarration();
}

void UMyProject1GameInstance::ContinueEventAfterEndNarration()
{
	ACharacter* PlayerChar = PendingEventEndReturnPlayer.Get();
	ASleepPoint* ReturnToSleepPoint = PendingEventEndReturnSleepPoint.Get();
	const FName ReturnID = PendingEventEndReturnWarpID;

	PendingEventEndReturnPlayer.Reset();
	PendingEventEndReturnSleepPoint.Reset();
	PendingEventEndReturnWarpID = NAME_None;

	if (ReturnToSleepPoint && PlayerChar)
	{
		// 戻り先へのワープはイベント終了後なので、カメラ衝突/重力の一時無効化（bIsEventContext=true）は行わない。
		// 行うと、元に戻す側（ResolveActiveEvent/BeginAnimEventSequenceIfNeeded）が既に走り終えているため無効のまま残る
		RequestWarpToTransform(ReturnToSleepPoint->GetPreSleepInteractTransform(), PlayerChar, /*bIsEventContext=*/false);
	}
	else if (!ReturnID.IsNone() && PlayerChar)
	{
		RequestWarp(ReturnID, PlayerChar, true);
	}
	else if (bWaitingForNarrationCompletion)
	{
		// 戻り先が無い（またはPlayerCharacterを喪失した）が、bShowNarrationOnEndにより既に暗転済み
		// （bWaitingForNarrationCompletion中）だったケース。ここで明転を再開しないと画面が真っ暗なまま固まる。
		// まだ画面が真っ暗な今のうちに、保留中の時間経過・疲労反映を確定させる（HandleWarpFadeOutCompleteと同じ順序）
		ApplyPendingSleepTimeAdvanceIfNeeded();

		bWaitingForNarrationCompletion = false;
		OnNarrationReadyToFadeIn.Broadcast();
		GetTimerManager().SetTimer(WarpFadeInTimerHandle, this,
			&UMyProject1GameInstance::HandleWarpFadeInComplete, WarpFadeInDuration, false);
	}
	else
	{
		// 戻り先が無く、ナレーションによる暗転も無かったケースの保険。既に画面は暗転していないため、
		// HandleWarpFadeInComplete側の呼び出しを待たず、ここで保留中の時間経過・疲労反映を確定させる
		ApplyPendingSleepTimeAdvanceIfNeeded();

		// 暗転も戻り先ワープも無く、HandleWarpFadeInCompleteが呼ばれないため、イベント終了待ちで保留していた会話の継続と
		// 予約された会話もここで始める
		ResumeDialogAfterEventIfNeeded();
		StartPendingEventDialogIfNeeded();
	}
}

void UMyProject1GameInstance::RebindActiveEventPlayer(ACharacter* NewPlayerCharacter)
{
	if (!bHasActiveEvent || !NewPlayerCharacter) return;

	ActiveEventPlayer = NewPlayerCharacter;
}

// ----------------------------------------------------
// アニメーションシーケンス再生（PlayAnimSequenceEvent。イベント分岐システムとは独立。GameInstance.h参照）
// ----------------------------------------------------

// PlayTarget（Player/NPC）に応じた再生対象キャラクターを解決する共通処理。
// FAnimEventStep経由の再生、PlayAnimSequenceRowDirectによる直接再生の両方から使う
static ACharacter* ResolveAnimEventTargetCharacter(EStatTargetActor PlayTarget, const TWeakObjectPtr<ACharacter>& PrimaryCharacter, const TWeakObjectPtr<AActor>& SecondaryContextActor)
{
	if (PlayTarget == EStatTargetActor::NPC)
	{
		return Cast<ACharacter>(SecondaryContextActor.Get());
	}
	return PrimaryCharacter.Get();
}

// AnimSequenceDataTable内でFAnimSequenceEntry::TagsにTagが含まれる行を集め、その中から1つをランダムに選ぶ
// （「パンチ1」「パンチ2」のような同じカテゴリ内の複数バリエーションから抽選するための処理。Montage本体だけでなくLine/bIsPlayerLineも使うため、行そのものを返す）
static const FAnimSequenceEntry* PickRandomAnimSequenceEntryForTag(UDataTable* AnimSequenceDataTable, FName Tag)
{
	if (!AnimSequenceDataTable || Tag.IsNone()) return nullptr;

	TArray<const FAnimSequenceEntry*> Candidates;
	for (const FName& RowName : AnimSequenceDataTable->GetRowNames())
	{
		if (const FAnimSequenceEntry* Entry = AnimSequenceDataTable->FindRow<FAnimSequenceEntry>(RowName, TEXT("PickRandomAnimSequenceEntryForTag")))
		{
			if (Entry->Tags.Contains(Tag) && Entry->Montage)
			{
				Candidates.Add(Entry);
			}
		}
	}

	if (Candidates.Num() == 0) return nullptr;
	return Candidates[FMath::RandHelper(Candidates.Num())];
}

void UMyProject1GameInstance::PlayAnimSequenceEvent(FName AnimEventID, ACharacter* PrimaryCharacter, AActor* SecondaryContextActor, bool bFadeInBeforeStart, TSoftObjectPtr<USkeletalMesh> ExtraParticipantMeshOverride, bool bHideSecondaryContextActorDuringAnim)
{
	if (!PrimaryCharacter || AnimEventID.IsNone() || !AnimEventDataTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayAnimSequenceEvent: invalid arguments or AnimEventDataTable not set (AnimEventID=%s)"), *AnimEventID.ToString());
		OnAnimSequenceEventFinished.Broadcast(false);
		return;
	}

	// PlayAnimSequenceRowDirect（位置調整テスト用の単独再生）がAnimEventPrimaryCharacter等の状態を
	// 共有しているため、テスト再生中に本来のイベントが割り込む場合は先に片付けておく
	if (CurrentAnimSequenceRowDirectMontage.IsValid())
	{
		StopAnimSequenceRowDirect();
	}

	// 前回呼び出しのStepチェーンが全Step完了を待たずに残っている状態で呼ばれた場合（会話の連続トリガー等）、
	// 後片付け（DestroyAnimEventExtraActors）を経ずにAnimEventPrimaryCharacter等を上書きしてしまうと、
	// 前回スポーンしたExtra参加者（AnimEventExtraActors）が新しいMesh・SpawnRelativeLocationを反映せず
	// そのまま使い回されてしまう（Tポーズ・位置ズレの原因になる）。新しいイベントを始める前に必ず打ち切る
	if (CurrentAnimEventStepIndex != INDEX_NONE)
	{
		AbortCurrentAnimEventStepChain();
	}

	FAnimEventDefinition* AnimEvent = AnimEventDataTable->FindRow<FAnimEventDefinition>(AnimEventID, TEXT("PlayAnimSequenceEvent"));
	if (!AnimEvent || AnimEvent->Steps.Num() == 0)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayAnimSequenceEvent: AnimEventID '%s' not found in AnimEventDataTable, or has no Steps"), *AnimEventID.ToString());
		OnAnimSequenceEventFinished.Broadcast(false);
		return;
	}

	CurrentAnimEventID = AnimEventID;
	AnimEventPrimaryCharacter = PrimaryCharacter;
	AnimEventSecondaryContextActor = SecondaryContextActor;

	// FAnimSequenceEntry::MeshLocationOffset/MeshRotationOffset適用前の基準値をキャッシュしておく。
	// 各ステップはこの基準値+Offsetを都度設定するため、途中で値がズレていかない
	if (USkeletalMeshComponent* PrimaryMesh = PrimaryCharacter->GetMesh())
	{
		AnimEventPrimaryBaseMeshLocation = PrimaryMesh->GetRelativeLocation();
		AnimEventPrimaryBaseMeshRotation = PrimaryMesh->GetRelativeRotation();
	}
	{
		const AMyProject1Character* MyPrimary = Cast<AMyProject1Character>(PrimaryCharacter);
		AnimEventPrimaryShoesOffsetAtStart = MyPrimary ? MyPrimary->CurrentShoesOffset : 0.0f;
	}
	// 再生開始直前のワールドTransformを固定基準として保存する（GetAnimSequenceLockedTransform参照）。
	// AMyProject1Character::Tickがこれを見て毎フレーム同じ位置・向きへ固定し直すため、ターゲット追従回転等の
	// 他のTickロジックが割り込んでも再生中はズレない
	AnimEventPrimaryLockedActorLocation = PrimaryCharacter->GetActorLocation();
	AnimEventPrimaryLockedActorRotation = PrimaryCharacter->GetActorRotation();
	if (ACharacter* SecondaryCharacter = Cast<ACharacter>(SecondaryContextActor))
	{
		// 会話終了直後は、AQuestNPCBase側の「向き直り前の向きへ戻す」TickTurn（ETurnMode::ReturnAfterTalk）が
		// まだ回転中の場合がある。これを止めないまま基準値をキャッシュすると、AnimEvent再生中もNPCのActor向きが
		// 変わり続けてOffsetがズレるため、キャッシュ前に必ず打ち切る
		if (AQuestNPCBase* QuestNPC = Cast<AQuestNPCBase>(SecondaryCharacter))
		{
			QuestNPC->StopReturnTurnImmediately();
		}

		// NPCのBehaviorTree（巡回・待機時の向き変更等）がAnimEvent再生中も動き続けると、
		// Offsetで合わせた位置関係とは無関係にNPC自身のActorが移動・回転してズレていくため、
		// 基準値をキャッシュする前に必ずAIロジックを止める（全ステップ完了時に再開する）
		if (AAIController* SecondaryAI = Cast<AAIController>(SecondaryCharacter->GetController()))
		{
			SecondaryAI->StopMovement();
			if (UBrainComponent* Brain = SecondaryAI->GetBrainComponent())
			{
				Brain->PauseLogic(TEXT("AnimSequenceEvent"));
			}
		}

		if (USkeletalMeshComponent* SecondaryMesh = SecondaryCharacter->GetMesh())
		{
			AnimEventSecondaryBaseMeshLocation = SecondaryMesh->GetRelativeLocation();
			AnimEventSecondaryBaseMeshRotation = SecondaryMesh->GetRelativeRotation();
		}
		AnimEventSecondaryLockedActorLocation = SecondaryCharacter->GetActorLocation();
		AnimEventSecondaryLockedActorRotation = SecondaryCharacter->GetActorRotation();
	}

	// このAnimEventID再生中にスポーンするExtra参加者（FAnimSequenceEntry::ExtraPairings）のメッシュ差し替え設定。
	// GetOrSpawnAnimEventExtraActorがスポーン時に参照し、全ステップ完了・強制終了時にリセットする
	CurrentAnimEventExtraMeshOverride = ExtraParticipantMeshOverride;

	// bHideSecondaryContextActorDuringAnim=trueなら、ExtraPairingsで話しかけた相手と同じ見た目を演じる
	// AAnimEventActorと、フィールドに立っている本体（SecondaryContextActor自身）が重なって「分身」に見えないよう、
	// 再生中だけ本体を非表示にする（再表示はDestroyAnimEventExtraActors側で行う）
	if (bHideSecondaryContextActorDuringAnim)
	{
		if (ACharacter* SecondaryCharacterToHide = Cast<ACharacter>(SecondaryContextActor))
		{
			SecondaryCharacterToHide->SetActorHiddenInGame(true);
			AnimEventHiddenSecondaryNPC = SecondaryCharacterToHide;
		}
	}

	// 再生中はマウスのカメラ操作以外（移動・アクション等）をロックする。専用フラグ（bAnimEventInputLocked）を使うため、
	// 会話終了処理（CloseDialog）等がbIsInputLockedをfalseに戻しても影響を受けない。
	// AMyProject1Character::DoLookはこのフラグを見ないため、カメラ操作だけは引き続き可能
	bAnimEventOverrodeMusic = false;
	if (AMyProject1Character* MyPrimaryCharacter = Cast<AMyProject1Character>(PrimaryCharacter))
	{
		MyPrimaryCharacter->SetAnimEventInputLocked(true);

		// EventBGMが設定されていればイベント中だけBGMをオーバーライドする（未設定ならフィールド/部屋BGMのまま何もしない）。
		// EnterOverrideMusicは、既に本物のRoomMusicVolume内にいた場合でもその状態を記憶し、
		// 終了時（ExitOverrideMusic）に正しく戻せるようにする
		if (!AnimEvent->EventBGM.IsNull() && MyPrimaryCharacter->MusicComp)
		{
			bAnimEventOverrodeMusic = true;
			MyPrimaryCharacter->MusicComp->EnterOverrideMusic(AnimEvent->EventBGM);
		}
	}

	// EventFaceMorphsが設定されていればイベント中だけ表情モーフを上書きする（未設定なら何もしない）
	ApplyAnimEventFaceMorphs(*AnimEvent);

	// 再生中はPrimary/Secondary（NPC）のCapsule同士が、Offsetで近づいた位置関係のまま重なることがあるため、
	// CharacterMovementComponentによる押し出し（Depenetration）で位置がズレないよう、Pawnチャンネルへの
	// 応答だけを一時的にIgnoreにする（Capsule自体のコリジョンは切らないため、地面判定・MovementModeは維持される）。
	// 全ステップ完了時（PlayAnimEventStep）に元の応答へ戻す
	if (UCapsuleComponent* PrimaryCapsule = PrimaryCharacter->GetCapsuleComponent())
	{
		AnimEventPrimaryOriginalPawnResponse = PrimaryCapsule->GetCollisionResponseToChannel(ECC_Pawn);
		PrimaryCapsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	}
	if (ACharacter* SecondaryCharacterForCollision = Cast<ACharacter>(SecondaryContextActor))
	{
		if (UCapsuleComponent* SecondaryCapsule = SecondaryCharacterForCollision->GetCapsuleComponent())
		{
			AnimEventSecondaryOriginalPawnResponse = SecondaryCapsule->GetCollisionResponseToChannel(ECC_Pawn);
			SecondaryCapsule->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		}
	}

	// アニメーション再生だけが目的で、その間キャラクターが移動する必要はないため、重力・床判定・RootMotionに
	// よる位置ズレ/めり込みを防ぐ目的でCharacterMovementComponent自体を一時停止する（MOVE_None。
	// DisableMovementと同じ標準的な停止方法）。全ステップ完了・強制終了時に元のMovementModeへ戻す
	if (UCharacterMovementComponent* PrimaryMovement = PrimaryCharacter->GetCharacterMovement())
	{
		AnimEventPrimaryOriginalMovementMode = PrimaryMovement->MovementMode;
		AnimEventPrimaryOriginalCustomMovementMode = PrimaryMovement->CustomMovementMode;
		PrimaryMovement->SetMovementMode(MOVE_None);
	}
	if (ACharacter* SecondaryCharacterForMovement = Cast<ACharacter>(SecondaryContextActor))
	{
		if (UCharacterMovementComponent* SecondaryMovement = SecondaryCharacterForMovement->GetCharacterMovement())
		{
			AnimEventSecondaryOriginalMovementMode = SecondaryMovement->MovementMode;
			AnimEventSecondaryOriginalCustomMovementMode = SecondaryMovement->CustomMovementMode;
			SecondaryMovement->SetMovementMode(MOVE_None);
		}
	}

	if (bFadeInBeforeStart)
	{
		// ワープを経由しない直接呼び出し（会話等）用。ステップ切り替えと同じ暗転を開始前にも挟む
		TransitionToAnimEventStep(0);
	}
	else
	{
		PlayAnimEventStep(0);
	}
}

void UMyProject1GameInstance::ApplyAnimEventFaceMorphs(const FAnimEventDefinition& AnimEvent)
{
	AnimEventAppliedMorphs.Reset();

	for (const FAnimEventFaceMorph& MorphEntry : AnimEvent.EventFaceMorphs)
	{
		if (MorphEntry.MorphTargetName.IsNone()) continue;

		ACharacter* MorphTargetCharacter = ResolveAnimEventTargetCharacter(MorphEntry.PlayTarget, AnimEventPrimaryCharacter, AnimEventSecondaryContextActor);
		USkeletalMeshComponent* MorphMesh = MorphTargetCharacter ? MorphTargetCharacter->GetMesh() : nullptr;
		if (!MorphMesh) continue;

		// GetMorphTargetは未設定の場合-1.0fを返すため、その場合は0.0fとして扱う
		const float OriginalValue = FMath::Max(MorphMesh->GetMorphTarget(MorphEntry.MorphTargetName), 0.0f);

		FAnimEventAppliedMorph& Applied = AnimEventAppliedMorphs.AddDefaulted_GetRef();
		Applied.MeshComp = MorphMesh;
		Applied.MorphTargetName = MorphEntry.MorphTargetName;
		Applied.OriginalValue = OriginalValue;

		MorphMesh->SetMorphTarget(MorphEntry.MorphTargetName, MorphEntry.Value);
	}
}

void UMyProject1GameInstance::RestoreAnimEventFaceMorphs()
{
	for (const FAnimEventAppliedMorph& Applied : AnimEventAppliedMorphs)
	{
		if (USkeletalMeshComponent* MeshComp = Applied.MeshComp.Get())
		{
			MeshComp->SetMorphTarget(Applied.MorphTargetName, Applied.OriginalValue);
		}
	}
	AnimEventAppliedMorphs.Reset();
}

FVector UMyProject1GameInstance::GetAnimEventMeshBaseLocation(bool bIsSecondaryTarget) const
{
	if (bIsSecondaryTarget)
	{
		return AnimEventSecondaryBaseMeshLocation;
	}

	// 基準値に含まれている「再生開始時に履いていた靴の高さ補正」を引いて素足の高さにする。
	// これで靴を履き替えたり脱いでいても、MeshLocationOffsetを調整した時（素足）と同じ高さになる
	FVector Base = AnimEventPrimaryBaseMeshLocation;
	Base.Z -= AnimEventPrimaryShoesOffsetAtStart;
	return Base;
}

void UMyProject1GameInstance::PlayAnimSequenceEventHeld(FName AnimEventID, ACharacter* PrimaryCharacter, AActor* SecondaryContextActor)
{
	// 前の再生が残っていると、PlayAnimSequenceEvent冒頭の打ち切り（AbortCurrentAnimEventStepChain）が保持フラグまで消してしまうため、
	// フラグを立てる前に済ませておく
	if (CurrentAnimEventStepIndex != INDEX_NONE)
	{
		AbortCurrentAnimEventStepChain();
	}

	bAnimEventHoldUntilStopped = true;
	PlayAnimSequenceEvent(AnimEventID, PrimaryCharacter, SecondaryContextActor, /*bFadeInBeforeStart=*/false);

	// 開始に失敗した場合（AnimEventID未登録等）はフラグを残さない
	if (CurrentAnimEventStepIndex == INDEX_NONE)
	{
		bAnimEventHoldUntilStopped = false;
	}
}

void UMyProject1GameInstance::StopAnimSequenceEventImmediately()
{
	if (CurrentAnimEventStepIndex == INDEX_NONE) return;

	// 暗転待ちの次ステップ遷移が残っていると、後からタイマーが古いステップへ再生し直してしまうため先に消しておく
	GetTimerManager().ClearTimer(AnimEventStepTransitionTimerHandle);

	// 遷移先をINDEX_NONE（＝全Step完了扱い）にしてHandleAnimEventStepTransitionFadeCompleteを直接呼ぶ。
	// ループ中のモンタージュ（メイン・Extra全参加者）の打ち切りと、PlayAnimEventStepの全Step完了時の後片付けが
	// そのまま実行される（正常終了パスと同じ復元内容にするため、独自の後片付けは書かない）
	PendingAnimEventNextStepIndex = INDEX_NONE;
	HandleAnimEventStepTransitionFadeComplete();
}

void UMyProject1GameInstance::SkipCurrentAnimEventStep()
{
	// 再生中のStepが無い／保持再生（会話中ループ）／既に次Stepへの暗転が始まっている（開始前の暗転を含む）場合は何もしない
	if (CurrentAnimEventStepIndex == INDEX_NONE || bAnimEventHoldUntilStopped) return;
	if (PendingAnimEventNextStepIndex != INDEX_NONE) return;

	// Step開始直後（明転が続いている間）は受け付けない。連打で明転中に暗転を再要求し、暗転演出が崩れるのを防ぐ
	if (FPlatformTime::Seconds() < AnimEventSkipBlockedUntilSeconds) return;

	// 最終Stepで呼ばれた場合、次のStep番号は範囲外になる。TransitionToAnimEventStepは、通常の自然終了
	// （最終Stepの再生が終わった時）と全く同じく範囲外の番号を受け取り、暗転→全Step完了の後片付け→
	// OnAnimSequenceEventFinishedへ進む。そのため最終Stepでも特別な分岐は不要

	// 時間切れ待ちのタイマーを消す。Duration側は暗転中に再発火すると二重に遷移してしまう
	GetTimerManager().ClearTimer(AnimEventStepDurationTimerHandle);
	GetTimerManager().ClearTimer(AnimEventStepFadeLeadTimerHandle);

	// 再生途中で切り上げるステップは、暗転が完了するまで今のポーズを保ち、完了時に
	// HandleAnimEventStepTransitionFadeCompleteが全参加者のモンタージュを打ち切る形にする。
	// （ループ扱いにしないと、非ループステップのモンタージュが暗転中に自然終了してIdleが透けたり、
	//  次のStepの再生対象が別のActorの場合に前のモンタージュが再生され続けて残ってしまう）
	bAnimEventStepLooping = true;

	TransitionToAnimEventStep(CurrentAnimEventStepIndex + 1);
}

bool UMyProject1GameInstance::IsPlayingAnimSequenceEventFor(const ACharacter* Character) const
{
	return Character && AnimEventPrimaryCharacter.Get() == Character;
}

bool UMyProject1GameInstance::IsAnimEventSecondaryContextActor(const AActor* Actor) const
{
	return Actor && AnimEventSecondaryContextActor.Get() == Actor;
}

bool UMyProject1GameInstance::IsActiveEventPendingAnimationSequence() const
{
	if (!bHasActiveEvent || !EventDefinitionDataTable) return false;

	FEventDefinition* Definition = EventDefinitionDataTable->FindRow<FEventDefinition>(ActiveEventID, TEXT("IsActiveEventPendingAnimationSequence"));
	return Definition && Definition->ClearCondition == EEventClearCondition::AnimationSequence;
}

bool UMyProject1GameInstance::IsActiveEventContextActorPendingAnimationSequence(const AActor* Actor) const
{
	return Actor && ActiveEventContextActor.Get() == Actor && IsActiveEventPendingAnimationSequence();
}

bool UMyProject1GameInstance::GetAnimSequenceLockedTransform(const AActor* Actor, FVector& OutLocation, FRotator& OutRotation) const
{
	if (!Actor) return false;

	if (AnimEventPrimaryCharacter.Get() == Actor)
	{
		OutLocation = AnimEventPrimaryLockedActorLocation;
		OutRotation = AnimEventPrimaryLockedActorRotation;
		return true;
	}
	if (AnimEventSecondaryContextActor.Get() == Actor)
	{
		OutLocation = AnimEventSecondaryLockedActorLocation;
		OutRotation = AnimEventSecondaryLockedActorRotation;
		return true;
	}
	return false;
}

void UMyProject1GameInstance::AlignAnimEventPrimaryAtFadeEnd(const FVector& WorldLocation, float WorldYaw)
{
	// 開始前の暗転待ち（Step0への遷移待ち）の間だけ有効。それ以外では予約が暗転完了で消費されず残ってしまう
	if (PendingAnimEventNextStepIndex != 0 || !AnimEventPrimaryCharacter.IsValid()) return;

	bHasPendingAnimEventPrimaryAlign = true;
	PendingAnimEventPrimaryAlignLocation = WorldLocation;
	PendingAnimEventPrimaryAlignYaw = WorldYaw;
}

void UMyProject1GameInstance::PlayAnimEventStep(int32 StepIndex)
{
	GetTimerManager().ClearTimer(AnimEventStepDurationTimerHandle);
	GetTimerManager().ClearTimer(AnimEventStepFadeLeadTimerHandle);
	bAnimEventStepLooping = false;

	FAnimEventDefinition* AnimEvent = AnimEventDataTable
		? AnimEventDataTable->FindRow<FAnimEventDefinition>(CurrentAnimEventID, TEXT("PlayAnimEventStep"))
		: nullptr;

	if (!AnimEvent || !AnimEvent->Steps.IsValidIndex(StepIndex))
	{
		bAnimEventHoldUntilStopped = false;

		// 全ステップ再生完了：入力ロックを解除し、EventBGMでオーバーライドしていれば元のBGMに戻してから状態をクリアする
		if (AMyProject1Character* MyPrimaryCharacter = Cast<AMyProject1Character>(AnimEventPrimaryCharacter.Get()))
		{
			MyPrimaryCharacter->SetAnimEventInputLocked(false);
			MyPrimaryCharacter->ResetOGauge();

			if (bAnimEventOverrodeMusic && MyPrimaryCharacter->MusicComp)
			{
				MyPrimaryCharacter->MusicComp->ExitOverrideMusic();
			}
		}

		// EventFaceMorphsで上書きした表情モーフを元の値へ戻す
		RestoreAnimEventFaceMorphs();

		// MeshLocationOffset/MeshRotationOffsetで動かした分を、キャッシュしておいた基準値へ戻す
		if (ACharacter* PrimaryCharacter = AnimEventPrimaryCharacter.Get())
		{
			if (USkeletalMeshComponent* PrimaryMesh = PrimaryCharacter->GetMesh())
			{
				PrimaryMesh->SetRelativeLocation(AnimEventPrimaryBaseMeshLocation);
				PrimaryMesh->SetRelativeRotation(AnimEventPrimaryBaseMeshRotation);
			}
			// 再生開始時にIgnoreにしたPawn応答を元に戻す
			if (UCapsuleComponent* PrimaryCapsule = PrimaryCharacter->GetCapsuleComponent())
			{
				PrimaryCapsule->SetCollisionResponseToChannel(ECC_Pawn, AnimEventPrimaryOriginalPawnResponse);
			}
			// 再生開始時にMOVE_Noneで止めたMovementModeを元に戻す
			if (UCharacterMovementComponent* PrimaryMovement = PrimaryCharacter->GetCharacterMovement())
			{
				PrimaryMovement->SetMovementMode(AnimEventPrimaryOriginalMovementMode, AnimEventPrimaryOriginalCustomMovementMode);
			}
		}
		if (ACharacter* SecondaryCharacter = Cast<ACharacter>(AnimEventSecondaryContextActor.Get()))
		{
			if (USkeletalMeshComponent* SecondaryMesh = SecondaryCharacter->GetMesh())
			{
				SecondaryMesh->SetRelativeLocation(AnimEventSecondaryBaseMeshLocation);
				SecondaryMesh->SetRelativeRotation(AnimEventSecondaryBaseMeshRotation);
			}
			if (UCapsuleComponent* SecondaryCapsule = SecondaryCharacter->GetCapsuleComponent())
			{
				SecondaryCapsule->SetCollisionResponseToChannel(ECC_Pawn, AnimEventSecondaryOriginalPawnResponse);
			}
			if (UCharacterMovementComponent* SecondaryMovement = SecondaryCharacter->GetCharacterMovement())
			{
				SecondaryMovement->SetMovementMode(AnimEventSecondaryOriginalMovementMode, AnimEventSecondaryOriginalCustomMovementMode);
			}
			// 再生開始時に止めたNPCのAIロジック（BehaviorTree）を再開する
			if (AAIController* SecondaryAI = Cast<AAIController>(SecondaryCharacter->GetController()))
			{
				if (UBrainComponent* Brain = SecondaryAI->GetBrainComponent())
				{
					Brain->ResumeLogic(TEXT("AnimSequenceEvent"));
				}
			}
		}

		// Extra参加者用にスポーンしたAAnimEventActorを全て破棄する
		DestroyAnimEventExtraActors();

		bAnimEventOverrodeMusic = false;
		CurrentAnimEventExtraMeshOverride.Reset();
		CurrentAnimEventStepIndex = INDEX_NONE;
		CurrentAnimEventID = NAME_None;
		AnimEventPrimaryCharacter.Reset();
		AnimEventSecondaryContextActor.Reset();
		CurrentAnimEventMontage.Reset();
		OnAnimSequenceEventFinished.Broadcast(true);
		return;
	}

	CurrentAnimEventStepIndex = StepIndex;
	const FAnimEventStep& Step = AnimEvent->Steps[StepIndex];

	// このStepへ切り替わった直後は、BP側の明転（WarpFadeInDuration秒）がまだ続いている。その間のスキップは受け付けない
	AnimEventSkipBlockedUntilSeconds = FPlatformTime::Seconds() + WarpFadeInDuration;

	ACharacter* TargetCharacter = ResolveAnimEventTargetCharacter(Step.PlayTarget, AnimEventPrimaryCharacter, AnimEventSecondaryContextActor);

	// このステップの再生開始時に、同じTagを持つ候補（パンチ1/パンチ2等）から1回だけ抽選する。
	// bLoop中に終了→再生を繰り返す間は、HandleAnimEventStepMontageEndedがここで選ばれたMontageをそのまま再生し続ける（再抽選しない）
	const FAnimSequenceEntry* SelectedEntry = PickRandomAnimSequenceEntryForTag(AnimSequenceDataTable, Step.Tag);
	UAnimMontage* Montage = SelectedEntry ? SelectedEntry->Montage : nullptr;

	SyncAnimEventEquipmentVisibility(TargetCharacter, SelectedEntry && SelectedEntry->bHideAllEquipmentDuringPlay, SelectedEntry && SelectedEntry->bKeepHeadEquipmentDuringPlay);
	SyncAnimEventTemporaryEquipment(TargetCharacter, SelectedEntry ? SelectedEntry->TemporaryEquipItemIDs : TArray<FName>());

	UAnimInstance* AnimInst = (TargetCharacter && TargetCharacter->GetMesh()) ? TargetCharacter->GetMesh()->GetAnimInstance() : nullptr;

	// このステップで実際に何か再生できたか（メイン対象・Extra参加者のいずれか1体でも再生できればステップは成立する）と、
	// 全参加者の中で最も短いモンタージュの長さ（非ループステップの暗転タイミングを合わせる基準。複数体同時再生時は
	// 最も短いものに合わせて次のステップへ進む仕様。bLoopの場合はStep.Durationが基準のままなので使わない）
	bool bAnyPlayed = false;
	float ShortestMontageLength = -1.0f;

	if (Montage && AnimInst)
	{
		bAnyPlayed = true;
		CurrentAnimEventMontage = Montage;

		// SelectedEntryのMeshLocationOffset/MeshRotationOffsetを、キャッシュしておいた基準値に加算して適用する。
		// PlayTargetがNPC（Secondary）かPlayer（Primary）かで参照する基準値を切り替える
		if (USkeletalMeshComponent* TargetMesh = TargetCharacter->GetMesh())
		{
			const bool bIsSecondaryTarget = (Step.PlayTarget == EStatTargetActor::NPC);
			const FVector BaseLocation = GetAnimEventMeshBaseLocation(bIsSecondaryTarget);
			const FRotator& BaseRotation = bIsSecondaryTarget ? AnimEventSecondaryBaseMeshRotation : AnimEventPrimaryBaseMeshRotation;
			TargetMesh->SetRelativeLocation(BaseLocation + SelectedEntry->MeshLocationOffset);
			TargetMesh->SetRelativeRotation(BaseRotation + SelectedEntry->MeshRotationOffset);

			// PropMesh（椅子等）はPlayer側の再生時のみスポーン対象（GameInstance.h参照）
			if (!bIsSecondaryTarget)
			{
				SpawnOrUpdateAnimSequenceProp(*SelectedEntry);
			}
		}

		PlayAnimEventStepMontage(AnimInst, Montage);

		// FAnimSequenceEntry::Soundの再生。前ステップと同じSoundWaveで、かつまだ再生中の場合のみ再生し直さず継続し、
		// 異なる場合（None⇔設定済みを含む）や前のサウンドが既に再生終了している場合は、前のサウンドを止めてから切り替える
		// （再生終了済みのAudioComponentは自動破棄されて無効になるため、Soundの一致だけで継続扱いにすると鳴らなくなる）
		const UAudioComponent* PrevAudioComp = CurrentAnimEventAudioComponent.Get();
		const bool bPrevSoundStillPlaying = PrevAudioComp && PrevAudioComp->IsPlaying();
		if (SelectedEntry->Sound != CurrentAnimEventSound.Get() || (SelectedEntry->Sound && !bPrevSoundStillPlaying))
		{
			if (UAudioComponent* PrevAudio = CurrentAnimEventAudioComponent.Get())
			{
				PrevAudio->Stop();
			}
			CurrentAnimEventAudioComponent = nullptr;

			if (SelectedEntry->Sound)
			{
				CurrentAnimEventAudioComponent = UGameplayStatics::SpawnSoundAtLocation(this, SelectedEntry->Sound, TargetCharacter->GetActorLocation());

				// O・Gauge発動SEの再生中に始まったサウンドは、無音から始めてAnimEventSoundFadeInTimerHandleで同じタイミングに戻す
				if (bAnimEventSoundDucked)
				{
					if (UAudioComponent* NewAudio = CurrentAnimEventAudioComponent.Get())
					{
						NewAudio->AdjustVolume(0.01f, 0.0f);
					}
				}
			}
			CurrentAnimEventSound = SelectedEntry->Sound;
		}

		// セリフが設定されていれば、再生開始と同時にログへ出す（bIsPlayerLine=trueならプレイヤー名付き、falseなら名前なし）
		if (!SelectedEntry->Line.IsEmpty())
		{
			FString LogMsg;
			if (SelectedEntry->bIsPlayerLine)
			{
				AMyProject1Character* MyPrimaryCharacter = Cast<AMyProject1Character>(AnimEventPrimaryCharacter.Get());
				FString PlayerName = (MyPrimaryCharacter && !MyPrimaryCharacter->MyStats.NPCName.IsEmpty())
					? MyPrimaryCharacter->MyStats.NPCName : TEXT("???");
				LogMsg = FString::Printf(TEXT("%s : %s"), *PlayerName, *SelectedEntry->Line.ToString());
			}
			else
			{
				LogMsg = SelectedEntry->Line.ToString();
			}

			if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(TargetCharacter))
			{
				RpgInterface->OnReceiveLogMessage(LogMsg, ELogMessageType::Dialogue);
			}
		}

		ShortestMontageLength = Montage->GetPlayLength();
	}
	else
	{
		CurrentAnimEventMontage.Reset();
	}

	// Extra参加者（喧嘩の2対1等、メイン対象と同時に別のアニメーションを再生する追加NPC）を1体ずつ再生する。
	// どの追加参加者が出るかは、このステップで実際に抽選で選ばれた行（SelectedEntry）が持つ設定に従う
	// （例："Wave"というTagの中に単体用の行と3人用の行を両方用意しておけば、抽選結果次第で単体・乱闘が切り替わる）
	CurrentAnimEventExtraMontages.Reset();
	if (SelectedEntry)
	{
		for (const FAnimEventPairing& Pairing : SelectedEntry->ExtraPairings)
		{
			const float PairingMontageLength = PlayAnimEventPairing(Pairing);
			if (PairingMontageLength < 0.0f) continue;

			bAnyPlayed = true;
			if (ShortestMontageLength < 0.0f || PairingMontageLength < ShortestMontageLength)
			{
				ShortestMontageLength = PairingMontageLength;
			}
		}
	}

	if (!bAnyPlayed)
	{
		// 再生対象・アセットのいずれも見つからない場合は、このステップを飛ばして次へ進む
		PlayAnimEventStep(StepIndex + 1);
		return;
	}

	// ステップ再生開始時に1回だけ、O・Gauge加算を適用する（ループ再生し直しでは通らない）。
	// ステータス増減(StatToChange)は開始時ではなくステップの終わり（HandleAnimEventStepTransitionFadeComplete）で適用する
	if (AMyProject1Character* StatPrimaryCharacter = Cast<AMyProject1Character>(AnimEventPrimaryCharacter.Get()))
	{
		if (Step.OGaugeAmount != 0.0f)
		{
			// チェックされたExStats3〜7の現在値(0〜100)を合算し、100につき基本値の+100%として上乗せする
			float BonusPercent = 0.0f;
			if (Step.bOGaugeBonusFromExStats3) BonusPercent += StatPrimaryCharacter->GetExtraStat(TEXT("ExStats3"));
			if (Step.bOGaugeBonusFromExStats4) BonusPercent += StatPrimaryCharacter->GetExtraStat(TEXT("ExStats4"));
			if (Step.bOGaugeBonusFromExStats5) BonusPercent += StatPrimaryCharacter->GetExtraStat(TEXT("ExStats5"));
			if (Step.bOGaugeBonusFromExStats6) BonusPercent += StatPrimaryCharacter->GetExtraStat(TEXT("ExStats6"));
			if (Step.bOGaugeBonusFromExStats7) BonusPercent += StatPrimaryCharacter->GetExtraStat(TEXT("ExStats7"));

			const int32 TriggerCountBefore = StatPrimaryCharacter->OGaugeTriggerCount;
			StatPrimaryCharacter->AddOGauge(Step.OGaugeAmount * (1.0f + BonusPercent / 100.0f));
			ActiveEventOGaugeTriggerCount += StatPrimaryCharacter->OGaugeTriggerCount - TriggerCountBefore;
			if (StatPrimaryCharacter->OGaugeTriggerCount > TriggerCountBefore)
			{
				DuckAnimEventSoundForOGaugeTrigger(StatPrimaryCharacter);
			}
		}
	}

	// ループするステップは、Montage自身の最後のセクションから最初のセクションへ繋ぐ（Montage内ループ）。
	// ブレンドアウト→再生し直し（HandleAnimEventStepMontageBlendingOut）だと、継ぎ目で新旧2つのMontageの
	// ウェイトが合計1にならずIdleが透けてポーズが一瞬ズレるが、Montage内ループならブレンドアウト自体が起きない。
	// ブレンドアウト側の再生し直しは、Montage内ループが効かなかった場合の保険として残る
	if (bAnimEventHoldUntilStopped || (Step.bLoop && Step.Duration > 0.0f))
	{
		auto SetMontageSelfLoop = [this](UAnimMontage* LoopMontage)
		{
			if (!LoopMontage || LoopMontage->GetNumSections() <= 0) return;
			if (UAnimInstance* LoopAnimInst = ResolveAnimInstanceForTrackedMontage(LoopMontage))
			{
				LoopAnimInst->Montage_SetNextSection(
					LoopMontage->GetSectionName(LoopMontage->GetNumSections() - 1),
					LoopMontage->GetSectionName(0), LoopMontage);
			}
		};

		SetMontageSelfLoop(CurrentAnimEventMontage.Get());
		for (const TPair<FName, TWeakObjectPtr<UAnimMontage>>& ExtraPair : CurrentAnimEventExtraMontages)
		{
			SetMontageSelfLoop(ExtraPair.Value.Get());
		}
	}

	if (bAnimEventHoldUntilStopped)
	{
		// 保持再生（PlayAnimSequenceEventHeld）：Durationの時間切れ・モンタージュ終了による次ステップへの暗転遷移は行わず、
		// bAnimEventStepLoopingだけ立ててHandleAnimEventStepMontageBlendingOutに継ぎ目の再生し直しをさせ続ける。
		// 打ち切りはStopAnimSequenceEventImmediately（HandleAnimEventStepTransitionFadeComplete経由）だけが行う
		bAnimEventStepLooping = true;
	}
	else if (Step.bLoop && Step.Duration > 0.0f)
	{
		bAnimEventStepLooping = true;

		// Durationいっぱいまでループさせてから暗転を始めると、暗転が完了しきる前にMontageを打ち切ることになり
		// Idleが透けて見えてしまう。暗転にかかる時間（WarpFadeOutDuration）を差し引いた時点で暗転を開始し、
		// その間もループを継続、暗転が完全に終わったタイミング（HandleAnimEventStepTransitionFadeComplete）で
		// 打ち切ることで、トータルの再生時間はDurationのまま、打ち切り自体は暗転で隠せる
		const float LoopFadeLeadTime = FMath::Max(Step.Duration - WarpFadeOutDuration, 0.0f);
		GetTimerManager().SetTimer(AnimEventStepDurationTimerHandle, this,
			&UMyProject1GameInstance::HandleAnimEventStepDurationTimeUp, LoopFadeLeadTime, false);
	}
	else
	{
		// 単発ステップ：全参加者の中で最も短いモンタージュの残り時間がWarpFadeOutDuration秒を切るタイミングで
		// 暗転を開始する。こうすることで、最短のモンタージュが自然終了してIdleへ戻るのとほぼ同時に画面が
		// 完全に暗くなり、暗転が完了しきる前にIdleが透けて見える現象を防ぐ
		const float FadeLeadTime = FMath::Max(ShortestMontageLength - WarpFadeOutDuration, 0.0f);
		GetTimerManager().SetTimer(AnimEventStepFadeLeadTimerHandle, this,
			&UMyProject1GameInstance::HandleAnimEventStepFadeLeadTimeUp, FadeLeadTime, false);
	}
}

// ParticipantIDのAAnimEventActorが未スポーンならAnimEventPrimaryCharacter基準でスポーンする
AAnimEventActor* UMyProject1GameInstance::GetOrSpawnAnimEventExtraActor(const FAnimEventPairing& Pairing)
{
	if (Pairing.ParticipantID.IsNone()) return nullptr;

	ACharacter* PrimaryCharacter = AnimEventPrimaryCharacter.Get();
	if (!PrimaryCharacter) return nullptr;

	// SpawnRelativeLocation/Rotation・Meshは、同じParticipantIDでもStepごとに異なる場合がある
	// （例：Step0は立ち姿勢、Step1は横たわる姿勢など）。既にスポーン済みでも、SpawnOrUpdateAnimSequenceProp
	// と同じ「スポーンor更新」方式で、呼ばれるたびに今回のPairingの内容へ更新し直す
	const FTransform RelativeTransform(Pairing.SpawnRelativeRotation, Pairing.SpawnRelativeLocation);
	const FTransform SpawnTransform = RelativeTransform * PrimaryCharacter->GetActorTransform();

	// CurrentAnimEventExtraMeshOverrideが設定されていれば、DT_AnimSequences側のPairing.Meshより優先する
	// （DT_Dialogs::AnimSequenceNPCMeshOverride経由。同じAnimEventIDを複数種のNPC見た目で使い回すための機能）
	const TSoftObjectPtr<USkeletalMesh>& MeshToUse = !CurrentAnimEventExtraMeshOverride.IsNull() ? CurrentAnimEventExtraMeshOverride : Pairing.Mesh;

	if (AAnimEventActor* Existing = AnimEventExtraActors.FindRef(Pairing.ParticipantID).Get())
	{
		Existing->SetActorTransform(SpawnTransform);
		if (USkeletalMeshComponent* ExistingMesh = Existing->GetMesh())
		{
			if (USkeletalMesh* LoadedMesh = MeshToUse.LoadSynchronous())
			{
				ExistingMesh->SetSkeletalMesh(LoadedMesh);
			}
		}
		return Existing;
	}

	UWorld* World = GetWorld();
	if (!World) return nullptr;

	FActorSpawnParameters SpawnParams;
	SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

	AAnimEventActor* NewActor = World->SpawnActor<AAnimEventActor>(AAnimEventActor::StaticClass(), SpawnTransform, SpawnParams);
	if (!NewActor) return nullptr;

	if (USkeletalMeshComponent* NewMesh = NewActor->GetMesh())
	{
		if (USkeletalMesh* LoadedMesh = MeshToUse.LoadSynchronous())
		{
			NewMesh->SetSkeletalMesh(LoadedMesh);
		}
	}

	AnimEventExtraActors.Add(Pairing.ParticipantID, NewActor);
	return NewActor;
}

// 抽選で選ばれたFAnimSequenceEntry::ExtraPairingsの1件分を再生する。再生できればモンタージュの長さを、できなければ負値を返す
float UMyProject1GameInstance::PlayAnimEventPairing(const FAnimEventPairing& Pairing, bool bLoopUntilStopped)
{
	if (Pairing.ParticipantID.IsNone()) return -1.0f;

	AAnimEventActor* ExtraActor = GetOrSpawnAnimEventExtraActor(Pairing);
	if (!ExtraActor) return -1.0f;

	UAnimMontage* Montage = Pairing.Montage;

	USkeletalMeshComponent* TargetMesh = ExtraActor->GetMesh();
	if (!Montage || !TargetMesh) return -1.0f;

	// mapに置いたSkeletalMeshComponentにAnimation Sequenceを直接セットして再生するのと同じ仕組み。
	// PlayAnimationはAnimationMode切替・SingleNodeInstance生成・Slotノード登録までまとめて行うため、
	// ABP（AnimClass）を用意せずにMontageを再生できる
	TargetMesh->PlayAnimation(Montage, false);
	UAnimInstance* AnimInst = TargetMesh->GetAnimInstance();
	if (!AnimInst) return -1.0f;

	CurrentAnimEventExtraMontages.Add(Pairing.ParticipantID, Montage);

	PlayAnimEventStepMontage(AnimInst, Montage);

	if (bLoopUntilStopped)
	{
		// PlayAnimSequenceRowDirect専用：位置調整中はポーズを保つため、Stepシステムのデリゲート
		// （PlayAnimEventStepMontageが直前に設定したもの）を専用のループ処理で上書きする
		FOnMontageBlendingOutStarted LoopDelegate;
		LoopDelegate.BindUFunction(this, FName(TEXT("HandleAnimSequenceRowDirectExtraMontageBlendingOut")));
		AnimInst->Montage_SetBlendingOutDelegate(LoopDelegate, Montage);
	}

	if (!Pairing.Line.IsEmpty())
	{
		FString LogMsg;
		if (Pairing.bIsPlayerLine)
		{
			AMyProject1Character* MyPrimaryCharacter = Cast<AMyProject1Character>(AnimEventPrimaryCharacter.Get());
			FString PlayerName = (MyPrimaryCharacter && !MyPrimaryCharacter->MyStats.NPCName.IsEmpty())
				? MyPrimaryCharacter->MyStats.NPCName : TEXT("???");
			LogMsg = FString::Printf(TEXT("%s : %s"), *PlayerName, *Pairing.Line.ToString());
		}
		else
		{
			LogMsg = Pairing.Line.ToString();
		}

		// AAnimEventActorはIRpgCharacterInterfaceを実装しない表示専用アクターのため、
		// セリフは常にプレイヤー（AnimEventPrimaryCharacter）のログへ出す
		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(AnimEventPrimaryCharacter.Get()))
		{
			RpgInterface->OnReceiveLogMessage(LogMsg, ELogMessageType::Dialogue);
		}
	}

	return Montage->GetPlayLength();
}

// O・Gauge発動SE(OGaugeTriggerSound)の再生中、FAnimSequenceEntry::Soundを無音へフェードアウトさせ、
// OGaugeTriggerSoundの再生が終わる直前からフェードインして戻す（再生中のAnimEventSoundがなければ何もしない）
void UMyProject1GameInstance::DuckAnimEventSoundForOGaugeTrigger(const AMyProject1Character* TriggerCharacter)
{
	if (!TriggerCharacter || !TriggerCharacter->OGaugeTriggerSound) return;

	const USoundBase* TriggerSound = TriggerCharacter->OGaugeTriggerSound;
	const float TriggerSoundDuration = TriggerSound->GetDuration();
	// ループ設定のSEは終わりが無く、フェードインのタイミングを決められないので対象外
	if (TriggerSound->IsLooping() || TriggerSoundDuration <= 0.0f) return;

	UAudioComponent* CurrentAudio = CurrentAnimEventAudioComponent.Get();
	if (!CurrentAudio || !CurrentAudio->IsPlaying()) return;

	const float FadeOutTime = TriggerCharacter->OGaugeTriggerSoundFadeOutTime;
	const float FadeInTime = TriggerCharacter->OGaugeTriggerSoundFadeInTime;

	// 0にしても止まらないよう、時間を持たせて下げる（Virtualization無効のSoundは、時間0・音量0のAdjustVolumeがStop扱いになるため）
	CurrentAudio->AdjustVolume(FMath::Max(FadeOutTime, 0.01f), 0.0f);
	bAnimEventSoundDucked = true;

	// フェードイン開始はOGaugeTriggerSoundの終了のFadeInTime前（フェードアウトが終わるより前にはならない）
	const float FadeInDelay = FMath::Max(TriggerSoundDuration - FadeInTime, FadeOutTime);
	GetTimerManager().SetTimer(AnimEventSoundFadeInTimerHandle,
		FTimerDelegate::CreateWeakLambda(this, [this, FadeInTime]()
		{
			bAnimEventSoundDucked = false;
			if (UAudioComponent* Audio = CurrentAnimEventAudioComponent.Get())
			{
				Audio->AdjustVolume(FMath::Max(FadeInTime, 0.01f), 1.0f);
			}
		}), FadeInDelay, false);
}

// AnimEventExtraActorsに残っている全Extra参加者と、CurrentAnimSequencePropActorを破棄してクリアする
void UMyProject1GameInstance::DestroyAnimEventExtraActors()
{
	GetTimerManager().ClearTimer(AnimEventSoundFadeInTimerHandle);
	bAnimEventSoundDucked = false;

	// FAnimSequenceEntry::Soundで再生中のサウンドを停止する（全Step完了・強制終了どちらの後片付けからも呼ばれる）
	if (UAudioComponent* CurrentAudio = CurrentAnimEventAudioComponent.Get())
	{
		CurrentAudio->Stop();
	}
	CurrentAnimEventAudioComponent = nullptr;
	CurrentAnimEventSound = nullptr;

	for (const TPair<FName, TWeakObjectPtr<AAnimEventActor>>& Pair : AnimEventExtraActors)
	{
		if (AAnimEventActor* ExtraActor = Pair.Value.Get())
		{
			ExtraActor->Destroy();
		}
	}
	AnimEventExtraActors.Reset();
	CurrentAnimEventExtraMontages.Reset();

	if (AStaticMeshActor* PropActor = CurrentAnimSequencePropActor.Get())
	{
		PropActor->Destroy();
	}
	CurrentAnimSequencePropActor.Reset();

	// PlayAnimSequenceEventがbHideSecondaryContextActorDuringAnim=trueで非表示にしたSecondaryContextActorを再表示する
	if (ACharacter* HiddenNPC = AnimEventHiddenSecondaryNPC.Get())
	{
		HiddenNPC->SetActorHiddenInGame(false);
	}
	AnimEventHiddenSecondaryNPC.Reset();

	// SyncAnimEventEquipmentVisibilityがFAnimSequenceEntry::bHideAllEquipmentDuringPlay=trueで非表示にした装備を再表示する
	if (ACharacter* HiddenEquipChar = AnimEventHiddenEquipmentCharacter.Get())
	{
		if (AMyProject1Character* MyHiddenEquipChar = Cast<AMyProject1Character>(HiddenEquipChar))
		{
			MyHiddenEquipChar->SetAllEquipmentComponentsVisible(true);
		}
	}
	AnimEventHiddenEquipmentCharacter.Reset();

	// SyncAnimEventTemporaryEquipmentがFAnimSequenceEntry::TemporaryEquipItemIDsで上書きした一時装備を元へ戻す
	RestoreAnimEventTemporaryEquipment();
}

// FAnimSequenceEntry::bHideAllEquipmentDuringPlayに従って、TargetCharacterの装備表示状態を同期する（GameInstance.h参照）
void UMyProject1GameInstance::SyncAnimEventEquipmentVisibility(ACharacter* TargetCharacter, bool bWantHidden, bool bKeepHead)
{
	ACharacter* CurrentlyHidden = AnimEventHiddenEquipmentCharacter.Get();

	// 対象が切り替わった、または非表示不要になった場合は、前回非表示にしたキャラクターを先に再表示する
	if (CurrentlyHidden && (CurrentlyHidden != TargetCharacter || !bWantHidden))
	{
		if (AMyProject1Character* MyCurrentlyHidden = Cast<AMyProject1Character>(CurrentlyHidden))
		{
			MyCurrentlyHidden->SetAllEquipmentComponentsVisible(true);
		}
		AnimEventHiddenEquipmentCharacter.Reset();
	}

	if (bWantHidden && TargetCharacter && AnimEventHiddenEquipmentCharacter.Get() != TargetCharacter)
	{
		if (AMyProject1Character* MyTargetCharacter = Cast<AMyProject1Character>(TargetCharacter))
		{
			MyTargetCharacter->SetAllEquipmentComponentsVisible(false);
			AnimEventHiddenEquipmentCharacter = TargetCharacter;
			bAnimEventKeepHeadEquipment = false;
		}
	}

	// 頭装備を残す指定の反映。Stepチェーンの途中で指定が変わることがあるため、非表示を続ける場合もここを通す。
	// 指定が変わった時だけ切り替えるのは、前のStepから残っている一時装備の表示状態を崩さないため
	if (bWantHidden && TargetCharacter && AnimEventHiddenEquipmentCharacter.Get() == TargetCharacter && bAnimEventKeepHeadEquipment != bKeepHead)
	{
		if (AMyProject1Character* MyTargetCharacter = Cast<AMyProject1Character>(TargetCharacter))
		{
			MyTargetCharacter->SetEquipmentSlotVisible(EEquipmentSlot::Head, bKeepHead);
			bAnimEventKeepHeadEquipment = bKeepHead;
		}
	}
}

// FAnimSequenceEntry::TemporaryEquipItemIDsに従って、TargetCharacterへ再生中だけの一時装備を反映する（GameInstance.h参照）
void UMyProject1GameInstance::SyncAnimEventTemporaryEquipment(ACharacter* TargetCharacter, const TArray<FName>& ItemIDs)
{
	ACharacter* CurrentlyApplied = AnimEventTemporaryEquipCharacter.Get();
	const bool bWantsTemporaryEquip = (ItemIDs.Num() > 0) && TargetCharacter;

	// 対象が切り替わった、または今回は一時装備が不要な場合は、前回上書きした装備を先に元へ戻す
	if (CurrentlyApplied && (CurrentlyApplied != TargetCharacter || !bWantsTemporaryEquip))
	{
		RestoreAnimEventTemporaryEquipment();
	}

	if (!bWantsTemporaryEquip)
	{
		return;
	}

	AMyProject1Character* MyTargetCharacter = Cast<AMyProject1Character>(TargetCharacter);
	if (!MyTargetCharacter || !MyTargetCharacter->EquipmentDataTable || !MyTargetCharacter->InventoryComp || !MyTargetCharacter->InventoryComp->ItemDataTable)
	{
		return;
	}

	for (const FName& ItemID : ItemIDs)
	{
		// TemporaryEquipItemIDsの参照先はDT_Items（ItemDataTable）のItemIDのため、まず実在確認する
		if (!MyTargetCharacter->InventoryComp->ItemDataTable->FindRow<FItemData>(ItemID, TEXT("SyncAnimEventTemporaryEquipment_ItemLookup")))
		{
			continue;
		}

		// 実際の見た目・装備先スロットはDT_Equipments側の設定を使う（装備品はDT_ItemsとDT_EquipmentsでRowNameを共有する規約。ShopNPCBase::GetAvailableShopItems等と同じ）
		FEquipmentData* EquipData = MyTargetCharacter->EquipmentDataTable->FindRow<FEquipmentData>(ItemID, TEXT("SyncAnimEventTemporaryEquipment"));
		if (!EquipData)
		{
			continue;
		}

		// 同じStepチェーン内で複数回呼ばれても、元々の装備は最初の1回だけ記録する（2回目以降は上書き後の状態を記録してしまうため）
		if (!AnimEventTemporaryEquipPreviousItems.Contains(EquipData->TargetSlot))
		{
			AnimEventTemporaryEquipPreviousItems.Add(EquipData->TargetSlot, MyTargetCharacter->GetEquippedItemID(EquipData->TargetSlot));
		}

		MyTargetCharacter->EquipItem(ItemID, *EquipData);

		// bHideAllEquipmentDuringPlayで他の装備が非表示中でも、一時装備したスロットだけは見せる
		// （EquipItem自体は表示/非表示を変更しないため、SyncAnimEventEquipmentVisibilityが
		// 先に非表示化していた場合に隠れたままになってしまうのを防ぐ）
		MyTargetCharacter->SetEquipmentSlotVisible(EquipData->TargetSlot, true);
	}

	AnimEventTemporaryEquipCharacter = TargetCharacter;
}

// SyncAnimEventTemporaryEquipmentが上書きした一時装備を、AnimEventTemporaryEquipPreviousItemsの記録から元へ戻す（GameInstance.h参照）
void UMyProject1GameInstance::RestoreAnimEventTemporaryEquipment()
{
	if (AMyProject1Character* MyTargetCharacter = Cast<AMyProject1Character>(AnimEventTemporaryEquipCharacter.Get()))
	{
		if (MyTargetCharacter->EquipmentDataTable)
		{
			for (const TPair<EEquipmentSlot, FName>& Pair : AnimEventTemporaryEquipPreviousItems)
			{
				if (Pair.Value.IsNone())
				{
					MyTargetCharacter->UnequipItem(Pair.Key);
				}
				else if (FEquipmentData* PrevEquipData = MyTargetCharacter->EquipmentDataTable->FindRow<FEquipmentData>(Pair.Value, TEXT("RestoreAnimEventTemporaryEquipment")))
				{
					MyTargetCharacter->EquipItem(Pair.Value, *PrevEquipData);
				}

				// bHideAllEquipmentDuringPlayがこのキャラクターに対して引き続き有効な場合、
				// SyncAnimEventTemporaryEquipmentがSetEquipmentSlotVisible(true)で強制表示していたスロットを
				// 非表示状態へ合わせ直す
				if (AnimEventHiddenEquipmentCharacter.Get() == MyTargetCharacter)
				{
					MyTargetCharacter->SetEquipmentSlotVisible(Pair.Key, bAnimEventKeepHeadEquipment && Pair.Key == EEquipmentSlot::Head);
				}
			}
		}
	}

	AnimEventTemporaryEquipCharacter.Reset();
	AnimEventTemporaryEquipPreviousItems.Reset();
}

// 進行中のAnimSequenceEvent（PlayAnimEventStepのStepチェーン）を、全Step完了を待たずに強制的に中断する。
// ResolveActiveEventの強制終了パスと、PlayAnimSequenceEventの再入防止（前回のStepチェーンが終わっていないまま
// 新しいイベントが呼ばれた場合、古いExtra参加者が新しいMesh・位置設定を受けずに使い回されてしまうのを防ぐ）から呼ぶ
void UMyProject1GameInstance::AbortCurrentAnimEventStepChain()
{
	// 正常完了後（PlayAnimEventStepが既にCurrentAnimEventIDを消している）やテスト再生だけの状態で呼ばれた場合は
	// AnimEventが終わったわけではないので、O・Gaugeには触れない
	const bool bAnimEventWasActive = !CurrentAnimEventID.IsNone();

	GetTimerManager().ClearTimer(AnimEventStepDurationTimerHandle);
	GetTimerManager().ClearTimer(AnimEventStepTransitionTimerHandle);
	CurrentAnimEventStepIndex = INDEX_NONE;
	bAnimEventStepLooping = false;
	bAnimEventHoldUntilStopped = false;
	bAnimEventSequenceStarted = false;
	CurrentAnimEventID = NAME_None;
	PendingAnimEventNextStepIndex = INDEX_NONE;
	bHasPendingAnimEventPrimaryAlign = false;
	CurrentAnimEventExtraMeshOverride.Reset();

	// PlayAnimEventStep側の後片付けが動かないため、止めた入力ロック・NPCのAIロジックをここで明示的に戻す。
	// あわせて、Mesh位置Offset・Capsuleの一時的なコリジョン応答・MovementModeも正常完了時と同じ内容へ戻す
	// （ここを戻さないまま次のPlayAnimSequenceEventが基準位置を再キャッシュすると、Offset分が基準値に
	// 混入して位置がズレ続ける原因になるため）
	if (ACharacter* PrimaryCharacter = AnimEventPrimaryCharacter.Get())
	{
		if (AMyProject1Character* MyPrimaryCharacter = Cast<AMyProject1Character>(PrimaryCharacter))
		{
			MyPrimaryCharacter->SetAnimEventInputLocked(false);
			if (bAnimEventWasActive)
			{
				MyPrimaryCharacter->ResetOGauge();
			}

			// EventBGMでオーバーライドしていた場合、正常完了時（PlayAnimEventStep）と同じくBGM状態を戻す
			if (bAnimEventOverrodeMusic && MyPrimaryCharacter->MusicComp)
			{
				MyPrimaryCharacter->MusicComp->ExitOverrideMusic();
			}
		}
		if (USkeletalMeshComponent* PrimaryMesh = PrimaryCharacter->GetMesh())
		{
			PrimaryMesh->SetRelativeLocation(AnimEventPrimaryBaseMeshLocation);
			PrimaryMesh->SetRelativeRotation(AnimEventPrimaryBaseMeshRotation);
		}
		if (UCapsuleComponent* PrimaryCapsule = PrimaryCharacter->GetCapsuleComponent())
		{
			PrimaryCapsule->SetCollisionResponseToChannel(ECC_Pawn, AnimEventPrimaryOriginalPawnResponse);
		}
		if (UCharacterMovementComponent* PrimaryMovement = PrimaryCharacter->GetCharacterMovement())
		{
			PrimaryMovement->SetMovementMode(AnimEventPrimaryOriginalMovementMode, AnimEventPrimaryOriginalCustomMovementMode);
		}
	}

	// EventBGM同様、EventFaceMorphsで上書きしていた表情モーフを元の値へ戻す
	RestoreAnimEventFaceMorphs();
	if (ACharacter* SecondaryCharacter = Cast<ACharacter>(AnimEventSecondaryContextActor.Get()))
	{
		if (AAIController* SecondaryAI = Cast<AAIController>(SecondaryCharacter->GetController()))
		{
			if (UBrainComponent* Brain = SecondaryAI->GetBrainComponent())
			{
				Brain->ResumeLogic(TEXT("AnimSequenceEvent"));
			}
		}
		if (USkeletalMeshComponent* SecondaryMesh = SecondaryCharacter->GetMesh())
		{
			SecondaryMesh->SetRelativeLocation(AnimEventSecondaryBaseMeshLocation);
			SecondaryMesh->SetRelativeRotation(AnimEventSecondaryBaseMeshRotation);
		}
		if (UCapsuleComponent* SecondaryCapsule = SecondaryCharacter->GetCapsuleComponent())
		{
			SecondaryCapsule->SetCollisionResponseToChannel(ECC_Pawn, AnimEventSecondaryOriginalPawnResponse);
		}
		if (UCharacterMovementComponent* SecondaryMovement = SecondaryCharacter->GetCharacterMovement())
		{
			SecondaryMovement->SetMovementMode(AnimEventSecondaryOriginalMovementMode, AnimEventSecondaryOriginalCustomMovementMode);
		}
	}

	AnimEventPrimaryCharacter.Reset();
	AnimEventSecondaryContextActor.Reset();
	CurrentAnimEventMontage.Reset();

	DestroyAnimEventExtraActors();
}

// Entry.PropMeshが設定されていれば、AnimEventPrimaryCharacter（Player）基準のPropRelativeLocation/Rotationへ
// CurrentAnimSequencePropActorをスポーン（未スポーンの場合）またはメッシュ差し替え・位置更新する。
// PropMesh未設定なら何もしない（Player再生時のみ呼ばれる想定。NPC側では呼ばない）
void UMyProject1GameInstance::SpawnOrUpdateAnimSequenceProp(const FAnimSequenceEntry& Entry)
{
	if (Entry.PropMesh.IsNull())
	{
		// 前のStepでPropMesh付きの行がスポーンしたPropが、今回のStepではPropMesh未設定で不要になった場合、
		// 消し忘れて次のStep（さらにはイベント完了まで）残り続けないよう、ここで破棄する
		if (AStaticMeshActor* StaleProp = CurrentAnimSequencePropActor.Get())
		{
			StaleProp->Destroy();
			CurrentAnimSequencePropActor.Reset();
		}
		return;
	}

	ACharacter* PrimaryCharacter = AnimEventPrimaryCharacter.Get();
	UWorld* World = GetWorld();
	if (!PrimaryCharacter || !World) return;

	UStaticMesh* LoadedMesh = Entry.PropMesh.LoadSynchronous();
	if (!LoadedMesh) return;

	const FTransform RelativeTransform(Entry.PropRelativeRotation, Entry.PropRelativeLocation);
	const FTransform SpawnTransform = RelativeTransform * PrimaryCharacter->GetActorTransform();

	AStaticMeshActor* PropActor = CurrentAnimSequencePropActor.Get();
	if (!PropActor)
	{
		FActorSpawnParameters SpawnParams;
		SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

		PropActor = World->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), SpawnTransform, SpawnParams);
		if (!PropActor) return;

		PropActor->SetMobility(EComponentMobility::Movable);
		if (UStaticMeshComponent* MeshComp = PropActor->GetStaticMeshComponent())
		{
			MeshComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		}

		CurrentAnimSequencePropActor = PropActor;
	}
	else
	{
		PropActor->SetActorTransform(SpawnTransform);
	}

	if (UStaticMeshComponent* MeshComp = PropActor->GetStaticMeshComponent())
	{
		MeshComp->SetStaticMesh(LoadedMesh);
	}
}

// ----------------------------------------------------
// DT_AnimSequencesの1行を直接再生するテスト用機能（位置調整確認用。GameInstance.h参照）
// ----------------------------------------------------

void UMyProject1GameInstance::PlayAnimSequenceRowDirect(FName RowName, ACharacter* PrimaryCharacter, AActor* SecondaryContextActor, EStatTargetActor PlayTarget)
{

	if (!PrimaryCharacter || RowName.IsNone() || !AnimSequenceDataTable)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayAnimSequenceRowDirect: invalid arguments or AnimSequenceDataTable not set (RowName=%s)"), *RowName.ToString());
		return;
	}

	// DT_AnimEventsのStepが進行中の間は、AnimEventPrimaryCharacter等の状態を奪い合うため使用できない
	if (CurrentAnimEventStepIndex != INDEX_NONE)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayAnimSequenceRowDirect: an AnimEvent sequence is currently playing, ignored (RowName=%s)"), *RowName.ToString());
		return;
	}

	const FAnimSequenceEntry* Entry = AnimSequenceDataTable->FindRow<FAnimSequenceEntry>(RowName, TEXT("PlayAnimSequenceRowDirect"));
	if (!Entry)
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayAnimSequenceRowDirect: RowName '%s' not found in AnimSequenceDataTable"), *RowName.ToString());
		return;
	}

	// 前回のテスト再生の残骸（Extra参加者・位置オフセット・ループ再生中のモンタージュ）が残っていれば先に片付ける
	StopAnimSequenceRowDirect();

	AnimEventPrimaryCharacter = PrimaryCharacter;
	AnimEventSecondaryContextActor = SecondaryContextActor;
	CurrentAnimSequenceRowDirectPlayTarget = PlayTarget;

	// FAnimSequenceEntry::MeshLocationOffset/MeshRotationOffset適用前の基準値をキャッシュしておく（PlayAnimSequenceEventと同じ方式）
	if (USkeletalMeshComponent* PrimaryMesh = PrimaryCharacter->GetMesh())
	{
		AnimEventPrimaryBaseMeshLocation = PrimaryMesh->GetRelativeLocation();
		AnimEventPrimaryBaseMeshRotation = PrimaryMesh->GetRelativeRotation();
	}
	{
		const AMyProject1Character* MyPrimary = Cast<AMyProject1Character>(PrimaryCharacter);
		AnimEventPrimaryShoesOffsetAtStart = MyPrimary ? MyPrimary->CurrentShoesOffset : 0.0f;
	}
	// PlayAnimSequenceEventと同じく、再生開始直前のワールドTransformを固定基準として保存する
	AnimEventPrimaryLockedActorLocation = PrimaryCharacter->GetActorLocation();
	AnimEventPrimaryLockedActorRotation = PrimaryCharacter->GetActorRotation();
	if (ACharacter* SecondaryCharacter = Cast<ACharacter>(SecondaryContextActor))
	{
		if (AQuestNPCBase* QuestNPC = Cast<AQuestNPCBase>(SecondaryCharacter))
		{
			QuestNPC->StopReturnTurnImmediately();
		}

		if (AAIController* SecondaryAI = Cast<AAIController>(SecondaryCharacter->GetController()))
		{
			SecondaryAI->StopMovement();
			if (UBrainComponent* Brain = SecondaryAI->GetBrainComponent())
			{
				Brain->PauseLogic(TEXT("AnimSequenceRowDirect"));
			}
		}

		if (USkeletalMeshComponent* SecondaryMesh = SecondaryCharacter->GetMesh())
		{
			AnimEventSecondaryBaseMeshLocation = SecondaryMesh->GetRelativeLocation();
			AnimEventSecondaryBaseMeshRotation = SecondaryMesh->GetRelativeRotation();
		}
		AnimEventSecondaryLockedActorLocation = SecondaryCharacter->GetActorLocation();
		AnimEventSecondaryLockedActorRotation = SecondaryCharacter->GetActorRotation();
	}

	// PlayAnimSequenceEventと同じ理由（重力・床判定・RootMotionによる位置ズレ/めり込み防止）で、
	// テスト再生中もCharacterMovementComponentを一時停止する（MOVE_None）。StopAnimSequenceRowDirectで元へ戻す
	if (UCharacterMovementComponent* PrimaryMovement = PrimaryCharacter->GetCharacterMovement())
	{
		AnimEventPrimaryOriginalMovementMode = PrimaryMovement->MovementMode;
		AnimEventPrimaryOriginalCustomMovementMode = PrimaryMovement->CustomMovementMode;
		PrimaryMovement->SetMovementMode(MOVE_None);
	}
	if (ACharacter* SecondaryCharacterForMovement = Cast<ACharacter>(SecondaryContextActor))
	{
		if (UCharacterMovementComponent* SecondaryMovement = SecondaryCharacterForMovement->GetCharacterMovement())
		{
			AnimEventSecondaryOriginalMovementMode = SecondaryMovement->MovementMode;
			AnimEventSecondaryOriginalCustomMovementMode = SecondaryMovement->CustomMovementMode;
			SecondaryMovement->SetMovementMode(MOVE_None);
		}
	}

	bool bAnyPlayed = false;

	const bool bIsSecondaryTarget = (PlayTarget == EStatTargetActor::NPC);
	ACharacter* TargetCharacter = ResolveAnimEventTargetCharacter(PlayTarget, AnimEventPrimaryCharacter, AnimEventSecondaryContextActor);
	USkeletalMeshComponent* TargetMesh = TargetCharacter ? TargetCharacter->GetMesh() : nullptr;
	UAnimInstance* AnimInst = TargetMesh ? TargetMesh->GetAnimInstance() : nullptr;

	SyncAnimEventEquipmentVisibility(TargetCharacter, Entry->bHideAllEquipmentDuringPlay, Entry->bKeepHeadEquipmentDuringPlay);
	SyncAnimEventTemporaryEquipment(TargetCharacter, Entry->TemporaryEquipItemIDs);

	if (Entry->Montage && TargetMesh && AnimInst)
	{
		bAnyPlayed = true;

		// 位置調整中はNudgeAnimSequenceRowDirectOffsetがこの値を書き換えていく（初期値はDT側の設定値）
		CurrentAnimSequenceRowDirectLocationOffset = Entry->MeshLocationOffset;
		CurrentAnimSequenceRowDirectRotationOffset = Entry->MeshRotationOffset;

		const FVector BaseLocation = GetAnimEventMeshBaseLocation(bIsSecondaryTarget);
		const FRotator& BaseRotation = bIsSecondaryTarget ? AnimEventSecondaryBaseMeshRotation : AnimEventPrimaryBaseMeshRotation;
		TargetMesh->SetRelativeLocation(BaseLocation + CurrentAnimSequenceRowDirectLocationOffset);
		TargetMesh->SetRelativeRotation(BaseRotation + CurrentAnimSequenceRowDirectRotationOffset);

		// PropMesh（椅子等）はPlayer側の再生時のみスポーン対象（GameInstance.h参照）。
		// デバッグメニュー（PlayAnimSequenceRowDirect経由）でもここで一緒にプレビューできる
		if (!bIsSecondaryTarget)
		{
			SpawnOrUpdateAnimSequenceProp(*Entry);
		}

		CurrentAnimSequenceRowDirectMontage = Entry->Montage;
		AnimInst->Montage_Play(Entry->Montage);

		// このMontage再生開始と同時に1回だけ再生するサウンド（FAnimSequenceEntry::Sound。未設定なら何もしない。
		// 位置調整用の無限ループ再生（下記）では継ぎ目ごとに再生し直さない＝ここで最初の1回のみ鳴らす）
		if (Entry->Sound)
		{
			UGameplayStatics::PlaySoundAtLocation(this, Entry->Sound, TargetCharacter->GetActorLocation());
		}

		// 位置調整のため、明示的に止める（StopAnimSequenceRowDirect）までループし続ける
		FOnMontageBlendingOutStarted BlendingOutDelegate;
		BlendingOutDelegate.BindUFunction(this, FName(TEXT("HandleAnimSequenceRowDirectMontageBlendingOut")));
		AnimInst->Montage_SetBlendingOutDelegate(BlendingOutDelegate, Entry->Montage);
	}
	else
	{
		UE_LOG(LogTemp, Warning, TEXT("PlayAnimSequenceRowDirect: no Montage on row, or target character/mesh not available (RowName=%s, PlayTarget=%s)"),
			*RowName.ToString(), bIsSecondaryTarget ? TEXT("NPC") : TEXT("Player"));
	}

	// ExtraPairingsも通常のイベント再生と同じ経路（スポーン→オフセット適用→モンタージュ再生）で同時に再生する。
	// メイン対象と同じく、明示的に止める（StopAnimSequenceRowDirect）までループし続ける
	// （Nudgeの対象は引き続きメイン対象のみ。ExtraPairing側のオフセット自体はDT_AnimSequences側の設定値のまま）
	for (const FAnimEventPairing& Pairing : Entry->ExtraPairings)
	{
		if (PlayAnimEventPairing(Pairing, /*bLoopUntilStopped=*/true) >= 0.0f)
		{
			bAnyPlayed = true;
		}
	}

	if (!bAnyPlayed)
	{
		// 何も再生できなかった場合はその場で後片付けする（AnimEventPrimaryCharacter等を残さない）
		StopAnimSequenceRowDirect();
	}
}

void UMyProject1GameInstance::NudgeAnimSequenceRowDirectOffset(FVector LocationDelta, FRotator RotationDelta)
{
	if (!CurrentAnimSequenceRowDirectMontage.IsValid()) return;

	ACharacter* TargetCharacter = ResolveAnimEventTargetCharacter(CurrentAnimSequenceRowDirectPlayTarget, AnimEventPrimaryCharacter, AnimEventSecondaryContextActor);
	USkeletalMeshComponent* TargetMesh = TargetCharacter ? TargetCharacter->GetMesh() : nullptr;
	if (!TargetMesh) return;

	CurrentAnimSequenceRowDirectLocationOffset += LocationDelta;
	CurrentAnimSequenceRowDirectRotationOffset += RotationDelta;

	const bool bIsSecondaryTarget = (CurrentAnimSequenceRowDirectPlayTarget == EStatTargetActor::NPC);
	const FVector BaseLocation = GetAnimEventMeshBaseLocation(bIsSecondaryTarget);
	const FRotator& BaseRotation = bIsSecondaryTarget ? AnimEventSecondaryBaseMeshRotation : AnimEventPrimaryBaseMeshRotation;
	TargetMesh->SetRelativeLocation(BaseLocation + CurrentAnimSequenceRowDirectLocationOffset);
	TargetMesh->SetRelativeRotation(BaseRotation + CurrentAnimSequenceRowDirectRotationOffset);

	// DTへ書き戻す数値をそのまま読み取れるよう、現在値を画面に表示しておく
	if (GEngine)
	{
		GEngine->AddOnScreenDebugMessage(9000, 5.0f, FColor::Yellow, FString::Printf(
			TEXT("MeshLocationOffset=%s\nMeshRotationOffset=%s"),
			*CurrentAnimSequenceRowDirectLocationOffset.ToString(), *CurrentAnimSequenceRowDirectRotationOffset.ToString()));
	}
}

// PlayAnimSequenceRowDirectで再生中のメイン対象モンタージュのBlendingOutデリゲート（GameInstance.h参照）
void UMyProject1GameInstance::HandleAnimSequenceRowDirectMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	if (bInterrupted) return;
	if (Montage != CurrentAnimSequenceRowDirectMontage.Get()) return;

	ACharacter* TargetCharacter = ResolveAnimEventTargetCharacter(CurrentAnimSequenceRowDirectPlayTarget, AnimEventPrimaryCharacter, AnimEventSecondaryContextActor);
	UAnimInstance* AnimInst = (TargetCharacter && TargetCharacter->GetMesh()) ? TargetCharacter->GetMesh()->GetAnimInstance() : nullptr;
	if (!AnimInst) return;

	// ブレンドアウトが完了しきる前（まだウェイトが高いうち）に同じモンタージュを再生し直し、ポーズを保つ
	AnimInst->Montage_Play(Montage);

	FOnMontageBlendingOutStarted BlendingOutDelegate;
	BlendingOutDelegate.BindUFunction(this, FName(TEXT("HandleAnimSequenceRowDirectMontageBlendingOut")));
	AnimInst->Montage_SetBlendingOutDelegate(BlendingOutDelegate, Montage);
}

// PlayAnimEventPairing(bLoopUntilStopped=true)で再生したExtra参加者のモンタージュのBlendingOutデリゲート
// （HandleAnimSequenceRowDirectMontageBlendingOutのExtra参加者版）
void UMyProject1GameInstance::HandleAnimSequenceRowDirectExtraMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	if (bInterrupted) return;

	// StopAnimSequenceRowDirect（DestroyAnimEventExtraActors）で既に破棄済みならnullptrが返るため、
	// その場合は何もせず自然にループが止まる
	UAnimInstance* AnimInst = ResolveAnimInstanceForTrackedMontage(Montage);
	if (!AnimInst) return;

	AnimInst->Montage_Play(Montage);

	FOnMontageBlendingOutStarted LoopDelegate;
	LoopDelegate.BindUFunction(this, FName(TEXT("HandleAnimSequenceRowDirectExtraMontageBlendingOut")));
	AnimInst->Montage_SetBlendingOutDelegate(LoopDelegate, Montage);
}

// PlayAnimSequenceRowDirectで動かした位置を基準値へ戻し、ループ再生中のモンタージュを止め、
// スポーンしたExtra参加者を破棄する
void UMyProject1GameInstance::StopAnimSequenceRowDirect()
{
	if (ACharacter* PrimaryCharacter = AnimEventPrimaryCharacter.Get())
	{
		if (USkeletalMeshComponent* PrimaryMesh = PrimaryCharacter->GetMesh())
		{
			PrimaryMesh->SetRelativeLocation(AnimEventPrimaryBaseMeshLocation);
			PrimaryMesh->SetRelativeRotation(AnimEventPrimaryBaseMeshRotation);
		}
		// テスト再生開始時にMOVE_Noneで止めたMovementModeを元に戻す
		if (UCharacterMovementComponent* PrimaryMovement = PrimaryCharacter->GetCharacterMovement())
		{
			PrimaryMovement->SetMovementMode(AnimEventPrimaryOriginalMovementMode, AnimEventPrimaryOriginalCustomMovementMode);
		}
	}
	if (ACharacter* SecondaryCharacter = Cast<ACharacter>(AnimEventSecondaryContextActor.Get()))
	{
		if (USkeletalMeshComponent* SecondaryMesh = SecondaryCharacter->GetMesh())
		{
			SecondaryMesh->SetRelativeLocation(AnimEventSecondaryBaseMeshLocation);
			SecondaryMesh->SetRelativeRotation(AnimEventSecondaryBaseMeshRotation);
		}
		if (UCharacterMovementComponent* SecondaryMovement = SecondaryCharacter->GetCharacterMovement())
		{
			SecondaryMovement->SetMovementMode(AnimEventSecondaryOriginalMovementMode, AnimEventSecondaryOriginalCustomMovementMode);
		}
		// 再生開始時に止めたNPCのAIロジック（BehaviorTree）を再開する
		if (AAIController* SecondaryAI = Cast<AAIController>(SecondaryCharacter->GetController()))
		{
			if (UBrainComponent* Brain = SecondaryAI->GetBrainComponent())
			{
				Brain->ResumeLogic(TEXT("AnimSequenceRowDirect"));
			}
		}
	}

	// ループ再生中のモンタージュを明示的に止める（bInterrupted=trueとなり、BlendingOutハンドラが再生し直さなくなる）
	if (UAnimMontage* Montage = CurrentAnimSequenceRowDirectMontage.Get())
	{
		ACharacter* TargetCharacter = ResolveAnimEventTargetCharacter(CurrentAnimSequenceRowDirectPlayTarget, AnimEventPrimaryCharacter, AnimEventSecondaryContextActor);
		if (UAnimInstance* AnimInst = (TargetCharacter && TargetCharacter->GetMesh()) ? TargetCharacter->GetMesh()->GetAnimInstance() : nullptr)
		{
			AnimInst->Montage_Stop(0.1f, Montage);
		}
	}

	DestroyAnimEventExtraActors();

	CurrentAnimSequenceRowDirectMontage.Reset();
	AnimEventPrimaryCharacter.Reset();
	AnimEventSecondaryContextActor.Reset();
}

// DT_AnimSequencesの全行を、UI表示用の軽量データ一覧として取得する（GetAllWarpDestinationsと同じパターン）
TArray<FAnimSequenceRowInfo> UMyProject1GameInstance::GetAllAnimSequenceRows() const
{
	TArray<FAnimSequenceRowInfo> Result;
	if (!AnimSequenceDataTable) return Result;

	for (const FName& RowName : AnimSequenceDataTable->GetRowNames())
	{
		const FAnimSequenceEntry* Row = AnimSequenceDataTable->FindRow<FAnimSequenceEntry>(RowName, TEXT("GetAllAnimSequenceRows"));
		if (!Row) continue;

		FAnimSequenceRowInfo Info;
		Info.RowName = RowName;
		Info.Tags = Row->Tags;
		Result.Add(Info);
	}
	return Result;
}

// Montageがメイン参加者・Extra参加者のいずれかで現在再生中として記録されているかを判定する
bool UMyProject1GameInstance::IsTrackedAnimEventMontage(UAnimMontage* Montage) const
{
	if (!Montage) return false;
	if (Montage == CurrentAnimEventMontage.Get()) return true;

	for (const TPair<FName, TWeakObjectPtr<UAnimMontage>>& Pair : CurrentAnimEventExtraMontages)
	{
		if (Pair.Value.Get() == Montage) return true;
	}
	return false;
}

// IsTrackedAnimEventMontageで一致したMontageについて、それを再生しているAnimInstanceを解決する
UAnimInstance* UMyProject1GameInstance::ResolveAnimInstanceForTrackedMontage(UAnimMontage* Montage) const
{
	if (!Montage) return nullptr;

	if (Montage == CurrentAnimEventMontage.Get())
	{
		FAnimEventDefinition* AnimEvent = AnimEventDataTable
			? AnimEventDataTable->FindRow<FAnimEventDefinition>(CurrentAnimEventID, TEXT("ResolveAnimInstanceForTrackedMontage"))
			: nullptr;
		if (!AnimEvent || !AnimEvent->Steps.IsValidIndex(CurrentAnimEventStepIndex)) return nullptr;

		const FAnimEventStep& Step = AnimEvent->Steps[CurrentAnimEventStepIndex];
		ACharacter* TargetCharacter = ResolveAnimEventTargetCharacter(Step.PlayTarget, AnimEventPrimaryCharacter, AnimEventSecondaryContextActor);
		return (TargetCharacter && TargetCharacter->GetMesh()) ? TargetCharacter->GetMesh()->GetAnimInstance() : nullptr;
	}

	for (const TPair<FName, TWeakObjectPtr<UAnimMontage>>& Pair : CurrentAnimEventExtraMontages)
	{
		if (Pair.Value.Get() != Montage) continue;

		AAnimEventActor* ExtraActor = AnimEventExtraActors.FindRef(Pair.Key).Get();
		return (ExtraActor && ExtraActor->GetMesh()) ? ExtraActor->GetMesh()->GetAnimInstance() : nullptr;
	}

	return nullptr;
}

void UMyProject1GameInstance::HandleAnimEventStepDurationTimeUp()
{
	if (CurrentAnimEventStepIndex == INDEX_NONE) return;

	// ここではまだモンタージュを止めない。次のステップへの暗転を開始するだけにして、
	// 実際の打ち切りは暗転が完全に終わった後（HandleAnimEventStepTransitionFadeComplete）まで遅らせる。
	// こうしないと、暗転が完了しきる前にIdleへ戻る瞬間が透けて見えてしまう
	TransitionToAnimEventStep(CurrentAnimEventStepIndex + 1);
}

void UMyProject1GameInstance::HandleAnimEventStepMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (CurrentAnimEventStepIndex == INDEX_NONE) return;

	// Montage_Stopで打ち切った古いステップのモンタージュから遅延して届く終了通知は、
	// 既に次のステップへ進んだ後の状態（bAnimEventStepLooping・タイマー）と誤って結びついてしまうため、
	// 「今のステップで実際に再生している（メイン・Extraいずれかの）モンタージュ」と一致しないものは無視する
	if (!IsTrackedAnimEventMontage(Montage)) return;

	if (bAnimEventStepLooping)
	{
		// ループの継ぎ目の再生し直しはHandleAnimEventStepMontageBlendingOut（ブレンドアウト開始時点）が
		// 既に行っている。ここで発火するEndは、その時点で再生し直した新しいインスタンスに対して
		// 役目を終えた「古いインスタンス」がブレンドアウトを完了した通知にすぎないため、何もしない
		return;
	}

	// 通常はHandleAnimEventStepMontageBlendingOut（ブレンドアウト開始時点）が既に次のステップへの
	// 暗転を始めている（PendingAnimEventNextStepIndexが立っている）。ここに来るのは、何らかの理由で
	// BlendingOut側が発火しなかった場合の保険
	if (PendingAnimEventNextStepIndex == INDEX_NONE)
	{
		TransitionToAnimEventStep(CurrentAnimEventStepIndex + 1);
	}
}

void UMyProject1GameInstance::HandleAnimEventStepMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted)
{
	// bInterrupted=trueはDuration経過（HandleAnimEventStepDurationTimeUp）等による明示的なMontage_Stop由来。
	// ループ・暗転のどちらも、その打ち切り処理側が既に次のステップへ進めるので、ここでは何もしない
	if (bInterrupted) return;
	if (CurrentAnimEventStepIndex == INDEX_NONE) return;
	if (!IsTrackedAnimEventMontage(Montage)) return;

	if (bAnimEventStepLooping)
	{
		// bAnimEventStepLoopingがtrueの間は、Duration用タイマーが既に発火済み（＝暗転中）でも
		// 同じモンタージュを再生し直してループを継続する（メイン・Extra問わず、参加者ごとに独立して継ぎ目を処理する）。
		// 実際に打ち切るのは暗転が完全に終わったタイミング（HandleAnimEventStepTransitionFadeComplete、
		// そこでbAnimEventStepLoopingをfalseにする）なので、この関数がそれより後に呼ばれることはない
		if (UAnimInstance* AnimInst = ResolveAnimInstanceForTrackedMontage(Montage))
		{
			// ブレンドアウトが完了しきる前（まだウェイトが高いうち）に次の再生を仕込むことで、
			// 完全にIdleへ戻ってから再生し直す場合よりもループの継ぎ目を目立たなくする
			// （新旧2つのMontageインスタンスが同時に存在し、クロスフェードする形になる）
			PlayAnimEventStepMontage(AnimInst, Montage);
		}
		return;
	}

	// ループなしステップ：ブレンドアウトが完了してIdleへ戻りきる前（HandleAnimEventStepMontageEndedの
	// 発火より早いタイミング）で暗転を始めることで、暗転が始まる前にIdleへ一瞬戻って見える現象を防ぐ
	if (PendingAnimEventNextStepIndex == INDEX_NONE)
	{
		TransitionToAnimEventStep(CurrentAnimEventStepIndex + 1);
	}
}

void UMyProject1GameInstance::PlayAnimEventStepMontage(UAnimInstance* AnimInst, UAnimMontage* Montage)
{
	AnimInst->Montage_Play(Montage);

	FOnMontageEnded EndDelegate;
	EndDelegate.BindUFunction(this, FName(TEXT("HandleAnimEventStepMontageEnded")));
	AnimInst->Montage_SetEndDelegate(EndDelegate, Montage);

	FOnMontageBlendingOutStarted BlendingOutDelegate;
	BlendingOutDelegate.BindUFunction(this, FName(TEXT("HandleAnimEventStepMontageBlendingOut")));
	AnimInst->Montage_SetBlendingOutDelegate(BlendingOutDelegate, Montage);
}

void UMyProject1GameInstance::HandleAnimEventStepFadeLeadTimeUp()
{
	if (CurrentAnimEventStepIndex == INDEX_NONE) return;
	if (bAnimEventStepLooping) return; // ループ中はDurationタイマー側が進行を管理するため対象外
	if (PendingAnimEventNextStepIndex != INDEX_NONE) return; // 既に他経路で暗転済みなら何もしない

	TransitionToAnimEventStep(CurrentAnimEventStepIndex + 1);
}

void UMyProject1GameInstance::TransitionToAnimEventStep(int32 NextStepIndex)
{
	PendingAnimEventNextStepIndex = NextStepIndex;

	// NextStepIndexが最終Stepを超える（＝この暗転でAnimSequenceEvent全体が完了し、この直後
	// OnAnimSequenceEventFinished→ResolveActiveEventへ続く）場合、この暗転はEnd暗転セリフ・戻り先ワープへ
	// そのまま引き継ぐ必要があるため、他のナレーション系と同じbWaitingForNarrationCompletionを立てておく。
	// こうすることで、直後にResolveActiveEventが呼ぶBeginWarpFadeが「既に暗転済み」として検知し、
	// 二重にOnWarpFadeOutRequestedを鳴らして画面を明転→再暗転させることなく、暗転を維持したまま
	// End暗転セリフ（またはbShowNarrationOnEndが無ければ戻り先ワープ）へ直結できる。
	// ただしこれは「進行中イベント（EventDistributor等）経由でPlayAnimSequenceEventが始まった」場合
	// （bHasActiveEvent && bAnimEventSequenceStarted。HandleAnimSequenceEventFinishedForActiveEvent参照）
	// だけに限る。QuestItemPointやDialogのPlayAnimSequenceアクションのような、ワープ/イベント抽選を
	// 経由しない単発呼び出しではこの先ResolveActiveEvent（→BeginWarpFade）が呼ばれずbWaitingForNarrationCompletionを
	// 解除する経路が無いため、trueのまま残ると暗転が永久に戻らなくなる
	const FAnimEventDefinition* AnimEvent = AnimEventDataTable
		? AnimEventDataTable->FindRow<FAnimEventDefinition>(CurrentAnimEventID, TEXT("TransitionToAnimEventStep"))
		: nullptr;
	if ((!AnimEvent || !AnimEvent->Steps.IsValidIndex(NextStepIndex)) && bHasActiveEvent && bAnimEventSequenceStarted)
	{
		bWaitingForNarrationCompletion = true;
	}

	// ワープと同じ暗転合図をUIへ送る（試験実装）。WBP_LoadingScreen側が暗転→維持→明転を自走してくれる想定
	OnWarpFadeOutRequested.Broadcast();

	GetTimerManager().SetTimer(AnimEventStepTransitionTimerHandle, this,
		&UMyProject1GameInstance::HandleAnimEventStepTransitionFadeComplete, WarpFadeOutDuration, false);
}

void UMyProject1GameInstance::HandleAnimEventStepTransitionFadeComplete()
{
	const int32 NextStepIndex = PendingAnimEventNextStepIndex;
	PendingAnimEventNextStepIndex = INDEX_NONE;

	// 終わるステップ（この時点のCurrentAnimEventStepIndex）のStatToChangeを、次のステップへ切り替わるこのタイミングで1回だけ適用する。
	// 開始前の暗転（TransitionToAnimEventStep(0)）ではCurrentAnimEventStepIndexがINDEX_NONEなので何も起きない
	if (const FAnimEventDefinition* EndingAnimEvent = AnimEventDataTable
		? AnimEventDataTable->FindRow<FAnimEventDefinition>(CurrentAnimEventID, TEXT("HandleAnimEventStepTransitionFadeComplete"))
		: nullptr)
	{
		if (EndingAnimEvent->Steps.IsValidIndex(CurrentAnimEventStepIndex))
		{
			const FAnimEventStep& EndingStep = EndingAnimEvent->Steps[CurrentAnimEventStepIndex];
			if (AMyProject1Character* StatPrimaryCharacter = Cast<AMyProject1Character>(AnimEventPrimaryCharacter.Get()))
			{
				UGameplayActionLibrary::ApplyStatChange(StatPrimaryCharacter, AnimEventSecondaryContextActor.Get(),
					EndingStep.StatToChange, EndingStep.StatTargetActor, EndingStep.ExtraStatName, EndingStep.StatChangeAmount);
			}
		}
	}

	// AlignAnimEventPrimaryAtFadeEndの予約を、画面が真っ暗になった今のタイミングで反映する。
	// 固定基準値を差し替えるだけでなくActorも即座に移動させるのは、直後のPlayAnimEventStep(0)が
	// Extra参加者・Propをプレイヤーの現在位置基準でスポーンするため（次のTickを待つと古い位置基準になる）
	if (bHasPendingAnimEventPrimaryAlign)
	{
		bHasPendingAnimEventPrimaryAlign = false;
		if (ACharacter* AlignCharacter = AnimEventPrimaryCharacter.Get())
		{
			AnimEventPrimaryLockedActorLocation.X = PendingAnimEventPrimaryAlignLocation.X;
			AnimEventPrimaryLockedActorLocation.Y = PendingAnimEventPrimaryAlignLocation.Y;
			AnimEventPrimaryLockedActorRotation.Yaw = PendingAnimEventPrimaryAlignYaw;
			AlignCharacter->SetActorLocationAndRotation(AnimEventPrimaryLockedActorLocation, AnimEventPrimaryLockedActorRotation);
		}
	}

	// ループ中のステップから抜ける場合は、暗転が完全に終わった今のタイミングでモンタージュを打ち切る
	// （メイン・Extra全参加者分）。Montageを明示して打ち切ることで、直後にPlayAnimEventStepが再生する
	// 次のモンタージュを巻き込まない
	if (bAnimEventStepLooping)
	{
		if (UAnimMontage* MainMontage = CurrentAnimEventMontage.Get())
		{
			if (UAnimInstance* AnimInst = ResolveAnimInstanceForTrackedMontage(MainMontage))
			{
				AnimInst->Montage_Stop(0.1f, MainMontage);
			}
		}

		for (const TPair<FName, TWeakObjectPtr<UAnimMontage>>& Pair : CurrentAnimEventExtraMontages)
		{
			UAnimMontage* ExtraMontage = Pair.Value.Get();
			if (!ExtraMontage) continue;

			if (UAnimInstance* AnimInst = ResolveAnimInstanceForTrackedMontage(ExtraMontage))
			{
				AnimInst->Montage_Stop(0.1f, ExtraMontage);
			}
		}

		bAnimEventStepLooping = false;
	}

	PlayAnimEventStep(NextStepIndex);
}

// ----------------------------------------------------
// イベント分岐システム側の統合：ClearCondition=AnimationSequence
// ----------------------------------------------------
void UMyProject1GameInstance::BeginAnimEventSequenceIfNeeded()
{
	if (!bHasActiveEvent || bAnimEventSequenceStarted || !EventDefinitionDataTable) return;

	FEventDefinition* Definition = EventDefinitionDataTable->FindRow<FEventDefinition>(ActiveEventID, TEXT("BeginAnimEventSequenceIfNeeded"));
	if (!Definition || Definition->ClearCondition != EEventClearCondition::AnimationSequence) return;

	bAnimEventSequenceStarted = true;

	// テレポート直後の一瞬だけ無効化していたCameraBoomの衝突判定をここで戻す。AnimEvent再生中もプレイヤーは
	// カメラを回せるため、無効のままだと壁を素通しして見えてはいけない裏側まで見えてしまう
	RestoreDirectWarpCameraCollisionTestIfNeeded(ActiveEventPlayer.Get());

	if (Definition->AnimEventID.IsNone())
	{
		// アニメーションイベントが未設定なら、演出なしでそのまま成立させる（安全策）
		ResolveActiveEvent(true);
		return;
	}

	if (!OnAnimSequenceEventFinished.IsAlreadyBound(this, &UMyProject1GameInstance::HandleAnimSequenceEventFinishedForActiveEvent))
	{
		OnAnimSequenceEventFinished.AddDynamic(this, &UMyProject1GameInstance::HandleAnimSequenceEventFinishedForActiveEvent);
	}

	// bFadeInBeforeStart=true：ワープ明転直後の急なStep0開始を避け、ステップ切り替えと同じ暗転をStep0の前にも挟む
	// （TransitionToAnimEventStep(0)経由。PlayAnimSequenceEvent参照）
	PlayAnimSequenceEvent(Definition->AnimEventID, ActiveEventPlayer.Get(), ActiveEventContextActor.Get(), true, ActiveEventExtraMeshOverride, bActiveEventHideContextActorDuringAnimEvent);
}

void UMyProject1GameInstance::HandleAnimSequenceEventFinishedForActiveEvent(bool bCompletedNormally)
{
	// bAnimEventSequenceStartedは「進行中イベント経由でPlayAnimSequenceEventを開始した」場合だけtrueになる。
	// 単体でのPlayAnimSequenceEvent呼び出し（会話・QuestItemPoint等、イベントを経由しない再生）の完了時は
	// bHasActiveEventがfalse、もしくはこのフラグがfalseのままなので何もしない
	if (!bHasActiveEvent || !bAnimEventSequenceStarted) return;

	ResolveActiveEvent(true);
}

