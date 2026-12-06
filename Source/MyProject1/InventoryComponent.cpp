// InventoryComponent.cpp

#include "InventoryComponent.h"
#include "Engine/DataTable.h"
#include "Kismet/GameplayStatics.h"
#include "Sound/SoundBase.h"
#include "MyProject1Character.h"
#include "QuestComponent.h"
#include "RpgCharacterInterface.h"

#pragma execution_character_set("utf-8")

UInventoryComponent::UInventoryComponent()
{
	PrimaryComponentTick.bCanEverTick = false; // Tickは使わないのでOFFにして軽量化
}

void UInventoryComponent::BeginPlay()
{
	Super::BeginPlay();
}

FItemData* UInventoryComponent::GetItemData(FName ItemID)
{
	// IDが None の場合は探さずにすぐ帰る（これでログの警告が消えます）
	if (ItemID.IsNone() || !ItemDataTable) return nullptr;

	return ItemDataTable->FindRow<FItemData>(ItemID, TEXT("InventoryContext"));
}

bool UInventoryComponent::AddItem(FName ItemID, int32 Amount)
{
	return AddItemInternal(ItemID, Amount, false);
}

bool UInventoryComponent::AddItemSilently(FName ItemID, int32 Amount)
{
	return AddItemInternal(ItemID, Amount, true);
}

bool UInventoryComponent::EnsureAtLeast(FName ItemID, int32 MinQuantity)
{
	if (ItemID.IsNone() || MinQuantity <= 0) return false;
	if (!GetItemData(ItemID)) return false;

	const int32 Missing = MinQuantity - GetItemQuantity(ItemID);
	if (Missing <= 0) return true;

	return AddItemInternal(ItemID, Missing, /*bSilent=*/true, /*bIgnoreRareLimit=*/true);
}

bool UInventoryComponent::AddItemInternal(FName ItemID, int32 Amount, bool bSilent, bool bIgnoreRareLimit)
{
	if (Amount <= 0) return false;

	FItemData* ItemInfo = GetItemData(ItemID);
	if (!ItemInfo)
	{
		UE_LOG(LogTemp, Warning, TEXT("Item ID [%s] not found in DataTable. Ignoring."), *ItemID.ToString());
		return false;
	}

	// ★世界に1つしかない（bIsRare）アイテムは、一度手に入れたら二度と手に入らない。
	// チェスト等が何らかの理由で同じIDを再度渡してきても、ここで確実に弾く。
	if (!bIgnoreRareLimit && ItemInfo->bIsRare && ObtainedRareItemIDs.Contains(ItemID))
	{
		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
		{
			FString LogMsg = FString::Printf(TEXT("%s は既に手に入れている。"), *ItemInfo->Name);
			RpgInterface->OnReceiveLogMessage(LogMsg, ELogMessageType::System);
		}
		return false;
	}

	int32 RemainingAmount = Amount;

	// 1. 既に持っているスロットを探して、スタック（重ねる）できるか試す
	for (FInventorySlot& Slot : InventoryContent)
	{
		if (Slot.ItemID == ItemID)
		{
			int32 SpaceInSlot = ItemInfo->MaxStack - Slot.Quantity;
			if (SpaceInSlot > 0)
			{
				int32 AddCount = FMath::Min(RemainingAmount, SpaceInSlot);
				Slot.Quantity += AddCount;
				RemainingAmount -= AddCount;

				// 全部入ったらループを抜ける
				if (RemainingAmount <= 0) break;
			}
		}
	}

	// 2. まだ残っている場合、新しいスロット（空き枠）を使う
	while (RemainingAmount > 0)
	{
		if (InventoryContent.Num() >= MaxSlots)
		{
			break; // カバンがいっぱいでこれ以上入らない
		}

		FInventorySlot NewSlot;
		NewSlot.ItemID = ItemID;

		int32 AddCount = FMath::Min(RemainingAmount, ItemInfo->MaxStack);
		NewSlot.Quantity = AddCount;

		InventoryContent.Add(NewSlot);
		RemainingAmount -= AddCount;
	}

	// 実際にカバンに入った数を計算
	int32 ActuallyAdded = Amount - RemainingAmount;

	// 1個でもカバンに入った場合の処理
	if (ActuallyAdded > 0)
	{
		// ★bIsRareアイテムを入手したことを記録しておく（二度と入手できないようにするため）
		if (ItemInfo->bIsRare)
		{
			ObtainedRareItemIDs.AddUnique(ItemID);
		}

		// クエストへの通知などは、まだ依存関係があるため一旦既存のキャラクターへのキャストを残します
		AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(GetOwner());
		if (OwnerChar && OwnerChar->QuestComp && !bSilent)
		{
			OwnerChar->QuestComp->UpdateGatherObjective(ItemID, ActuallyAdded);
		}

		// ★ログ出力部分をインターフェース（窓口）経由に変更！
		// これにより、将来プレイヤー以外のNPCがアイテムを拾った時でもエラーにならずログが流せます
		IRpgCharacterInterface* RpgInterface = bSilent ? nullptr : Cast<IRpgCharacterInterface>(GetOwner());
		if (RpgInterface)
		{
			FString LogMsg;
			if (ActuallyAdded == 1)
			{
				LogMsg = FString::Printf(TEXT("%sを手に入れた。"), *ItemInfo->Name);
			}
			else
			{
				LogMsg = FString::Printf(TEXT("%sを%d個手に入れた。"), *ItemInfo->Name, ActuallyAdded);
			}
			RpgInterface->OnReceiveLogMessage(LogMsg, ELogMessageType::System);
		}

		// 取得音を再生（入手経路を問わず共通。位置に依存しないUI寄りの音なのでPlaySound2Dを使用）
		if (ItemPickupSound && !bSilent)
		{
			UGameplayStatics::PlaySound2D(this, ItemPickupSound);
		}

		// UI更新
		OnInventoryUpdated.Broadcast();

		// だいじなもの(KeyItem)は所持しているだけでEffectsのステータス増減が有効になるため、再集計する
		if (OwnerChar && ItemInfo->ItemType == EItemType::KeyItem && ItemInfo->Effects.Num() > 0)
		{
			OwnerChar->RefreshEquipmentStats();
		}
	}

	return RemainingAmount <= 0;
}

bool UInventoryComponent::RemoveItem(FName ItemID, int32 Amount)
{
	if (Amount <= 0) return false;

	// まず持っている総数をチェック
	if (GetItemQuantity(ItemID) < Amount)
	{
		return false; // 足りない
	}

	// 装備中の分は減らせない（装備中のアイテムはカバンにも残す仕様。売却・破棄・納品などの共通の安全弁）
	if (const AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(GetOwner()))
	{
		if (GetItemQuantity(ItemID) - Amount < OwnerChar->GetEquippedCount(ItemID))
		{
			return false;
		}
	}

	int32 RemainingToRemove = Amount;

	// 後ろのスロットから消していく（インデックス操作の都合上安全）
	for (int32 i = InventoryContent.Num() - 1; i >= 0; --i)
	{
		if (InventoryContent[i].ItemID == ItemID)
		{
			if (InventoryContent[i].Quantity > RemainingToRemove)
			{
				// このスロットから一部だけ減らして終了
				InventoryContent[i].Quantity -= RemainingToRemove;
				RemainingToRemove = 0;
				break;
			}
			else
			{
				// このスロットを使い切る（削除する）
				RemainingToRemove -= InventoryContent[i].Quantity;
				InventoryContent.RemoveAt(i);
			}

			if (RemainingToRemove <= 0) break;
		}
	}

	OnInventoryUpdated.Broadcast();

	// だいじなもの(KeyItem)の所持によるステータス増減を再集計する（所持が無くなれば元に戻る）
	const FItemData* RemovedItemInfo = GetItemData(ItemID);
	if (RemovedItemInfo && RemovedItemInfo->ItemType == EItemType::KeyItem && RemovedItemInfo->Effects.Num() > 0)
	{
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(GetOwner()))
		{
			OwnerChar->RefreshEquipmentStats();
		}
	}
	return true;
}

bool UInventoryComponent::DiscardItem(FName ItemID, int32 Amount)
{
	if (Amount <= 0) return false;

	// EXアイテム（イベントや会話での受け渡しでのみ増減する特別な品）は捨てられない
	FItemData* ItemInfo = GetItemData(ItemID);
	if (ItemInfo && ItemInfo->bIsEx)
	{
		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
		{
			FString CannotDiscardMsg = FString::Printf(TEXT("%s は捨てられない。"), *ItemInfo->Name);
			RpgInterface->OnReceiveLogMessage(CannotDiscardMsg, ELogMessageType::System);
		}
		return false;
	}

	// 装備中の分は捨てられない
	if (const AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(GetOwner()))
	{
		if (GetItemQuantity(ItemID) - Amount < OwnerChar->GetEquippedCount(ItemID))
		{
			if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
			{
				const FString Name = ItemInfo ? ItemInfo->Name : ItemID.ToString();
				RpgInterface->OnReceiveLogMessage(FString::Printf(TEXT("%s は装備中なので捨てられない。"), *Name), ELogMessageType::System);
			}
			return false;
		}
	}

	// 通常の削除処理へ委譲（所持数チェック・スロット整理・OnInventoryUpdatedはRemoveItem側で行う）
	return RemoveItem(ItemID, Amount);
}

TArray<FInventorySlot> UInventoryComponent::GetInventoryByType(EItemType TargetType)
{
	TArray<FInventorySlot> FilteredSlots;

	for (const FInventorySlot& Slot : InventoryContent)
	{
		FItemData* ItemInfo = GetItemData(Slot.ItemID);
		if (ItemInfo && ItemInfo->ItemType == TargetType)
		{
			FilteredSlots.Add(Slot);
		}
	}

	return FilteredSlots;
}

TArray<FInventorySlot> UInventoryComponent::GetInventoryByTypes(const TArray<EItemType>& TargetTypes)
{
	TArray<FInventorySlot> FilteredSlots;

	for (const FInventorySlot& Slot : InventoryContent)
	{
		FItemData* ItemInfo = GetItemData(Slot.ItemID);
		if (ItemInfo && TargetTypes.Contains(ItemInfo->ItemType))
		{
			FilteredSlots.Add(Slot);
		}
	}

	return FilteredSlots;
}

int32 UInventoryComponent::GetItemQuantity(FName ItemID)
{
	int32 Total = 0;
	for (const FInventorySlot& Slot : InventoryContent)
	{
		if (Slot.ItemID == ItemID)
		{
			Total += Slot.Quantity;
		}
	}
	return Total;
}

void UInventoryComponent::AddGil(int32 Amount)
{
	Gil += Amount;
	// 上限チェック（9億9999万ギルなど）を入れるならここ
	OnInventoryUpdated.Broadcast();
}

bool UInventoryComponent::TrySpendGil(int32 Amount)
{
	if (Gil >= Amount)
	{
		Gil -= Amount;
		OnInventoryUpdated.Broadcast();
		return true;
	}
	return false;
}

int32 UInventoryComponent::RemoveGil(int32 Amount)
{
	const int32 ActualAmount = FMath::Clamp(Amount, 0, Gil);
	if (ActualAmount <= 0) return 0;

	Gil -= ActualAmount;
	OnInventoryUpdated.Broadcast();
	return ActualAmount;
}

bool UInventoryComponent::UseItem(FName ItemID)
{
	return UseItemInternal(ItemID, true);
}

bool UInventoryComponent::UseItemFree(FName ItemID)
{
	return UseItemInternal(ItemID, false);
}

bool UInventoryComponent::UseItemInternal(FName ItemID, bool bConsumeFromInventory)
{
	if (bConsumeFromInventory && GetItemQuantity(ItemID) <= 0) return false;
	FItemData* ItemInfo = GetItemData(ItemID);
	AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(GetOwner());
	if (!ItemInfo || !OwnerChar) return false;

	// ---消費アイテム以外（武器・防具・素材・だいじなもの等）なら使えないように弾く ---
	if (ItemInfo->ItemType != EItemType::Consumable &&
		ItemInfo->ItemType != EItemType::Potion &&
		ItemInfo->ItemType != EItemType::Food)
	{
		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
		{
			FString CannotUseMsg = FString::Printf(TEXT("%s は使えない。"), *ItemInfo->Name);
			RpgInterface->OnReceiveLogMessage(CannotUseMsg, ELogMessageType::System);
		}
		return false;
	}

	// ---bCanUseがfalseなら効果を発動させず使用不可ログのみ出す ---
	if (!ItemInfo->bCanUse)
	{
		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
		{
			FString CannotUseMsg = FString::Printf(TEXT("%s は使用できない！"), *ItemInfo->Name);
			RpgInterface->OnReceiveLogMessage(CannotUseMsg, ELogMessageType::System);
		}
		return false;
	}

	// --- 食べ物（飲み物以外のFood）は、前の食事の効果が切れるまで次を食べられない ---
	// 即時効果の適用・アイテム消費より前に弾く（食べられないのにアイテムだけ減るのを防ぐ）
	const bool bIsMeal = (ItemInfo->ItemType == EItemType::Food && !ItemInfo->bIsDrink);
	if (bIsMeal && OwnerChar->HasActiveMealBuff())
	{
		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
		{
			FString FullMsg = FString::Printf(TEXT("まだお腹がいっぱいで、%s は食べられない。"), *ItemInfo->Name);
			RpgInterface->OnReceiveLogMessage(FullMsg, ELogMessageType::System);
		}
		return false;
	}

	// --- 拘束具・呪物の「鍵」：装備ロック（bCannotUnequipManually）を解除する ---
	// 効果（Effects）ループには入らず、ここで完結して return する。
	if (ItemInfo->bUnlocksRestraint)
	{
		int32 UnlockedCount = 0;
		const TArray<EEquipmentSlot> LockedSlots = OwnerChar->GetLockedEquipmentSlots();
		for (EEquipmentSlot Slot : LockedSlots)
		{
			if (!ItemInfo->bRestraintUnlockAnySlot && Slot != ItemInfo->RestraintUnlockSlot) continue;
			// 鍵・ショップ解除はインベントリに戻す仕様
			if (OwnerChar->ForceRemoveLockedEquipment(Slot, /*bReturnToInventory=*/true))
			{
				++UnlockedCount;
			}
		}

		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
		{
			const FString Msg = (UnlockedCount > 0)
				? FString::Printf(TEXT("%s で拘束を解除した。"), *ItemInfo->Name)
				: FString::Printf(TEXT("%s で外せる装備がない。"), *ItemInfo->Name);
			RpgInterface->OnReceiveLogMessage(Msg, ELogMessageType::System);
		}

		if (UnlockedCount > 0)
		{
			if (!ItemInfo->UseSound.IsNull())
			{
				if (USoundBase* SoundToPlay = ItemInfo->UseSound.LoadSynchronous())
				{
					UGameplayStatics::PlaySoundAtLocation(this, SoundToPlay, OwnerChar->GetActorLocation());
				}
			}
			if (bConsumeFromInventory && ItemInfo->bConsumeOnUse) { RemoveItem(ItemID, 1); }
			return true;
		}
		return false;
	}

	if (!ItemInfo->UseSound.IsNull())
	{
		USoundBase* SoundToPlay = ItemInfo->UseSound.LoadSynchronous();
		if (SoundToPlay)
		{
			UGameplayStatics::PlaySoundAtLocation(this, SoundToPlay, OwnerChar->GetActorLocation());
		}
	}

	TArray<FItemEffect> TimedEffects;
	float TotalHealed = 0.0f;
	float TotalStaminaHealed = 0.0f; // ← 【追加】スタミナ回復量を記録する変数
	bool bAnyEffectApplied = false;

	// CapValue（0=上限なし）を考慮して、実際に加算していい量を計算するヘルパー
	// 現在値が既にCapValue以上なら0、途中までならCapValueに届く分だけを返す
	auto ClampAmountToCap = [](float CurrentValue, float RawAmount, float CapValue) -> float
	{
		if (CapValue <= 0.0f || RawAmount <= 0.0f) return RawAmount;
		if (CurrentValue >= CapValue) return 0.0f;
		return FMath::Min(RawAmount, CapValue - CurrentValue);
	};

	for (const FItemEffect& Effect : ItemInfo->Effects)
	{
		switch (Effect.TargetStat)
		{
		case ETargetStat::HP:
			if (Effect.EffectDuration <= 0.0f)
			{
				TotalHealed += OwnerChar->UpdateHealth(Effect.EffectAmount);
				bAnyEffectApplied = true;
			}
			else
			{
				TimedEffects.Add(Effect);
				bAnyEffectApplied = true;
			}
			break;

			// ▼▼ Stamina を他のステータスから独立させる ▼▼
		case ETargetStat::Stamina:
			if (Effect.EffectDuration <= 0.0f)
			{
				// スタミナの即時回復処理
				float OldStamina = OwnerChar->MyStats.Stamina;
				OwnerChar->MyStats.Stamina = FMath::Clamp(OwnerChar->MyStats.Stamina + Effect.EffectAmount, 0.0f, OwnerChar->MyStats.MaxStamina);
				TotalStaminaHealed += (OwnerChar->MyStats.Stamina - OldStamina);

				// UIのスタミナバーをリアルタイムで更新する合図を送る
				if (OwnerChar->OnStaminaChangedDelegate.IsBound())
				{
					OwnerChar->OnStaminaChangedDelegate.Broadcast(OwnerChar->MyStats.Stamina, OwnerChar->MyStats.MaxStamina);
				}
				bAnyEffectApplied = true;
			}
			else
			{
				TimedEffects.Add(Effect);
				bAnyEffectApplied = true;
			}
			break;

		case ETargetStat::Fame:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
			}
			else
			{
				OwnerChar->MyStats.Fame += ClampAmountToCap(OwnerChar->MyStats.Fame, Effect.EffectAmount, Effect.CapValue);
			}
			bAnyEffectApplied = true;
			break;

		case ETargetStat::Favor:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
			}
			else
			{
				OwnerChar->MyStats.Favor += ClampAmountToCap(OwnerChar->MyStats.Favor, Effect.EffectAmount, Effect.CapValue);
			}
			bAnyEffectApplied = true;
			break;

		case ETargetStat::Charm:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
			}
			else
			{
				OwnerChar->MyStats.Charm += ClampAmountToCap(OwnerChar->MyStats.Charm, Effect.EffectAmount, Effect.CapValue);
			}
			bAnyEffectApplied = true;
			break;

		case ETargetStat::Alcohol:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
			}
			else
			{
				OwnerChar->MyStats.Alcohol += ClampAmountToCap(OwnerChar->MyStats.Alcohol, Effect.EffectAmount, Effect.CapValue);
			}
			bAnyEffectApplied = true;
			break;

		case ETargetStat::Mental:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
			}
			else
			{
				OwnerChar->MyStats.MentalBonus += ClampAmountToCap(OwnerChar->MyStats.MentalBonus, Effect.EffectAmount, Effect.CapValue);
				OwnerChar->RefreshEquipmentStats();
			}
			bAnyEffectApplied = true;
			break;

		case ETargetStat::SP:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
			}
			else
			{
				OwnerChar->MyStats.SP += ClampAmountToCap(OwnerChar->MyStats.SP, Effect.EffectAmount, Effect.CapValue);
			}
			bAnyEffectApplied = true;
			break;

		// 欲求不満度は0～100の整数でクランプされる値のため、時限バフ（加算→期限切れで減算）には向かない。
		// EffectDurationに関係なく即時に増減させる（負の値で下げる用途を想定）
		case ETargetStat::Frustration:
			{
				const int32 OldFrustration = OwnerChar->MyStats.Frustration;
				const float AddAmount = ClampAmountToCap(static_cast<float>(OldFrustration), Effect.EffectAmount, Effect.CapValue);
				OwnerChar->MyStats.Frustration = FMath::Clamp(OldFrustration + FMath::RoundToInt(AddAmount), 0, 100);
				if (OwnerChar->MyStats.Frustration != OldFrustration)
				{
					OwnerChar->NotifyStatsChanged();
				}
				bAnyEffectApplied = true;
			}
			break;

		case ETargetStat::CustomExtraStat:
			if (!Effect.ExtraStatName.IsNone())
			{
				if (Effect.EffectDuration > 0.0f)
				{
					TimedEffects.Add(Effect);
				}
				else
				{
					float CurrentValue = OwnerChar->GetExtraStat(Effect.ExtraStatName);
					float AddAmount = ClampAmountToCap(CurrentValue, Effect.EffectAmount, Effect.CapValue);
					if (AddAmount != 0.0f)
					{
						OwnerChar->AddExtraStat(Effect.ExtraStatName, AddAmount);
					}
				}
				bAnyEffectApplied = true;
			}
			break;

		// 妊娠無効は効果時間中だけ有効な状態（Character::IsConceptionPrevented()が期限待ちの一覧を見る）。
		// 効果時間が0だと持続する期間がなく何も起きないため、その場合は使用扱い（消費）にしない
		case ETargetStat::ConceptionPrevention:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
				bAnyEffectApplied = true;
			}
			break;

		case ETargetStat::STR:
		case ETargetStat::DEX:
		case ETargetStat::VIT:
		case ETargetStat::AGI:
		case ETargetStat::Accuracy:
		case ETargetStat::Evasion:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
			}
			bAnyEffectApplied = true;
			break;

			// 攻撃力・防御力は永続効果ならBaseAttackPower/BaseDefensePowerに積み、疲労補正込みの表示値を再計算する
			// （時限効果は他と同じくApplyItemBuff経由でBase側に積まれる：TimedEffects参照）
			// ※EffectAmountは％補正として扱う（CapValueは補正後の絶対値の上限）
		case ETargetStat::AttackPower:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
			}
			else
			{
				OwnerChar->MyStats.BaseAttackPower += ClampAmountToCap(OwnerChar->MyStats.BaseAttackPower, OwnerChar->MyStats.BaseAttackPower * (Effect.EffectAmount / 100.0f), Effect.CapValue);
				OwnerChar->RecalculateFatigueAdjustedCombatStats();
			}
			bAnyEffectApplied = true;
			break;

		case ETargetStat::DefensePower:
			if (Effect.EffectDuration > 0.0f)
			{
				TimedEffects.Add(Effect);
			}
			else
			{
				OwnerChar->MyStats.BaseDefensePower += ClampAmountToCap(OwnerChar->MyStats.BaseDefensePower, OwnerChar->MyStats.BaseDefensePower * (Effect.EffectAmount / 100.0f), Effect.CapValue);
				OwnerChar->RecalculateFatigueAdjustedCombatStats();
			}
			bAnyEffectApplied = true;
			break;
		default:
			break;
		}
	}

	if (bAnyEffectApplied)
	{
		
		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
		{
			FString LogMsg = FString::Printf(TEXT("%sを使用した。"), *ItemInfo->Name);
			RpgInterface->OnReceiveLogMessage(LogMsg, ELogMessageType::System);

			if (TotalHealed > 0.0f)
			{
				FString HealMsg = FString::Printf(TEXT("HPが %.0f 回復した。"), TotalHealed);
				RpgInterface->OnReceiveLogMessage(HealMsg, ELogMessageType::System);
			}

			if (TotalStaminaHealed > 0.0f)
			{
				FString StaminaMsg = FString::Printf(TEXT("スタミナが %.0f 回復した。"), TotalStaminaHealed);
				RpgInterface->OnReceiveLogMessage(StaminaMsg, ELogMessageType::System);
			}
		}

		if (bConsumeFromInventory && ItemInfo->bConsumeOnUse) { RemoveItem(ItemID, 1); }
	}

	if (TimedEffects.Num() > 0)
	{
		const EFoodBuffKind FoodKind = ItemInfo->bIsDrink ? EFoodBuffKind::Drink : (bIsMeal ? EFoodBuffKind::Meal : EFoodBuffKind::None);
		OwnerChar->ApplyItemBuffWithKind(ItemInfo->Name, ItemInfo->Icon, TimedEffects, TimedEffects[0].EffectDuration, FoodKind);
	}

	return bAnyEffectApplied;
}


bool UInventoryComponent::GetItemDataBP(FName ItemID, FItemData& OutData)
{
	FItemData* Data = GetItemData(ItemID);
	if (Data)
	{
		OutData = *Data; // 見つかったら中身をコピーして渡す
		return true;
	}
	return false; // 見つからなければ false
}


void UInventoryComponent::SetItemActionMenuState(bool bIsOpen)
{
	bIsItemActionMenuOpen = bIsOpen;

	// 閉じる時は、実際にUIを消す処理が誰から呼ばれても確実に反映されるよう合図を出す
	if (!bIsOpen)
	{
		OnItemActionMenuForceClose.Broadcast();
	}
}
