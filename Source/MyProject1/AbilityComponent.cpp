#include "AbilityComponent.h"
#include "Engine/DataTable.h"
#include "Engine/World.h"
#include "TimerManager.h"
#include "RpgCharacterInterface.h" 
#include "Kismet/GameplayStatics.h"
#include "GameFramework/Character.h"
#include "RpgDamageCalculator.h"
#include "MyProject1Character.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "NiagaraComponent.h"

UAbilityComponent::UAbilityComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	bIsCasting = false;
	CurrentTarget = nullptr;
	HotbarSlots.Init(NAME_None, NumHotbarSlots);
}

void UAbilityComponent::BeginPlay()
{
	Super::BeginPlay();
}

void UAbilityComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

	if (RecastTimers.Num() > 0)
	{
		TArray<FName> KeysToRemove;
		for (auto& Pair : RecastTimers)
		{
			Pair.Value -= DeltaTime;
			if (Pair.Value <= 0.0f)
			{
				KeysToRemove.Add(Pair.Key);
			}
		}

		for (FName Key : KeysToRemove)
		{
			RecastTimers.Remove(Key);
		}
	}
}

void UAbilityComponent::LearnAbility(FName AbilityID)
{
	if (!LearnedAbilities.Contains(AbilityID))
	{
		LearnedAbilities.Add(AbilityID);
	}
}

bool UAbilityComponent::GrantAbility(FName AbilityID, bool bShowLog)
{
	if (LearnedAbilities.Contains(AbilityID)) return false;

	const FAbilityData* Data = FindAbilityData(AbilityID);
	if (!Data)
	{
		// 報酬設定などの行名の誤り。黙って無視せず、原因が追えるようログを残す
		UE_LOG(LogTemp, Warning, TEXT("GrantAbility: アビリティ '%s' がAbilityDataTableに見つかりません"), *AbilityID.ToString());
		return false;
	}

	LearnAbility(AbilityID);

	// パッシブは習得した瞬間から補正が乗る（装備と同じ集計に含まれているので、再計算させる）
	if (Data->bIsPassive)
	{
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(GetOwner()))
		{
			OwnerChar->RefreshEquipmentStats();
		}
	}

	if (bShowLog)
	{
		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
		{
			RpgInterface->OnReceiveLogMessage(FString::Printf(TEXT("アビリティ「%s」を習得した！"), *Data->AbilityName), ELogMessageType::System);
		}
	}

	return true;
}

void UAbilityComponent::GrantAbilitiesForLevel(int32 Level, bool bShowLog)
{
	// AbilityDataTableを持たないキャラ（敵・NPC等）は対象外
	if (!AbilityDataTable) return;

	AbilityDataTable->ForeachRow<FAbilityData>(TEXT("GrantAbilitiesForLevel"), [&](const FName& RowName, const FAbilityData& Row)
	{
		if (Row.LearnLevel > 0 && Row.LearnLevel <= Level)
		{
			GrantAbility(RowName, bShowLog);
		}
	});
}

bool UAbilityComponent::AssignHotbarSlot(int32 SlotIndex, FName AbilityID)
{
	if (!HotbarSlots.IsValidIndex(SlotIndex)) return false;
	if (AbilityID.IsNone() || !LearnedAbilities.Contains(AbilityID)) return false;

	// パッシブは常時発動なのでホットバーには割り当てられない
	const FAbilityData* AssignData = FindAbilityData(AbilityID);
	if (AssignData && AssignData->bIsPassive) return false;

	// 同じアビリティが別スロットに入っていたら空にする（1つのアビリティは1スロットだけ）
	for (FName& Existing : HotbarSlots)
	{
		if (Existing == AbilityID)
		{
			Existing = NAME_None;
		}
	}

	HotbarSlots[SlotIndex] = AbilityID;
	OnHotbarChanged.Broadcast();
	return true;
}

void UAbilityComponent::ClearHotbarSlot(int32 SlotIndex)
{
	if (!HotbarSlots.IsValidIndex(SlotIndex)) return;

	HotbarSlots[SlotIndex] = NAME_None;
	OnHotbarChanged.Broadcast();
}

bool UAbilityComponent::UseHotbarSlot(int32 SlotIndex)
{
	if (!HotbarSlots.IsValidIndex(SlotIndex) || HotbarSlots[SlotIndex].IsNone()) return false;

	return TryCastAbility(HotbarSlots[SlotIndex], nullptr);
}

void UAbilityComponent::RestoreFromSave(const TArray<FName>& InLearnedAbilities, const TArray<FName>& InHotbarSlots)
{
	LearnedAbilities = InLearnedAbilities;

	// セーブ時とスロット数が違っても常にNumHotbarSlots個に保つ
	HotbarSlots.Init(NAME_None, NumHotbarSlots);
	for (int32 i = 0; i < FMath::Min(NumHotbarSlots, InHotbarSlots.Num()); ++i)
	{
		HotbarSlots[i] = InHotbarSlots[i];
	}

	OnHotbarChanged.Broadcast();
}

const FAbilityData* UAbilityComponent::FindAbilityData(FName AbilityID) const
{
	if (!AbilityDataTable || AbilityID.IsNone()) return nullptr;

	return AbilityDataTable->FindRow<FAbilityData>(AbilityID, TEXT("AbilityFind"));
}

float UAbilityComponent::GetRecastRemaining(FName AbilityID) const
{
	const float* Remaining = RecastTimers.Find(AbilityID);
	return Remaining ? *Remaining : 0.0f;
}

bool UAbilityComponent::TryCastAbility(FName AbilityID, AActor* TargetActor)
{
	if (bIsCasting) return false;
	if (!AbilityDataTable) return false;

	FAbilityData* Data = AbilityDataTable->FindRow<FAbilityData>(AbilityID, TEXT("AbilityCast"));
	if (!Data) return false;

	// パッシブは習得中ずっと自動で効果が乗るもので、発動操作の対象ではない
	if (Data->bIsPassive) return false;

	if (RecastTimers.Contains(AbilityID))
	{
		return false;
	}

	IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner());
	if (!RpgInterface) return false;

	FCharacterStats& Stats = RpgInterface->GetCharacterStats();

	// =========================================================
	// 対象（ターゲット）の自動決定と有効性チェック
	// =========================================================
	AActor* FinalTarget = TargetActor;

	// 自分自身が対象のアビリティは、ロックオン対象や引数を無視して常に自分を対象にする
	// （これにより下の射程チェックも FinalTarget == GetOwner() でスキップされる）
	if (Data->TargetType == EAbilityTargetType::Self)
	{
		FinalTarget = GetOwner();
	}
	// 引数の TargetActor が空の場合、オーナー（キャラクター）が現在ロックオンしているターゲットを適用
	else if (!FinalTarget)
	{
		if (AMyProject1Character* OwnerChar = Cast<AMyProject1Character>(GetOwner()))
		{
			FinalTarget = OwnerChar->CurrentTarget; // キャラクターが保持しているCurrentTargetを取得
		}
	}

	// 敵単体対象（EnemySingle）のアビリティの場合のチェック
	if (Data->TargetType == EAbilityTargetType::EnemySingle)
	{
		// ターゲットがいない、またはターゲットが死んでいる場合は発動させない
		if (!FinalTarget)
		{
			RpgInterface->OnReceiveLogMessage(TEXT("有効なターゲットがいません。"), ELogMessageType::System);
			return false;
		}

		AMyProject1Character* TargetChar = Cast<AMyProject1Character>(FinalTarget);
		if (TargetChar && TargetChar->IsDead())
		{
			RpgInterface->OnReceiveLogMessage(TEXT("その相手はすでに倒されています。"), ELogMessageType::System);
			return false;
		}
	}

	if (FinalTarget && FinalTarget != GetOwner())
	{
		if (Data->AbilityRange > 0.0f) // 0以上の制限値が設定されている場合のみ
		{
			// 自分とターゲットの距離を計算
			float Distance = GetOwner()->GetDistanceTo(FinalTarget);

			// 距離が射程をオーバーしていたら発動キャンセル
			if (Distance > Data->AbilityRange)
			{
				RpgInterface->OnReceiveLogMessage(TEXT("ターゲットが遠すぎます。"), ELogMessageType::Default);
				return false;
			}
		}
	}

	// =========================================================
	// スタミナの消費チェックと実行
	// =========================================================
	if (Data->CostStamina > 0.0f)
	{
		if (Stats.Stamina < Data->CostStamina)
		{
			RpgInterface->OnReceiveLogMessage(TEXT("スタミナが足りない！"), ELogMessageType::System);
			return false;
		}

		Stats.Stamina -= Data->CostStamina;

		if (AMyProject1Character* MyChar = Cast<AMyProject1Character>(GetOwner()))
		{
			if (MyChar->OnStaminaChangedDelegate.IsBound())
			{
				MyChar->OnStaminaChangedDelegate.Broadcast(Stats.Stamina, Stats.MaxStamina);
			}
		}

		RpgInterface->NotifyStatsChanged();
	}

	// --- 詠唱の開始 ---
	bIsCasting = true;
	CurrentCastingAbilityID = AbilityID;
	CurrentTarget = FinalTarget; // 自動決定した確定ターゲットを保存

	FString LogMsg = FString::Printf(TEXT("%s は %s の構え。"), *Stats.NPCName, *Data->AbilityName);
	RpgInterface->OnReceiveLogMessage(LogMsg, ELogMessageType::Default);

	if (!Data->CastEffect.IsNull())
	{
		UNiagaraSystem* CastNiagaraSys = Data->CastEffect.LoadSynchronous();
		if (CastNiagaraSys)
		{
			// 詠唱エフェクトは「自分」の足元に追従するようにアタッチ（吸着）して発生させる
			ActiveCastEffectComponent = UNiagaraFunctionLibrary::SpawnSystemAttached(
				CastNiagaraSys,
				GetOwner()->GetRootComponent(), // キャラクターの根本にアタッチ
				NAME_None,
				FVector(0.0f, 0.0f, -90.0f),    // 足元の高さになるように少し下げる
				FRotator::ZeroRotator,
				EAttachLocation::KeepRelativeOffset,
				true
			);
		}
	}

	if (Data->CastTime > 0.0f)
	{
		GetWorld()->GetTimerManager().SetTimer(CastTimerHandle, this, &UAbilityComponent::ExecuteAbility, Data->CastTime, false);
	}
	else
	{
		ExecuteAbility();
	}

	return true;
}

void UAbilityComponent::CancelCasting()
{
	if (bIsCasting)
	{
		GetWorld()->GetTimerManager().ClearTimer(CastTimerHandle);
		bIsCasting = false;

		if (IsValid(ActiveCastEffectComponent))
		{
			ActiveCastEffectComponent->Deactivate();
			ActiveCastEffectComponent = nullptr;
		}

		if (IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner()))
		{
			RpgInterface->OnReceiveLogMessage(TEXT("動作が中断された！"), ELogMessageType::System);
		}
	}
}

void UAbilityComponent::ExecuteAbility()
{
	bIsCasting = false;

	if (IsValid(ActiveCastEffectComponent))
	{
		ActiveCastEffectComponent->Deactivate();
		ActiveCastEffectComponent = nullptr; // 記憶をリセット
	}

	if (!AbilityDataTable) return;
	FAbilityData* Data = AbilityDataTable->FindRow<FAbilityData>(CurrentCastingAbilityID, TEXT("AbilityExecute"));
	if (!Data) return;

	IRpgCharacterInterface* RpgInterface = Cast<IRpgCharacterInterface>(GetOwner());
	if (RpgInterface)
	{
		FString LogMsg = FString::Printf(TEXT("%s が発動！"), *Data->AbilityName);
		RpgInterface->OnReceiveLogMessage(LogMsg, ELogMessageType::Default);

		// --- 1. アニメーション（発動モーション）の再生 ---
		if (Data->ExecuteMontage)
		{
			if (ACharacter* OwnerChar = Cast<ACharacter>(GetOwner()))
			{
				OwnerChar->PlayAnimMontage(Data->ExecuteMontage);
			}
		}

		if (!Data->ExecuteEffect.IsNull())
		{
			// エフェクトを非同期でロード（すでにメモリにあれば一瞬でロードされます）
			UNiagaraSystem* NiagaraSys = Data->ExecuteEffect.LoadSynchronous();
			if (NiagaraSys)
			{
				// 自分用バフなら自分、攻撃魔法ならターゲットを中心にエフェクトを出す
				AActor* EffectTarget = nullptr;
				if (Data->TargetType == EAbilityTargetType::EnemySingle) EffectTarget = CurrentTarget;
				else if (Data->TargetType == EAbilityTargetType::Self) EffectTarget = GetOwner();
				else EffectTarget = CurrentTarget ? CurrentTarget : GetOwner();

				if (EffectTarget)
				{
					// 対象の「足元」にエフェクトをスポーンする
					UNiagaraFunctionLibrary::SpawnSystemAtLocation(
						GetWorld(),
						NiagaraSys,
						EffectTarget->GetActorLocation(),     // 足元に出す
						EffectTarget->GetActorRotation()      // 向きを合わせる
					);
				}
			}
		}

		// =========================================================
		// --- 2. 効果の適用 A：攻撃アビリティ（ダメージ技）の場合 ---
		// =========================================================
		if (Data->bIsAttackAbility)
		{
			AActor* AttackTarget = nullptr;
			if (Data->TargetType == EAbilityTargetType::EnemySingle) AttackTarget = CurrentTarget;
			else if (Data->TargetType == EAbilityTargetType::Self) AttackTarget = GetOwner();
			else AttackTarget = CurrentTarget ? CurrentTarget : GetOwner();

			if (AttackTarget)
			{
				IRpgCharacterInterface* TargetInterface = Cast<IRpgCharacterInterface>(AttackTarget);
				if (TargetInterface)
				{
					AMyProject1Character* TargetChar = Cast<AMyProject1Character>(AttackTarget);

					// 防御側のガード／カウンターで攻撃が無効になったら、この技のダメージ処理は行わない（多段技でも判定は技ごとに1回）
					AMyProject1Character* AttackerChar = Cast<AMyProject1Character>(GetOwner());
					const bool bNegatedByDefense = TargetChar && AttackerChar && TargetChar != AttackerChar && !TargetChar->IsDead()
						&& TargetChar->TryDefendIncomingAttack(AttackerChar, EAbilityDefenseScope::PlusAbilityAttack);

					if (!bNegatedByDefense && (!TargetChar || !TargetChar->IsDead()))
					{
						FCharacterStats& TargetStats = TargetInterface->GetCharacterStats();
						FString TargetName = TargetStats.NPCName;
						FCharacterStats& CasterStats = RpgInterface->GetCharacterStats();

						// --- ダメージとヒット数、クリティカル有無を合算・記録する変数を用意 ---
						float TotalDamage = 0.0f;
						int32 ActualHitCount = 0;
						bool bAnyCritical = false;

						// ヒット数分ループして内部計算のみ行う
						for (int32 i = 0; i < Data->HitCount; ++i)
						{
							if (TargetChar && TargetChar->IsDead()) break;

							// RpgDamageCalculatorに丸投げする！
							// 引数：(攻撃者, 防御者, 技の倍率(1.0), クリティカルボーナス, 基本D値)
							FDamageResult Result = URpgDamageCalculator::CalculateDamage(
								CasterStats,
								TargetStats,
								1.0f,
								Data->CriticalRate,
								Data->BaseDamage
							);

							// 命中した場合
							if (Result.bIsHit)
							{
								TotalDamage += Result.DamageAmount; // ダメージを合算
								ActualHitCount++;                   // ヒット回数を加算

								if (Result.bIsCritical)
								{
									bAnyCritical = true;            // 1回でもクリティカルが出たらフラグを立てる
								}
							}
						}

						// --- ループが終わった後に、合算した結果を元にログを出力・ダメージを適用 ---
						if (ActualHitCount > 0)
						{
							// ダメージを敵アクターに適用（合計ダメージを1回で与える）
							UGameplayStatics::ApplyDamage(
								AttackTarget,
								TotalDamage,
								GetOwner()->GetInstigatorController(),
								GetOwner(),
								bAnyCritical ? UCriticalDamageType::StaticClass() : UDamageType::StaticClass()
							);

							FString DmgLogMsg;

							// もし多段ヒットの設定（HitCount > 1）なら、ログにヒット数も記載する（例：3Hit!）
							if (Data->HitCount > 1)
							{
								if (bAnyCritical)
								{
									DmgLogMsg = FString::Printf(TEXT("【%s】(%d Hit!) → %sにクリティカル！ 計 %.0f のダメージ！"), *Data->AbilityName, ActualHitCount, *TargetName, TotalDamage);
								}
								else
								{
									DmgLogMsg = FString::Printf(TEXT("【%s】(%d Hit!) → %sに 計 %.0f のダメージ！"), *Data->AbilityName, ActualHitCount, *TargetName, TotalDamage);
								}
							}
							else
							{
								// 単発技の場合
								if (bAnyCritical)
								{
									DmgLogMsg = FString::Printf(TEXT("【%s】→ %sにクリティカル！ %.0f のダメージ！"), *Data->AbilityName, *TargetName, TotalDamage);
								}
								else
								{
									DmgLogMsg = FString::Printf(TEXT("【%s】→ %sに %.0f のダメージ！"), *Data->AbilityName, *TargetName, TotalDamage);
								}
							}

							RpgInterface->OnReceiveLogMessage(DmgLogMsg, bAnyCritical ? ELogMessageType::Critical : ELogMessageType::DamageDealt);
						}
						else
						{
							// 1回も命中しなかった（全弾ミス）場合
							FString MissLogMsg = FString::Printf(TEXT("【%s】→ %sにミス！"), *Data->AbilityName, *TargetName);
							RpgInterface->OnReceiveLogMessage(MissLogMsg, ELogMessageType::Default);
						}
					}
				}
			}
		}

		// =========================================================
		// --- 2. 効果の適用 B：バフ・デバフ・回復（Effects配列） ---
		// =========================================================
		for (const FItemEffect& Effect : Data->Effects)
		{
			// ※ 新しい攻撃システムを使う場合、Effects配列に混ざっている旧式の「HPマイナス効果」は無視する
			if (Data->bIsAttackAbility && Effect.TargetStat == ETargetStat::HP && Effect.EffectAmount < 0.0f)
			{
				continue;
			}

			AActor* EffectTarget = nullptr;
			if (Data->TargetType == EAbilityTargetType::EnemySingle) EffectTarget = CurrentTarget;
			else if (Data->TargetType == EAbilityTargetType::Self) EffectTarget = GetOwner();
			else EffectTarget = CurrentTarget ? CurrentTarget : GetOwner();

			if (!EffectTarget) continue;

			IRpgCharacterInterface* TargetInterface = Cast<IRpgCharacterInterface>(EffectTarget);
			if (!TargetInterface) continue;

			FCharacterStats& TargetStats = TargetInterface->GetCharacterStats();
			FString TargetName = TargetStats.NPCName;

			// 旧式のダメージ処理（bIsAttackAbilityのチェックを入れていない魔法用）
			if (Effect.TargetStat == ETargetStat::HP && Effect.EffectAmount < 0.0f)
			{
				AMyProject1Character* TargetChar = Cast<AMyProject1Character>(EffectTarget);
				if (TargetChar && TargetChar->IsDead()) continue;

				// 防御側のガード／カウンターで攻撃が無効になったら、この効果のダメージは与えない
				AMyProject1Character* AttackerChar = Cast<AMyProject1Character>(GetOwner());
				if (TargetChar && AttackerChar && TargetChar != AttackerChar
					&& TargetChar->TryDefendIncomingAttack(AttackerChar, EAbilityDefenseScope::PlusAbilityAttack))
				{
					continue;
				}

				float BaseDamage = FMath::Abs(Effect.EffectAmount);
				FCharacterStats& CasterStats = RpgInterface->GetCharacterStats();
				float FinalDamage = BaseDamage + (CasterStats.AttackPower * 1.5f);

				UGameplayStatics::ApplyDamage(
					EffectTarget,
					FinalDamage,
					GetOwner()->GetInstigatorController(),
					GetOwner(),
					UDamageType::StaticClass()
				);

				FString DmgLogMsg = FString::Printf(TEXT("【%s】→ %sに %.0f のダメージ！"), *Data->AbilityName, *TargetName, FinalDamage);
				RpgInterface->OnReceiveLogMessage(DmgLogMsg, ELogMessageType::DamageDealt);
			}
			// プラス効果（回復やバフ・デバフの適用）の場合
			else if (Effect.EffectAmount > 0.0f)
			{
				switch (Effect.TargetStat)
				{
				case ETargetStat::HP:
					TargetStats.HP = FMath::Min(TargetStats.HP + Effect.EffectAmount, TargetStats.MaxHP);
					RpgInterface->OnReceiveLogMessage(FString::Printf(TEXT("%s のHPが %.0f 回復！"), *TargetName, Effect.EffectAmount), ELogMessageType::Default);

					if (AMyProject1Character* MyChar = Cast<AMyProject1Character>(EffectTarget))
					{
						MyChar->OnHPChanged(TargetStats.HP, TargetStats.MaxHP);
						if (MyChar->OnHPChangedDelegate.IsBound())
						{
							MyChar->OnHPChangedDelegate.Broadcast(TargetStats.HP, TargetStats.MaxHP);
						}
					}
					break;

				case ETargetStat::Stamina:
					TargetStats.Stamina = FMath::Min(TargetStats.Stamina + Effect.EffectAmount, TargetStats.MaxStamina);
					RpgInterface->OnReceiveLogMessage(FString::Printf(TEXT("%s のスタミナが %.0f 回復！"), *TargetName, Effect.EffectAmount), ELogMessageType::Default);

					if (AMyProject1Character* MyChar = Cast<AMyProject1Character>(EffectTarget))
					{
						if (MyChar->OnStaminaChangedDelegate.IsBound())
						{
							MyChar->OnStaminaChangedDelegate.Broadcast(TargetStats.Stamina, TargetStats.MaxStamina);
						}
					}
					break;

				default:
					break;
				}

				TargetInterface->NotifyStatsChanged();
			}
		}

		// =========================================================
		// --- 2. 効果の適用 C：数秒間のガード／カウンターの構え ---
		// =========================================================
		if (Data->Stance != EAbilityStance::None)
		{
			if (AMyProject1Character* StanceOwner = Cast<AMyProject1Character>(GetOwner()))
			{
				StanceOwner->StartDefenseStance(Data->Stance, Data->StanceDuration, Data->DefenseScope, Data->StanceBuffID, Data->AbilityName);
			}
		}
	}

	// --- 3. リキャスト（クールダウン）を開始 ---
	if (Data->RecastTime > 0.0f)
	{
		RecastTimers.Add(CurrentCastingAbilityID, Data->RecastTime);
	}
}