#include "GameplayActionLibrary.h"
#include "RpgCharacterInterface.h"
#include "QuestComponent.h"
#include "InventoryComponent.h"
#include "ConfiscationComponent.h"
#include "MyProject1GameInstance.h"
#include "MyProject1Character.h"
#include "QuestNPCBase.h"
#include "WarpPortal.h"
#include "GameFramework/Character.h"

// 日本語文字化け・コンパイルエラー対策
#pragma execution_character_set("utf-8")

void UGameplayActionLibrary::ExecuteAction(IRpgCharacterInterface* RpgInterface, AActor* OwnerActor, AActor* ContextActor, UWorld* World,
	EDialogActionType ActionType, const FString& ActionPayload, FName ItemID, int32 ItemAmount,
	EStatTargetActor AnimSequenceRowPlayTarget, const TSoftObjectPtr<USkeletalMesh>& AnimSequenceNPCMeshOverride,
	bool bHideContextActorDuringAnimEvent)
{
	if (!RpgInterface) return;

	switch (ActionType)
	{
	case EDialogActionType::AcceptQuest:
		if (UQuestComponent* QuestComp = RpgInterface->GetQuestComponent())
			QuestComp->AcceptQuest(FName(*ActionPayload));
		break;

	case EDialogActionType::ReportQuest:
		if (UQuestComponent* QuestComp = RpgInterface->GetQuestComponent())
			QuestComp->ReportQuest(FName(*ActionPayload));
		break;

	case EDialogActionType::CancelQuest:
		if (UQuestComponent* QuestComp = RpgInterface->GetQuestComponent())
			QuestComp->CancelQuest(FName(*ActionPayload));
		break;

	case EDialogActionType::ClearQuest:
		if (UQuestComponent* QuestComp = RpgInterface->GetQuestComponent())
			QuestComp->ForceClearQuest(FName(*ActionPayload));
		break;

	case EDialogActionType::TalkProgress:
		if (UQuestComponent* QuestComp = RpgInterface->GetQuestComponent())
		{
			FString QuestIDText, TalkIDText;
			if (ActionPayload.Split(TEXT(":"), &QuestIDText, &TalkIDText))
			{
				// 「QuestID:TalkID」指定：相手アクターがいない会話やイベントからでも「TalkIDと話した」扱いにする
				QuestComp->UpdateTalkObjectiveByID(FName(*QuestIDText.TrimStartAndEnd()), FName(*TalkIDText.TrimStartAndEnd()));
			}
			else
			{
				// 話しかけた相手（NPC）の識別はActorのTags（詳細パネルで設定）を使う。親クラスを問わず使えるようにするため
				QuestComp->UpdateTalkObjective(FName(*ActionPayload), ContextActor);
			}
		}
		break;

	case EDialogActionType::AddFlag:
		RpgInterface->AddFlag(FName(*ActionPayload));
		break;

	case EDialogActionType::RemoveFlag:
		RpgInterface->RemoveFlag(FName(*ActionPayload));
		break;

	case EDialogActionType::Warp:
		if (World)
		{
			if (UMyProject1GameInstance* GameInst = Cast<UMyProject1GameInstance>(World->GetGameInstance()))
			{
				FName WarpIDToUse = FName(*ActionPayload);

				if (ActionPayload.IsEmpty() || WarpIDToUse.IsNone())
				{
					if (AWarpPortal* Portal = Cast<AWarpPortal>(ContextActor))
					{
						WarpIDToUse = Portal->TargetWarpID;
					}
				}

				if (!WarpIDToUse.IsNone())
				{
					// ワープ関数はACharacterを要求するため、OwnerをACharacterにキャストして渡す
					if (ACharacter* OwnerChar = Cast<ACharacter>(OwnerActor))
					{
						GameInst->RequestWarp(WarpIDToUse, OwnerChar);
					}
				}
				else
				{
					UE_LOG(LogTemp, Warning, TEXT("ワープIDが設定されていません！"));
				}
			}
		}
		break;

	case EDialogActionType::RequestRankUp:
		// ActionPayloadに設定先の等級（EAdventurerRankの行名。例："Rank4"）を入れて使う
		RpgInterface->SetAdventurerRank(FName(*ActionPayload));
		break;

	case EDialogActionType::AddSkinOverlay:
		// ActionPayloadにタトゥーのRowName（TattooDataTableの行名）を入れて使う。傷跡はAddScarOverlayを使う。
		// ショップ購入ではない強制追加のため、常にTattooカテゴリ・無償(bIsShopPurchase=false)で扱う
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(OwnerActor))
		{
			OwnerChar->TryAddSkinOverlay(FName(*ActionPayload), false);
		}
		break;

	case EDialogActionType::RemoveSkinOverlay:
		// AddSkinOverlayと対。ActionPayloadに消去対象のRowNameを入れて使う（Tattooカテゴリ扱い。傷跡はRemoveScarOverlay）
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(OwnerActor))
		{
			OwnerChar->TryRemoveSkinOverlay(FName(*ActionPayload), false);
		}
		break;

	case EDialogActionType::AddScarOverlay:
		// AddSkinOverlayの傷跡版。ActionPayloadにDT_ScarOverlayの行名を入れる（無償の強制追加）
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(OwnerActor))
		{
			OwnerChar->TryAddSkinOverlay(FName(*ActionPayload), false, 0, FString(), EShopModeCategory::Scar);
		}
		break;

	case EDialogActionType::RemoveScarOverlay:
		// RemoveSkinOverlayの傷跡版。ActionPayloadにDT_ScarOverlayの行名を入れる
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(OwnerActor))
		{
			OwnerChar->TryRemoveSkinOverlay(FName(*ActionPayload), false, 0, FString(), EShopModeCategory::Scar);
		}
		break;

	case EDialogActionType::EquipEquipment:
		// ActionPayloadにDT_Equipments（EquipmentDataTable）の行名を入れる。プレイヤー自身（OwnerActor）に装備させる
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(OwnerActor))
		{
			if (OwnerChar->EquipmentDataTable)
			{
				const FName EquipRowName(*ActionPayload);
				if (FEquipmentData* EquipData = OwnerChar->EquipmentDataTable->FindRow<FEquipmentData>(EquipRowName, TEXT("ExecuteAction EquipEquipment")))
				{
					OwnerChar->EquipItem(EquipRowName, *EquipData);
				}
			}
		}
		break;

	case EDialogActionType::UnequipEquipment:
		// ActionPayloadにEEquipmentSlotの行名（例："Torso"）を入れる。プレイヤー自身（OwnerActor）の装備を、
		// ロックの有無に関わらず強制的に外し、インベントリへ戻す
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(OwnerActor))
		{
			const UEnum* SlotEnum = StaticEnum<EEquipmentSlot>();
			const int64 SlotValue = SlotEnum->GetValueByName(FName(*ActionPayload));
			if (SlotValue != INDEX_NONE)
			{
				OwnerChar->UnequipItemAndReturnToInventory(static_cast<EEquipmentSlot>(SlotValue));
			}
		}
		break;

	case EDialogActionType::UnlockRestraint:
		// UnequipEquipmentのレベル判定つき版。ActionPayloadにEEquipmentSlotの行名を入れ、話しかけているNPC
		// （AQuestNPCBase::RestraintUnlockLevel）の技術レベルで外せる時だけ外す。NPCがいない場面では何もしない
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(OwnerActor))
		{
			const AQuestNPCBase* UnlockNPC = Cast<AQuestNPCBase>(ContextActor);
			if (!UnlockNPC)
			{
				UE_LOG(LogTemp, Warning, TEXT("[Action] UnlockRestraint: 話しかけているAQuestNPCBaseがいないため実行しない (context=%s)"), *GetNameSafe(ContextActor));
				break;
			}

			const UEnum* SlotEnum = StaticEnum<EEquipmentSlot>();
			const int64 SlotValue = SlotEnum->GetValueByName(FName(*ActionPayload));
			if (SlotValue != INDEX_NONE)
			{
				OwnerChar->TryNpcUnlockRestraint(static_cast<EEquipmentSlot>(SlotValue), UnlockNPC->RestraintUnlockLevel);
			}
		}
		break;

	case EDialogActionType::AddItem:
		// ItemID/ItemAmountで指定したアイテムをプレイヤーのインベントリに追加する（渡す）。
		// カバンが満杯で入り切らない場合はAddItem側がfalseを返すが、ここでは通知は出さない
		if (!ItemID.IsNone() && ItemAmount > 0)
		{
			if (UInventoryComponent* Inv = OwnerActor ? OwnerActor->FindComponentByClass<UInventoryComponent>() : nullptr)
				Inv->AddItem(ItemID, ItemAmount);
		}
		break;

	case EDialogActionType::RemoveItem:
		// ItemID/ItemAmountで指定したアイテムをプレイヤーのインベントリから削除する（奪う）。
		// UInventoryComponent::RemoveItem自体はログを出さない（ポーション消費など内部利用で無言にするため）ので、
		// 会話でのアイテム受け渡し時だけここでログを出す（AddItem側はAddItem内でログが出るのと対になる）
		if (!ItemID.IsNone() && ItemAmount > 0)
		{
			if (UInventoryComponent* Inv = OwnerActor ? OwnerActor->FindComponentByClass<UInventoryComponent>() : nullptr)
			{
				if (Inv->RemoveItem(ItemID, ItemAmount))
				{
					FItemData ItemInfo;
					const FString ItemName = Inv->GetItemDataBP(ItemID, ItemInfo) ? ItemInfo.Name : ItemID.ToString();
					const FString LogMsg = (ItemAmount == 1)
						? FString::Printf(TEXT("%sを渡した。"), *ItemName)
						: FString::Printf(TEXT("%sを%d個渡した。"), *ItemName, ItemAmount);
					RpgInterface->OnReceiveLogMessage(LogMsg, ELogMessageType::System);
				}
			}
		}
		break;

	case EDialogActionType::UseItem:
		// ItemID/ItemAmountで指定したアイテムを、プレイヤーのインベントリから使用する（効果発動＋1個消費）。
		// 使用不可・未所持でUseItemがfalseを返した時点で、残りの個数分は試行しない
		if (!ItemID.IsNone() && ItemAmount > 0)
		{
			if (UInventoryComponent* Inv = OwnerActor ? OwnerActor->FindComponentByClass<UInventoryComponent>() : nullptr)
			{
				for (int32 i = 0; i < ItemAmount; ++i)
				{
					if (!Inv->UseItem(ItemID)) break;
				}
			}
		}
		break;

	case EDialogActionType::UseItemFree:
		// UseItemと同じ効果発動を、所持の有無に関係なく行う（個数確認・消費なし）。
		// 使用不可でUseItemFreeがfalseを返した時点で、残りの回数分は試行しない
		if (!ItemID.IsNone() && ItemAmount > 0)
		{
			if (UInventoryComponent* Inv = OwnerActor ? OwnerActor->FindComponentByClass<UInventoryComponent>() : nullptr)
			{
				for (int32 i = 0; i < ItemAmount; ++i)
				{
					if (!Inv->UseItemFree(ItemID)) break;
				}
			}
		}
		break;

	case EDialogActionType::ConfiscateBelongings:
		// ActionPayloadにDT_ConfiscationProfilesの行名を入れる。装備とカバンの中身を没収し、行に指定された服を着せる
		if (UConfiscationComponent* ConfiscationComp = OwnerActor ? OwnerActor->FindComponentByClass<UConfiscationComponent>() : nullptr)
		{
			ConfiscationComp->ConfiscateByProfile(FName(*ActionPayload));
		}
		break;

	case EDialogActionType::ReturnBelongings:
		// ActionPayloadに保管先IDを入れる。空欄なら保管中のすべてを返却する
		if (UConfiscationComponent* ConfiscationComp = OwnerActor ? OwnerActor->FindComponentByClass<UConfiscationComponent>() : nullptr)
		{
			if (ActionPayload.IsEmpty())
			{
				ConfiscationComp->ReturnAllStashes();
			}
			else
			{
				ConfiscationComp->ReturnStash(FName(*ActionPayload));
			}
		}
		break;

	case EDialogActionType::AddGil:
		// ActionPayloadに入れた金額（￥）の数値文字列をプレイヤーの所持金に加算する（報酬の前金など）。
		// RemoveItemと同じく、渡した時だけここでシステムログを出す
		{
			const int32 GilAmount = FCString::Atoi(*ActionPayload);
			if (GilAmount > 0)
			{
				if (UInventoryComponent* Inv = OwnerActor ? OwnerActor->FindComponentByClass<UInventoryComponent>() : nullptr)
				{
					Inv->AddGil(GilAmount);
					RpgInterface->OnReceiveLogMessage(FString::Printf(TEXT("%d￥ 手に入れた。"), GilAmount), ELogMessageType::System);
				}
			}
		}
		break;

	case EDialogActionType::RemoveGil:
		// ActionPayloadに入れた金額（￥）の数値文字列をプレイヤーの所持金から減らす（盗まれる等）。
		// 実際の所持金より多い額を指定した場合は持っている分だけが減る。AddGilと同じくここでログを出す
		{
			const int32 GilAmount = FCString::Atoi(*ActionPayload);
			if (GilAmount > 0)
			{
				if (UInventoryComponent* Inv = OwnerActor ? OwnerActor->FindComponentByClass<UInventoryComponent>() : nullptr)
				{
					const int32 ActualAmount = Inv->RemoveGil(GilAmount);
					if (ActualAmount > 0)
					{
						RpgInterface->OnReceiveLogMessage(FString::Printf(TEXT("%d￥ 盗まれた。"), ActualAmount), ELogMessageType::System);
					}
				}
			}
		}
		break;

	case EDialogActionType::PayGil:
		// RemoveGilと同じく所持金を減らす。ログだけ「支払った」にする（足りない場合は持っている分だけ減る）
		{
			const int32 GilAmount = FCString::Atoi(*ActionPayload);
			if (GilAmount > 0)
			{
				if (UInventoryComponent* Inv = OwnerActor ? OwnerActor->FindComponentByClass<UInventoryComponent>() : nullptr)
				{
					const int32 ActualAmount = Inv->RemoveGil(GilAmount);
					if (ActualAmount > 0)
					{
						RpgInterface->OnReceiveLogMessage(FString::Printf(TEXT("%d￥ 支払った！"), ActualAmount), ELogMessageType::System);
					}
				}
			}
		}
		break;

	case EDialogActionType::AddExperience:
		// ActionPayloadに入れた経験値の数値文字列をプレイヤーに加算する。
		// 「○○ポイントの経験値を獲得！」のログとレベルアップ判定はAddExperience側が行う
		{
			const int32 ExpAmount = FCString::Atoi(*ActionPayload);
			if (ExpAmount > 0)
			{
				if (AMyProject1Character* PlayerChar = Cast<AMyProject1Character>(OwnerActor))
				{
					PlayerChar->AddExperience(ExpAmount);
				}
			}
		}
		break;

	case EDialogActionType::AdvanceDailySequence:
		// ActionPayloadに日替わり会話シーケンスのID（AQuestNPCBase::DailyDialogSequenceID）を入れる。
		// NPCを経由せずStepだけを進める（LastAdvanceDayは触らない）。上限はTalkToNPC側のStep >= Rows.Num()判定でDone扱いになる
		if (!ActionPayload.IsEmpty())
		{
			RpgInterface->GetCharacterStats().DailyDialogProgress.FindOrAdd(FName(*ActionPayload)).Step++;
		}
		break;

	case EDialogActionType::Shower:
		// 疲労回復の実処理とログはAMyProject1Character側。ActionPayloadが空欄なら0が渡り、既定の回復量が使われる
		if (AMyProject1Character* PlayerChar = Cast<AMyProject1Character>(OwnerActor))
		{
			PlayerChar->ApplyShowerFatigueRecovery(FCString::Atof(*ActionPayload));
		}
		break;

	case EDialogActionType::SkipTime:
		// ActionPayloadに進める時間数を入れる（"1"で1時間）。待機メニューと同じ暗転付きの時間スキップ経路に乗せる
		if (World)
		{
			if (UMyProject1GameInstance* GameInst = Cast<UMyProject1GameInstance>(World->GetGameInstance()))
			{
				if (ACharacter* OwnerChar = Cast<ACharacter>(OwnerActor))
				{
					GameInst->RequestFadeThenAdvanceTime(FMath::RoundToInt(FCString::Atof(*ActionPayload) * 60.0f), OwnerChar);
				}
			}
		}
		break;

	case EDialogActionType::Close:
		// ダイアログUIを閉じる処理は呼び出し側（DialogComponent）が個別に行う。ここでは何もしない
		break;

	case EDialogActionType::PlayAnimSequence:
		// ActionPayloadにDT_AnimEventsの行名（AnimEventID）を入れる。イベント抽選・ワープを経由せず直接再生する。
		// ContextActor（話しかけている相手のNPC）はFAnimEventStep::PlayTarget=NPC時の再生対象になる。
		// AnimSequenceNPCMeshOverrideは、このAnimEventID再生中にスポーンするExtra参加者（ExtraPairings）の
		// メッシュ差し替えに使う（ContextActor自身のメッシュには影響しない）
		if (World)
		{
			if (UMyProject1GameInstance* GameInst = Cast<UMyProject1GameInstance>(World->GetGameInstance()))
			{
				if (ACharacter* OwnerChar = Cast<ACharacter>(OwnerActor))
				{
					// ワープを経由しない直接呼び出しのため、開始前にも暗転を挟む（bFadeInBeforeStart=true）
					GameInst->PlayAnimSequenceEvent(FName(*ActionPayload), OwnerChar, ContextActor, true, AnimSequenceNPCMeshOverride, bHideContextActorDuringAnimEvent);
				}
			}
		}
		break;

	case EDialogActionType::PlayAnimSequenceRow:
		// ActionPayloadにDT_AnimSequencesの行名を直接入れる。DT_AnimEvents・Tag抽選・BGM切替・暗転演出を経由せず、
		// 行のExtraPairingsも含めて1行分をそのまま再生する（位置調整の確認用）
		if (World)
		{
			if (UMyProject1GameInstance* GameInst = Cast<UMyProject1GameInstance>(World->GetGameInstance()))
			{
				if (ACharacter* OwnerChar = Cast<ACharacter>(OwnerActor))
				{
					GameInst->PlayAnimSequenceRowDirect(FName(*ActionPayload), OwnerChar, ContextActor, AnimSequenceRowPlayTarget);
				}
			}
		}
		break;

	default:
		break;
	}
}

void UGameplayActionLibrary::ApplyStatChange(IRpgCharacterInterface* RpgInterface, AActor* ContextActor,
	ETargetStat StatToChange, EStatTargetActor StatTargetActor, FName ExtraStatName, float StatChangeAmount)
{
	if (!RpgInterface || StatToChange == ETargetStat::None || StatChangeAmount == 0.0f) return;

	float ChangeVal = StatChangeAmount;
	FString StatName = TEXT("不明なステータス");

	// StatTargetActor=NPCなら、対象自身のMyStats（個体ごとのFavor/Hostility等）を書き換える。
	// キャストに失敗した場合（対象未設定、IRpgCharacterInterface非対応など）はRpgInterface側にフォールバックする
	IRpgCharacterInterface* StatOwnerInterface = RpgInterface;
	if (StatTargetActor == EStatTargetActor::NPC)
	{
		if (IRpgCharacterInterface* NPCInterface = Cast<IRpgCharacterInterface>(ContextActor))
		{
			StatOwnerInterface = NPCInterface;
		}
	}

	// 参照(&)で受け取るため、ここで書き換えると本体のステータスに直結します
	FCharacterStats& Stats = StatOwnerInterface->GetCharacterStats();

	switch (StatToChange)
	{
	case ETargetStat::Favor:
		Stats.Favor += ChangeVal;
		StatName = TEXT("好感度");
		break;
	case ETargetStat::Hostility:
		Stats.Hostility += ChangeVal;
		StatName = TEXT("敵対度");

		// 対象がHostileFlag設定済みのQuestNPCなら、敵対心の記録と閾値判定を行わせる（RpgInterface＝敵対心を加算した側＝プレイヤー）
		if (StatTargetActor == EStatTargetActor::NPC)
		{
			if (AQuestNPCBase* HostileNPC = Cast<AQuestNPCBase>(ContextActor))
			{
				HostileNPC->OnHostilityChanged(Cast<AMyProject1Character>(RpgInterface));
			}
		}
		break;
	case ETargetStat::Fame:
		Stats.Fame += ChangeVal;
		StatName = TEXT("名声");
		break;
	case ETargetStat::Karma:
		Stats.Karma += ChangeVal;
		StatName = TEXT("カルマ");
		break;
	case ETargetStat::Charm:
		Stats.Charm += ChangeVal;
		StatName = TEXT("魅力");
		break;

	case ETargetStat::Alcohol:
		Stats.Alcohol += ChangeVal;
		StatName = TEXT("飲酒量");
		break;

	case ETargetStat::Frustration:
	{
		// 欲求不満度は0～100の整数。上限・下限で頭打ちになった場合は、実際に変化した量でログを出す
		const int32 OldFrustration = Stats.Frustration;
		Stats.Frustration = FMath::Clamp(OldFrustration + FMath::RoundToInt(ChangeVal), 0, 100);
		ChangeVal = static_cast<float>(Stats.Frustration - OldFrustration);
		StatName = TEXT("欲求不満度");
		break;
	}

	case ETargetStat::Mental:
		Stats.Mental += ChangeVal;
		StatName = TEXT("精神力");
		break;

	case ETargetStat::SP:
		Stats.SP += ChangeVal;
		StatName = TEXT("SP");
		break;

	case ETargetStat::Fatigue:
		// 疲労度はプレイヤーだけの仕組み。蓄積分との兼ね合いがあるためキャラクター側で処理し、
		// 実際に変化した量（整数に丸め、0なら何も出さない）でログを出す
		if (AMyProject1Character* FatigueOwnerChar = Cast<AMyProject1Character>(StatOwnerInterface))
		{
			ChangeVal = FMath::RoundToFloat(FatigueOwnerChar->ApplyFatigueStatChange(ChangeVal));
		}
		else
		{
			ChangeVal = 0.0f;
		}
		StatName = TEXT("疲労度");
		break;

	case ETargetStat::CustomExtraStat:
		if (!ExtraStatName.IsNone())
		{
			float* CurrentVal = Stats.ExtraStats.Find(ExtraStatName);

			if (CurrentVal)
			{
				const float NewVal = FMath::Clamp(*CurrentVal + ChangeVal, 0.0f, 100.0f);
				// 直接マップを書き換えるとExtraStatMorphLinksのモーフターゲットが更新されないため、
				// プレイヤーの場合はモーフ更新を伴うSetExtraStat経由で反映する
				if (AMyProject1Character* StatOwnerChar = Cast<AMyProject1Character>(StatOwnerInterface))
				{
					StatOwnerChar->SetExtraStat(ExtraStatName, NewVal);
				}
				else
				{
					*CurrentVal = NewVal;
				}
				StatName = Stats.GetExtraStatDisplayName(ExtraStatName);
			}
			else
			{
				UE_LOG(LogTemp, Warning, TEXT("【GameplayAction Error】 ExtraStat '%s' が登録されていません！"), *ExtraStatName.ToString());
				ChangeVal = 0.0f;
			}
		}
		else
		{
			ChangeVal = 0.0f;
		}
		break;
	default:
		break;
	}

	if (ChangeVal != 0.0f)
	{
		FString Sign = (ChangeVal > 0) ? TEXT("上がった") : TEXT("下がった");
		FString LogMsg = FString::Printf(TEXT("%sが %.0f %s。"), *StatName, FMath::Abs(ChangeVal), *Sign);

		// ログもUI通知もインターフェース経由
		RpgInterface->OnReceiveLogMessage(LogMsg, ELogMessageType::System);
		RpgInterface->NotifyStatsChanged();
	}
}

bool UGameplayActionLibrary::TryGetTargetStatValue(IRpgCharacterInterface* RpgInterface, AActor* ContextActor,
	ETargetStat TargetStat, EStatTargetActor StatTargetActor, FName ExtraStatName, float& OutValue)
{
	OutValue = 0.0f;
	if (!RpgInterface || TargetStat == ETargetStat::None) return false;

	// StatTargetActor=NPCなら、対象自身のMyStats（個体ごとのFavor/Hostility等）を読み取る。
	// ApplyStatChangeと異なり、対象未設定/非対応の場合はRpgInterfaceへフォールバックせず判定不能（false）とする
	IRpgCharacterInterface* StatOwnerInterface = RpgInterface;
	if (StatTargetActor == EStatTargetActor::NPC)
	{
		IRpgCharacterInterface* NPCInterface = Cast<IRpgCharacterInterface>(ContextActor);
		if (!NPCInterface) return false;
		StatOwnerInterface = NPCInterface;
	}

	const FCharacterStats& Stats = StatOwnerInterface->GetCharacterStats();

	switch (TargetStat)
	{
	case ETargetStat::HP:                  OutValue = Stats.HP; return true;
	case ETargetStat::STR:                 OutValue = Stats.STR; return true;
	case ETargetStat::DEX:                 OutValue = Stats.DEX; return true;
	case ETargetStat::VIT:                 OutValue = Stats.VIT; return true;
	case ETargetStat::AGI:                 OutValue = Stats.AGI; return true;
	case ETargetStat::Stamina:             OutValue = Stats.Stamina; return true;
	case ETargetStat::Accuracy:            OutValue = Stats.Accuracy; return true;
	case ETargetStat::Evasion:             OutValue = Stats.Evasion; return true;
	case ETargetStat::AttackPower:         OutValue = Stats.AttackPower; return true;
	case ETargetStat::DefensePower:        OutValue = Stats.DefensePower; return true;
	case ETargetStat::Favor:               OutValue = Stats.Favor; return true;
	case ETargetStat::Hostility:           OutValue = Stats.Hostility; return true;
	case ETargetStat::Fame:                OutValue = Stats.Fame; return true;
	case ETargetStat::Karma:               OutValue = Stats.Karma; return true;
	case ETargetStat::Charm:               OutValue = Stats.Charm; return true;
	case ETargetStat::Alcohol:             OutValue = Stats.Alcohol; return true;
	case ETargetStat::Frustration:         OutValue = static_cast<float>(Stats.Frustration); return true;
	case ETargetStat::Mental:              OutValue = Stats.Mental; return true;
	case ETargetStat::SP:                  OutValue = Stats.SP; return true;
	case ETargetStat::Fatigue:             OutValue = Stats.Energy; return true;
	case ETargetStat::FatigueGainRate:     OutValue = Stats.FatigueGainRateBonus; return true;
	case ETargetStat::FatigueRecoveryRate: OutValue = Stats.FatigueRecoveryRateBonus; return true;
	case ETargetStat::OGaugeGainRate:      OutValue = Stats.OGaugeGainRateBonus; return true;
	case ETargetStat::OGaugeRecoveryRate:  OutValue = Stats.OGaugeRecoveryRateBonus; return true;
	case ETargetStat::MovementSpeedRate:   OutValue = Stats.MovementSpeedRateBonus; return true;
	case ETargetStat::CriticalRate:        OutValue = Stats.CriticalRateBonus; return true;
	case ETargetStat::AttackSpeedRate:     OutValue = Stats.AttackSpeedRateBonus; return true;
	case ETargetStat::StaminaRecoveryRate: OutValue = Stats.StaminaRecoveryRateBonus; return true;
	case ETargetStat::CustomExtraStat:
		if (!ExtraStatName.IsNone())
		{
			if (const float* Extra = Stats.ExtraStats.Find(ExtraStatName))
			{
				OutValue = *Extra;
				return true;
			}
		}
		return false;
	default:
		// MP等、FCharacterStatsに対応するメンバーが存在しないステータス種別は未対応
		return false;
	}
}
