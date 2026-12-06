// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "Kismet/KismetMathLibrary.h" // これを追加
#include "MyProject1Types.h" // これを追加！
#include "Components/SlateWrapperTypes.h"
#include "InventoryComponent.h"
#include "InputActionValue.h"
#include "RpgCharacterInterface.h"
#include "NPCAIInterface.h"
#include "MyProject1Character.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
class UInputMappingContext;
class UDialogComponent;
class UStaticMeshComponent;
class USkeletalMeshComponent;
class UCableComponent;
class AShopNPCBase;
class ASleepPoint;
class UAnimInstance;
struct FInputActionValue;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnHPChangedSignature, float, CurrentHP, float, MaxHP);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnStaminaChangedDelegate, float, CurrentStamina, float, MaxStamina);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnLogScrollToBottomSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCharacterDeathSignature, AActor*, DeadActor);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnStatsUpdatedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnBuffListChangedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnSkinOverlayUIChangedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnAdventurerRankChangedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFlagAddedSignature, FName, FlagName);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnFlagRemovedSignature, FName, FlagName);


// クリティカルダメージを識別するための専用クラス
UCLASS()
class UCriticalDamageType : public UDamageType
{
	GENERATED_BODY()
};

UCLASS(abstract)
class AMyProject1Character : public ACharacter, public IRpgCharacterInterface, public INPCAIInterface
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category = "Input")
	UInputAction* MouseLookAction;

	// --- 水に入った時の処理 ---
		// 水中での歩行スピード
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float WaterWalkSpeed = 200.0f;

	// 陸上での基本歩行スピード（パトロール速度とは別の、プレイヤーの基本速度）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement")
	float LandWalkSpeed = 500.0f;

	

	/** ズーム操作用の入力アクション（Enhanced Input用） */
	UPROPERTY(EditAnywhere, Category = "Input")
	class UInputAction* ZoomAction;

	/** 待機（その場で時間を進める）用の入力アクション（Enhanced Input用） */
	UPROPERTY(EditAnywhere, Category = "Input")
	class UInputAction* WaitAction;

	// --- PlayAnimSequenceRowDirect再生中の位置調整デバッグ用
	// （矢印キーで水平オフセット、Delete/PageDownで左右回転、Home/Endで高さ） ---
	// 通常の移動・カメラ操作（MoveAction/LookAction）と別キーにすることで、位置調整中に意図しない
	// キャラ移動・カメラ回転が混ざらないようにしている（矢印キーはIMC側でMoveActionから外して使う想定）

	/** 水平方向（X/Y）オフセット調整用の入力アクション。Axis2D。矢印キーの上下→Y、左右→Xを想定 */
	UPROPERTY(EditAnywhere, Category = "Input|Debug")
	class UInputAction* DebugNudgeLocationAction;

	/** 左右回転（Yaw）調整用の入力アクション。Axis1D。Delete=マイナス方向、PageDown=プラス方向を想定 */
	UPROPERTY(EditAnywhere, Category = "Input|Debug")
	class UInputAction* DebugNudgeRotateAction;

	/** 高さ（Z）調整用の入力アクション。Axis1D。Home=プラス方向、End=マイナス方向を想定 */
	UPROPERTY(EditAnywhere, Category = "Input|Debug")
	class UInputAction* DebugNudgeHeightAction;

	/** DebugNudgeLocationAction 1単位あたりの水平移動量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Debug")
	float DebugNudgeLocationStep = 1.0f;

	/** DebugNudgeRotateAction 1単位あたりのYaw回転量（度） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Debug")
	float DebugNudgeRotateStep = 1.0f;

	/** DebugNudgeHeightAction 1単位あたりの高さ移動量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Input|Debug")
	float DebugNudgeHeightStep = 1.0f;

	/** 非戦闘時のHP自動回復の間隔（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Regeneration")
	float AutoRecoveryInterval = 5.0f;

	/** 1回あたりの回復量（最大HPに対する割合 0.05 = 5%） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Regeneration")
	float AutoRecoveryRate = 0.05f;

	/** 戦闘時の1秒あたりのスタミナ回復量（毎秒どれくらい回復するか） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Regeneration")
	float StaminaRecoveryCombat = 10.0f;

	/** 非戦闘時の1秒あたりのスタミナ回復量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Regeneration")
	float StaminaRecoveryField = 25.0f;

	/** 自動回復を管理するタイマーハンドル */
	FTimerHandle TimerHandle_AutoRecovery;

	/** 定期的に呼ばれる回復関数 */
	void HandleAutoRecovery();

	/** 疲労度を1秒ごとに計算するためのタイマー */
	FTimerHandle TimerHandle_FatigueUpdate;

	/** 1秒ごとに呼ばれる疲労度計算関数 */
	void HandleFatigueTick();

	/** シャワーの「さっぱりして疲れが取れた！」ログの出力待ち。アニメーションシーケンスや暗転が完全に終わって
	 *  操作できる状態に戻ってから、HandleFatigueTickが1回だけ出す */
	bool bPendingShowerLog = false;

	/** O・Gaugeを1秒ごとに減衰させるためのタイマー */
	FTimerHandle TimerHandle_OGaugeUpdate;

	/** 1秒ごとに呼ばれるO・Gauge減衰関数 */
	void HandleOGaugeTick();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Regeneration")
	float AutoRecoveryStartDelay = 10.0f;

	/** 最後に戦闘行動（ターゲット、攻撃、被弾）があった時刻 */
	double LastCombatTime = 0.0;

	/** ログをスクロールさせるためのイベント（BPで実装） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|UI")
	void OnScrollLog(float ScrollDelta);

	FTimerHandle LogScrollTimerHandle;

	void HandleLogAutoScroll();

	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|UI")
	void OnRequestLogScrollToBottom();

	/** スペースキーが離された時の通知用（BPで実装） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|UI")
	void OnSpaceActionReleased();

	/** WASD移動またはスペースキーの入力があった時、ログウィンドウを再表示させるための通知（BPで実装） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|UI")
	void OnRequestShowLogWindow();

	/** 入力をフックするための関数 */
	void HandleJumpCompleted();

	/** カメラの最短距離 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MinTargetArmLength = 250.0f;

	/** カメラの最長距離 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float MaxTargetArmLength = 1000.0f;

	/** 1回のホイール操作で動く距離 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera")
	float ZoomStep = 25.0f;

	/** ズーム入力を処理する関数 */
	void ZoomCamera(const struct FInputActionValue& Value);

	void ExpireItemBuff(FString ItemName, TArray<FItemEffect> Effects, int32 StackID);

	/** 時限バフの期限切れ待ち（保存対象外。時限バフ自体がセーブされないのと同じ扱い。FPendingBuffExpiryはMyProject1Types.h） */
	TArray<FPendingBuffExpiry> PendingBuffExpiries;

	/** GameInstance::OnInGameTimeChangedにバインドし、ゲーム内時間が進むたびに期限切れの時限バフを解除する */
	UFUNCTION()
	void HandleInGameTimeChangedForBuffs(int32 Year, int32 Month, int32 Day, int32 Hour, int32 Minute);

	// --- まばたき・目閉じ（モーフターゲット）制御 ---

	/** 目を閉じるモーフターゲットの名前（VRMの場合は "Blink" や "Fcl_EYE_Close" など） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	FName BlinkMorphName = TEXT("Blink");

	/** まばたきする間隔の最小値（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	float BlinkIntervalMin = 2.0f;

	/** まばたきする間隔の最大値（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	float BlinkIntervalMax = 6.0f;

	/** まばたきの開閉スピード */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Animation")
	float BlinkSpeed = 15.0f;

	// 内部処理用の変数
	float CurrentBlinkValue = 0.0f;
	float TimeUntilNextBlink = 0.0f;
	bool bIsBlinking = false;
	bool bIsClosingEyes = false;

	/** 毎フレーム呼び出されてまばたきを計算する関数 */
	void UpdateBlink(float DeltaTime);

	UPROPERTY()
	UMaterialInstanceDynamic* DynamicBodyMaterialInstance;

	
	

public:
	/** Constructor */
	AMyProject1Character();

	// キャラクターの名前
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "UI")
	FString CharacterName = "Senshi";

	// UIに名前を通知するイベント
	UFUNCTION(BlueprintImplementableEvent, Category = "UI")
	void UpdateHealthWidgetName(const FString& NewName);

	UPROPERTY(BlueprintAssignable, Category = "Combat|UI")
	FOnStatsUpdatedSignature OnStatsUpdatedDelegate;

	// 現在かかっているバフのリスト
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Buff")
	TArray<FActiveBuff> ActiveBuffs;

	// 重複可のバフを連続使用した際に、使用ごとへ振る通し番号（次に使う値）
	int32 NextBuffStackID = 1;

	// bLockExtraStatCeilingの時限効果が発動中のExtraStatごとの固定値（SetExtraStatが加算・減算を無視してこの値にする。複数なら最後の要素）。
	// 保存対象外（時限バフ自体がセーブされないのと同じ扱い）
	TMap<FName, TArray<float>> ExtraStatCeilings;

	// 疲労段階バフ専用に予約したStackID（NextBuffStackIDは1から増える一方なので、負の値なら衝突しない）
	static constexpr int32 FatigueBuffStackID = -1;

	// バフが増減した時にUIへ知らせる合図
	UPROPERTY(BlueprintAssignable, Category = "Combat|UI")
	FOnBuffListChangedSignature OnBuffListChangedDelegate;

	/** 別マップへのワープでキャラクターが作り直される前に、時限バフ（アイコンと期限管理）をGameInstanceへ預ける。
	 *  ステータス加算分はスナップショット（MyStats）に残るため、期限管理も引き継がないと効果が永久に残ってしまう */
	void StashTimedBuffsForLevelTravel();

	/** 新しいキャラクターのBeginPlayから呼ばれ、GameInstanceに預けておいた時限バフを引き継いで期限切れ判定を続ける */
	void RestoreTimedBuffsFromLevelTravel();

	
	UFUNCTION(BlueprintCallable, Category = "Combat|Stats")
	void NotifyStatsChanged() override;

	// --- アビリティコンポーネント ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UAbilityComponent* AbilityComp;

	// --- 没収・返却コンポーネント（捕まって装備と持ち物を取り上げられるイベント用） ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UConfiscationComponent* ConfiscationComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Loot")
	TArray<FLootItem> PersonalLootTable;


	// --- フラグ管理 ---
	/** フラグが追加された瞬間に発火する。会話フラグをトリガーに、同じレベル内でワープや
	    クエストアイテムポイントをレベル再読み込みなしにその場で出現させたい時に購読する */
	UPROPERTY(BlueprintAssignable, Category = "RPG Combat|Flags")
	FOnFlagAddedSignature OnFlagAdded;

	/** フラグが削除された瞬間に発火する。表示切替（VisibilityFlag）などフラグ追加時と対になる
	    後片付け・リセット処理を、レベル再読込なしにその場で反映させたい時に購読する */
	UPROPERTY(BlueprintAssignable, Category = "RPG Combat|Flags")
	FOnFlagRemovedSignature OnFlagRemoved;

	/** フラグ（条件）を獲得する */
	UFUNCTION(BlueprintCallable, Category = "RPG Combat|Flags")
	void AddFlag(FName FlagName) override;

	// フラグを消去する
	UFUNCTION(BlueprintCallable, Category = "RPG Combat|Flags")
	void RemoveFlag(FName FlagName) override;

	/** 指定したフラグ（条件）を持っているか確認する */
	UFUNCTION(BlueprintPure, Category = "RPG Combat|Flags")
	bool HasFlag(FName FlagName) const override;

	virtual FCharacterStats& GetCharacterStats() override { return MyStats; }
	virtual UQuestComponent* GetQuestComponent() const override { return QuestComp; }

	// ギルドNPCへの申請等で、指定した等級（EAdventurerRankの行名。例："Rank4"）に直接設定する（IRpgCharacterInterface実装）。
	// 条件判定はしない（呼び出し側＝Questの受注条件などで既に制御されている前提）
	virtual bool SetAdventurerRank(FName TargetRankRowName) override;

	// --- 疲労度（Energy）設定 ---

	/** ゲーム内の1日あたりに溜まる蓄積疲労度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue")
	float FatigueIncreasePerInGameDay = 20.0f;

	/** オートアタック1回ごとに増える疲労度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue")
	float FatigueIncreasePerAttack = 1.0f;

	/** 戦闘中、1秒間にジワジワ増える疲労度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue")
	float FatigueIncreasePerSec = 0.5f;

	/** 非戦闘中、1秒間に回復（減少）する疲労度 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue")
	float FatigueDecreasePerSec = 2.0f;
	
	/** 疲労度を安全に増減させ、UIを更新する関数 */
	UFUNCTION(BlueprintCallable, Category = "Combat|Fatigue")
	void UpdateEnergy(float Amount);

	/** 待機/睡眠などで一気に進めたゲーム内時間（分）に応じて、蓄積疲労度(BaseEnergy)を進める。
	 *  HandleFatigueTickの「ゲーム内1日単位」の計算をAdvanceTimeByによる時間スキップ分にもそのまま適用するためのもの。
	 *  bIsSleepがtrueの場合は疲労が増える代わりに、睡眠時間に応じて疲労度を回復させる */
	UFUNCTION(BlueprintCallable, Category = "Combat|Fatigue")
	void ApplyFatigueForSkippedMinutes(int32 MinutesSkipped, bool bIsSleep = false);

	/** 睡眠1時間あたりに蓄積疲労度(BaseEnergy)を回復させる割合（MaxEnergyに対する%） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue")
	float FatigueDecreasePercentPerSleepHour = 20.0f;

	/** 蓄積疲労度(BaseEnergy)のうち、シャワーでしか取れない分(MyStats.ShowerEnergy)の上限。
	 *  時間経過で増えた蓄積疲労度は先にここへ溜まり、あふれた分が睡眠で取れる分になる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue", meta = (ClampMin = "0.0"))
	float FatigueShowerCapacity = 15.0f;

	/** シャワーによる疲労回復。MyStats.ShowerEnergy（シャワーでしか取れない分）をBaseEnergy/Energyと一緒に下げる。
	 *  Amountが0以下ならShowerEnergyを全て取る。ShowerEnergyが0（汚れていない）なら何も起きない */
	UFUNCTION(BlueprintCallable, Category = "Combat|Fatigue")
	void ApplyShowerFatigueRecovery(float Amount = 0.0f);

	/** 会話・イベント等のStats to Change（ETargetStat::Fatigue）による疲労度の直接増減。プレイヤー以外には何もしない。
	 *  マイナス：睡眠と同じく、Energyと蓄積疲労度(BaseEnergy)を下げる（ShowerEnergy分より下には下げない）。
	 *  プラス：UpdateEnergyと同じく、一時的な疲労(Energy)だけを増やす。
	 *  戻り値は実際に変化したEnergyの量（下がった場合はマイナス） */
	float ApplyFatigueStatChange(float Amount);

	// --- ExStats17設定（ゲーム内時間の経過で自然に減少するステータス。旧SP自然減少ロジックの移設先） ---

	/** ゲーム内1時間あたりに自然減少するExStats17の量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|ExStats17")
	float ExStats17DecreasePerHour = 2.0f;

	/** ゲーム内時間が経過した分（分単位）だけExtraStats["ExStats17"]を減少させる。
	 *  通常時はUMyProject1GameInstance::UpdateInGameTimeが「時」が変わった瞬間にMinutesElapsed=60で呼び、
	 *  待機/睡眠による時間スキップ時はApplyPendingSleepTimeAdvanceIfNeededが実際にスキップした分数で呼ぶ */
	UFUNCTION(BlueprintCallable, Category = "Stats|ExStats17")
	void ApplyExStats17DecayForElapsedMinutes(int32 MinutesElapsed);

	// --- 欲求不満度設定（ゲーム内時間の経過で自然に増加するステータス） ---

	/** ゲーム内1時間あたりに自然増加する欲求不満度の量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|Frustration")
	int32 FrustrationIncreasePerHour = 2;

	/** ゲーム内で「時」をまたいだ回数だけ欲求不満度を増加させる（上限100）。
	 *  通常時はUMyProject1GameInstance::UpdateInGameTimeが「時」が変わった瞬間にHoursElapsed=1で呼び、
	 *  待機/睡眠による時間スキップ時はApplyPendingSleepTimeAdvanceIfNeededがスキップ中にまたいだ「時」の数で呼ぶ */
	UFUNCTION(BlueprintCallable, Category = "Stats|Frustration")
	void ApplyFrustrationIncreaseForElapsedHours(int32 HoursElapsed);

	// --- 疲労度によるペナルティ設定（3段階：軽度50超／中度75以上／重度90以上） ---

	/** 軽度の疲労（デバフ①）が始まる数値（この値以上で発動） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueThreshold1 = 50.0f;

	/** 中度の疲労（デバフ②）が始まる数値 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueThresholdMid = 75.0f;

	/** 重度の疲労（デバフ③）が始まる数値 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueThreshold2 = 90.0f;

	/** 軽度疲労時の攻撃力ダウン率（0.05 = 5%ダウン） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueAttackPenalty1 = 0.05f;

	/** 中度疲労時の攻撃力ダウン率（0.15 = 15%ダウン） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueAttackPenaltyMid = 0.15f;

	/** 重度疲労時の攻撃力ダウン率（0.30 = 30%ダウン） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueAttackPenalty2 = 0.30f;

	/** 重度疲労時の攻撃速度ダウン率（0.05 = 間隔が5%延長されて遅くなる） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueSpeedPenalty2 = 0.05f;

	/** 軽度疲労時の防御力ダウン率（0.05 = 5%ダウン） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueDefensePenalty1 = 0.05f;

	/** 中度疲労時の防御力ダウン率（0.15 = 15%ダウン） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueDefensePenaltyMid = 0.15f;

	/** 重度疲労時の防御力ダウン率（0.30 = 30%ダウン） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	float FatigueDefensePenalty2 = 0.30f;

	// --- 疲労段階に応じて自動でON/OFFするバフアイコン（DT_Buffsの行名を指定） ---

	/** 軽度疲労（デバフ①）中に表示するバフのBuffID（DT_Buffsの行名） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	FName FatigueBuffID1 = "6";

	/** 中度疲労（デバフ②）中に表示するバフのBuffID（DT_Buffsの行名） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	FName FatigueBuffIDMid = "7";

	/** 重度疲労（デバフ③）中に表示するバフのBuffID（DT_Buffsの行名） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Fatigue Penalty")
	FName FatigueBuffID2 = "8";

	/** 現在ActiveBuffsに出している疲労バフのBuffID（段階が変わっていないかの判定用。NAME_Noneなら非表示中） */
	FName CurrentFatigueBuffID = NAME_None;

	/** 現在の疲労度を加味した最終的な【攻撃間隔】を返す関数（AttackSpeedはMyStatsに保持しない値のため、こちらは今まで通り都度計算） */
	UFUNCTION(BlueprintPure, Category = "Combat|Fatigue Penalty")
	float GetModifiedAttackSpeed() const;

	/** MyStats.BaseAttackPower/BaseDefensePowerに現在の疲労度による倍率を掛け、MyStats.AttackPower/DefensePowerへ直接反映する。
	 *  ステータス画面はAttackPower/DefensePowerを直接表示しているだけなので、これを呼べば表示にもそのまま反映される。
	 *  HandleFatigueTick（疲労度が変わった時）とRefreshEquipmentStats等（Base側が変わった時）の両方から呼ばれる */
	UFUNCTION(BlueprintCallable, Category = "Combat|Fatigue Penalty")
	void RecalculateFatigueAdjustedCombatStats();

	// --- O・Gauge設定（疲労とは別枠。敵の攻撃／イベント／インタラクトで加算され、現実時間で自然減衰する） ---

	/** 非戦闘時含め、1秒間に自然減衰するO・Gaugeの量 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|OGauge")
	float OGaugeDecreasePerSec = 1.0f;

	/** この値に達すると発動する閾値 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|OGauge")
	float OGaugeTriggerThreshold = 100.0f;

	/** 発動した瞬間に即座に落ちる値 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|OGauge")
	float OGaugeTriggerDropTo = 50.0f;

	/** 発動中にActiveBuffsへ表示するアイコンのBuffID（DT_Buffsの行名。未設定なら無アイコン） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|OGauge")
	FName OGaugeTriggerBuffID;

	/** 発動時に適用するステータス異常の内容。各要素のEffectDurationが0以下なら即時・永続効果、
	 *  0より大きければそのゲーム内の分数だけの時限効果（ApplyItemBuffと同じ仕組みで適用・自動解除）として扱う */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|OGauge")
	TArray<FItemEffect> OGaugeTriggerEffects;

	/** 発動した瞬間に鳴らすSE（位置非依存なのでPlaySound2D。未設定なら鳴らさない） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|OGauge")
	USoundBase* OGaugeTriggerSound = nullptr;

	/** AnimEvent中に発動した際、DT_AnimSequencesのSoundを無音へフェードアウトさせる秒数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|OGauge", meta = (ClampMin = "0.0"))
	float OGaugeTriggerSoundFadeOutTime = 0.3f;

	/** AnimEvent中に発動した際、OGaugeTriggerSoundの再生終了のこの秒数前からDT_AnimSequencesのSoundをフェードインさせる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|OGauge", meta = (ClampMin = "0.0"))
	float OGaugeTriggerSoundFadeInTime = 1.0f;

	/** 発動した瞬間にログへ出すテキスト（空なら出さない） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|OGauge")
	FString OGaugeTriggerLogText;

	/** O・Gaugeを安全に増減させ、閾値到達時の発動処理も行う関数（敵の攻撃／イベント／インタラクトから呼ぶ） */
	UFUNCTION(BlueprintCallable, Category = "Combat|OGauge")
	void AddOGauge(float Amount);

	/** O・Gaugeを0に戻す（AnimEvent終了時に呼ぶ。OGaugeTriggerCountには触れない） */
	void ResetOGauge();

	/** AddOGaugeで閾値到達による発動が起きた累計回数（呼び出し側が前後で比較して発動有無を検知する用。セーブはしない） */
	int32 OGaugeTriggerCount = 0;

	/** OGaugeTriggerEffectsのうちEffectDuration<=0（即時・永続）の1要素を、消費アイテムの永続効果と同じロジックで適用する */
	void ApplyInstantOGaugeEffect(const FItemEffect& Effect);

	/** 特殊技（ウェポンスキル等）を実行する関数 */
	UFUNCTION(BlueprintCallable, Category = "Combat|Special")
	void PerformSpecialAttack(UAnimMontage* SpecialMontage);

	/** 武器を表示するためのコンポーネント */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	USkeletalMeshComponent* WeaponMeshComp;

	/** 武器を表示するためのコンポーネント（Static用） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UStaticMeshComponent* StaticWeaponMeshComp;

	/** 操作をロックするかどうかのフラグ */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Input")
	bool bIsInputLocked = false;

	// AnimEvent（PlayAnimSequenceEvent/PlayAnimSequenceRowDirect）再生専用の入力ロック。
	// bIsInputLockedは会話・ショップ等のUI開閉処理からも自由に true/false されるため、
	// AnimEvent再生中にそれらの処理（CloseDialog等）が割り込むとロックが解除されてしまう事故が起きていた。
	// AnimEvent側だけが触る独立したフラグにすることで、他システムからの干渉を受けないようにする
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Input")
	bool bAnimEventInputLocked = false;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Cinematic")
	bool bIsInCutscene = false;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Input")
	UInputAction* ToggleMenuAction;

	/** 操作ロックを切り替える関数（BPから呼び出し可能） */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void SetInputLocked(bool bLocked) override;

	/** AnimEvent再生専用の入力ロック。カメラ操作（DoLook）はこれまで通り効いたままにする */
	UFUNCTION(BlueprintCallable, Category = "Input")
	void SetAnimEventInputLocked(bool bLocked);

	UFUNCTION(BlueprintCallable, Category = "Combat|UI")
	bool IsReadingOldLogs() const;

	/** NPCとしてログに台詞を表示する */
	UFUNCTION(BlueprintCallable, Category = "Combat|UI")
	void TalkToLog(const FString& Message);

	// 2. WidgetからBindできるように UPROPERTY(BlueprintAssignable) をつける
	UPROPERTY(BlueprintAssignable, Category = "Combat|UI")
	FOnHPChangedSignature OnHPChangedDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Combat|UI")
	FOnStaminaChangedDelegate OnStaminaChangedDelegate;

	UPROPERTY(BlueprintAssignable, Category = "Combat|UI")
	FOnLogScrollToBottomSignature OnLogScrollToBottomDelegate;

	/** HPを増減させる汎用関数（正の数で回復、負の数でダメージ） */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	float UpdateHealth(float Amount);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void ToggleCombatMode();
	
	UFUNCTION(BlueprintCallable, Category = "Combat|Buff")
	void ApplyItemBuff(FString ItemName, UTexture2D* Icon, const TArray<FItemEffect>& Effects, float Duration);

	/** ApplyItemBuffの食品区分つき版（C++専用。ApplyItemBuffのBlueprintピンを変えないために分けている） */
	void ApplyItemBuffWithKind(FString ItemName, UTexture2D* Icon, const TArray<FItemEffect>& Effects, float Duration, EFoodBuffKind FoodKind);

	/** 効果が切れていない「食べ物」のバフがあるか（満腹で次の食べ物を食べられない判定用） */
	bool HasActiveMealBuff() const;

	UFUNCTION(BlueprintCallable, Category = "Character|Audio")
	void PlayFootstepSound();

	/** 材質ごとの音を登録するマップ（データテーブルでも可） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Audio")
	TMap<TEnumAsByte<EPhysicalSurface>, USoundBase*> FootstepSounds;
	
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Character|Audio")
	class USoundAttenuation* FootstepAttenuation;

	UPROPERTY(BlueprintAssignable, Category = "Combat")
	FOnCharacterDeathSignature OnDeathDelegate;

	// ==========================================
	// 装備システム（見た目用コンポーネント）
	// ==========================================

	// --- 柔らかい装備（SkeletalMesh） ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* HairMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* FaceMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* HeadMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* TorsoMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* InnerUpperMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* InnerLowerMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* WaistMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* HandsMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* LegsMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* FeetMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* WristSkeletalMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* NeckSkeletalMeshComp;

	// 足首装備（アンクレット・足枷等）。メッシュ側でFootボーンへのスキンウェイトを外し、
	// LowerLegのみに追従させることでFootの回転（歩行・ヒール補正・IK等）から独立させている。
	// Leader Pose Componentで本体に追従するだけで良く、専用ABPでの回転上書きは不要
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* AnkleSkeletalMeshComp;

	// --- 特殊枠（SkeletalMesh・ピアス等） ---

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra1MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra2MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra3MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra4MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra5MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra6MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra7MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra8MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra9MeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	USkeletalMeshComponent* Extra10MeshComp;

	/** 現在適用されている靴の高さ補正値（脱ぐ時に元に戻すため） */
	float CurrentShoesOffset = 0.0f;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Offset")
	FRotator CurrentAnkleRotationOffset = FRotator::ZeroRotator;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Offset")
	FRotator CurrentToeRotationOffset = FRotator::ZeroRotator;


	// --- FRotator ToeRotation を引数に追加 ---
	void ApplyShoesOffset(bool bEquip, float Offset = 0.0f, FRotator RotationOffset = FRotator::ZeroRotator, FRotator ToeRotation = FRotator::ZeroRotator);

	// 現在装備中の胴・腰装備のbHideInnerUpper/bHideInnerLower設定を見て、
	// インナー(InnerUpperMeshComp/InnerLowerMeshComp)の表示・非表示を更新する
	void RefreshInnerVisibility();


	// --- 固いアクセサリー（StaticMesh） ---
	// ※ソケットに直接アタッチします

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	UStaticMeshComponent* NeckMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	UStaticMeshComponent* WristMeshComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Components")
	UStaticMeshComponent* AnkleMeshComp;

	// ==========================================
	// 装備システムのデータと関数
	// ==========================================

	// 現在装備しているアイテムのデータテーブルRowNameを保持
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment")
	TMap<EEquipmentSlot, FName> CurrentEquippedItems;

	// ※装備・肌・月齢サイクルが加算済みのExtraStats量の記録(EquipmentExtraStatBonuses等)は、ロード後の二重加算を防ぐためFCharacterStats(MyStats)側に持つ

	// アイテムIDと装備データの両方を受け取るようにします
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void EquipItem(FName ItemID, FEquipmentData EquipData);

	// 外す部位を指定して受け取ります（見た目・鎖・状態の実処理。ロック判定はしない）
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void UnequipItem(EEquipmentSlot TargetSlot);

	// 装備メニューの「外す」ボタンはこの関数を呼ぶこと（UnequipItemを直接呼ばない）。
	// bCannotUnequipManually な装備はここで弾かれ、「外せない」ログを出して false を返す。
	// FItemData::bIsEx に対する UInventoryComponent::DiscardItem() と同じ役割。
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool TryUnequipItem(EEquipmentSlot TargetSlot);

	// ロック（bCannotUnequipManually）の有無に関わらず強制的に外し、インベントリへ戻す。
	// Dialog/イベント抽選経由の装備着脱（EDialogActionType::UnequipEquipment）など、
	// UI経由の「外す」ボタンを介さず正規の手段として強制的に脱がせたい用途に使う。
	// 何も装備していないスロットを指定した場合は何もせず false を返す
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool UnequipItemAndReturnToInventory(EEquipmentSlot TargetSlot);

	// 指定スロットの装備が「自力では外せない」ロック装備かどうか（UIのボタン表示制御用）
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Equipment")
	bool IsSlotLocked(EEquipmentSlot TargetSlot);

	// 鍵アイテム／専門ショップ／破壊ポイントなど、正規の解除手段からのみ呼ぶ強制解除。
	// ロック装備以外のスロットには作用しない。
	// bReturnToInventory=true: 外した装備をインベントリに戻す（鍵・ショップ解除）
	// bReturnToInventory=false: 戻さず消滅させる（破壊による解除）
	// 戻り値: 実際にロック装備を外したら true
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool ForceRemoveLockedEquipment(EEquipmentSlot TargetSlot, bool bReturnToInventory);

	// 指定スロットのロック装備を外すのに必要な職人レベル（FEquipmentData::UnlockLevel）。
	// ロック装備でない／何も装備していない場合は0を返す（C++専用。会話NPCの解除判定用）
	int32 GetLockedEquipmentUnlockLevel(EEquipmentSlot TargetSlot);

	// 会話NPC（裏解錠屋）による解除。NPCの技術レベルがUnlockLevel以上なら、料金は取らずに外してインベントリへ戻す。
	// 足りなければ外さず「解除できそうにない」ログを出す。ロック装備でないスロットには何もしない（C++専用。
	// EDialogActionType::UnlockRestraint用）。戻り値: 外したらtrue
	bool TryNpcUnlockRestraint(EEquipmentSlot TargetSlot, int32 NpcUnlockLevel);

	// 現在装備しているロック装備（bCannotUnequipManually）のスロット一覧。
	// 解錠屋ショップUI・破壊ポイントの対象選択・鍵の対象判定などから使う。
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Equipment")
	TArray<EEquipmentSlot> GetLockedEquipmentSlots();

	// 解錠屋ショップ（EShopModeCategory::Restraint）からの解除。
	// FEquipmentDataのUnlockLevel/UnlockPriceを見て、職人レベル判定→ギル支払い→解除（インベントリに戻す）まで行う。
	// 戻り値: 解除できたら true（レベル不足・所持金不足・非ロックなら false ＋ログ）
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool TryShopUnlockRestraint(EEquipmentSlot TargetSlot, int32 ShopLevel);

	// --- ピアス医者ショップ（EShopModeCategory::Piercing）用 ---
	// ピアス＝TargetSlotがExtra1〜Extra10の装備。将来 bIsPiercing を導入するならこの判定を差し替える。
	UFUNCTION(BlueprintPure, Category = "Equipment")
	static bool IsPiercingSlot(EEquipmentSlot Slot);

	// 現在装備している「呪われピアス」（Extra1〜10 かつ bCannotUnequipManually）のスロット一覧。医者ショップの除去タブ用。
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Equipment")
	TArray<EEquipmentSlot> GetEquippedCursedPiercingSlots();

	// DT_Equipments のうち TargetSlot が Extra1〜10 の行名一覧。医者ショップの装着タブのカタログ用。
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Equipment")
	TArray<FName> GetAllPiercingEquipmentRowNames();

	// 医者ショップ：呪われピアスを有料で除去する（UnlockLevel判定→UnlockPrice支払い→装備を外す。インベントリには残る。
	// ただし FEquipmentData::bDestroyOnShopRemoval が true の行はインベントリからも1個消える）。
	// EquipRowName は現在装備中の呪われピアスの行名。装備中スロットは内部で解決する。
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool TryDoctorRemovePiercing(FName EquipRowName, int32 ShopLevel);

	// 医者ショップ：ピアス装備を DT_Items の Price ＋ PriceMarkup で購入（インベントリに入る）し、その場で装着する。
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool TryDoctorAddPiercing(FName EquipRowName, int32 PriceMarkup);

	// 医者ショップ（EShopModeCategory::Piercing）のリストを FOverlayShopItemInfo 形式で丸ごと返す。
	// ・未装備のピアス行 = カタログ（bIsOwned=false, BuyPrice = DT_Items.Price + ActiveShopNPCのPiercingAddMarkup）
	// ・装備中の呪われピアス = 除去対象（bIsOwned=true, RemovePrice = FEquipmentData.UnlockPrice）
	// SkinOverlayComponent::GetGenerateShopItemList が Piercing カテゴリでこれに委譲するため、既存の施術ショップWBPがそのまま使える。
	TArray<FOverlayShopItemInfo> BuildPiercingShopList() const;

	// 解錠屋ショップ（EShopModeCategory::Restraint）のリストを FOverlayShopItemInfo 形式で返す。
	// ・現在装備中のロック装備（bCannotUnequipManually かつ 非ピアス枠）＝解除対象（bIsOwned=true, RemovePrice = FEquipmentData.UnlockPrice）
	// ・拘束具は「購入」概念がないためカタログ行は返さない（除去専用リスト）。
	// SkinOverlayComponent::GetGenerateShopItemList が Restraint カテゴリでこれに委譲するため、既存の施術ショップWBPがそのまま使える。
	TArray<FOverlayShopItemInfo> BuildRestraintShopList() const;

	
	// 全装備のステータス補正を再計算して適用する
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void RefreshEquipmentStats();

	// 装備（DT_ItemsのEffects）によるステータス補正を反映するかどうか。
	// Player本体ではtrueのまま、AQuestNPCBaseがfalseに上書きすることで、
	// NPCはEquipItem()で見た目（メッシュ・オーバーレイ）だけ変わり、MyStatsは変化しなくなる
	virtual bool ShouldApplyEquipmentStatBonuses() const { return true; }

	// ==========================================
	// 拘束具（足枷等）による移動制限
	// ==========================================

	/** 現在、移動制限のかかる装備（足枷等）を身につけているか */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Movement|Restraint")
	bool bIsMovementRestricted = false;

	/** 移動制限中の速度上限（GameInstanceの設定値から解決される） */
	UPROPERTY(VisibleInstanceOnly, BlueprintReadOnly, Category = "Movement|Restraint")
	float RestrainedSpeedCap = 0.0f;

	/** 現在差し替え中の拘束用ABPの番号（GameInstanceの配列エレメント番号）。差し替えていなければINDEX_NONE */
	int32 ActiveRestrainedAnimIndex = INDEX_NONE;

	/** 拘束用ABPに差し替える前の、元々のAnimBlueprintクラス（解除時に復元するため） */
	UPROPERTY()
	TSubclassOf<UAnimInstance> DefaultAnimBlueprintClass;

	/** 現在装備中のアイテムをすべて確認し、移動制限とアニメーション差し替えの状態を更新する（EquipItem/UnequipItemから呼ばれる） */
	UFUNCTION(BlueprintCallable, Category = "Movement|Restraint")
	void RefreshMovementRestriction();

	// 装備データテーブルの参照
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	UDataTable* EquipmentDataTable;

	// 完全新規開始時（セーブロードでも別マップワープでもない初回Play）にだけ装備させる初期装備。
	// EquipmentDataTable（DT_Equipments）のRow名を並べるだけで、BeginPlayでEquipItem()経由で反映される。
	// AQuestNPCBase::InitialEquipmentRowNamesのプレイヤー版だが、
	// プレイヤーはShouldApplyEquipmentStatBonuses()がtrueのままなので装備のステータス補正（DT_ItemsのEffects）も通常どおり乗る。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment")
	TArray<FName> DefaultEquipmentRowNames;

	/** DefaultEquipmentRowNamesをEquipmentDataTableから引いて装備させる。完全新規開始時のみBeginPlayから呼ばれる。 */
	void ApplyDefaultEquipment();

	// 完全新規開始時のみ初期適用する刺青・傷跡。SkinOverlayComp->TattooDataTable / ScarDataTableのRow名を並べる。
	// AQuestNPCBase::InitialTattooOverlayRowNames / InitialScarOverlayRowNamesのプレイヤー版。
	// AddOverlay()を直接呼ぶため、ショップ購入扱い（所持金消費・ログ）にはならない。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment")
	TArray<FName> DefaultTattooOverlayRowNames;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Equipment")
	TArray<FName> DefaultScarOverlayRowNames;

	/** DefaultTattooOverlayRowNames / DefaultScarOverlayRowNamesをSkinOverlayComp->AddOverlay()で反映する。完全新規開始時のみBeginPlayから呼ばれる。 */
	void ApplyDefaultSkinOverlays();

	// 完全新規開始時（NEW GAME／セーブロードでも別マップワープでもない初回Play）にだけ、カバンへ入れて始める初期所持品。
	// ItemID = ItemDataTable（DT_Items）のRow名、Quantity = 個数。入手ログと取得音は出さない。
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Inventory")
	TArray<FInventorySlot> DefaultInventoryItems;

	/** DefaultInventoryItemsをカバンへ入れる。完全新規開始時のみBeginPlayから呼ばれる。 */
	void ApplyDefaultInventoryItems();

	
	// バフ専用データテーブルの参照
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Buff")
	UDataTable* BuffDataTable;

	
	/**
	 * 指定した部位（スロット）に装備されているアイテムのIDを取得します。
	 * UIのボタンに「Tシャツ」などの名前を表示する際に使います。
	 * 何も装備していない場合は "None" が返ります。
	 */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Equipment")
	FName GetEquippedItemID(EEquipmentSlot Slot);

	// 指定アイテムを現在いくつ装備しているか（同じIDを複数スロットに着けている場合は複数になる）
	int32 GetEquippedCount(FName ItemID) const;

	// 指定アイテムを装備中か。インベントリ画面の「装備中」マーク表示などに使う。
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Equipment")
	bool IsItemEquipped(FName ItemID) const;

	// インベントリ内のアイテムを装備する（装備メニュー／アイテムメニューの「装備」ボタン用）。
	// 装備してもカバンからは減らない（装備中のアイテムもカバンに残る）。同じ部位に装備中のものがあれば入れ替わる。
	// カバンに無い、装備データが無い、部位がロックされている場合は何もせず false。
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	bool EquipItemFromInventory(FName ItemID);

	// 装備中の全アイテムが、カバンにも入っているように補充する（旧セーブデータ・イベント装備などの救済）。
	void EnsureEquippedItemsInInventory();

	/** 動的な鎖を表現するコンポーネント */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Cable")
	UCableComponent* EquipmentCableComp;
		
	/** 鎖の始点スケールバグを中継して消し去るための、スケール1の透明なダミーコンポーネント */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Cable")
	USceneComponent* CableDummyStart;

	/** 鎖の終点スケールバグを中継して消し去るための、スケール1の透明なダミーコンポーネント */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Cable")
	USceneComponent* CableDummyEnd;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Cable")
	UCableComponent* EquipmentCableComp_Hands;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Cable")
	USceneComponent* CableDummyStart_Hands;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Equipment|Cable")
	USceneComponent* CableDummyEnd_Hands;

	// 手・腕用の鎖の追従状態を管理する変数群
	FName CurrentCableSourceSocket_Hands;
	UPROPERTY()
	USceneComponent* CurrentCableSourceComponent_Hands;

	FName CurrentCableTargetSocket_Hands;
	UPROPERTY()
	USceneComponent* CurrentCableTargetComponent_Hands;

	/** 武器の鉄球など、鎖の先端にぶら下がるサブメッシュ（スタティック） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	UStaticMeshComponent* WeaponSubMeshComp;

	/** 現在の鎖の始点ソケット名（毎フレームの追従バグ回避用） */
	FName CurrentCableSourceSocket;

	/** 現在の鎖の始点コンポーネント */
	UPROPERTY()
	USceneComponent* CurrentCableSourceComponent;

	/** 現在の鎖の終点ソケット名（右足用） */
	FName CurrentCableTargetSocket;

	/** 現在の鎖の終点コンポーネント */
	UPROPERTY()
	USceneComponent* CurrentCableTargetComponent;

	// 装備の状態（CurrentEquippedItems）は変えず、現在装備している全パーツの表示/非表示だけを切り替える。
	// HairMeshComp（髪型）・FaceMeshComp（顔面）はキャラクター本体の見た目のため対象外。
	// 呪われ装備・拘束具など自力で外せないロック装備（bCannotUnequipManually）も他の装備と同じく全て切り替える
	// （隠したくない場合は呼び出し元をオフにする）。鎖（ケーブル）も一緒に切り替える。
	// DT_AnimSequences再生中に一時的に装備を隠す用途（FAnimSequenceEntry::bHideAllEquipmentDuringPlay。
	// UMyProject1GameInstance::SyncAnimEventEquipmentVisibility参照）。bVisible=trueへ戻す際は、
	// インナー(InnerUpper/InnerLower)だけは単純に表示せず、RefreshInnerVisibility()で
	// 現在の胴・腰装備のbHideInnerUpper/bHideInnerLower設定に従って正しい表示状態へ戻す
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void SetAllEquipmentComponentsVisible(bool bVisible);

	// 指定した1スロットのパーツだけ表示/非表示を切り替える（SetAllEquipmentComponentsVisibleの単一スロット版）。
	// DT_AnimSequences再生中、bHideAllEquipmentDuringPlayで全体を隠しつつ、
	// FAnimSequenceEntry::TemporaryEquipItemIDsで一時装備させたスロットだけ見せたい場合に使う
	// （UMyProject1GameInstance::SyncAnimEventTemporaryEquipment参照）
	UFUNCTION(BlueprintCallable, Category = "Equipment")
	void SetEquipmentSlotVisible(EEquipmentSlot Slot, bool bVisible);

	// 薄地装備（OverlayTexture方式）はメッシュを持たず、USkinOverlayComponentが体のテクスチャへ描き込むため、
	// SetAllEquipmentComponentsVisible/SetEquipmentSlotVisibleで非表示にされたスロットはここに記録し、
	// USkinOverlayComponent::ExecuteRefreshBodyMaterialsがこのスロットのオーバーレイを描かないようにする
	bool IsEquipmentSlotOverlayHidden(EEquipmentSlot Slot) const { return HiddenOverlaySlots.Contains(Slot); }

private:
	TSet<EEquipmentSlot> HiddenOverlaySlots;

	/** 指定スロットの装備が鎖（FEquipmentData::CableSettings）を使っている場合に、その鎖の表示/非表示を切り替える。
	 *  鎖は装備メッシュとは別のUCableComponent（Hands/Wristは_Hands側）なので、メッシュのSetVisibilityでは隠れない。
	 *  Tickの鎖ダミー位置更新はIsVisible()を見ているため、更新を止めないようSetHiddenInGameで切り替える
	 *  （再表示時に鎖が飛ぶのを防ぐ。ClearCableSystemが消した鎖はSetVisibility(false)のままなので再表示されない）。
	 *  鎖につながる武器サブメッシュ（WeaponSubMeshComp）も同様に切り替える */
	void ApplyCableVisibilityForSlot(EEquipmentSlot Slot, bool bVisible);

public:

	/** ショップやNPCから呼ばれる、タトゥー/傷跡/治療/ピアスの購入・追加を試みる共通窓口 */
	UFUNCTION(BlueprintCallable, Category = "Skin Overlay|Shop")
	void TryAddSkinOverlay(FName RowName, bool bIsShopPurchase, int32 OverridePrice = 0, FString DisplayName = TEXT(""), EShopModeCategory ShopCategory = EShopModeCategory::Tattoo);

	/** ショップやNPCから呼ばれる、タトゥー/傷跡/治療/ピアスの消去を試みる共通窓口 */
	UFUNCTION(BlueprintCallable, Category = "Skin Overlay|Shop")
	void TryRemoveSkinOverlay(FName RowName, bool bIsShopPurchase, int32 OverridePrice = 0, FString DisplayName = TEXT(""), EShopModeCategory ShopCategory = EShopModeCategory::Tattoo);

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Shop")
	class AShopNPCBase* ActiveShopNPC;

	UPROPERTY(BlueprintAssignable, Category = "Skin Overlay|UI")
	FOnSkinOverlayUIChangedSignature OnSkinOverlayUIChangedDelegate;

private:
	/** ショップ購入（TryAdd/RemoveSkinOverlayのbIsShopPurchase=true）の「適用＋ログ」を、ActiveShopNPCの暗転セリフ（TreatmentFadeText）の明転後まで遅らせる。
	 *  暗転を開始できたらtrue（ApplyTreatmentは明転後に実行される）。TreatmentFadeTextが空、または暗転を要求できない場合はfalse（呼び出し側がその場で実行する） */
	bool TryBeginShopTreatmentFade(TFunction<void()> ApplyTreatment);

	/** TryShopUnlockRestraint / TryDoctorRemovePiercing / TryDoctorAddPiercing の本体。bDeferToFadeがtrue（ショップ購入）の時だけ、
	 *  支払い後の「適用＋ログ」をTryBeginShopTreatmentFade経由で明転後に遅らせる。公開側のUFUNCTIONはfalseで呼ぶ（従来動作のまま） */
	bool TryShopUnlockRestraintInternal(EEquipmentSlot TargetSlot, int32 ShopLevel, bool bDeferToFade);
	bool TryDoctorRemovePiercingInternal(FName EquipRowName, int32 ShopLevel, bool bDeferToFade);
	bool TryDoctorAddPiercingInternal(FName EquipRowName, int32 PriceMarkup, bool bDeferToFade);

	/** 暗転セリフの会話終了（UDialogComponent::OnDialogClosed。明転が終わり、入力モードが戻された後）に呼ばれ、隠していたショップ画面を戻して保留中の施術を適用する */
	UFUNCTION()
	void OnShopTreatmentFadeDialogClosed();

	/** 暗転セリフの明転後に実行する、施術の適用＋ログ（TryBeginShopTreatmentFadeで保存） */
	TFunction<void()> PendingShopTreatment;

	/** 暗転セリフ中だけ隠しているショップ画面（刺青/治療）と、隠す前の表示状態 */
	TWeakObjectPtr<class UUserWidget> ShopTreatmentHiddenMenu;
	ESlateVisibility ShopTreatmentHiddenMenuVisibility = ESlateVisibility::Visible;

	/** 暗転セリフ〜明転後の適用が終わるまでtrue。この間のショップ購入は二重課金を防ぐため受け付けない */
	bool bShopTreatmentFadePending = false;

public:

	/** ショップから通常のアイテム（消費アイテム・装備・素材など）を購入する共通窓口 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Shop")
	bool TryBuyItem(FName ItemID, int32 Amount = 1);

	/** ショップへ手持ちのアイテムを売却する共通窓口 */
	UFUNCTION(BlueprintCallable, Category = "Inventory|Shop")
	bool TrySellItem(FName ItemID, int32 Amount = 1);

	/** アイテム購入が成功した時に鳴らすお金のSE（入手音とは別枠。位置非依存なのでPlaySound2D） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Shop|Sounds")
	USoundBase* ShopPurchaseSound = nullptr;

	/** アイテム売却が成功した時に鳴らすお金のSE（位置非依存なのでPlaySound2D） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory|Shop|Sounds")
	USoundBase* ShopSellSound = nullptr;

protected:
	/** 鎖設定に基づいてコンポーネントの状態を再構築する内部関数 */
	void SetupCableSystem(const FCableAttachmentSettings& Settings, EEquipmentSlot Slot, USceneComponent* AssociatedComponent = nullptr);

	/** 現在有効な鎖を安全に消去する関数 */
	void ClearCableSystem(EEquipmentSlot Slot);

	/** 鎖ダミー(Start/End)を、現在のソケット位置へワールド同期する。AnimEvent再生中のTickロックでもこれを呼ぶ */
	void SyncCableDummyLocations();

protected:

	void OnToggleMenuPressed();

	/** Space(JumpAction)：ターゲット中の対象に応じて会話開始/ショップ開始/戦闘開始を振り分ける */
	void OnActionKeyPressed();

	/** G/H等(WaitAction)：その場で時間を進める「待機」メニューを開く */
	void OnWaitKeyPressed();

	/** 1〜0キー：対応するホットバー枠（0=キー1 ... 9=キー0）のアビリティを発動する */
	void OnHotbarKeyPressed(int32 SlotIndex);

	/** 1〜0キー用のInputAction（Editorにアセットを作らず、SetupPlayerInputComponentでC++から生成してGCから守る） */
	UPROPERTY(Transient)
	TArray<TObjectPtr<UInputAction>> HotbarActions;

	/** 上記10個のInputActionに加え、AnimEventのStepスキップ用の左クリックActionも割り当てた、C++生成のマッピングコンテキスト */
	UPROPERTY(Transient)
	TObjectPtr<UInputMappingContext> HotbarMappingContext;

	/** AnimEvent再生中（bAnimEventInputLocked中）に、現在のStepを設定時間を待たず次のStepへ進める。
	 *  スペースはOnActionKeyPressedから、左クリックは下のAnimEventSkipClickActionから呼ばれる */
	void OnAnimEventSkipPressed();

	/** 左クリック用のInputAction（HotbarActionsと同じくC++で生成し、GCから守る） */
	UPROPERTY(Transient)
	TObjectPtr<UInputAction> AnimEventSkipClickAction;

public:
	/** デバッグ用コンソールコマンド（DebugLearnAllAbilities）。AbilityDataTableの全アビリティを習得させる。ホットバーには入れない。習得の入口が実装されるまでの動作確認用 */
	UFUNCTION(Exec)
	void DebugLearnAllAbilities();

	/** デバッグ用コンソールコマンド（DebugSetRank Rank4 のように等級の行名を指定）。条件判定なしでSetAdventurerRankを呼ぶ */
	UFUNCTION(Exec)
	void DebugSetRank(const FString& RankRowName);

protected:

public:
	/**
	 * OnActionKeyPressedで、CurrentTargetがQuestNPC/ShopNPC/Enemyのどれでもなかった場合に呼ばれる。
	 * BPI_InteractableはBlueprint専用インターフェースでC++から直接呼べないため、
	 * BP_Character側でEキーと同じ「Interact(Message)」ノードをTargetピンに繋いで実装する。
	 */
	UFUNCTION(BlueprintImplementableEvent, Category = "Input")
	void BP_TryInteractWithTarget(AActor* Target);

	/**
	 * 待機/睡眠メニューを開く共通の入口。会話中・カットシーン中・戦闘中はfalseを返して弾く。
	 * ベッドなどのInteractable(BP側のBPI_Interactable実装)からもこの関数を直接呼ぶ想定で、
	 * 「待機」キーとベッドのInteractの両方が同じガード条件・同じメニュー(HUDのOpenTimeSkipMenu)を共有する。
	 */
	UFUNCTION(BlueprintCallable, Category = "Time")
	bool TryOpenTimeSkipMenu(bool bIsSleepMode);

	/** ASleepPoint::TryInteractが、睡眠メニューを開けた直後に「どのSleepPointで眠ろうとしているか」を記憶させる。
	 *  UMyProject1GameInstance::ExecuteWarpProcessが睡眠による時間スキップ完了時にGetPendingSleepPointContextで
	 *  参照し、そのSleepPointのbTriggerEventPoolOnSleepがtrueならEventDistributorComponentの抽選を発生させる */
	void SetPendingSleepPointContext(ASleepPoint* InSleepPoint);

	/** SetPendingSleepPointContextで記憶した値を返す */
	ASleepPoint* GetPendingSleepPointContext() const;

private:
	// SetPendingSleepPointContext/GetPendingSleepPointContextが読み書きする値
	TWeakObjectPtr<ASleepPoint> PendingSleepPointContext;

protected:
	/** インプットのセットアップ */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;


protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

	/** DebugNudgeLocationAction（矢印キー）：PlayAnimSequenceRowDirect再生中のメッシュ位置オフセット（水平）を
	 *  その場で加算調整する。再生中でなければGameInstance側で無視される */
	void OnDebugNudgeLocation(const FInputActionValue& Value);

	/** DebugNudgeRotateAction（Delete/PageDown）：PlayAnimSequenceRowDirect再生中のメッシュ回転オフセットを
	 *  その場で加算調整する。再生中でなければGameInstance側で無視される */
	void OnDebugNudgeRotate(const FInputActionValue& Value);

	/** DebugNudgeHeightAction（Home/End）：PlayAnimSequenceRowDirect再生中のメッシュ位置オフセット（高さ）を
	 *  その場で加算調整する。再生中でなければGameInstance側で無視される */
	void OnDebugNudgeHeight(const FInputActionValue& Value);

	/** ゲーム開始時に呼ばれる */
	virtual void BeginPlay() override;

	/** 特殊技を発動中かどうかのフラグ */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Special")
	bool bIsUsingSpecialAttack = false;

	// 現在発動している特殊技モンタージュを記憶しておく変数
	UPROPERTY()
	UAnimMontage* ActiveSpecialMontage = nullptr;

	/** アニメーションモンタージュが終了した時に自動で呼ばれる関数 */
	UFUNCTION()
	void OnMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	FSpecialAttackData CurrentExecutingSkillData;

	
public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category = "Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

protected:
	/** 攻撃開始ボタンを押してから実際にオートアタックが始まるまでの準備フラグ */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat")
	bool bIsPreparingAttack = false;

	/** 準備（構え）時間の長さ（2.5秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackStartupDelay = 2.5f;

	/** 攻撃開始ボタンを押した時刻を記録 */
	double StartAttackTimestamp = 0.0;


public:

	/** ログメッセージをUIに送るためのイベント（BPで中身を書く） */
	UFUNCTION(BlueprintCallable, BlueprintImplementableEvent, Category = "Combat|UI")
	void OnReceiveLogMessage(const FString& Message, ELogMessageType MessageType) override;

	/** 現在ターゲットしている敵（空っぽならターゲットなし） */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat")
	AActor* CurrentTarget;

	/** オートアタックを実行中かどうか（抜刀状態） */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat")
	bool bIsAutoAttacking = false;

	/** 攻撃準備（構え）中か。bIsPreparingAttackはprotectedなので、C++側のUIから読むための読み取り専用getter */
	bool IsPreparingAttack() const { return bIsPreparingAttack; }

	/** オートアタックを開始する命令（メニューの攻撃ボタンから呼ぶ） */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void StartAutoAttack();

	// ★ UFUNCTIONを追加して、BPから呼べるようにする
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void SetCurrentTarget(AActor* NewTarget) override;

	// ターゲットを明示的に解除する関数
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void CancelTarget() override;

	// BP側でマーカーの表示/非表示を制御するためのイベント
	// C++から呼び出して、BP側に処理を投げます
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnTargetUpdated(AActor* TargetActor, bool bIsTargeted);

	/** ターゲットできる最大距離 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float TargetingRange = 2000.0f;

	/** 会話やインタラクトが届く距離 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Interact")
	float InteractRange = 250.0f;

	/** HPバーを自動表示する範囲（cm）。1000〜1500くらいが目安 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|UI")
	float HPBarDisplayRange = 1000.0f;

	/** HPバーの表示/非表示を切り替えるためのイベント（BPで実装） */
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat|UI")
	void OnHPBarVisibilityChanged(bool bVisible);

	/** 一番近い敵を探してターゲットする関数 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void TargetNearestEnemy();

	/** ターゲットを順送り（サイクル）にする関数 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void CycleTarget();


	// ★追加：HPが変化した時に呼ばれるイベント（BPで実装する）
	UFUNCTION(BlueprintImplementableEvent, Category = "Combat")
	void OnHPChanged(float CurrentHP, float MaxHP);

private:
		/** 前回の表示状態を覚えておく変数（毎フレームのUI更新を避けるため） */
		bool bLastHPBarVisibility = false;

protected:
	/** 攻撃を中断する関数（死亡時やターゲット喪失時に呼ぶ） */
	void StopAutoAttack(); // ← これが無いとエラーになるので追加！

public:
	// --- ダメージ処理関係 ---

	// ダメージを受けた時に呼ばれる関数（オーバーライド）
	virtual float TakeDamage(float DamageAmount, struct FDamageEvent const& DamageEvent, class AController* EventInstigator, AActor* DamageCauser) override;

	// 死亡しているか確認
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool IsDead() const override { return bIsDead; }

	/** bIsDeadを解除し、行動可能な状態に戻す。イベント分岐（プレイヤーが敵に敗北→施設イベント）で、
	 *  OnDeath(false)によりActor破棄はされずに死亡状態のまま施設へ届いたプレイヤーを、到着時に行動可能へ戻すために使う。
	 *  通常の死亡からの蘇生（コンティニュー等）には未対応 */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Revive(float RestoreHP = 1.0f);

protected:
	// 死亡処理。bAllowDestroy=falseにすると、bDestroyOnDeathが有効でもActorの破棄予約（SetLifeSpan）を行わない
	// （イベント分岐で敗北→施設へワープさせたいだけで、Actor自体は消したくない場合に使う）
	virtual void OnDeath(bool bAllowDestroy = true);

	// プレイヤーがHP0になったが、イベントディストリビュータ（敵側のUEventDistributorComponent）で処理されない場合の復帰処理。
	// 全快した上で、現在のレベルのAPlayerStartへ暗転を挟んで戻す。PlayerStartTagが"DefeatRespawn"のAPlayerStartが
	// あればそれを優先し、なければ倒れた位置から最も近いAPlayerStartを使う
	void HandleDefeatWithoutEvent();

	// 死亡フラグ（AnimBPから読めるように UPROPERTY を追加！）
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat")
	bool bIsDead = false;

public:

	// --- 疑似飛行（ホバー）設定 ---
	/** 空中を飛ぶ敵などの場合、地上からどれくらいメッシュを浮かすか (0なら通常) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Movement|Hover")
	float HoverHeight = 0.0f;

	// --- パトロール設定 (Combatカテゴリ) ---

/** パトロールをするかどうか（Falseなら定点監視） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Patrol")
	bool bCanPatrol = true;

	/** パトロール範囲（半径） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Patrol")
	float PatrolRadius = 1000.0f;

	/** パトロール待機時間の最小値（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Patrol")
	float PatrolWaitMin = 2.0f;

	/** パトロール待機時間の最大値（秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Patrol")
	float PatrolWaitMax = 5.0f;

	/**パトロール中の歩き速度(FF11風なら200~300くらい)*/
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Patrol")
	float PatrolWalkSpeed = 250.0f;

	/** 発見時の走り速度 (通常は600くらい) */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Patrol")
	float ChaseRunSpeed = 600.0f;



public:
	// --- AI 知覚設定 (Combat|Sensors) ---

/** 敵を見つける距離（cm）。これより遠くは気づかない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sensors")
	float AISightRadius = 1500.0f;

	/** 敵を見失う距離（cm）。一度見つかったら、これ以上離れるまで追いかける（少し長めにするのがコツ） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sensors")
	float AILoseSightRadius = 2000.0f;

	/** 視野角（度）。90度なら前だけ、180度なら真横まで、360度なら背中も見えます */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sensors")
	float AIVisionAngle = 90.0f;

	/** Trueなら、一度見つけたら距離や壁に関係なく絶対に見失わない（ボス用） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sensors")
	bool bNeverLoseSight = false;

	/** 聴覚を有効にするかどうか */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sensors")
	bool bAIEnableHearing = true;

	/** 聴覚の範囲。これを小さくすると足音などに気づかれにくくなります */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sensors")
	float AIHearingRange = 3000.0f;

public:
	// --- INPCAIInterface実装 ---
	// AMyAIController（汎用の徘徊・索敵AI）がこのクラスの型を知らなくても
	// 同じ設定値・関数を読めるようにするための橋渡し。中身は既存プロパティの単純な受け渡し
	UFUNCTION(BlueprintCallable, Category = "AI") virtual bool CanPatrol() const override { return bCanPatrol; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual float GetPatrolWalkSpeed() const override { return PatrolWalkSpeed; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual float GetChaseRunSpeed() const override { return ChaseRunSpeed; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual float GetPatrolRadius() const override { return PatrolRadius; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual float GetPatrolWaitMin() const override { return PatrolWaitMin; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual float GetPatrolWaitMax() const override { return PatrolWaitMax; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual float GetAISightRadius() const override { return AISightRadius; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual float GetAILoseSightRadius() const override { return AILoseSightRadius; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual float GetAIVisionAngle() const override { return AIVisionAngle; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual bool IsAIHearingEnabled() const override { return bAIEnableHearing; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual float GetAIHearingRange() const override { return AIHearingRange; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual bool IsActiveEnemy() const override { return bIsActiveEnemy; }
	UFUNCTION(BlueprintCallable, Category = "AI") virtual bool GetNeverLoseSight() const override { return bNeverLoseSight; }

protected:

	/** 死亡時に自動でActorを削除するかどうか */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	bool bDestroyOnDeath = true;

	/** 死亡してから削除されるまでの時間（秒）。FF11なら5秒〜10秒くらいが目安 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float DeathLifeSpan = 5.0f;

public:

	/** ロックオン時のカメラ回転速度（大きいほどキビキビ動く） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float CameraLockSpeed = 5.0f;

	// Tick関数（毎フレーム呼ばれる関数）のオーバーライド
	// ※元々書いてある場合は追加しなくてOKです
	virtual void Tick(float DeltaTime) override;

public:
	// ここにステータスを追加
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG Stats")
	FCharacterStats MyStats;

	// エディタ（BP）上で「ExtraStatsのキー名」と「モーフ設定」を紐付けるためのリスト
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG Stats|Extra")
	TMap<FName, FExtraStatMorphConfig> ExtraStatMorphLinks;

	// ExtraStatの値を取得する
	UFUNCTION(BlueprintPure, Category = "RPG Stats|Extra")
	float GetExtraStat(FName StatName) const;

	// ExtraStatの値を直接上書き（Set）する
	UFUNCTION(BlueprintCallable, Category = "RPG Stats|Extra")
	void SetExtraStat(FName StatName, float Value);

	// ExtraStatの値を増減（Add/Sub）する（ダメージや回復のように使う）
	UFUNCTION(BlueprintCallable, Category = "RPG Stats|Extra")
	void AddExtraStat(FName StatName, float Amount);

	/** 現在のサイクルの状態（状態A, B, C） */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Time Cycle")
	ECycleState CurrentCycleState;

	/** 現在のサイクルにおける日数（1〜30） */
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Time Cycle")
	int32 CurrentCycleDay;

	/** サイクルを計算して状態を更新する関数 */
	UFUNCTION(BlueprintCallable, Category = "Time Cycle")
	void UpdateCycleState();

	/** 妊娠抽選が無効化されているか。装備等のEffects（ETargetStat::ConceptionPrevention、RefreshEquipmentStatsが毎回計算し直す）か、
	    効果時間中の消費アイテム（PendingBuffExpiriesに残っている間）のどちらかが提供していればtrue。保存対象外 */
	bool IsConceptionPrevented() const;

protected:
		// UpdateCycleStateが最後に適用したフェーズ（段階×ルール行）の識別値。同じ状態(A〜D)が続くフェーズ切り替えも検出するため
		int32 LastCyclePhaseKey = INDEX_NONE;

		// モーフターゲットを更新する内部処理
		void UpdateMorphTargetFromStat(FName StatName, float Value);

public:
	// --- RPGシステム用の追加関数 ---

	/** 経験値を加算する関数。Blueprintからも呼び出せるようにします */
	UFUNCTION(BlueprintCallable, Category = "RPG Combat")
	void AddExperience(int32 Amount);

protected:
	/** レベルアップ時の計算を行う内部関数 */
	void LevelUp();

public:

	/** 攻撃が届く距離（ターゲット距離2000より短く、例えば150くらい） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackRange = 150.0f;

	/** 攻撃ミス時の共通SE */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Sounds")
	USoundBase* GlobalMissSound;

	/** 攻撃間隔（秒）。2.0なら2秒に1回攻撃 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	float AttackSpeed = 2.0f;

protected:
	/** 最後に攻撃した時刻を記録する変数 */
	double LastAttackTime = 0.0;

	// 連続でオートアタックした回数
		UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Combat|Special")
	int32 ConsecutiveAttackCount = 0;

	// 各特殊技の最後に使った時間を記憶（インデックス番号, 時刻）
	TMap<int32, double> SpecialAttackCooldowns;

	// オートアタックの代わりに特殊技を発動できるかチェックする関数
	bool TryUseSpecialAttack();

	// --- ダブル／トリプルアタック（通常攻撃のモンタージュを、一定間隔で頭から再生し直す） ---
	/** 追加で再生する残り回数（ダブル=1、トリプル=2から始まり、再生のたびに減る） */
	int32 RemainingExtraAttackHits = 0;

	/** 追加再生の対象になっている通常攻撃モンタージュ（nullptrなら連続攻撃中ではない） */
	UPROPERTY()
	UAnimMontage* ExtraHitMontage = nullptr;

	/** ダブル／トリプルアタックのヒット間隔（秒）。この間隔ごとに攻撃モンタージュを頭から再生し直す
	    （前のモーションは途中で切れる。短いほど連続攻撃が速くなる） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Passive", meta = (ClampMin = "0.1"))
	float ExtraHitDuration = 0.5f;

	/** 連続攻撃中の攻撃モンタージュの再生速度の上限（1.0=等速）。モンタージュの長さがヒット間隔より長い時は、
	    この上限まで速くして間隔に近づける。上げすぎるとモーションが崩れるので、見た目を見て調整する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Passive", meta = (ClampMin = "1.0"))
	float ExtraHitMaxPlayRate = 2.0f;

	/** 現在の連続攻撃で使っているモンタージュの再生速度（PlayAutoAttackMontageが計算する） */
	float ExtraHitPlayRate = 1.0f;

	/** 直近に再生した攻撃モーションの間に、ダメージ判定（OnAttackHit）が1回でも呼ばれたか。
	    モーションを途中で切る時に、判定の通知が間に合わなかった分を補うために使う */
	bool bAttackHitSinceLastPlay = false;

	FTimerHandle ExtraHitTimerHandle;

	/** 通常攻撃のモンタージュを再生し、ダブル／トリプルアタックの抽選をして追加再生を予約する */
	void PlayAutoAttackMontage(UAnimMontage* Montage);

	/** ExtraHitDuration秒ごとに呼ばれ、攻撃モンタージュを頭から再生し直して次のヒットに進む */
	void ContinueExtraAttackHit();

	// --- カウンターの反撃（防御側が通常攻撃モーションで反撃し、次のOnAttackHitを必中にする） ---
	bool bCounterAttackPending = false;
	TWeakObjectPtr<AActor> CounterAttackTarget;
	/** この時刻（ワールド秒）を過ぎても反撃の判定が来なければ、予約を無効にする（モーション中断などで予約が残り続けるのを防ぐ） */
	double CounterAttackPendingUntil = 0.0;

	/** 習得パッシブのうち、ガード／カウンターが対抗できる攻撃の範囲（RefreshEquipmentStatsが毎回計算し直す） */
	EAbilityDefenseScope PassiveGuardScope = EAbilityDefenseScope::NormalAttackOnly;
	EAbilityDefenseScope PassiveCounterScope = EAbilityDefenseScope::NormalAttackOnly;

	/** 妊娠無効の効果（ETargetStat::ConceptionPrevention）が装備等から乗っているか（RefreshEquipmentStatsが毎回計算し直す） */
	bool bConceptionPrevented = false;

	// --- 手動アビリティによるガード／カウンターの構え（保存対象外） ---
	struct FDefenseStanceState
	{
		bool bActive = false;
		EAbilityDefenseScope Scope = EAbilityDefenseScope::NormalAttackOnly;
		FTimerHandle TimerHandle;
		int32 BuffStackID = 0;
		FString Name;
	};
	FDefenseStanceState GuardStance;
	FDefenseStanceState CounterStance;

	/** 構えの効果時間が切れた時（または死亡時）に、構えを解除してアイコンを消しログを出す */
	void EndDefenseStance(EAbilityStance Stance);

	/** 防御側のカウンターを開始する（攻撃者へ向き直り、通常攻撃モーションで必中の反撃をする）。始められなければfalse */
	bool StartCounterAttack(AMyProject1Character* Attacker);

public:
	/** 防御側（このキャラ）として攻撃を受けた時に、攻撃側のOnAttackHit／アビリティ攻撃から呼ばれる。
	 *  カウンターまたはガードが成立して攻撃が無効になったらtrue（攻撃側はダメージ処理をしない）。
	 *  AttackKindは攻撃側の種別（通常攻撃=NormalAttackOnly／特殊技=PlusSpecialAttack／アビリティ攻撃=PlusAbilityAttack）。
	 *  対抗範囲に入っていない種別の攻撃にはガード／カウンターは発動しない */
	bool TryDefendIncomingAttack(AMyProject1Character* Attacker, EAbilityDefenseScope AttackKind);

	/** 手動アビリティの発動で、Duration秒間ガードまたはカウンターの構えをとる（構え中は確率100%で発動）。
	 *  すでに構え中なら効果時間を延長するだけでアイコンは増やさない。BuffIDはDT_Buffsの行名（空ならアイコンなし） */
	void StartDefenseStance(EAbilityStance Stance, float Duration, EAbilityDefenseScope Scope, FName BuffID, const FString& StanceName);

public: // ★ public に変更（どこからでも呼べるようにする）

	/** 実際に攻撃を実行する関数 */
	// UFUNCTIONを追加して、BTT_Attackから呼べるようにする
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void PerformAutoAttack();	

	/** 攻撃間隔をチェックして攻撃を試行する関数（新しく追加） */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool TryPerformAutoAttack(); // ここに追加	

	/** ダメージ計算と適用を行う関数（重要！） */
	UFUNCTION(BlueprintCallable, Category = "Combat")
	void OnAttackHit(); // ★この1行が絶対に必要です！

public:

	/** 攻撃時に再生するアニメーション（モンタージュ） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	UAnimMontage* AttackMontage;

	// ダメージを受けた時ののけぞりアニメーション
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	UAnimMontage* HitReactMontage;

	// 抜刀・納刀のアニメーション
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	UAnimMontage* UnsheatheMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat")
	UAnimMontage* SheatheMontage;

public:

	/** 攻撃時に出す掛け声の候補（複数設定するとランダムに1つ選ばれる。空なら掛け声は鳴らさない） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice|Attack")
	TArray<USoundBase*> AttackVoiceSounds;

	/** 攻撃時に掛け声を鳴らす確率（0.0〜1.0。0.5なら約50%の確率で鳴る） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Voice|Attack", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float AttackVoiceChance = 0.5f;

public:
	/** リンクする範囲（半径）。FF11なら1000〜1500くらいが目安 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	float LinkRadius = 1000.0f;

	/** アクティブな敵かどうか（Trueなら見つけ次第攻撃、Falseなら攻撃されるまで襲ってこないノンアクティブ） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	bool bIsActiveEnemy = true;

	/** 周囲の仲間が攻撃された時にリンク（加勢）するかどうか */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|AI")
	bool bCanLink = true;

	/** 周囲の仲間にターゲットを通知する関数 */
	void NotifyNearbyAllies(AActor* TargetToAttack);

	
public:
	// --- 追加：ジョブシステム ---
	// クラスを二重に定義せず、変数と関数だけを追加します

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG Stats|Job")
	FDataTableRowHandle JobRow;

	UFUNCTION(BlueprintCallable, Category = "RPG Stats|Job")
	void ApplyJobData();

	// --- 代行者クラスの等級（ギルドNPCへの申請で昇格） ---

	/** 等級ごとの昇格ボーナスを定義したデータテーブル（行名は設定先のEAdventurerRank名と一致させる）。
	    昇格条件はもうここでは見ない（Quest側のRequiredStats/RequiredFlagで受注可否を制御する方式に変更したため）。
	    行が見つからなければボーナス無しで等級だけ変わる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "RPG Stats|Rank")
	UDataTable* AdventurerRankDataTable;

	/** 等級が変化した時にUIへ知らせる合図 */
	UPROPERTY(BlueprintAssignable, Category = "RPG Stats|Rank")
	FOnAdventurerRankChangedSignature OnAdventurerRankChangedDelegate;

	/** 現在の等級の表示名（「五等」「番外」など）をUI表示用に取得する */
	UFUNCTION(BlueprintPure, Category = "RPG Stats|Rank")
	FText GetAdventurerRankDisplayName() const;

protected:
	/** ActiveRestrainedAnimIndexの状態に応じて、拘束用ABPへの差し替え／元のABPへの復元を実際に行う */
	void ApplyRestrainedAnimBlueprint();

	/** ターゲットが死亡した際に、次のターゲットを自動で探す関数 */
	void HandleTargetDeath();

	/** 自分を狙っている、または一番近い敵を探す内部関数 */
	AActor* FindBestNextTarget();

public:
#if WITH_EDITOR
	// エディタでの値変更を検知する関数
	virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
#endif

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Inventory")
	class UInventoryComponent* InventoryComp;

	/** 傷・タトゥー・化粧をインベントリ（箱）形式で一括管理するコンポーネント */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Skin Overlay", meta = (AllowPrivateAccess = "true"))
	class USkinOverlayComponent* SkinOverlayComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Quest")
	class UQuestComponent* QuestComp;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Dialog", meta = (AllowPrivateAccess = "true"))
	class UDialogComponent* DialogComp;

	
	// BGM管理コンポーネント
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Audio")
	class UMusicControlComponent* MusicComp;


};
