#pragma once

#include "CoreMinimal.h"
#include "Engine/DataTable.h" // generatedより上に書く
#include "MyProject1Types.generated.h" // これが必ず最後

// --- 追加：武器タイプの定義 ---
UENUM(BlueprintType)
enum class EWeaponType : uint8
{
	HandToHand  UMETA(DisplayName = "格闘"),
	Sword       UMETA(DisplayName = "片手剣"),
	GreatSword  UMETA(DisplayName = "両手剣"),
	Axe         UMETA(DisplayName = "斧")
};

// MyProject1Types.h に追加、もしくは Character.h の UCLASS 前に追加
UENUM(BlueprintType)
enum class ELogMessageType : uint8
{
	Default      UMETA(DisplayName = "Default"),      // 白色（通常の行動など）
	DamageDealt  UMETA(DisplayName = "DamageDealt"),  // 自分が与えたダメージ
	DamageTaken  UMETA(DisplayName = "DamageTaken"),  // 自分が受けたダメージ
	ExpGain      UMETA(DisplayName = "ExpGain"),      // 経験値取得（青系）
	System       UMETA(DisplayName = "System"),       // システム（黄色や緑系）
	Critical     UMETA(DisplayName = "Critical"),      // クリティカル（強調）
	Dialogue     UMETA(DisplayName = "Dialogue")
};

// --- ログウィンドウの履歴1件分（レベル移動をまたいでGameInstanceに保存するため） ---
USTRUCT(BlueprintType)
struct FLogHistoryEntry
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadWrite, Category = "Log")
	FString Message;

	UPROPERTY(BlueprintReadWrite, Category = "Log")
	ELogMessageType LogType = ELogMessageType::Default;
};

// --- 追加：選択肢の文字色 ---
UENUM(BlueprintType)
enum class EDialogChoiceColor : uint8
{
	White   UMETA(DisplayName = "白（通常）"),
	Red     UMETA(DisplayName = "赤（危険・警告）"),
	Blue    UMETA(DisplayName = "青（冷静・知性）"),
	Purple  UMETA(DisplayName = "紫（特殊・狂気）")
};

// --- 特殊技の発動条件 ---
UENUM(BlueprintType)
enum class ESpecialCondition : uint8
{
	None            UMETA(DisplayName = "条件なし（手動用）"),
	HPBelowPercent  UMETA(DisplayName = "HPが指定%以下のとき"),
	AttackCount     UMETA(DisplayName = "オートアタック指定回数ごと")
};

// --- 特殊技の追加効果の種類（将来用） ---
UENUM(BlueprintType)
enum class ESpecialEffectType : uint8
{
	None        UMETA(DisplayName = "なし"),
	Stun        UMETA(DisplayName = "スタン（行動停止）"),
	Knockback   UMETA(DisplayName = "ノックバック"),
	HealHP      UMETA(DisplayName = "HP吸収"),
	LowerDefense UMETA(DisplayName = "防御ダウン")
};

// --- 30日サイクルの状態 ---
UENUM(BlueprintType)
enum class ECycleState : uint8
{
	StateA      UMETA(DisplayName = "状態A"),
	StateB      UMETA(DisplayName = "状態B"),
	StateC      UMETA(DisplayName = "状態C"),
	StateD      UMETA(DisplayName = "状態D")
};

// --- サイクルの大きな段階（通常の月齢サイクル → 妊娠 → 産後の回復期 → 通常に戻る） ---
UENUM(BlueprintType)
enum class ECycleMode : uint8
{
	Normal      UMETA(DisplayName = "通常（月齢サイクル）"),
	Pregnancy   UMETA(DisplayName = "妊娠中"),
	Postpartum  UMETA(DisplayName = "産後の回復期")
};

UENUM(BlueprintType)
enum class EShopModeCategory : uint8
{
	Tattoo    UMETA(DisplayName = "刺青施術 (Tattoo)"),
	Scar      UMETA(DisplayName = "傷跡整形 (Scar)"),
	Piercing  UMETA(DisplayName = "ピアス装着 (Piercing)"),
	Disease   UMETA(DisplayName = "病気治療 (Disease)"),
	Weapon    UMETA(DisplayName = "武器屋 (Weapon)"),
	Armor     UMETA(DisplayName = "防具屋 (Armor)"),
	Potion    UMETA(DisplayName = "ポーション屋 (Potion)"),
	Material  UMETA(DisplayName = "素材屋 (Material)"),
	Food      UMETA(DisplayName = "料理屋 (Food)"),
	Restraint UMETA(DisplayName = "解錠屋・鍛冶（拘束具/呪物の解除）")
};

// ショップNPCが「特定アイテムのみ売買」モードの時に使う、個別アイテムの取扱設定
USTRUCT(BlueprintType)
struct FShopItemOverride
{
	GENERATED_BODY()

	// 対象アイテム（アイテムデータテーブルの行名）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	FName ItemID;

	// このNPCから購入できるか
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	bool bCanBuy = true;

	// このNPCへ売却できるか
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Shop")
	bool bCanSell = true;
};

// --- 特殊効果の設定構造体 ---
USTRUCT(BlueprintType)
struct FSpecialEffectInfo
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ESpecialEffectType EffectType = ESpecialEffectType::None;

	/** 効果の強さや確率、持続時間など */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Value = 0.0f;
};

// --- 特殊技1つ分の設定データ ---
USTRUCT(BlueprintType)
struct FSpecialAttackData
{
	GENERATED_BODY()

	/** 技の名前（ログ表示用） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString SkillName = TEXT("特殊技");

	/** 発動するモンタージュ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UAnimMontage* Montage = nullptr;

	/** 発動する条件 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ESpecialCondition Condition = ESpecialCondition::None;

	/** 条件の数値（HPなら50.0で50%以下、AttackCountなら3.0で3回ごと） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float ConditionValue = 0.0f;

	/** 連続発動を防ぐためのクールダウン（秒）。HP条件の場合に毎フレーム発動するのを防ぎます */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float Cooldown = 10.0f;

	/** ダメージ倍率（1.5なら通常の1.5倍の威力） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float DamageMultiplier = 1.0f;

	/** クリティカル率のボーナス（20.0なら+20%） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float CriticalRateBonus = 0.0f;

	/** 特殊効果のリスト（＋ボタンで複数追加可能） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effects")
	TArray<FSpecialEffectInfo> SpecialEffects;
};

USTRUCT(BlueprintType)
struct FLootItem
{
	GENERATED_BODY()

	// 落とすアイテムのID（FItemDataの行名）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ItemID;

	// ドロップする確率（%）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DropRate = 5.0f;

	// 落とす個数
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Quantity = 1;
};

// --- 追加：ジョブの基本データ（データテーブル用） ---
USTRUCT(BlueprintType)
struct FJobAttributes : public FTableRowBase
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData|Base Stats")
	float BaseHP = 100.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData|Base Stats")
	float BaseSTR = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData|Base Stats")
	float BaseVIT = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData|Base Stats")
	float BaseDEX = 10.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData|Base Stats")
	float BaseAGI = 10.f;

	// そのジョブ（敵）が共通で落とすアイテムリスト
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData|Loot")
	TArray<FLootItem> BaseLootTable;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	EWeaponType DefaultWeapon = EWeaponType::HandToHand;

	// このジョブ（武器）の基本アニメーション（AnimBP）を指定する枠
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TSubclassOf<class UAnimInstance> AnimBlueprintClass;

	// そのジョブ（敵）の本体メッシュ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TSoftObjectPtr<USkeletalMesh> CharacterMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TSoftObjectPtr<USkeletalMesh> HairMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TSoftObjectPtr<USkeletalMesh> FaceMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TSoftObjectPtr<USoundBase> AttackSound;

	// そのジョブが装備する武器のメッシュ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TSoftObjectPtr<USkeletalMesh> WeaponMesh;

	// 武器の大きさ（デフォルトは 1.0, 1.0, 1.0）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	FVector WeaponScale = FVector(1.0f, 1.0f, 1.0f);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	FName WeaponSocketName = FName("hand_r_socket");

	// そのジョブが装備する武器のメッシュ (Static用：バットや剣などはこちらを使うことが多いです)
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TSoftObjectPtr<class UStaticMesh> StaticWeaponMesh;

	// ジョブごとの攻撃モーションセット（必要に応じて）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TArray<UAnimMontage*> AttackMontages;

	// ジョブが持つ特殊技（ウェポンスキル）のリスト
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TArray<FSpecialAttackData> SpecialAttacks;

	/** クリティカルヒット時の音 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "JobData")
	TSoftObjectPtr<USoundBase> CriticalSound;
};


// --- 代行者クラスの等級（数値が大きいほど上位。未登録が最下位、番外が最上位） ---
UENUM(BlueprintType)
enum class EAdventurerRank : uint8
{
	None     UMETA(DisplayName = "未登録"),
	Rank5    UMETA(DisplayName = "五等"),
	Rank4    UMETA(DisplayName = "四等"),
	Rank3    UMETA(DisplayName = "三等"),
	Rank2    UMETA(DisplayName = "二等"),
	Rank1    UMETA(DisplayName = "一等"),
	Special  UMETA(DisplayName = "特等"),
	Extra    UMETA(DisplayName = "番外")
};

// --- NPCの日替わり会話シーケンス1件分の進行記録 ---
// FCharacterStats::DailyDialogProgress の値。キーは AQuestNPCBase::DailyDialogSequenceID。
// AQuestNPCBase::TalkToNPC が読み書きし、セーブは FCharacterStats ごと丸ごと保存される
USTRUCT(BlueprintType)
struct FDailyDialogProgress
{
	GENERATED_BODY()

	// 次に表示する DailyDialogSequenceRows のインデックス（0始まり。Rows.Num()に達したら完走）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	int32 Step = 0;

	// 最後にステップを進めた時点の UMyProject1GameInstance::TotalElapsedDays。
	// -1 は「一度も進めていない」の番兵（初回の話しかけを必ず通すため）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	int32 LastAdvanceDay = -1;
};

// --- ステータス管理用の構造体 ---
USTRUCT(BlueprintType)
struct FCharacterStats
{
	GENERATED_BODY()

	// --- 追加：ログに表示するための名前 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	FString NPCName = TEXT("Monster");

	// --- 既存のステータス ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float HP = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxHP = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float STR = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float VIT = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float DEX = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AGI = 10.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float AttackPower = 20.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float DefensePower = 15.0f;

	/** 疲労デバフを適用する前の「素の攻撃力」（STR・装備・バフ等はここに積み上げる。AttackPowerはこれに疲労補正を掛けた表示・実戦闘用の値） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float BaseAttackPower = 20.0f;

	/** 疲労デバフを適用する前の「素の防御力」（VIT・装備・バフ等はここに積み上げる。DefensePowerはこれに疲労補正を掛けた表示・実戦闘用の値） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float BaseDefensePower = 15.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Stamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxStamina = 100.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Accuracy = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Evasion = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Karma = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Fame = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Favor = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Hostility = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Charm = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Alcohol = 0.0f;

	/** 欲求不満度（0～100の整数）。現状はStatusScreenへの表示のみで、将来の利用に備えた値 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats", meta = (ClampMin = "0", ClampMax = "100"))
	int32 Frustration = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Mental = 1.0f;

	// --- SP（仮称。StatusScreenのTxt_SPValueに表示する新規ステータス） ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float SP = 0.0f;

	/** ランクアップ等で恒久的に加算される分（RefreshEquipmentStatsの再計算で消えないよう、装備ボーナスとは別に保持する） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MentalBonus = 0.0f;

	/** 直近でRefreshEquipmentStatsが装備等から加算したFame/Favor/Hostility/Charm/Alcohol/SPの量（再計算時に差分だけ反映するための記録。
	    これらはアイテム消費等でも恒久的に増減する値で単純な再計算ができないため。MyStatsごとセーブされるので、ロード後の二重加算も防げる） */
	UPROPERTY()
	TMap<FName, float> AppliedEquipmentBonuses; // キー: "Fame" "Favor" "Hostility" "Charm" "Alcohol" "SP"（ETargetStatはこの構造体より後ろで定義されているためFName）

	/** 直近でRefreshEquipmentStatsが装備から加算したExtraStats量（再計算時に差分だけ戻すための記録。ExtraStatsはアイテム消費等でも永続的に増減する値なので、単純な再計算だと二重加算になってしまうため。
	    加算済みの値はExtraStats本体にセーブされるため、この記録もMyStatsごとセーブしないと、ロード・ワープ復元のたびに同じボーナスが再加算されてしまう） */
	UPROPERTY()
	TMap<FName, float> EquipmentExtraStatBonuses;

	/** 直近でRefreshEquipmentStatsが病気・ケガ／タトゥー／ピアスから加算したExtraStats量（装備分とは別の記録。理由は上記と同じ） */
	UPROPERTY()
	TMap<FName, float> SkinOverlayExtraStatBonuses;

	/** 直近でRefreshEquipmentStatsが月齢サイクルのフェーズから加算したExtraStats量（装備・肌の記録とは別。理由は上記と同じ） */
	UPROPERTY()
	TMap<FName, float> CyclePhaseExtraStatBonuses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float Energy = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxEnergy = 100.0f; // 疲労度の限界値

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float BaseEnergy = 0.0f; // 蓄積疲労度（休息してもこれ以上は回復しない値）

	// BaseEnergyのうち「シャワーでしか取れない分」（常にShowerEnergy <= BaseEnergy）。時間経過で増えるBaseEnergyのうち
	// 先にここへ溜まり（上限はAMyProject1Character::FatigueShowerCapacity）、あふれた分が睡眠で取れる分になる。
	// 睡眠はBaseEnergyをこの値までしか下げられない
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float ShowerEnergy = 0.0f;

	// --- O・Gauge（疲労とは別枠の、敵の攻撃やイベントで溜まっていくゲージ） ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float OGauge = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	float MaxOGauge = 100.0f;

	// --- 装備／タトゥー・ピアス／月齢フェーズ／消費アイテムの時限効果から合算される、
	//     疲労度・O・Gauge・移動速度の増減速度に対する％補正（+20なら1.2倍、-30なら0.7倍として使う） ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float FatigueGainRateBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float FatigueRecoveryRateBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float OGaugeGainRateBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float OGaugeRecoveryRateBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float MovementSpeedRateBonus = 0.0f;

	// --- 装備／タトゥー・ピアス／月齢フェーズ／消費アイテムの時限効果から合算される、
	//     クリティカル発生率・攻撃速度に対する％補正（+20なら1.2倍として使う） ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float CriticalRateBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float AttackSpeedRateBonus = 0.0f;

	// スタミナ自然回復速度に対する％補正（+1なら1.01倍、0.5なら1.005倍）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float StaminaRecoveryRateBonus = 0.0f;

	// --- 習得パッシブ／装備等から合算される、通常攻撃の追加回数・防御の発動率（％。100なら必ず発動） ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float DoubleAttackChanceBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float TripleAttackChanceBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float GuardChanceBonus = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|RateBonus")
	float CounterChanceBonus = 0.0f;

	// --- 予備・カスタムステータス枠 ---
	// 好きな名前（FName）と数値（float）を自由にペアにして追加できるリスト
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|Extra")
	TMap<FName, float> ExtraStats;

	// ExtraStatsの各キー（"ExStats1"等）に対応する、ログ表示専用の自由な名称。
	// キー名（ExtraStatsと同じFName）はStatusScreenWidget等が参照する識別子なので変更せず、
	// ここに表示名を登録すると増減ログにその名前が使われる（未登録ならキー名をそのまま使う）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|Extra")
	TMap<FName, FString> ExtraStatDisplayNames;


	// --- 代行者クラスの等級（ギルドNPCへの申請で昇格） ---
	// 初期値は「未登録」。代行者登録ダイアログでRequestRankUpを実行すると五等になる
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	EAdventurerRank AdventurerRank = EAdventurerRank::None;

	// --- レベル・経験値の追加 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Level = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 CurrentXP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 MaxXP = 1500; // 次のレベルまでに必要な経験値

	// --- 追加：レベルアップ判定と報酬 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	bool bCanLevelUp = false; // プレイヤーのみTrueにする

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 ExperienceReward = 50; // 敵が持っている経験値

	// --- 獲得済みのストーリーフラグや条件のリスト ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|Flags")
	TArray<FName> UnlockedFlags;

	// --- NPCの日替わり会話シーケンスの進行記録 ---
	// キー：AQuestNPCBase::DailyDialogSequenceID。値：到達ステップと最後に進めた日。
	// AQuestNPCBase::TalkToNPC が自動で読み書きするので、GrantFlag/ExcludeFlagの手管理は不要
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|Dialog")
	TMap<FName, FDailyDialogProgress> DailyDialogProgress;

	// --- NPCごとの敵対心の記録（セーブ用） ---
	// NPC個体のMyStatsはレベルを跨ぐと失われるため、AQuestNPCBase::HostileFlagを設定したNPCの敵対心だけをここへ控える。
	// キー：そのNPCのHostileFlag（NPCごとに別名なので、そのままNPCの識別子になる）。値：その時点のHostility。
	// AQuestNPCBase::OnHostilityChangedが書き込み、同フラグがRemoveFlagされるとAMyProject1Character::RemoveFlagが記録ごと消す
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats|Dialog")
	TMap<FName, float> NPCHostilityRecords;

	// 名前指定でステータス数値を取り出す（クエストの受注条件判定などで使う汎用ルックアップ）
	// 既知のステータス名で見つからなければExtraStatsにフォールバックする
	bool TryGetStatValue(FName StatName, float& OutValue) const
	{
		if (StatName == FName(TEXT("Level")))        { OutValue = (float)Level; return true; }
		if (StatName == FName(TEXT("HP")))            { OutValue = HP; return true; }
		if (StatName == FName(TEXT("MaxHP")))         { OutValue = MaxHP; return true; }
		if (StatName == FName(TEXT("STR")))           { OutValue = STR; return true; }
		if (StatName == FName(TEXT("VIT")))           { OutValue = VIT; return true; }
		if (StatName == FName(TEXT("DEX")))           { OutValue = DEX; return true; }
		if (StatName == FName(TEXT("AGI")))           { OutValue = AGI; return true; }
		if (StatName == FName(TEXT("AttackPower")))   { OutValue = AttackPower; return true; }
		if (StatName == FName(TEXT("DefensePower")))  { OutValue = DefensePower; return true; }
		if (StatName == FName(TEXT("Karma")))         { OutValue = Karma; return true; }
		if (StatName == FName(TEXT("Fame")))          { OutValue = Fame; return true; }
		if (StatName == FName(TEXT("Favor")))         { OutValue = Favor; return true; }
		if (StatName == FName(TEXT("Hostility")))     { OutValue = Hostility; return true; }
		if (StatName == FName(TEXT("Charm")))         { OutValue = Charm; return true; }
		if (StatName == FName(TEXT("Mental")))        { OutValue = Mental; return true; }
		if (StatName == FName(TEXT("SP")))            { OutValue = SP; return true; }
		if (StatName == FName(TEXT("Alcohol")))       { OutValue = Alcohol; return true; }
		if (StatName == FName(TEXT("Frustration")))   { OutValue = (float)Frustration; return true; }
		if (StatName == FName(TEXT("Energy")))        { OutValue = Energy; return true; }
		if (StatName == FName(TEXT("OGauge")))        { OutValue = OGauge; return true; }
		if (StatName == FName(TEXT("CurrentXP")))     { OutValue = (float)CurrentXP; return true; }

		if (const float* Extra = ExtraStats.Find(StatName))
		{
			OutValue = *Extra;
			return true;
		}

		return false;
	}

	// ExtraStatsのキーに対応するログ表示名を取得する（会話アクション・クエストペナルティ等のステータス増減ログで使用）
	// ExtraStatDisplayNamesに登録があればそれを、無ければキー名（FName）をそのまま返す
	FString GetExtraStatDisplayName(FName StatKey) const
	{
		if (const FString* DisplayName = ExtraStatDisplayNames.Find(StatKey))
		{
			if (!DisplayName->IsEmpty())
			{
				return *DisplayName;
			}
		}
		return StatKey.ToString();
	}

	void ClampAll()
	{
		// 1. [-100, 100] グループ（Karma、精神力、名声）
		Karma = FMath::Clamp(Karma, -100.0f, 100.0f);
		Mental = FMath::Clamp(Mental, -100.0f, 100.0f);
		Fame = FMath::Clamp(Fame, -100.0f, 100.0f);
		Frustration = FMath::Clamp(Frustration, 0, 100);

		// 2. [0, 999] グループ（その他の通常ステータス）
		// ※ 既存の変数名に合わせて、必要に応じて行を追加・コメント解除してください
		// HP     = FMath::Clamp(HP, 0.0f, 999.0f);
		// MP     = FMath::Clamp(MP, 0.0f, 999.0f);
		// Attack = FMath::Clamp(Attack, 0.0f, 999.0f);

		// 3. [0, 100] グループ（特殊ステータス：ExtraStats）
		// 既に実装されているExtraStatsのコレクション（TMapやTArrayなど）に対してループ処理を行います
		for (auto& Elem : ExtraStats)
		{
			Elem.Value = FMath::Clamp(Elem.Value, 0.0f, 100.0f);
		}

	}
};

// --- 計算結果を返す用の構造体（変更なし） ---
USTRUCT(BlueprintType)
struct FDamageResult
{
	GENERATED_BODY()

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	float DamageAmount = 0.0f;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bIsHit = false;

	UPROPERTY(BlueprintReadOnly, Category = "Combat")
	bool bIsCritical = false;
};

// アイテムの種類
UENUM(BlueprintType)
enum class EItemType : uint8
{
	Weapon      UMETA(DisplayName = "武器"),
	Armor       UMETA(DisplayName = "防具"),
	Potion      UMETA(DisplayName = "薬品（ポーション等）"),
	Food        UMETA(DisplayName = "料理"),
	Material    UMETA(DisplayName = "素材"),
	KeyItem     UMETA(DisplayName = "だいじなもの"),
	Consumable  UMETA(DisplayName = "その他消費アイテム")
};

// --- 装備スロットの定義 ---
// ※FItemData（拘束具の鍵）からも参照するため、ここで早めに定義しておく
UENUM(BlueprintType)
enum class EEquipmentSlot : uint8
{
	Hair          UMETA(DisplayName = "髪型"),
	Head          UMETA(DisplayName = "頭防具"),
	Torso         UMETA(DisplayName = "胴防具"),
	InnerUpper    UMETA(DisplayName = "上半身インナー"),
	InnerLower    UMETA(DisplayName = "下半身インナー"),
	Waist         UMETA(DisplayName = "腰装備（スカート等）"),
	Hands         UMETA(DisplayName = "手防具（手袋・小手）"),
	Legs          UMETA(DisplayName = "脚防具"),
	Feet          UMETA(DisplayName = "足防具"),
	Neck          UMETA(DisplayName = "首装備（Static）"),
	Wrist         UMETA(DisplayName = "腕輪（Static）"),
	Ankle         UMETA(DisplayName = "足輪（Static）"),
	Weapon        UMETA(DisplayName = "メイン武器"),
	Extra1        UMETA(DisplayName = "特殊枠1（ピアス等）"),
	Extra2        UMETA(DisplayName = "特殊枠2（ピアス等）"),
	Extra3        UMETA(DisplayName = "特殊枠3（ピアス等）"),
	Extra4        UMETA(DisplayName = "特殊枠4（ピアス等）"),
	Extra5        UMETA(DisplayName = "特殊枠5（ピアス等）"),
	Extra6        UMETA(DisplayName = "特殊枠6（ピアス等）"),
	Extra7        UMETA(DisplayName = "特殊枠7（ピアス等）"),
	Extra8        UMETA(DisplayName = "特殊枠8（ピアス等）"),
	Extra9        UMETA(DisplayName = "特殊枠9（ピアス等）"),
	Extra10       UMETA(DisplayName = "特殊枠10（ピアス等）"),
	Max          UMETA(Hidden)
};

//どのステータスを変化させるかの定義
UENUM(BlueprintType)
enum class ETargetStat : uint8
{
	None        UMETA(DisplayName = "なし"),
	HP          UMETA(DisplayName = "HP"),
	MP          UMETA(DisplayName = "MP"),
	STR         UMETA(DisplayName = "STR (腕力)"),
	DEX         UMETA(DisplayName = "DEX (器用さ)"),
	VIT         UMETA(DisplayName = "VIT (生命力)"),
	AGI         UMETA(DisplayName = "AGI (素早さ)"),
	Stamina     UMETA(DisplayName = "Stamina (持久力)"),
	Accuracy    UMETA(DisplayName = "命中率"),
	Evasion     UMETA(DisplayName = "回避率"),
	AttackPower UMETA(DisplayName = "攻撃力"),
	Favor       UMETA(DisplayName = "好感度 (Favor)"),
	Hostility   UMETA(DisplayName = "敵対度 (Hostility)"),
	Fame        UMETA(DisplayName = "名声 (Fame)"),
	Charm       UMETA(DisplayName = "魅力 (Charm)"),
	CustomExtraStat UMETA(DisplayName = "カスタムステータス (ExtraStats)"),
	DefensePower UMETA(DisplayName = "防御力"),
	Mental      UMETA(DisplayName = "精神力 (Mental)"),
	Alcohol     UMETA(DisplayName = "飲酒量 (Alcohol)"),
	FatigueGainRate     UMETA(DisplayName = "疲労上昇速度％ (FatigueGainRate)"),
	FatigueRecoveryRate UMETA(DisplayName = "疲労回復速度％ (FatigueRecoveryRate)"),
	OGaugeGainRate      UMETA(DisplayName = "O・Gauge上昇速度％ (OGaugeGainRate)"),
	OGaugeRecoveryRate  UMETA(DisplayName = "O・Gauge回復速度％ (OGaugeRecoveryRate)"),
	MovementSpeedRate   UMETA(DisplayName = "移動速度％ (MovementSpeedRate)"),
	SP          UMETA(DisplayName = "SP"),
	CriticalRate    UMETA(DisplayName = "クリティカル発生率％ (CriticalRate)"),
	AttackSpeedRate UMETA(DisplayName = "攻撃速度％ (AttackSpeedRate)"),
	StaminaRecoveryRate UMETA(DisplayName = "スタミナ回復速度％ (StaminaRecoveryRate)"),
	Frustration UMETA(DisplayName = "欲求不満度 (Frustration)"),
	Karma       UMETA(DisplayName = "カルマ (Karma)"),
	DoubleAttackChance  UMETA(DisplayName = "ダブルアタック発動率％ (DoubleAttackChance)"),
	TripleAttackChance  UMETA(DisplayName = "トリプルアタック発動率％ (TripleAttackChance)"),
	GuardChance         UMETA(DisplayName = "ガード発動率％ (GuardChance)"),
	CounterChance       UMETA(DisplayName = "カウンター発動率％ (CounterChance)"),
	// 会話・イベント等のStats to Changeと、その条件判定専用（アイテム効果・装備ボーナス・クエスト報酬では何も起きない）。
	// 既存データの数値を変えないよう、enumの末尾に追加している
	Fatigue             UMETA(DisplayName = "疲労度 (Fatigue)"),
	// 装備中／所持中（KeyItem）の間、妊娠抽選が行われなくなる。EffectAmountが0より大きければ有効（RefreshEquipmentStatsが集計）。
	// 既に妊娠中の場合は何も起きない。アイテム消費・会話などのStats to Changeでは何も起きない
	ConceptionPrevention UMETA(DisplayName = "妊娠無効 (ConceptionPrevention)")
};

// Stats to Changeで変化させる対象。NPCを選ぶと、会話相手であるそのNPC自身のMyStats（個体ごとのFavor/Hostility等）を書き換える
UENUM(BlueprintType)
enum class EStatTargetActor : uint8
{
	Player  UMETA(DisplayName = "プレイヤー"),
	NPC     UMETA(DisplayName = "話しかけているNPC")
};

// --- 数値ステータス条件の比較演算子 ---
UENUM(BlueprintType)
enum class EStatCompareOp : uint8
{
	GreaterOrEqual  UMETA(DisplayName = "以上"),
	LessOrEqual     UMETA(DisplayName = "以下"),
	Equal           UMETA(DisplayName = "等しい"),
	Greater         UMETA(DisplayName = "より大きい"),
	Less            UMETA(DisplayName = "より小さい")
};

// --- バフ・デバフ専用のデータ（データテーブル用） ---
USTRUCT(BlueprintType)
struct FBuffData : public FTableRowBase
{
	GENERATED_BODY()

	// 画面に表示するバフの名前（「攻撃力アップ」「毒」など）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
	FString BuffName;

	// 画面上部に並べる専用アイコン画像
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
	UTexture2D* BuffIcon = nullptr;

	// ※将来的に「毒のダメージ量」や「キラキラ光るエフェクトの色」などもここに足せます
};

USTRUCT(BlueprintType)
struct FItemEffect
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	ETargetStat TargetStat = ETargetStat::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (EditCondition = "TargetStat == ETargetStat::CustomExtraStat"))
	FName ExtraStatName;

	/** 効果量（回復なら正、ダメージなら負） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EffectAmount = 0.0f;

	/** このアイテムで上げられる上限値（0なら上限なし。既にこの値以上なら効果なし、途中までならこの値までで頭打ち） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float CapValue = 0.0f;

	/** 効果時間（ゲーム内の分。0なら即時、0より大きければリジェネやバフとして扱う想定。待機/睡眠の時間スキップでも経過する） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float EffectDuration = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
	FName BuffID;

	/** チェックを入れると、この効果が発動中でも再度アイテムを使うたびに効果が重複して乗る（例：ビールを連続で飲むとアルコール度がその都度加算される）。
	    チェックなし（デフォルト）の場合は、既に効果が発動中なら再使用しても効果なし（従来通り） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff")
	bool bAllowStacking = false;

	/** CustomExtraStat専用（効果時間が0より大きい場合のみ有効）。チェックを入れると、加算ではなく「効果中はExtraStatをEffectAmountの値に固定する」効果になる。
	    発動時に現在値がEffectAmountになり、効果中は他から加算・減算されても無視される（EffectAmountは0〜100に収める。0以下なら0に固定）。
	    効果が切れても値は元に戻らず、そのまま（固定中の値）になる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Buff", meta = (EditCondition = "TargetStat == ETargetStat::CustomExtraStat"))
	bool bLockExtraStatCeiling = false;
};

// ==========================================
// ▼ アビリティ（魔法・スキル）システム用の定義 ▼
// ==========================================

// --- アビリティの使用可能なタイミング ---
UENUM(BlueprintType)
enum class EAbilityUsageContext : uint8
{
	Anywhere      UMETA(DisplayName = "いつでも（ケアルなど）"),
	CombatOnly    UMETA(DisplayName = "戦闘中のみ（ウェポンスキルなど）"),
	FieldOnly     UMETA(DisplayName = "非戦闘時のみ（テレポなど）")
};

// --- アビリティの対象 ---
UENUM(BlueprintType)
enum class EAbilityTargetType : uint8
{
	Self          UMETA(DisplayName = "自分自身"),
	AllySingle    UMETA(DisplayName = "味方単体"),
	EnemySingle   UMETA(DisplayName = "敵単体"),
	AreaOfEffect  UMETA(DisplayName = "範囲（AoE）")
};

// --- ガード／カウンターが対抗できる攻撃の範囲（数値が大きいほど広い）。
//     攻撃側の種別を表す時も同じ並びを使う（通常攻撃=0／特殊技=1／アビリティ攻撃=2）---
UENUM(BlueprintType)
enum class EAbilityDefenseScope : uint8
{
	NormalAttackOnly   UMETA(DisplayName = "通常攻撃のみ"),
	PlusSpecialAttack  UMETA(DisplayName = "通常攻撃＋特殊技"),
	PlusAbilityAttack  UMETA(DisplayName = "通常攻撃＋特殊技＋アビリティ攻撃")
};

// --- 手動発動アビリティが数秒間とる構え ---
UENUM(BlueprintType)
enum class EAbilityStance : uint8
{
	None     UMETA(DisplayName = "なし"),
	Guard    UMETA(DisplayName = "ガード（受けるダメージを0にする）"),
	Counter  UMETA(DisplayName = "カウンター（攻撃を無効にして必中で反撃）")
};

// --- アビリティの設計図（データテーブルの1行分） ---
USTRUCT(BlueprintType)
struct FAbilityData : public FTableRowBase
{
	GENERATED_BODY()

	// アビリティの名前
	UPROPERTY(EditAnywhere, BlueprintReadWrite)

	FString AbilityName;

	// 説明文
	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (MultiLine = true))
	FText Description;

	// アイコン画像
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	class UTexture2D* Icon = nullptr;

	// --- 発動条件 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	EAbilityUsageContext UsageContext = EAbilityUsageContext::Anywhere;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	EAbilityTargetType TargetType = EAbilityTargetType::EnemySingle;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Condition")
	float AbilityRange = 150.0f;

	// =========================================================
	// 攻撃アビリティ専用のパラメータ
	// =========================================================
	/** このアビリティが直接ダメージを与える「攻撃技」かどうか */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage")
	bool bIsAttackAbility = false;

	/** 基本ダメージ（D値） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (EditCondition = "bIsAttackAbility"))
	float BaseDamage = 10.0f;

	/** 攻撃回数（ヒット数） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (EditCondition = "bIsAttackAbility", ClampMin = "1"))
	int32 HitCount = 1;

	/** クリティカル発生率（％） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Damage", meta = (EditCondition = "bIsAttackAbility"))
	float CriticalRate = 5.0f;
	// =========================================================

	// --- 消費コスト ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cost")
	float CostStamina = 0.0f;

	// ウェポンスキルなどに使用するTP（タクティカルポイント）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cost")
	int32 CostTP = 0;

	// --- 時間管理 ---
	// 詠唱にかかる時間（秒）。0なら即時発動（ウェポンスキルなど）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time")
	float CastTime = 2.0f;

	// 次に使えるようになるまでのクールタイム（秒）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time")
	float RecastTime = 10.0f;

	// --- 演出と効果 ---
	// 詠唱中にループ再生するモーション（魔法陣を出すなど）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	class UAnimMontage* CastMontage = nullptr;

	// 発動した瞬間に再生するモーション（剣を振り下ろす、杖を掲げるなど）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual")
	class UAnimMontage* ExecuteMontage = nullptr;

	// 詠唱中に発生するエフェクト（足元の魔法陣やオーラなど。今回は枠だけ用意）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Effect")
	TSoftObjectPtr<class UNiagaraSystem> CastEffect;

	// 発動時（ダメージ発生時）に対象に発生するエフェクト（爆発や斬撃など）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Visual|Effect")
	TSoftObjectPtr<class UNiagaraSystem> ExecuteEffect;

	// 既存のアイテム効果（FItemEffect）の仕組みを完全に使い回して、何が起きるかを定義します
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Effect")
	TArray<FItemEffect> Effects;

	// --- 習得 ---
	// プレイヤーがこのレベルに達すると自動で習得する。0ならレベルアップでは習得しない（クエスト報酬などで習得させる）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Learn", meta = (ClampMin = "0"))
	int32 LearnLevel = 0;

	// --- パッシブ ---
	/** チェックすると「パッシブ」になる。習得している間ずっとEffectsの補正が自動で乗り、ホットバーには割り当てられない（発動操作も不要）。
	    ダブル／トリプルアタック・ガード・カウンターは、EffectsにETargetStatの該当項目（発動率％をEffectAmountに入れる）を入れて作る。
	    同じ項目を持つパッシブを複数習得している場合、発動率は合算される */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passive")
	bool bIsPassive = false;

	/** ガード／カウンターが対抗できる攻撃の範囲。パッシブのEffectsにGuardChance／CounterChanceがある時、または下のStanceを使う時に意味を持つ
	    （パッシブを複数習得している場合は、その項目を持つものの中で最も広い範囲が使われる） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Passive")
	EAbilityDefenseScope DefenseScope = EAbilityDefenseScope::NormalAttackOnly;

	// --- 手動発動の構え（パッシブではない通常アビリティ用。TargetTypeは「自分自身」にする） ---
	/** 発動すると、StanceDuration秒の間ガード／カウンターが必ず発動する構えをとる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stance")
	EAbilityStance Stance = EAbilityStance::None;

	/** 構えを保つ時間（現実の秒） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stance", meta = (EditCondition = "Stance != EAbilityStance::None", ClampMin = "0.1"))
	float StanceDuration = 5.0f;

	/** 構え中に画面へ出すバフアイコンのBuffID（DT_Buffsの行名。空欄ならアイコンなし） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stance", meta = (EditCondition = "Stance != EAbilityStance::None"))
	FName StanceBuffID;
};

// 食品由来のバフの区分（食べ物は同時に1つまで、飲み物はアイコンを1つに統合するための判別用）
UENUM(BlueprintType)
enum class EFoodBuffKind : uint8
{
	None   UMETA(DisplayName = "食品以外"),
	Meal   UMETA(DisplayName = "食べ物"),
	Drink  UMETA(DisplayName = "飲み物")
};

// --- アクティブなバフ・デバフを管理する構造体 ---
USTRUCT(BlueprintType)
struct FActiveBuff
{
	GENERATED_BODY()

	// 食品由来のバフかどうか（食べ物の同時摂取制限・飲み物のアイコン統合に使う）
	UPROPERTY(BlueprintReadOnly, Category = "Buff")
	EFoodBuffKind FoodKind = EFoodBuffKind::None;

	// バフの名前（"プロテス" など。解除時の検索用にも使います）
	UPROPERTY(BlueprintReadOnly, Category = "Buff")
	FString BuffName;

	// 画面に表示するアイコン画像
	UPROPERTY(BlueprintReadOnly, Category = "Buff")
	UTexture2D* BuffIcon = nullptr;

	// このバフが切れる時刻（ゲーム内の累計分。TotalElapsedDays*1440 + CurrentTimeInMinutes 基準。-1なら期限なし）
	UPROPERTY(BlueprintReadOnly, Category = "Buff")
	float ExpirationTime = 0.0f;

	// このバフが「何回目の使用で発動したか」を区別するID（重複可アイテムを連続使用した際に、
	// 期限切れになった使用分の効果・アイコンだけを正しく取り除くために使う）
	UPROPERTY(BlueprintReadOnly, Category = "Buff")
	int32 StackID = 0;
};

// 時限バフの期限切れ待ち1件分（保存対象外。別マップへのワープ時のみGameInstanceへ預けて新しいキャラクターへ引き継ぐ）
// ※UObject参照を持たないリフレクション無しの構造体
struct FPendingBuffExpiry
{
	FString ItemName;
	TArray<FItemEffect> Effects;
	int32 StackID = 0;
	/** 期限切れになるゲーム内累計分（TotalElapsedDays*1440 + CurrentTimeInMinutes 基準） */
	double ExpireAtMinute = 0.0;
};


// アイテムの基本データ（データテーブルの1行分）
USTRUCT(BlueprintType)
struct FItemData : public FTableRowBase
{
	GENERATED_BODY() // これが構造体の先頭に必要です

public:
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FString Name;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, meta = (MultiLine = true))
	FText Description;

	// 落とすアイテムのID（FItemDataの行名）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	FName ItemID;

	// ドロップする確率（%）
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	float DropRate = 5.0f;

	// 落とす個数
	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Quantity = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	UTexture2D* Icon;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	EItemType ItemType;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Requirements", meta = (ClampMin = "1"))
	int32 ItemLevel = 1;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 Price = 100;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 SellPrice = 10;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	int32 MaxStack = 99;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsRare = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite)
	bool bIsEx = false;

	/** trueにすると「非合法アイテム」扱い。非合法の売買を許可していない店では購入も買取もできなくなる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bIsIllegal = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Effect")
	TArray<FItemEffect> Effects;
		
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bConsumeOnUse = true;

	// falseの場合、UseItem()で効果を発動させず「使用できない」ログのみ出す
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bCanUse = true;

	/** trueなら飲み物扱い。食べ物（ItemTypeがFoodでfalse）は効果が切れるまで次を食べられないが、飲み物はこの制限の対象外で、バフアイコンも1つに統合される */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item")
	bool bIsDrink = false;

	// --- 拘束具・呪物の「鍵」設定（UseItem()で装備ロックを解除する） ---
	// ※このアイテムはItemTypeがConsumable/Potion/Foodのいずれかである必要がある（UseItem()の使用可否ゲート）

	/** trueにすると、このアイテムの使用で装備ロック（FEquipmentData::bCannotUnequipManually）を解除する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|RestraintKey")
	bool bUnlocksRestraint = false;

	/** trueなら万能鍵：装備中のロック装備をすべて解除する。falseならRestraintUnlockSlotの1スロットのみ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|RestraintKey", meta = (EditCondition = "bUnlocksRestraint"))
	bool bRestraintUnlockAnySlot = false;

	/** この鍵が解除できる装備スロット（bRestraintUnlockAnySlot=falseのときのみ使用） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|RestraintKey", meta = (EditCondition = "bUnlocksRestraint && !bRestraintUnlockAnySlot"))
	EEquipmentSlot RestraintUnlockSlot = EEquipmentSlot::Hands;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item|Audio")
	TSoftObjectPtr<USoundBase> UseSound;
	
};

// 3. インベントリ用：カバンの中身（スロット）
USTRUCT(BlueprintType)
struct FInventorySlot
{
	GENERATED_BODY()

	// どのアイテムか？（データテーブルの行名）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	FName ItemID;

	// 何個持っているか？
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Inventory")
	int32 Quantity;
};

// 没収（EDialogActionType::ConfiscateBelongings）の条件1件分。DT_ConfiscationProfilesの1行。
// 行名がActionPayloadに入れるProfileIDになる。UConfiscationComponent::ProfileDataTableにこのテーブルを設定すること
USTRUCT(BlueprintType)
struct FConfiscationProfile : public FTableRowBase
{
	GENERATED_BODY()

	/** 没収品の保管先ID。同じIDを返却アクション（ReturnBelongings）や箱のアクションに指定すると返却される。空欄ならこの行名をIDとして使う */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Confiscation")
	FName StashID;

	/** 没収後に着せる服（DT_Equipmentsの行名。囚人服など）。DT_Itemsにも同じ行名が必要（装備品の規約）。
	 *  服自体を外せなくしたい場合は、DT_Equipments側でbCannotUnequipManuallyを付けておく */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Confiscation")
	TArray<FName> OutfitRowNames;

	/** 没収しない装備スロット。既定は髪型とピアス（Extra1〜10） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Confiscation")
	TArray<EEquipmentSlot> SlotsToKeep = { EEquipmentSlot::Hair, EEquipmentSlot::Extra1, EEquipmentSlot::Extra2, EEquipmentSlot::Extra3, EEquipmentSlot::Extra4, EEquipmentSlot::Extra5, EEquipmentSlot::Extra6, EEquipmentSlot::Extra7, EEquipmentSlot::Extra8, EEquipmentSlot::Extra9, EEquipmentSlot::Extra10 };

	/** trueなら、自力で外せないロック装備（拘束具など）も没収する。falseならロック装備は着けたままにし、そのスロットには服を着せない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Confiscation")
	bool bConfiscateLockedEquipment = true;

	/** trueなら、だいじなもの（ItemTypeがKeyItem）は没収しない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Confiscation")
	bool bKeepKeyItems = true;

	/** trueなら、EXアイテム（FItemData::bIsEx）は没収しない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Confiscation")
	bool bKeepExItems = true;

	/** 上記の種別とは別に、個別に没収しないアイテム（DT_Itemsの行名） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Confiscation")
	TArray<FName> KeepItemIDs;

	/** 所持金のうち没収する割合（0.0〜1.0）。1.0で全額、0.0で没収しない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Confiscation", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float GilConfiscateRatio = 1.0f;

	/** trueなら返却時に着せていた服を脱がせ（カバンからも消す）、没収時に着ていた装備を着せ直す。
	 *  falseなら持ち物をカバンに戻すだけで、服はそのまま（着替えは自分でする） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Confiscation")
	bool bReEquipOnReturn = true;
};

// 没収されて保管中の持ち物（StashIDごと）。UConfiscationComponent::Stashesに入り、セーブ/レベル移動で保持される
USTRUCT(BlueprintType)
struct FConfiscatedStash
{
	GENERATED_BODY()

	/** 没収されたアイテム（まだ返却できていない分） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Confiscation")
	TArray<FInventorySlot> Items;

	/** 没収時に着ていた装備（スロット→DT_Equipmentsの行名）。返却時の着せ直し用 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Confiscation")
	TMap<EEquipmentSlot, FName> Equipment;

	/** 没収された所持金 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Confiscation")
	int32 Gil = 0;

	/** 没収時に着せた服（DT_Equipmentsの行名）。返却時に脱がせる */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Confiscation")
	TArray<FName> OutfitRowNames;

	/** FConfiscationProfile::bReEquipOnReturnを没収時に写したもの */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Confiscation")
	bool bReEquipOnReturn = true;
};

// --- 会話アクションの種類 ---
UENUM(BlueprintType)
enum class EDialogActionType : uint8
{
	None            UMETA(DisplayName = "何もしない（次の会話へ）"),
	AcceptQuest     UMETA(DisplayName = "クエストを受注する"),
	ReportQuest     UMETA(DisplayName = "クエストを報告する"),
	CancelQuest     UMETA(DisplayName = "クエストを放棄する（あきらめる）"),
	// ActionPayloadの書き方（クエストID＝DT_QuestDataの行名、会話ID＝そのクエストのRequiredTalkNPCIDsに入れた名前）
	// ・クエストIDだけ（例：30_0012）… 会話相手のTagで判定する
	// ・クエストID:会話ID（例：30_0012:30_0012A）… 相手がいなくても会話IDと話した扱い。コロンは半角
	TalkProgress    UMETA(DisplayName = "会話クエストの進捗を進める（このNPCと話した）"),
	ChangeStat      UMETA(DisplayName = "ステータスを変化させる"),
	AddItem         UMETA(DisplayName = "アイテムを渡す（インベントリに追加）"),
	AddFlag         UMETA(DisplayName = "フラグを獲得する"),
	RemoveFlag      UMETA(DisplayName = "フラグを消去する"),
	Warp            UMETA(DisplayName = "ワープを実行する"),
	Close           UMETA(DisplayName = "会話を終了する"),
	AddSkinOverlay     UMETA(DisplayName = "タトゥーを強制追加（ActionPayload=DT_TattooOverlayの行名）"),
	RemoveSkinOverlay  UMETA(DisplayName = "タトゥーを強制削除（ActionPayload=DT_TattooOverlayの行名）"),
	// ActionPayloadにDT_Equipments（EquipmentDataTable）の行名を入れる。プレイヤー自身（OwnerActor）に装備させる。
	// 既に同じスロットへ何か装備していればEquipItem()の仕様通り上書きする
	EquipEquipment     UMETA(DisplayName = "装備を着せる（ActionPayload=DT_Equipmentsの行名）"),
	// ActionPayloadにEEquipmentSlotの行名（例："Torso"）を入れる。プレイヤー自身（OwnerActor）の装備を、
	// ロック（bCannotUnequipManually）の有無に関わらず強制的に外し、インベントリへ戻す
	UnequipEquipment   UMETA(DisplayName = "装備を外す（ActionPayload=EEquipmentSlotの行名）"),
	// ActionPayloadに設定先のEAdventurerRank行名（例："Rank4"）を入れる。条件判定はせず直接その等級に設定する
	RequestRankUp      UMETA(DisplayName = "代行者等級を設定する（ActionPayload=等級名）"),
	// AddItemと対。ItemID/ItemAmountで指定したアイテムをプレイヤーのインベントリから削除する
	RemoveItem      UMETA(DisplayName = "アイテムを奪う（インベントリから削除）"),
	// ActionPayloadに渡す金額（￥）を数値の文字列で入れる（例："500"）。プレイヤーの所持金に加算する（報酬の前金など）
	AddGil          UMETA(DisplayName = "お金を渡す（ActionPayload=金額）"),
	// AddGilと対。ActionPayloadに渡す金額（￥）を数値の文字列で入れる。プレイヤーの所持金から減らす（盗まれる等）。
	// 実際の所持金より多い額を指定した場合は、持っている分だけが減る（マイナスにはならない）
	RemoveGil       UMETA(DisplayName = "お金を奪う（ActionPayload=金額）"),
	// ActionPayloadにEventDistributorComponentのEventPoolID（DT_EventPoolsの行名）を入れる。
	// 話しかけている相手（CurrentNPC）のUEventDistributorComponentを探して抽選を開始する
	// （ActionPayloadが空欄なら、そのコンポーネント自身が持つEventPoolIDにフォールバックする）
	TriggerEvent    UMETA(DisplayName = "イベント抽選を開始する（ActionPayload=EventPoolID）"),
	// ActionPayloadにDT_AnimEventsの行名（AnimEventID）を入れる。イベント抽選・ワープを一切経由せず、
	// その場でUMyProject1GameInstance::PlayAnimSequenceEventを直接呼ぶ。話しかけている相手（CurrentNPC）が
	// FAnimEventStep::PlayTarget=NPC時の再生対象になる
	PlayAnimSequence UMETA(DisplayName = "アニメーションシーケンスを再生する（ActionPayload=AnimEventID）"),
	// ActionPayloadにDT_AnimSequencesの行名を直接入れる。DT_AnimEvents・Tag抽選・BGM切替・暗転演出を一切経由せず、
	// その場でUMyProject1GameInstance::PlayAnimSequenceRowDirectを直接呼ぶ。行のExtraPairingsも同時に再生されるため、
	// Player/NPCのMeshLocationOffset/MeshRotationOffsetと、追加参加者のSpawnRelativeLocation/Rotationを
	// まとめて確認する調整用途を想定している
	PlayAnimSequenceRow UMETA(DisplayName = "アニメーション1行を直接再生する（調整確認用。ActionPayload=DT_AnimSequencesの行名）"),
	// エリアChangeと同じ暗転（OnWarpFadeOutRequested）を挟み、画面が真っ暗になった状態でFadeNarrationTextを
	// ナレーション表示する。既存の逐次表示システム（改行区切り・クリック/決定入力で1行ずつ送る）をそのまま使い、
	// 全行読み終えると明転→NextDialogIDへ継続する（NextDialogIDが空なら会話を終了する）
	ShowTextDuringFade UMETA(DisplayName = "暗転中にセリフを表示する（ActionPayload未使用。FadeNarrationTextを使用）"),
	// RemoveGilと同じ処理（ActionPayloadに金額を入れ、プレイヤーの所持金から減らす）だが、
	// 盗まれたのではなく料金の支払いなので、ログは「○○￥ 支払った！」と表示する
	PayGil          UMETA(DisplayName = "お金を支払う（ActionPayload=金額）"),
	// プレイヤーの蓄積疲労度(BaseEnergy)をシャワーで回復する。睡眠ではBaseEnergyのうちShowerEnergy分より下には回復できないが、
	// これはその分（ShowerEnergy）を取れる。ActionPayloadに回復量を数値で入れる（空欄なら溜まっている分を全て取る）
	Shower          UMETA(DisplayName = "シャワーで疲労を回復する（ActionPayload=回復量。空欄で全回復）"),
	// ItemID/ItemAmountで指定したアイテムを、プレイヤーのインベントリから使用する（UInventoryComponent::UseItemと同じ。
	// 効果が発動し1個消費される。所持していない・使用不可のアイテムは何も起きない）
	UseItem         UMETA(DisplayName = "アイテムを使用する（ItemID/ItemAmountを使用）"),
	// UseItemと同じ使用可否判定・効果発動を、プレイヤーの所持の有無に関係なく行う。
	// インベントリの個数は確認せず、消費もしない（所持していても減らない）。ItemID/ItemAmountを使用
	UseItemFree     UMETA(DisplayName = "アイテムを使用する（所持不問・消費なし。ItemID/ItemAmountを使用）"),
	// ActionPayloadにDT_ConfiscationProfiles（UConfiscationComponent::ProfileDataTable）の行名を入れる。
	// プレイヤーの装備とカバンの中身（だいじなもの等を除く）を没収して保管し、行に指定された服（囚人服など）を着せる
	ConfiscateBelongings UMETA(DisplayName = "持ち物を没収して着替えさせる（ActionPayload=DT_ConfiscationProfilesの行名）"),
	// ActionPayloadに保管先ID（FConfiscationProfile::StashID）を入れる。没収した持ち物をカバンへ戻す。
	// 空欄なら保管中のすべてを返却する。カバンに入り切らない分は保管されたまま残る
	ReturnBelongings UMETA(DisplayName = "没収した持ち物を返却する（ActionPayload=保管先ID。空欄で全て）"),
	// AddSkinOverlay/RemoveSkinOverlay（タトゥー用）の傷跡版。ActionPayloadにDT_ScarOverlayの行名を入れる。
	// 既存データの数値を変えないよう、enumの末尾に追加している
	AddScarOverlay     UMETA(DisplayName = "傷跡を強制追加（ActionPayload=DT_ScarOverlayの行名）"),
	RemoveScarOverlay  UMETA(DisplayName = "傷跡を強制削除（ActionPayload=DT_ScarOverlayの行名）"),
		// イベント（DT_EventDefinitionsのSuccessActions/FailureActions）専用。ActionPayloadにGameInstanceのDialogDataTable
		// （DT_Dialogs）の行名を入れる。イベント終了後、戻り先への移動と明転が終わってからプレイヤーの会話として始める。
		// 会話内のActionTypeに指定しても何も起きない（会話を続けるにはNextDialogIDを使う）
		StartDialog        UMETA(DisplayName = "会話を始める（イベント専用。ActionPayload=DT_Dialogsの行名）"),
	// ActionPayloadにDT_QuestDataのQuestIDを入れる。進行中（または報告待ち）のクエストを、目的を達成していなくても
	// その場で強制的にクリアし、報告完了と同じ報酬付与・完了処理まで行う（NPCやItemPointがいない会話・イベントからの脱出成功など用）。
	// 受注していない・既にクリア済みのクエストには何も起きない
	ClearQuest         UMETA(DisplayName = "クエストを強制クリアする（ActionPayload=QuestID）"),
	// ActionPayloadに進める時間数（ゲーム内の「時間」。例："1"で1時間）を入れる。待機メニューと同じく暗転を挟んで時計を進め、
	// 疲労・欲求不満などの経過分もまとめて反映する（UMyProject1GameInstance::RequestFadeThenAdvanceTime）
	SkipTime           UMETA(DisplayName = "時間をスキップする（ActionPayload=進める時間数）"),
	// ActionPayloadに獲得させる経験値を数値の文字列で入れる（例："100"）。プレイヤー自身（OwnerActor）に
	// AMyProject1Character::AddExperienceで加算する（ログ表示とレベルアップ処理もそちらが行う）。
	// 選択肢（FDialogChoice）のActionTypeや追加アクションに指定すれば、選んだ内容に応じた経験値を渡せる
	AddExperience      UMETA(DisplayName = "経験値を渡す（ActionPayload=経験値）"),
	// ActionPayloadにAQuestNPCBase::DailyDialogSequenceIDを入れる。そのIDの日替わり会話シーケンスを1歩進める（Step++のみ。
	// 日付は記録しない）。他のNPCの会話・イベント・ItemPointなど、どこからでも進められる。
	// 対象NPCのbDailyDialogSequenceAdvanceByActionOnlyをtrueにして使う想定（日付で進むNPCに使うと日付に関係なく1歩進む）
	AdvanceDailySequence UMETA(DisplayName = "日替わり会話シーケンスを進める（ActionPayload=DailyDialogSequenceID）"),
	// UnequipEquipmentのレベル判定つき版（裏解錠屋など）。ActionPayloadにEEquipmentSlotの行名（例："Neck"）を入れる。
	// 話しかけているNPC（AQuestNPCBase::RestraintUnlockLevel）の技術レベルが、その装備のFEquipmentData::UnlockLevel以上の時だけ
	// 外してインベントリへ戻す。足りなければ外さず「解除できそうにない」ログを出す。料金は取らない（PayGilを併用する）。
	// 話しかけているNPCがいない場面（イベント等）や、AQuestNPCBaseでない相手では何もしない。
	// 既存データの数値を変えないよう、enumの末尾に追加している
	UnlockRestraint  UMETA(DisplayName = "ロック装備を解除する（NPCの技術レベル判定つき。ActionPayload=EEquipmentSlotの行名）")
};

// イベント成立時／失敗時／会話の追加アクションとして実行する1アクション分のデータ（FDialogChoiceのアクション部分の簡易版）。
// ActionTypeはEDialogActionTypeをそのまま流用し、実行はUGameplayActionLibrary::ExecuteAction/ApplyStatChangeが
// DialogComponentと共通で行う
USTRUCT(BlueprintType)
struct FEventAction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	EDialogActionType ActionType = EDialogActionType::None;

	// アクションの引数（QuestIDの文字列やフラグ名など）。
	// 会話クエストの進捗は「QuestID」なら相手のTagで判定、「QuestID:会話ID」（半角コロン）なら相手なしで会話IDと話した扱い
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FString ActionPayload;

	// ActionType=AddItem/RemoveItem/UseItem時に対象となるアイテムの行名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "ActionType == EDialogActionType::AddItem || ActionType == EDialogActionType::RemoveItem || ActionType == EDialogActionType::UseItem || ActionType == EDialogActionType::UseItemFree"))
	FName ItemID;

	// ActionType=AddItem/RemoveItem/UseItem時の個数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "ActionType == EDialogActionType::AddItem || ActionType == EDialogActionType::RemoveItem || ActionType == EDialogActionType::UseItem || ActionType == EDialogActionType::UseItemFree", ClampMin = "1"))
	int32 ItemAmount = 1;

	// ActionTypeとは独立して、併用できるステータス変化（FDialogChoiceのStatToChangeと同じ扱い）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	ETargetStat StatToChange = ETargetStat::None;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "StatToChange != ETargetStat::None"))
	EStatTargetActor StatTargetActor = EStatTargetActor::Player;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "StatToChange == ETargetStat::CustomExtraStat"))
	FName ExtraStatName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	float StatChangeAmount = 0.0f;
};

// --- 選択肢1つ分のデータ ---
USTRUCT(BlueprintType)
struct FDialogChoice
{
	GENERATED_BODY()

	// 選択肢のテキスト（「わかった！」「断る」など）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FString ChoiceText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Condition")
	EDialogChoiceColor ChoiceColor = EDialogChoiceColor::White;

	// チェックを入れた時だけ、下のRequiredStat系の条件でこの選択肢の選択可否を制御する（従来のRequiredMental固定仕様を汎用化したもの）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Condition")
	bool bUseStatCondition = false;

	// 条件判定に使うステータスの種類
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Condition", meta = (EditCondition = "bUseStatCondition"))
	ETargetStat RequiredStat = ETargetStat::Mental;

	// RequiredStat=CustomExtraStat時のみ使用する、ExtraStatsのキー名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Condition", meta = (EditCondition = "bUseStatCondition && RequiredStat == ETargetStat::CustomExtraStat"))
	FName RequiredStatExtraName;

	// 判定対象。プレイヤー自身か、話しかけているNPC自身か
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Condition", meta = (EditCondition = "bUseStatCondition"))
	EStatTargetActor RequiredStatTargetActor = EStatTargetActor::Player;

	// RequiredStatValueとの比較方法（以上／以下／等しい／より大きい／より小さい）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Condition", meta = (EditCondition = "bUseStatCondition"))
	EStatCompareOp RequiredStatCompareOp = EStatCompareOp::GreaterOrEqual;

	// 比較対象の数値
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Condition", meta = (EditCondition = "bUseStatCondition"))
	float RequiredStatValue = 0.0f;

	// 必須フラグ（空欄ならフラグ不要。文字が入っていれば、そのフラグを持っている時だけ選べる）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Condition")
	FName RequiredFlag;

	// 必要所持金（￥）。0なら条件なし。プレイヤーの所持金がこの額に満たない間は、この選択肢を選べない
	// （支払い自体はActionType=PayGilで行う。この値は選択可否の判定にだけ使う）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Condition", meta = (ClampMin = "0"))
	int32 RequiredGil = 0;

	// 選んだ時に何をするか
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	EDialogActionType ActionType = EDialogActionType::None;

	// アクションの引数（QuestIDの文字列や、好感度の増減数値など）。
	// 会話クエストの進捗は「QuestID」なら相手のTagで判定、「QuestID:会話ID」（半角コロン）なら相手なしで会話IDと話した扱い
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FString ActionPayload;

	// ActionType=PlayAnimSequenceRow時、ActionPayloadで指定したDT_AnimSequences行のMontageを
	// Player/NPCどちらで再生するか（既存のFAnimEventStep::PlayTargetと同じ意味）。
	// 行のExtraPairingsは、このPlayTargetの設定に関わらず常に同時に再生される
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (EditCondition = "ActionType == EDialogActionType::PlayAnimSequenceRow"))
	EStatTargetActor AnimSequenceRowPlayTarget = EStatTargetActor::Player;

	// ActionType=PlayAnimSequence時、または ActionType=TriggerEvent経由で抽選されたDT_EventDefinitions行が
	// ClearCondition=AnimationSequenceでAnimEventIDを再生する場合、そのStepsが再生中にスポーンするExtra参加者
	// （FAnimSequenceEntry::ExtraPairings）のメッシュを、DT_AnimSequences側のPairing.Meshの代わりにこれで差し替える
	// （未設定ならDT_AnimSequences側の設定のまま。FDialogData::AnimSequenceNPCMeshOverride参照）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (EditCondition = "ActionType == EDialogActionType::PlayAnimSequence || ActionType == EDialogActionType::TriggerEvent"))
	TSoftObjectPtr<class USkeletalMesh> AnimSequenceNPCMeshOverride;

	// trueにすると、このAnimEvent再生中だけ話しかけている相手（CurrentNPC）自身を非表示にする。
	// ExtraPairingsでスポーンするAAnimEventActorが話しかけた相手と同じ見た目を演じる演出（喧嘩・変身等）で、
	// フィールドに立っている本体と重なって「分身」に見えるのを防ぐ用途。再生完了・強制終了のどちらでも
	// 自動的に再表示する（UMyProject1GameInstance::PlayAnimSequenceEvent参照）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (EditCondition = "ActionType == EDialogActionType::PlayAnimSequence || ActionType == EDialogActionType::TriggerEvent"))
	bool bHideTalkingNPCDuringAnimEvent = false;

	// ActionType=AddItem/RemoveItem/UseItem時に対象となるアイテムの行名（DT_ItemData等の行名）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (EditCondition = "ActionType == EDialogActionType::AddItem || ActionType == EDialogActionType::RemoveItem || ActionType == EDialogActionType::UseItem || ActionType == EDialogActionType::UseItemFree"))
	FName ItemID;

	// ActionType=AddItem/RemoveItem/UseItem時の個数（常に正の値。奪う場合もRemoveItem側で減算する）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (EditCondition = "ActionType == EDialogActionType::AddItem || ActionType == EDialogActionType::RemoveItem || ActionType == EDialogActionType::UseItem || ActionType == EDialogActionType::UseItemFree", ClampMin = "1"))
	int32 ItemAmount = 1;

	// ActionTypeとは別に、続けて実行する追加アクション（上から順に実行）。ActionType=ShowTextDuringFadeの場合は
	// 画面が真っ暗になった瞬間（ナレーション表示の開始時）に実行する。それ以外はActionTypeの直後に実行する。
	// TriggerEvent/Close/ShowTextDuringFadeは追加アクションでは動作しない（ActionType側で指定すること）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	TArray<FEventAction> AdditionalActions;

	// 空欄でなければ、ActionTypeが何であっても（TalkProgressなどと併用でも）このフラグを追加で獲得する
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FName GrantFlag;

	// trueにすると、GrantFlagの付与をエリアChangeと同じ暗転（フェード）を挟んでから行う
	// （NPCの表示切替などを、フラグが立った瞬間の一瞬のポップではなく暗転の裏で行いたい時に使う。GrantFlagが空欄なら意味を持たない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	bool bFadeOnGrantFlag = false;

	// 空欄でなければ、ActionTypeが何であっても（Warpなどと併用でも）このフラグを消去する
	// （例：バイトを終了してワープで部屋を出る選択肢に、開始時に立てたフラグの消去をここで併用させる）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FName RemoveFlag;

	// trueにすると、RemoveFlagの消去をエリアChangeと同じ暗転（フェード）を挟んでから行う。
	// ActionType=Warpと併用時は、Warp自身の暗転に相乗りして同じ真っ暗タイミングで消去される（二重に暗転しない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	bool bFadeOnRemoveFlag = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	ETargetStat StatToChange = ETargetStat::None;

	// StatToChangeで選んだステータスを、プレイヤー自身と話しかけているNPCのどちらで変化させるか
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (EditCondition = "StatToChange != ETargetStat::None"))
	EStatTargetActor StatTargetActor = EStatTargetActor::Player;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (EditCondition = "StatToChange == ETargetStat::CustomExtraStat"))
	FName ExtraStatName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	float StatChangeAmount = 0.0f;

	// trueにすると、ActionTypeが何であってもこの選択肢を選んだ時にAQuestNPCBaseの日替わり会話シーケンスを1歩進める。
	// 「はい/いいえ」のような分岐で、実際にステップを完了したと判断できる方にだけチェックを入れる用途
	// （いいえ側はfalseのままにしておけば、次に話しかけた時に同じ行がもう一度出る）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	bool bAdvanceDailySequence = false;

	// 次に飛ぶ会話のID（会話を続ける場合）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FName NextDialogID;

	// ActionType=ShowTextDuringFade時、暗転して画面が真っ暗になった後に表示するナレーションテキスト。
	// 改行で複数ページに分割され、通常の会話と同じくクリック/決定入力で1行ずつ読み進める。
	// 全行読み終えると明転し、NextDialogIDで指定した会話へ続く
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (EditCondition = "ActionType == EDialogActionType::ShowTextDuringFade", MultiLine = true))
	FText FadeNarrationText;
};

// --- 会話全体のデータ（データテーブル用） ---
USTRUCT(BlueprintType)
struct FDialogData : public FTableRowBase
{
	GENERATED_BODY()

	// 誰が喋っているか（空欄ならNPCの名前を使う想定）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FString SpeakerName;

	// セリフ本文
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog", meta = (MultiLine = true))
	FText DialogText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Audio")
	class USoundBase* DialogSE = nullptr;

	// 再生するボイス音声
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Audio")
	class USoundBase* DialogVoice = nullptr;

	// 再生するモーション（頷く、怒るなど）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Animation")
	class UAnimMontage* DialogEmote = nullptr;

	// ActionType=PlayAnimSequence時、または ActionType=TriggerEvent経由で抽選されたDT_EventDefinitions行が
	// ClearCondition=AnimationSequenceでAnimEventIDを再生する場合、そのStepsが再生中にスポーンするExtra参加者
	// （FAnimSequenceEntry::ExtraPairings）のメッシュを、DT_AnimSequences側のPairing.Meshの代わりにこれで差し替える
	// （未設定ならDT_AnimSequences側の設定のまま）。話しかけている相手（NPC）自身のメッシュには影響しない。
	// 同じDT_AnimEvents/EventPoolを複数種のNPC見た目で使い回したい場合に使う
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Animation", meta = (EditCondition = "ActionType == EDialogActionType::PlayAnimSequence || ActionType == EDialogActionType::TriggerEvent"))
	TSoftObjectPtr<class USkeletalMesh> AnimSequenceNPCMeshOverride;

	// trueにすると、このAnimEvent再生中だけ話しかけている相手（NPC）自身を非表示にする
	// （FDialogChoice::bHideTalkingNPCDuringAnimEvent参照）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Animation", meta = (EditCondition = "ActionType == EDialogActionType::PlayAnimSequence || ActionType == EDialogActionType::TriggerEvent"))
	bool bHideTalkingNPCDuringAnimEvent = false;

	// このセリフの表示開始と同時に再生を始める、DT_AnimEventsの行名（AnimEventID）。尋問のように「会話しながら姿勢を保つ」演出用で、
	// 会話の進行は待たない。DT_AnimEvents側のStep設定（bLoop/Duration）に関わらず、先頭ステップのアニメーションを止められるまでループし続ける
	// （時間切れによる暗転・待機姿勢への復帰は起こらない）。複数ステップあるAnimEventは先頭ステップだけが再生される。
	// 空欄なら何もしない（再生中のループはそのまま継続する）。直前の行と同じIDで再生中なら止めずに継続し、別のIDなら切り替える。
	// 再生中のループは、会話が終了した時・別のAnimEvent（PlayAnimSequenceアクション等）が再生される時に止まる（暗転ナレーションでは止まらない）。
	// 暗転ナレーションが絡む場合は、画面が真っ暗で見えなくなってから切り替える：
	// ・このセリフ自身が暗転ナレーションを起動する行（ShowTextDuringFade。選択肢ありでも同じ）なら、暗転に入ってから再生を始める
	// ・暗転ナレーションの直後に続く行にこれが設定されていれば、そのIDへ暗転中のうちに切り替える（無ければこの行の指定を使う）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Animation")
	FName LoopAnimEventID;

	// このセリフを読み終わった時に会話を明示的に終了するフラグ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	bool bEndDialog = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	FName NextDialogID;

	// 選択肢のリスト（配列）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog")
	TArray<FDialogChoice> Choices;

	// --- 選択肢を挟まず、このセリフだけで実行するアクション（Choicesが空の時のみ使用） ---
	// ただしShowTextDuringFade（暗転セリフ）だけはChoicesと併用でき、その場合は選択肢が暗転ナレーションの最終行に重なって出る。
	// 選んだ選択肢のアクションを暗転中に実行した後、明転して選択肢のNextDialogIDへ続く
	// （選択肢のActionTypeにClose/ShowTextDuringFadeは使えない。Closeは明転後に会話を閉じる扱いになる）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action", meta = (EditCondition = "Choices.Num() == 0 || ActionType == EDialogActionType::ShowTextDuringFade"))
	EDialogActionType ActionType = EDialogActionType::None;

	// アクションの引数。会話クエストの進捗は「QuestID」なら相手のTagで判定、「QuestID:会話ID」（半角コロン）なら相手なしで会話IDと話した扱い
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action")
	FString ActionPayload;

	// ActionType=AddItem/RemoveItem/UseItem時に対象となるアイテムの行名（DT_ItemData等の行名）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action", meta = (EditCondition = "ActionType == EDialogActionType::AddItem || ActionType == EDialogActionType::RemoveItem || ActionType == EDialogActionType::UseItem || ActionType == EDialogActionType::UseItemFree"))
	FName ItemID;

	// ActionType=AddItem/RemoveItem/UseItem時の個数（常に正の値。奪う場合もRemoveItem側で減算する）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action", meta = (EditCondition = "ActionType == EDialogActionType::AddItem || ActionType == EDialogActionType::RemoveItem || ActionType == EDialogActionType::UseItem || ActionType == EDialogActionType::UseItemFree", ClampMin = "1"))
	int32 ItemAmount = 1;

	// ActionTypeとは別に、続けて実行する追加アクション（上から順に実行）。ActionType=ShowTextDuringFadeの場合は
	// 画面が真っ暗になった瞬間（ナレーション表示の開始時）に実行する。それ以外はActionTypeの直後に実行する。
	// TriggerEvent/Close/ShowTextDuringFadeは追加アクションでは動作しない（ActionType側で指定すること）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action")
	TArray<FEventAction> AdditionalActions;

	// 空欄でなければ、ActionTypeが何であっても（TalkProgressなどと併用でも）このフラグを追加で獲得する
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action")
	FName GrantFlag;

	// trueにすると、GrantFlagの付与をエリアChangeと同じ暗転（フェード）を挟んでから行う
	// （NPCの表示切替などを、フラグが立った瞬間の一瞬のポップではなく暗転の裏で行いたい時に使う。GrantFlagが空欄なら意味を持たない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action")
	bool bFadeOnGrantFlag = false;

	// 空欄でなければ、ActionTypeが何であっても（Warpなどと併用でも）このフラグを消去する
	// （例：バイトを終了してワープで部屋を出る選択肢に、開始時に立てたフラグの消去をここで併用させる）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action")
	FName RemoveFlag;

	// trueにすると、RemoveFlagの消去をエリアChangeと同じ暗転（フェード）を挟んでから行う。
	// ActionType=Warpと併用時は、Warp自身の暗転に相乗りして同じ真っ暗タイミングで消去される（二重に暗転しない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action")
	bool bFadeOnRemoveFlag = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action")
	ETargetStat StatToChange = ETargetStat::None;

	// StatToChangeで選んだステータスを、プレイヤー自身と話しかけているNPCのどちらで変化させるか
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action", meta = (EditCondition = "StatToChange != ETargetStat::None"))
	EStatTargetActor StatTargetActor = EStatTargetActor::Player;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action", meta = (EditCondition = "StatToChange == ETargetStat::CustomExtraStat"))
	FName ExtraStatName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action")
	float StatChangeAmount = 0.0f;

	// trueにすると、ActionTypeが何であってもこの行の到達時にAQuestNPCBaseの日替わり会話シーケンスを1歩進める。
	// Choicesが空の行（分岐なし）で、そのままステップ完了とみなしてよい場合に使う
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action")
	bool bAdvanceDailySequence = false;

	// ActionType=ShowTextDuringFade時、暗転して画面が真っ暗になった後に表示するナレーションテキスト。
	// 改行で複数ページに分割され、通常の会話と同じくクリック/決定入力で1行ずつ読み進める。
	// 全行読み終えると明転し、NextDialogIDで指定した会話へ続く
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Dialog|Action", meta = (EditCondition = "ActionType == EDialogActionType::ShowTextDuringFade", MultiLine = true))
	FText FadeNarrationText;
};

// --- クエストの種類 ---
UENUM(BlueprintType)
enum class EQuestType : uint8
{
	Kill        UMETA(DisplayName = "討伐クエスト"),
	Gather      UMETA(DisplayName = "収集クエスト"),
	Delivery    UMETA(DisplayName = "お使い・会話クエスト"),
	Achievement UMETA(DisplayName = "実績クエスト（他クエストの達成が条件）")
};

// --- クエストの進行状態 ---
UENUM(BlueprintType)
enum class EQuestStatus : uint8
{
	NotStarted          UMETA(DisplayName = "未受注"),
	InProgress          UMETA(DisplayName = "進行中"),
	ObjectiveCleared    UMETA(DisplayName = "条件達成（報告待ち）"),
	Completed           UMETA(DisplayName = "完了（報酬受取済）")
};

// --- 数値ステータス条件1件分（例：Level が 10 以上） ---
USTRUCT(BlueprintType)
struct FQuestStatRequirement
{
	GENERATED_BODY()

	// FCharacterStats::TryGetStatValueが認識する名前（"Level","Karma"等）か、ExtraStatsのキー
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Condition")
	FName StatName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Condition")
	EStatCompareOp CompareOp = EStatCompareOp::GreaterOrEqual;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Condition")
	float RequiredValue = 0.0f;

	// このステータス条件をStatsが満たしているか判定する。
	// 未知のStatName（TryGetStatValueもExtraStatsも認識しない名前）は設定ミスとみなし、安全側でfalseを返す。
	// ※UQuestComponent::CanAcceptQuest内には同等のインライン判定が別に存在するが、既存動作を変えないためそちらは触っていない
	bool IsSatisfiedBy(const FCharacterStats& Stats) const
	{
		float StatValue = 0.0f;
		if (!Stats.TryGetStatValue(StatName, StatValue))
		{
			return false;
		}
		switch (CompareOp)
		{
		case EStatCompareOp::GreaterOrEqual: return StatValue >= RequiredValue;
		case EStatCompareOp::LessOrEqual:    return StatValue <= RequiredValue;
		case EStatCompareOp::Equal:          return FMath::IsNearlyEqual(StatValue, RequiredValue);
		case EStatCompareOp::Greater:        return StatValue > RequiredValue;
		case EStatCompareOp::Less:           return StatValue < RequiredValue;
		}
		return false;
	}
};

// --- イベントディストリビュータの抽選開始条件（プレイヤーのステータス値による判定。例：欲求不満度が50以上） ---
// ETargetStat（TryGetTargetStatValueが対応する種別）で比較する。UEventDistributorComponent / ANPCSpawnerで共用
USTRUCT(BlueprintType)
struct FEventStatCondition
{
	GENERATED_BODY()

	/** オンにすると、下のステータス条件を満たした時だけ抽選に進む */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event|Condition")
	bool bUseStatCondition = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event|Condition", meta = (EditCondition = "bUseStatCondition"))
	ETargetStat RequiredStat = ETargetStat::Frustration;

	/** RequiredStatがCustomExtraStatの時の、ExtraStatsのキー名（ExStats1等） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event|Condition", meta = (EditCondition = "bUseStatCondition && RequiredStat == ETargetStat::CustomExtraStat"))
	FName RequiredStatExtraName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event|Condition", meta = (EditCondition = "bUseStatCondition"))
	EStatCompareOp RequiredStatCompareOp = EStatCompareOp::GreaterOrEqual;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event|Condition", meta = (EditCondition = "bUseStatCondition"))
	float RequiredStatValue = 0.0f;
};

// --- クエスト成功報酬のステータス増減1件分（例：Fame を +10） ---
USTRUCT(BlueprintType)
struct FQuestStatReward
{
	GENERATED_BODY()

	// 変化させるプレイヤーのステータス（Noneなら無視される）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	ETargetStat Stat = ETargetStat::None;

	// Statが「カスタムステータス (ExtraStats)」の時だけ使う、ExtraStats側のキー名。
	// プレイヤーのMyStats.ExtraStatsに事前登録済みのキーのみ変更できる（会話アクションのExtraStatNameと同じ仕様）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward", meta = (EditCondition = "Stat == ETargetStat::CustomExtraStat"))
	FName ExtraStatName;

	// 変化量。減らしたい場合は負の値を入れる（会話アクションの増減と同じ符号ルール）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	float Amount = 0.0f;
};

// --- クエストの基本データ（データテーブル用） ---
// --- クエストの基本データ（データテーブル用） ---
USTRUCT(BlueprintType)
struct FQuestData : public FTableRowBase
{
	GENERATED_BODY()

	// --- クエストの受注条件 ---
	// 空欄なら誰でも受注可能。文字が入っていれば、そのフラグ（称号）が必要
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Condition")
	FName RequiredFlag;

	// 受注に必要な最低代行者等級。None（未登録）＝等級条件なし。
	// 例：Rank4 を指定すると「四等以上」でないと受注できない（EAdventurerRankは数値が大きいほど上位）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Condition")
	EAdventurerRank RequiredRank = EAdventurerRank::None;

	// 汎用の受注前提クエスト（クエスト種別を問わず使える）。ここに列挙した全てのクエストが
	// EverCompletedQuestIDsに含まれていないと受注不可。
	// ※Achievement専用のRequiredQuestIDs（達成カウント用の進捗判定）とは役割が別なので分離している
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Condition")
	TArray<FName> PrerequisiteQuestIDs;

	// 受注に必要な数値ステータス条件（レベル・Karma等、複数指定した場合は全てAND判定）。空なら制限なし
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Condition")
	TArray<FQuestStatRequirement> RequiredStats;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Info")
	FText QuestName;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Info", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective")
	EQuestType QuestType = EQuestType::Kill;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective", meta = (EditCondition = "QuestType != EQuestType::Achievement && QuestType != EQuestType::Delivery"))
	FName TargetID;

	// Achievement専用：これらのクエストを最低1回ずつクリアすると達成対象としてカウントされる
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective", meta = (EditCondition = "QuestType == EQuestType::Achievement"))
	TArray<FName> RequiredQuestIDs;

	// Delivery専用：この順番通りにNPCと話す必要がある（各NPCのActor詳細パネルのTagsに同じ名前を1つ設定する）。最後の依頼主は含めず、報告はReportQuestアクションで行う
	// bUnorderedTalkがtrueの場合は「順番」ではなく「対象一覧」の意味になる（下記参照）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective", meta = (EditCondition = "QuestType == EQuestType::Delivery"))
	TArray<FName> RequiredTalkNPCIDs;

	// Delivery専用：trueにすると、RequiredTalkNPCIDsを「順番」ではなく「これを全部インタラクトすればOKな一覧」として扱う。
	// 例：フィールドに複数設置したAQuestItemPoint（お供え物・お参り等）を、プレイヤーが好きな順に全部インタラクトしたらクリアにしたい場合に使う。
	// 各ポイントのActor Tagsに、ここに列挙したのと同じ名前を1つずつ重複なく設定しておくこと
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective", meta = (EditCondition = "QuestType == EQuestType::Delivery"))
	bool bUnorderedTalk = false;

	// Delivery専用（任意）：空欄なら純粋な会話クエスト。設定すると、RequiredTalkNPCIDs全員と話した後、
	// この対象（敵のMyStats.NPCName＝スポナーのSpawnerNPCNameと一致させる）を討伐するまで目的達成にならない。
	// 「情報収集で居場所を特定し、そのまま討伐して報告」を1クエストで表現するために使う。
	// 会話完了時点でObjectiveClearedFlagは付与される（対象を出現させるトリガーにできる）が、Statusはまだ報告待ちにならない
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective", meta = (EditCondition = "QuestType == EQuestType::Delivery"))
	FName DeliveryKillTargetID;

	// Delivery専用：DeliveryKillTargetIDの討伐必要数（DeliveryKillTargetIDが空欄なら未使用）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective", meta = (EditCondition = "QuestType == EQuestType::Delivery", ClampMin = "1"))
	int32 DeliveryKillAmount = 1;

	// Delivery専用（任意）：会話（情報収集）パートが完了した時に流すログ文言。
	// 空欄なら「クエスト「〇〇」：情報を集め終えた。」を表示。「敵のアジトへ向かえ！」等、クエストごとに自由設定
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective", meta = (EditCondition = "QuestType == EQuestType::Delivery"))
	FText DeliveryTalkCompleteLog;

	// Kill/Gatherでの目標数。AchievementとDeliveryでは使用しない（それぞれRequiredQuestIDs/RequiredTalkNPCIDsの数で判定するため）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective", meta = (EditCondition = "QuestType != EQuestType::Achievement && QuestType != EQuestType::Delivery"))
	int32 RequiredAmount = 1;

	// trueにすると、目的を達成した時に依頼主への報告を待たず、自動で報告（報酬付与・クリア）まで進める。
	// ObjectiveClearedFlagを「達成〜報告の間だけ立つトリガー」として使うクエストでは、達成と同時に外れるため併用しないこと。
	// Deliveryでも有効：会話（インタラクト）パート／討伐パートの完了時点で自動報告する（依頼主への報告が不要なお使い・お参りクエスト用）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Objective")
	bool bAutoReportOnObjectiveCleared = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	int32 RewardExperience = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	int32 RewardGil = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	FName RewardItemID;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	int32 RewardItemAmount = 0;

	// --- クエストのクリア報酬（アビリティ習得） ---
	// DT_Abilitiesの行名。空欄なら何もしない。報告完了時にそのアビリティを習得させる（習得済みなら何もしない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	FName RewardAbilityID;

	// --- クエストのクリア報酬（ステータス増減） ---
	// 報告完了時に、ここに列挙した全てのステータスを順に増減する（名声+10と好感度+5を同時に、等）。空なら何もしない
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	TArray<FQuestStatReward> RewardStats;

	// --- クエストのクリア報酬（称号・フラグ） ---
	// 空欄なら何もしない。文字が入っていればクリア時にフラグを付与
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	FName RewardFlag;

	// --- 目的達成時に付与するフラグ（対象出現トリガー用の一時フラグ） ---
	// 空欄なら何もしない。文字が入っていれば、目的を達成した瞬間（＝報告待ちになった時）にフラグを付与する。
	// 依頼主への報告を待たずにNPCSpawner等をその場で反応させたい時に使う（討伐・収集・会話クエストで動作。実績クエストは対象外）。
	// このフラグは「目的達成〜報告／放棄／再受注」の間だけ立つ一時フラグとして、C++側（UQuestComponent）が
	// 受注・報告・放棄・Delivery討伐パートの討伐完了時に自動で削除する。手動でのRemoveFlag設定は不要。
	// 恒久的に残したい称号はRewardFlagを使うこと
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	FName ObjectiveClearedFlag;

	// --- 報告完了時に削除するフラグ ---
	// 空欄なら何もしない。文字が入っていれば、クエストを報告して完了した瞬間にそのフラグを削除する。
	// 周回クエストで、前周に立てたフラグ（ObjectiveClearedFlag等）を毎周リセットしたい時に使う
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Reward")
	FName CompletionRemoveFlag;

	// --- 受注時に付与するフラグ ---
	// 空欄なら何もしない。文字が入っていれば受注した瞬間にフラグを付与する
	// （例：収集クエストを受注した瞬間にAQuestItemPointのRequiredFlagを解放して表示させる、等）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Condition")
	FName AcceptFlag;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Audio")
	class USoundBase* AcceptSound = nullptr; // 受注時の音

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Audio")
	class USoundBase* CompletionSound = nullptr; // 完了時の音

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Audio")
	class USoundBase* ObjectiveClearedSound = nullptr; // 目的達成（報告待ちになった）時の音

	// --- 掲載場所の設定 ---
	// Trueならクエストボードに表示、FalseならNPCから直接受注する専用クエスト
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Display")
	bool bIsBoardQuest = true;

	// どのボードに掲載するか（例："TownA", "Guild" など。ボード側の設定と合わせる）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Display", meta = (EditCondition = "bIsBoardQuest"))
	FName BoardGroupID;

	// --- 繰り返し（デイリー等）設定 ---
	// 再受注可能かどうか
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Repeat")
	bool bIsRepeatable = false;

	// クリアしてから何日経過で再受注できるか（1なら翌日。0なら即時）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|Repeat", meta = (EditCondition = "bIsRepeatable"))
	int32 CooldownDays = 1;

	// --- 制限時間（期限切れで強制失敗） ---
	// 受注してからこの日数が経過すると、報告前でも強制的に失敗扱いになる。0なら期限なし（機能OFF）。
	// 例：3にすると受注日から3日経過（睡眠・待機で進めた分も含む）で失敗する
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|TimeLimit", meta = (ClampMin = "0"))
	int32 TimeLimitDays = 0;

	// 失敗した時（期限切れ、またはNPCSpawnerのFailQuestIDOnPlayerDefeatによる敗北失敗）に変化させるプレイヤーのステータス（Noneなら変化なし）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|TimeLimit")
	ETargetStat FailurePenaltyStat = ETargetStat::None;

	// FailurePenaltyStatが「カスタムステータス (ExtraStats)」の時だけ使う、ExtraStats側のキー名。
	// プレイヤーのMyStats.ExtraStatsに事前登録済みのキーのみ変更できる（会話アクションのExtraStatNameと同じ仕様）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|TimeLimit", meta = (EditCondition = "FailurePenaltyStat == ETargetStat::CustomExtraStat"))
	FName FailurePenaltyExtraStatName;

	// 強制失敗した時の変化量。名声などを下げたい場合は -10 のように負の値を入れる（会話アクションの増減と同じ符号ルール）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Quest|TimeLimit", meta = (EditCondition = "FailurePenaltyStat != ETargetStat::None"))
	float FailurePenaltyAmount = 0.0f;
};

// --- プレイヤーが保持するクエスト進行データ ---
USTRUCT(BlueprintType)
struct FQuestProgress
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Quest|Progress")
	FName QuestID;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Quest|Progress")
	EQuestStatus Status = EQuestStatus::NotStarted;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Quest|Progress")
	int32 CurrentAmount = 0;

	// Delivery型でbUnorderedTalk=trueの時だけ使用：既にインタラクト/会話済みのRequiredTalkNPCIDsのTagを記録する（順不同判定用）
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Quest|Progress")
	TArray<FName> CollectedTalkIDs;

	// Delivery型でDeliveryKillTargetIDが設定されている時だけ使用：会話パート完了後の討伐数
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Quest|Progress")
	int32 DeliveryKillCount = 0;

	// 受注した時点のTotalElapsedDays（制限時間の判定起点）。-1は「未設定」で、
	// TimeLimitDaysを後から設定した旧セーブの進行中クエストを即失敗させないための番兵として使う
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Quest|Progress")
	int32 AcceptedTotalDays = -1;

	FQuestProgress() {}

	FQuestProgress(FName InQuestID)
	{
		QuestID = InQuestID;
		Status = EQuestStatus::InProgress;
		CurrentAmount = 0;
	}
};

// --- クリアしたクエストの履歴用構造体 ---
USTRUCT(BlueprintType)
struct FCompletedQuestInfo
{
	GENERATED_BODY()

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Quest|Progress")
	FName QuestID;

	// クリアした時の「累計日数」を記録しておく（クールタイム判定用）
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Quest|Progress")
	int32 CompletedTotalDays = 0;
};

// --- NPCが扱うクエスト1件分の設定（QuestID + 状態別ダイアログ行名） ---
// AQuestNPCBaseのQuests配列の要素。1体のNPCがこれを複数持てるので、
// 「クエスト1完了後は自動的にクエスト2を提示する」といった連鎖をNPC側の分岐ロジック無しで表現できる
USTRUCT(BlueprintType)
struct FQuestDialogSet
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName QuestID;

	// RequiredFlag・PrerequisiteQuestIDs等の受注条件を満たしていない間に表示する行（クエストの気配を出さない世間話用）。
	// 空欄なら従来通りDialogRowName_NotStartedをそのまま使う（後方互換）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName DialogRowName_Locked;

	// 受注条件を満たした後に表示する、クエストの導入セリフ（ここから受注選択に繋げる）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName DialogRowName_NotStarted;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName DialogRowName_InProgress;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName DialogRowName_ObjectiveCleared;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName DialogRowName_Completed;
};

// --- 会話エントリの成立に必要な「所持アイテム」1件分（FConditionalDialogEntryで使用） ---
USTRUCT(BlueprintType)
struct FDialogItemRequirement
{
	GENERATED_BODY()

	// 必要なアイテムの行名（インベントリのItemIDと同じ）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName ItemID;

	// 必要な最低所持数
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC", meta = (ClampMin = "1"))
	int32 RequiredAmount = 1;
};

// --- ConditionalDialogsでロック装備の状態を見る条件（FConditionalDialogEntry::LockedEquipmentCondition） ---
UENUM(BlueprintType)
enum class ELockedEquipmentCondition : uint8
{
	Ignore          UMETA(DisplayName = "見ない"),
	HasUnlockable   UMETA(DisplayName = "このNPCが外せるロック装備を着けている（UnlockLevel<=NPCの技術レベル）"),
	HasTooHigh      UMETA(DisplayName = "このNPCには外せないロック装備を着けている（UnlockLevel>NPCの技術レベル）")
};

// --- 条件（フラグ／代行者等級）に応じて出し分ける会話1件分（AQuestNPCBaseのConditionalDialogs配列の要素） ---
// FirstMeetFlagが「1フラグ→1行・一度きり」なのに対し、これは「複数の状態を優先順位付きで、話しかけるたびに」出す用途。
// 配列を先頭から評価し、設定された条件（フラグ所持・除外フラグ非所持・等級）を全て満たした最初の行を表示する。
// 例：ギルド受付で「未登録→受付案内」「登録済み(五等)→五等向け」「四等→四等向け」…と現在の状態の台詞を出し分ける。
// フラグの付与はDT_Dialogs側のGrantFlag、等級の変更はRequestRankUpアクションで行う想定（このエントリ自身は状態を変えない）
USTRUCT(BlueprintType)
struct FConditionalDialogEntry
{
	GENERATED_BODY()

	// このエントリを選ぶ条件フラグ（プレイヤーが所持していれば該当）。空欄ならフラグ条件なし
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName RequiredFlag;

	// このフラグを持っていたらこのエントリは飛ばす（上位の状態に上書きされた時用）。空欄なら除外条件なし
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName ExcludeFlag;

	// この代行者等級「以上」なら該当（None＝等級条件なし）。「登録済み」の判定にはRank5（五等）以上を指定する。
	// EAdventurerRankは数値が大きいほど上位（None < Rank5 < Rank4 < ... < Extra）なので、
	// 別々の台詞を出したい時は配列で上位等級のエントリを先に並べること
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	EAdventurerRank MinRank = EAdventurerRank::None;

	// このエントリを選ぶのに必要な数値ステータス条件（例：魅力=Charm が 3 以上）。複数指定した場合は全てAND。
	// 空なら条件なし。StatNameはFCharacterStats::TryGetStatValueが認識する名前（"Charm","Level","Fame"等）かExtraStatsのキー。
	// 1つでも未達なら、このエントリは飛ばして次の（より下の）エントリを評価する
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	TArray<FQuestStatRequirement> RequiredStats;

	// このエントリを選ぶのに必要な所持アイテム（ItemID＋最低所持数）。複数指定した場合は全てAND。
	// 空なら条件なし。プレイヤーにInventoryComponentが無い場合は所持数0として扱う
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	TArray<FDialogItemRequirement> RequiredItems;

	// プレイヤーが装備しているロック装備（FEquipmentData::bCannotUnequipManually。呪い装備・拘束具・呪われピアス等）の
	// 状態による条件。「外せる／外せない」は、装備のUnlockLevelとこのNPCのRestraintUnlockLevelの比較で決まる。
	// 「外せない」エントリを「外せる」エントリより上に並べれば、外せない装備を着けている時に先に拒否の会話が出る
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	ELockedEquipmentCondition LockedEquipmentCondition = ELockedEquipmentCondition::Ignore;

	// 表示する会話行（NPCのDialogTable内のRowName）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName DialogRowName;
};

// --- 日替わり会話シーケンス1件分（AQuestNPCBaseのDailyDialogSequenceRows配列の要素） ---
// ConditionalDialogsと同じ条件セット（等級・数値ステータス・所持アイテム）を、日替わりで進む各ステップにも
// 個別に設定できるようにしたもの。条件を1つでも満たさない日は、そのステップを表示せず（進行＝Step/LastAdvanceDayも
// 更新せず）通常のConditionalDialogs／Quests判定へフォールスルーする。条件を満たした日に改めて同じステップを評価する
USTRUCT(BlueprintType)
struct FDailyDialogSequenceStep
{
	GENERATED_BODY()

	// 表示する会話行（NPCのDialogTable内のRowName）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	FName DialogRowName;

	// この代行者等級「以上」でないとこのステップを表示しない（None＝等級条件なし）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	EAdventurerRank MinRank = EAdventurerRank::None;

	// このステップに必要な数値ステータス条件（例：魅力=Charm が 3 以上）。複数指定した場合は全てAND。空なら条件なし
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	TArray<FQuestStatRequirement> RequiredStats;

	// このステップに必要な所持アイテム（ItemID＋最低所持数）。複数指定した場合は全てAND。空なら条件なし
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "QuestNPC")
	TArray<FDialogItemRequirement> RequiredItems;
};


// --- ワープポータルの種類（今後のマップ配置用） ---
UENUM(BlueprintType)
enum class EWarpPortalType : uint8
{
	TouchToWarp     UMETA(DisplayName = "触れると即ワープ"),
	InteractToWarp  UMETA(DisplayName = "調べてワープ（確認なし）"),
	ConfirmToWarp   UMETA(DisplayName = "調べてワープ（「移動しますか？」の確認あり）")
};

// --- 壁抜けワープ（AWallWarpLink）の起動条件。同一レベル内の2点間を直結する軽量ワープ専用で、
// DataTable検索や確認ダイアログを挟まないためEWarpPortalTypeとは別に定義する ---
UENUM(BlueprintType)
enum class EWallWarpTriggerType : uint8
{
	TouchToWarp     UMETA(DisplayName = "触れると即ワープ"),
	InteractToWarp  UMETA(DisplayName = "調べてワープ")
};

// --- フラグの有無でアクターの表示/非表示を切り替える時の挙動。
// 「フラグが立つまで隠しておく」「フラグが立ったら消える」の両方をこの1つで表現する ---
UENUM(BlueprintType)
enum class EFlagVisibilityMode : uint8
{
	None       UMETA(DisplayName = "何もしない（常に表示）"),
	ShowOnFlag UMETA(DisplayName = "フラグが立ったら表示する"),
	HideOnFlag UMETA(DisplayName = "フラグが立ったら消える")
};

// --- ゲーム内時間帯でアクターの表示/非表示を切り替える設定（「18時〜22時だけ居るNPC」等）。QuestNPC／ShopNPCで共通利用 ---
USTRUCT(BlueprintType)
struct FActiveTimeWindow
{
	GENERATED_BODY()

	/** ONにすると、下の時間帯の間だけ表示される（時間帯の外では消えて当たり判定もOFFになる）。OFFなら常に表示のまま */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Window")
	bool bEnabled = false;

	/** 居始める時刻（ゲーム内の時、0〜23）。この時刻ちょうどから表示される */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Window", meta = (EditCondition = "bEnabled", ClampMin = "0", ClampMax = "23"))
	int32 StartHour = 18;

	/** 居なくなる時刻（ゲーム内の時、0〜24）。この時刻ちょうどに消える。開始より小さい値にすると日をまたぐ
	    （例：開始22・終了6 → 22時〜翌6時）。開始と同じ値にすると常に表示になる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time Window", meta = (EditCondition = "bEnabled", ClampMin = "0", ClampMax = "24"))
	int32 EndHour = 22;

	/** MinutesOfDay（0〜1439、GameInstance::CurrentTimeInMinutes）が時間帯の中なら真。bEnabledがfalseなら常に真 */
	bool IsActiveAt(int32 MinutesOfDay) const
	{
		if (!bEnabled) return true;

		const int32 StartMinutes = StartHour * 60;
		const int32 EndMinutes = EndHour * 60;
		if (StartMinutes == EndMinutes) return true;
		if (StartMinutes < EndMinutes) return MinutesOfDay >= StartMinutes && MinutesOfDay < EndMinutes;
		return MinutesOfDay >= StartMinutes || MinutesOfDay < EndMinutes; // 日またぎ
	}
};

// --- ワープ先の基本データ（データテーブル用） ---
USTRUCT(BlueprintType)
struct FWarpDestination : public FTableRowBase
{
	GENERATED_BODY()

	// 飛ぶ先のマップ名（現在のマップと同じなら空欄でもOK、という仕様にします）
	// ※「Map_Town」のように、レベルファイルの名前と一致させる必要があります
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp")
	FName TargetLevelName;

	// ワープ後の座標と向き（X, Y, Z と 回転）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp")
	FTransform DestinationTransform;

	// UIに表示する名前（「王都ルシス・城門前」など）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp")
	FText DisplayName;

	// 飛ぶために必要なフラグ（空欄なら無条件。フラグ名があれば、それを持っていないと飛べない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp")
	FName RequiredFlag;

	// RequiredFlagを持っていない時にログへ流す台詞（空欄なら既定の文言を使う）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp")
	FString RequiredFlagMessage;

	// trueの場合、このWarpIDへのワープ実行時（暗転して画面が真っ暗になった直後、実際の移動より前）に
	// FadeNarrationTextを表示する（FEventDefinition::bShowNarrationOnStartと同じ暗転セリフUIを流用）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp")
	bool bShowFadeNarrationOnWarp = false;

	// bShowFadeNarrationOnWarp時に表示する暗転セリフ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp", meta = (EditCondition = "bShowFadeNarrationOnWarp", MultiLine = true))
	FText FadeNarrationText;
};

// --- ワープ一覧UI用の軽量データ（デバッグメニュー等、C++からBPへ一覧を渡す用） ---
// DT_WarpDestinationsの行そのものではなく、UI表示に必要な最小限だけを持つ。
// 将来ポータル側の行先選択UIを作る際も、このままフィルタして流用できる想定。
USTRUCT(BlueprintType)
struct FWarpDestinationInfo
{
	GENERATED_BODY()

	// DT_WarpDestinationsの行名（RequestWarpへ渡すWarpID）
	UPROPERTY(BlueprintReadOnly, Category = "Warp")
	FName WarpID;

	// UIに表示する名前
	UPROPERTY(BlueprintReadOnly, Category = "Warp")
	FText DisplayName;
};

// ==========================================
// ▼ イベント分岐システム（EventDistributorComponent用）▼
// ==========================================
// NPCとの会話（EDialogActionType::TriggerEvent）／QuestItemPointのインタラクト成功／戦闘敗北などをきっかけに、
// 重み付き抽選で複数の候補（脱出イベント・救出イベント等）から1つを選び、対応する施設（DT_WarpDestinations）へ
// ワープさせて成立を待つ。成立条件（時間経過／インタラクト）はFEventDefinition::ClearConditionで指定する。

// イベントの分類（処理自体はSuccessActions/FailureActions側のデータで表現するため、enumは分類・表示用）
UENUM(BlueprintType)
enum class EEventType : uint8
{
	Escape  UMETA(DisplayName = "脱出"),
	Rescue  UMETA(DisplayName = "救出"),
	Custom  UMETA(DisplayName = "その他")
};

// イベントの成立条件
UENUM(BlueprintType)
enum class EEventClearCondition : uint8
{
	TimeElapsed UMETA(DisplayName = "制限時間の経過で成立"),
	Interact    UMETA(DisplayName = "施設内のインタラクトで成立"),
	Both        UMETA(DisplayName = "どちらか早い方で成立"),
	AnimationSequence UMETA(DisplayName = "アニメーションシーケンス完走で成立"),
	// ワープを一切経由せず、StartEventが呼ばれたその場でSuccessActionsだけを即時実行して終了する。
	// 睡眠中に金品を盗まれる等、施設への強制送致を伴わない即時イベント用（WarpID/ReturnWarpID/AnimEventIDは未使用）
	Instant     UMETA(DisplayName = "即時成立（ワープなし）")
};

// 抽選プールの候補1件分（DT_EventPools用）
USTRUCT(BlueprintType)
struct FEventPoolEntry
{
	GENERATED_BODY()

	// 抽選対象のイベント行名（DT_EventDefinitionsの行名）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FName EventID;

	// 相対的な重み（合計が100である必要はない。他候補との比率だけで抽選される）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (ClampMin = "0.0"))
	float Weight = 1.0f;

	// 空欄でなければ、このフラグを持っている時だけ候補に含める
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FName RequiredFlag;
};

// 抽選プール1つ分のデータ（DT_EventPools用）
USTRUCT(BlueprintType)
struct FEventPoolData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	TArray<FEventPoolEntry> Entries;
};

// イベント1つ分の実体データ（DT_EventDefinitions用）
USTRUCT(BlueprintType)
struct FEventDefinition : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	EEventType EventType = EEventType::Escape;

	// 飛ばす施設のWarpID（DT_WarpDestinationsの行名）。ClearCondition=Instantの場合はワープしないため空欄でよい。
	// bUseContextActorLocationInsteadOfWarpがtrueの場合はこちらではなくEventContextActorの座標を使うため空欄でよい
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "ClearCondition != EEventClearCondition::Instant && !bUseContextActorLocationInsteadOfWarp && !bPlayAnimEventInPlace"))
	FName WarpID;

	// trueの場合、WarpID（DT_WarpDestinations）を使わず、StartEventのEventContextActor（TriggerEventPoolを
	// 呼んだOwnerActor。例：BP_SleepPoint）自身のActorTransformへ、暗転を挟んでワープする。
	// このイベントが成立/失敗した後の戻り先は、EventContextActorがASleepPointの場合はReturnWarpIDではなく、
	// プレイヤーがそのSleepPointにインタラクトした時点の座標へ戻す（ASleepPoint::GetPreSleepInteractTransform参照）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "ClearCondition != EEventClearCondition::Instant && !bPlayAnimEventInPlace"))
	bool bUseContextActorLocationInsteadOfWarp = false;

	// trueの場合、ワープ（WarpID・bUseContextActorLocationInsteadOfWarp）を一切行わず、プレイヤーがいるその場で
	// AnimEventID（DT_AnimEvents）を再生する（敵に倒された直後にその場で凌辱アニメを流す等）。
	// 暗転→明転を挟んでからAnimEventが始まり、全Step完了で成立する点は通常のAnimationSequenceと同じ。
	// ReturnWarpIDが空欄ならAnimEvent終了後もその場に留まり、設定されていればそこへ戻る。
	// ClearCondition=AnimationSequenceの時のみ有効
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "ClearCondition == EEventClearCondition::AnimationSequence"))
	bool bPlayAnimEventInPlace = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	EEventClearCondition ClearCondition = EEventClearCondition::Interact;

	// ClearCondition=TimeElapsed/Both時の制限時間（秒）。0以下なら無制限（＝実質Interactのみ）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "ClearCondition != EEventClearCondition::Interact && ClearCondition != EEventClearCondition::Instant"))
	float TimeLimitSeconds = 0.0f;

	// 成立（クリア）時に実行するアクション群
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	TArray<FEventAction> SuccessActions;

	// ルート2（AnimEvent再生中にO・Gaugeが発動した場合。EventEndNarrationText2と同じ条件）で、SuccessActionsの代わりに
	// 実行するアクション群。ルート2では本リストのみが実行され、SuccessActionsは実行されない（空なら何も実行しない）。
	// 成立（クリア）時のみ対象で、FailureActionsは常に共通
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	TArray<FEventAction> SuccessActions2;

	// 成立（クリア）時、SuccessActions／SuccessActions2の実行後、戻り先への移動と明転が終わってから最後に始める会話の行名
	// （GameInstanceのDialogDataTableの行）。空欄なら何もしない。失敗時（FailureActions）は対象外。
	// 実体はActionType=StartDialogと同じ予約の仕組み（PendingEventDialogRowName）を使うため、
	// SuccessActions側にもStartDialogがある場合は、こちらが後から上書きして優先される
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FName ClearDialogRowName;

	// 失敗時に実行するアクション群（失敗の判定自体は施設側のBP等からResolveActiveEvent(false)を呼んで通知する）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	TArray<FEventAction> FailureActions;

	// イベント終了後（成功・失敗どちらでも）に戻す先のWarpID（DT_WarpDestinationsの行名）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	FName ReturnWarpID;

	// ClearCondition=AnimationSequence時に再生するアニメーションイベント（DT_AnimEventsの行名）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "ClearCondition == EEventClearCondition::AnimationSequence"))
	FName AnimEventID;

	// trueの場合、StartEventで暗転して画面が真っ暗になった直後（実際のワープ移動より前）にEventStartNarrationTextを
	// 表示する。ASleepPoint::EventEncounterNarrationTextと同じ仕組み（クリック等での読み進めはせず、
	// EventStartNarrationDisplaySeconds秒間表示した後、自動的に消えてワープを実行する）。
	// ClearCondition=Instantの場合はワープせず、暗転→（開始セリフ）→SuccessActions実行→（終了セリフ）→明転の順で進む
	// （StartEventのInstant分岐参照）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	bool bShowNarrationOnStart = false;

	// bShowNarrationOnStart時に表示する暗転セリフ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "bShowNarrationOnStart", MultiLine = true))
	FText EventStartNarrationText;

	// EventStartNarrationTextを表示しておく秒数（この秒数後、自動的に消えてワープを実行する）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "bShowNarrationOnStart", ClampMin = "0.1"))
	float EventStartNarrationDisplaySeconds = 3.0f;

	// trueの場合、イベント終了時（成立・不成立どちらでも、ResolveActiveEventでReturnWarpID等の戻り先へ
	// ワープする直前）に暗転してEventEndNarrationTextを表示する。bShowNarrationOnStartと同じ仕組み
	// （クリック等での読み進めはせず、EventEndNarrationDisplaySeconds秒間表示した後、自動的に消えて
	// 戻り先（ReturnWarpID等）へワープする）。ClearCondition=Instantの場合はワープがないため、SuccessActions実行の
	// 直後（まだ暗転中）にEventEndNarrationTextを表示してから明転する
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	bool bShowNarrationOnEnd = false;

	// bShowNarrationOnEnd時に表示する暗転セリフ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "bShowNarrationOnEnd", MultiLine = true))
	FText EventEndNarrationText;

	// AnimEvent再生中にO・Gaugeが閾値（100）に達して発動した場合、EventEndNarrationTextの代わりに表示する暗転セリフ。
	// 空の場合は発動していてもEventEndNarrationTextを表示する。発動の記録はイベント完了時にリセットされる
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "bShowNarrationOnEnd", MultiLine = true))
	FText EventEndNarrationText2;

	// EventEndNarrationTextを表示しておく秒数（この秒数後、自動的に消えて戻り先へワープする）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (EditCondition = "bShowNarrationOnEnd", ClampMin = "0.1"))
	float EventEndNarrationDisplaySeconds = 3.0f;

	// イベント終了時にゲーム内時間を進める時間（単位：時間。1=1時間、0.5=30分）。0なら進めない。
	// 終了ナレーションがある場合はEventEndNarrationTextを表示し始めるタイミング、無い場合は戻り先へのワープの
	// 暗転中（Instantは即時）に進める
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event", meta = (ClampMin = "0.0"))
	float EventEndTimeAdvanceHours = 0.0f;
};

// ==========================================
// ▼ アニメーションイベント再生（EEventClearCondition::AnimationSequence用）▼
// ==========================================
// DT_AnimSequences（行名=Tag）とDT_AnimEvents（行名=AnimEventID）の2テーブルで管理する。
// FEventDefinition::AnimEventIDで参照されたDT_AnimEventsの行のStepsを先頭から順に再生し、
// 全ステップ再生完了でUMyProject1GameInstance::ResolveActiveEvent(true)が自動的に呼ばれる
// （BeginAnimEventSequenceIfNeeded/PlayAnimEventStep参照）。

// あるアニメーション行（FAnimSequenceEntry）が選ばれた時に、そのメイン参加者と同時に
// 別のアニメーションを再生する追加参加者1体分の設定（喧嘩・群舞等、複数NPCが同時に絡む演出用）。
// 参加者はこのためだけに一時スポーンされるAAnimEventActor（AI・Collisionを持たない表示専用Character）であり、
// フィールド上の実在NPCとは無関係。イベント終了時（全Step完了・強制終了どちらも）にGameInstance側で自動破棄される。
// Mesh・Montageともに1件のPairingにつき固定（Tagによる抽選は行わない）。バリエーションが欲しい場合は
// DT_AnimSequences側に単体用・複数人用の行を複数用意し、行単位で異なるExtraPairingsを設定することで実現する
USTRUCT(BlueprintType)
struct FAnimEventPairing
{
	GENERATED_BODY()

	// この追加参加者を識別するID。同じAnimEvent内の複数Stepで同じIDを使うと、初登場時にスポーンした
	// アクターをそのまま使い回す（Stepをまたいで消えたり作り直されたりしない）。空欄なら再生をスキップする
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FName ParticipantID;

	// スポーンするメッシュ（このParticipantIDが初めて登場するStepでのみ参照される。ABPは使わずMontageを直接再生する）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	TSoftObjectPtr<class USkeletalMesh> Mesh;

	// スポーン位置・回転（AnimEventPrimaryCharacter＝プレイヤーのワールドTransformからの相対値。初登場時のみ参照される）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FVector SpawnRelativeLocation = FVector::ZeroVector;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FRotator SpawnRelativeRotation = FRotator::ZeroRotator;

	// このPairingで再生するモンタージュ（NPC用スケルトン向け。メイン参加者側のTag抽選プールとは別に、
	// ここで直接指定する。メイン対象のMontageと共通のスケルトンである必要はない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	class UAnimMontage* Montage = nullptr;

	// このアニメーション再生開始と同時にログへ表示するセリフ（空欄なら何も表示しない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FText Line;

	// true: ログに「プレイヤー名 : セリフ」の形で表示する。false（デフォルト）: 名前を付けずセリフだけ表示する
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	bool bIsPlayerLine = false;
};

// アニメーション1本分のデータ（DT_AnimSequences用）。
// 行名は「Punch01」「Punch02」のような個別ID。Tagsは「PunchBare」のようなカテゴリ分類で、
// 同じTagを持つ複数行がバリエーション候補になる（PlayAnimEventStepが抽選で1つ選ぶ）。
// 1行を複数カテゴリに所属させたい場合のため複数設定可能（例："Wave"と"Greeting"の両方に該当する行）
USTRUCT(BlueprintType)
struct FAnimSequenceEntry : public FTableRowBase
{
	GENERATED_BODY()

	// カテゴリ分類用のTag（例："PunchBare"＝素手の殴打）。同じTagを持つ行同士がバリエーション候補として扱われる。
	// 1行に複数のTagを設定可能（いずれかのTagで検索された時に候補となる）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	TArray<FName> Tags;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	class UAnimMontage* Montage = nullptr;

	// このMontage再生中、対象キャラのMesh相対位置（RelativeLocation）に加算するオフセット。
	// 元の姿勢用オフセットを基準に加算するため、この値は「立ちポーズからのズレ量」だけを入れればよい。
	// プレイヤー側の基準位置は、履いている靴の高さ補正（FEquipmentData::HeightOffset）を除いた素足の高さ。
	// つまりこの値は「靴を脱いだ状態」で調整すること（靴を履いていても高さは変わらない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FVector MeshLocationOffset = FVector::ZeroVector;

	// このMontage再生中、対象キャラのMesh相対回転（RelativeRotation）に加算するオフセット
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FRotator MeshRotationOffset = FRotator::ZeroRotator;

	// このアニメーション再生開始と同時にログへ表示するセリフ（空欄なら何も表示しない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FText Line;

	// true: ログに「プレイヤー名 : セリフ」の形で表示する。false（デフォルト）: 名前を付けずセリフだけ表示する
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	bool bIsPlayerLine = false;

	// この行が選ばれた時、メイン参加者と同時に別アニメーションを再生する追加参加者（喧嘩の2対1等）。
	// 空なら従来通りメイン参加者1体だけの再生。同じTagを持つ行ごとに個別設定できるため、
	// 例えば"Wave"というTagに「1人で手を振る行（空）」と「3人で手を振る行（ここに2件設定）」を
	// 両方用意しておけば、抽選で単体演出と乱闘的な複数人演出がランダムに出せる
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	TArray<FAnimEventPairing> ExtraPairings;

	// この行の再生中（Player側のみ）、Player Character基準の相対位置に一時表示する小道具のスタティックメッシュ
	// （椅子に座るモーション用等）。未設定（None）なら何もスポーンしない。座り系以外の行では空欄のままでよい
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	TSoftObjectPtr<class UStaticMesh> PropMesh;

	// PropMeshのスポーン位置（Player CharacterのActorTransformからの相対値。ExtraPairings::SpawnRelativeLocationと同じ考え方）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FVector PropRelativeLocation = FVector::ZeroVector;

	// PropMeshのスポーン回転（Player CharacterのActorTransformからの相対値）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FRotator PropRelativeRotation = FRotator::ZeroRotator;

	// trueにすると、この行の再生対象キャラクター（PlayTargetで決まるPlayer/NPC）の装備を、
	// 見た目だけ一時的に全て非表示にする（CurrentEquippedItemsの状態は変えない。脱衣シーン等の簡易対応用）。
	// 再生終了・強制終了のどちらでも自動的に再表示する（UMyProject1GameInstance::SyncAnimEventEquipmentVisibility参照）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	bool bHideAllEquipmentDuringPlay = false;

	// trueにすると、bHideAllEquipmentDuringPlayで装備を隠す時に、頭装備（EEquipmentSlot::Head）だけは表示したままにする
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent", meta = (EditCondition = "bHideAllEquipmentDuringPlay"))
	bool bKeepHeadEquipmentDuringPlay = false;

	// この行の再生対象キャラクターに、再生中だけ着せるDT_Items（ItemDataTable）のItemID一覧
	// （装備品はDT_ItemsとDT_Equipmentsで同じ行名を共有する規約のため、実際の見た目・装備スロットは
	// 同じIDでDT_Equipments側を引いて適用する。ShopNPCBase::GetAvailableShopItems等と同じ規約）。
	// bHideAllEquipmentDuringPlayとは別軸の機能で、CurrentEquippedItemsの状態も一時的に上書きする
	// （EquipEquipment同様、上書きされた元の装備はインベントリへは戻らず見た目だけ退避される）。
	// 再生終了・強制終了のどちらでも、対象スロットの装備は自動的に元へ戻る
	// （UMyProject1GameInstance::SyncAnimEventTemporaryEquipment参照）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	TArray<FName> TemporaryEquipItemIDs;

	// このMontage再生開始と同時に1回だけ再生するサウンド（未設定なら何も鳴らさない）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	class USoundBase* Sound = nullptr;
};

// --- DT_AnimSequences一覧UI用の軽量データ（デバッグメニュー等、C++からBPへ一覧を渡す用。FWarpDestinationInfoと同じ用途） ---
USTRUCT(BlueprintType)
struct FAnimSequenceRowInfo
{
	GENERATED_BODY()

	// DT_AnimSequencesの行名（PlayAnimSequenceRowDirectへ渡すRowName）
	UPROPERTY(BlueprintReadOnly, Category = "AnimEvent")
	FName RowName;

	// 行が属するTag一覧（同じTagの行をグループ表示したい場合の参考情報）
	UPROPERTY(BlueprintReadOnly, Category = "AnimEvent")
	TArray<FName> Tags;
};

// アニメーションイベントの再生ステップ1件分
USTRUCT(BlueprintType)
struct FAnimEventStep
{
	GENERATED_BODY()

	// 再生するアニメーションのカテゴリ（DT_AnimSequencesのTag）。
	// 同じTagを持つ行が複数あれば、このステップの再生開始時にその中から1つをランダムに選ぶ
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FName Tag;

	// 再生対象。NPCを選んだ場合はEventDistributorComponentが付いているActor
	// （TriggerEventPoolを呼び出したイベント起点のActor。会話中のCurrentNPCとは無関係）を指す
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	EStatTargetActor PlayTarget = EStatTargetActor::Player;

	// bLoop=trueの場合、この秒数だけモンタージュを繰り返し再生してから次のステップへ進む
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent", meta = (EditCondition = "bLoop"))
	float Duration = 0.0f;

	// true: Duration秒間ループ再生する（例：A・Bのループ待機演出）
	// false: モンタージュを1回再生し、再生終了と同時に次のステップへ進む（例：C・FINALの単発モーション）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	bool bLoop = false;

	// このステップの終わり（次のステップへ切り替わる時。最終ステップなら全ステップ完了の直前）に1回だけ適用するステータス増減
	// （FEventAction::StatToChange等と同じ仕様。UGameplayActionLibrary::ApplyStatChangeで処理するため、対応する種別もそちらに準じる）。
	// bLoop=trueでもループのたびには適用されない。イベントが強制終了された場合、途中のステップ分は適用されない。
	// StatToChange=Noneまたは増減量0なら何もしない
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	ETargetStat StatToChange = ETargetStat::None;

	// StatToChange=CustomExtraStat時の対象ExtraStats名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	FName ExtraStatName;

	// 増減量（負数で減少）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	float StatChangeAmount = 0.0f;

	// ステータスを増減させる対象。NPCはイベント起点のActor（PlayTarget=NPCと同じ）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	EStatTargetActor StatTargetActor = EStatTargetActor::Player;

	// このステップの再生開始時に1回だけプレイヤーのO・Gaugeへ加算する値（負数で減少、0なら何もしない）。
	// AMyProject1Character::AddOGauge経由のため、上昇速度％補正と閾値到達時の発動処理も通常通り行われる
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	float OGaugeAmount = 0.0f;

	// OGaugeAmount（基本増加量）への補正に使うExtraStats。チェックしたものの現在値(0〜100)を合算して
	// 「基本値 × (1 + 合計/100)」にする（例：基本25、ExStats3=100とExStats4=100を両方チェック→25×3=75）。
	// 補正はプレイヤーのExtraStatsの値を参照する。全てfalseなら基本値のまま
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	bool bOGaugeBonusFromExStats3 = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	bool bOGaugeBonusFromExStats4 = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	bool bOGaugeBonusFromExStats5 = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	bool bOGaugeBonusFromExStats6 = false;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent|Stats")
	bool bOGaugeBonusFromExStats7 = false;
};

// イベント再生中だけ表情モーフを上書きする設定1件分（DT_AnimEvents用）。
// PlayAnimSequenceEvent開始時にMorphTargetNameへValueを適用し、全ステップ完了・強制終了のどちらでも
// 適用前の値へ自動的に戻す（FAnimEventDefinition::EventFaceMorphs参照）
USTRUCT(BlueprintType)
struct FAnimEventFaceMorph
{
	GENERATED_BODY()

	// モーフを適用する対象。FAnimEventStep::PlayTargetと同じ意味（NPC＝EventDistributorComponentが付いた起点Actor）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	EStatTargetActor PlayTarget = EStatTargetActor::Player;

	// 適用するモーフターゲット名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	FName MorphTargetName;

	// 適用する値
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	float Value = 0.0f;
};

// アニメーションイベント1つ分の実体データ（DT_AnimEvents用）
USTRUCT(BlueprintType)
struct FAnimEventDefinition : public FTableRowBase
{
	GENERATED_BODY()

	// 先頭から順に再生するステップ列
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	TArray<FAnimEventStep> Steps;

	// イベント再生中に流すBGM（未設定なら何もオーバーライドせず、フィールド/部屋BGMがそのまま流れ続ける）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	TSoftObjectPtr<class USoundBase> EventBGM;

	// イベント再生中だけ上書きする表情モーフ（未設定なら何もしない）。
	// PlayAnimSequenceEvent開始時に適用し、全ステップ完了・強制終了のどちらでも元の値へ自動的に戻す
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	TArray<FAnimEventFaceMorph> EventFaceMorphs;
};

// --- セーブ画面のスロット一覧UI用の軽量データ（C++からBPへ1スロット分の見出し情報を渡す用） ---
// スロットのセーブ本体（UMyProject1SaveGame）そのものではなく、一覧に並べて表示するのに必要な項目だけを持つ。
// データが無いスロットは bHasData=false で返し、BP側は「-- 空き --」表示に使う。
USTRUCT(BlueprintType)
struct FSaveSlotDisplayInfo
{
	GENERATED_BODY()

	// Save/Load関数へ渡す内部スロット名（"SaveSlot1"〜"SaveSlot5" もしくは "AutoSave"）
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FString SlotName;

	// 手動スロットは1〜5。オートセーブスロットは0。
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 SlotIndex = 0;

	// オートセーブ専用スロットか（BP側で行の見た目や「上書き禁止」を出し分ける用）
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	bool bIsAutoSave = false;

	// このスロットにセーブデータが存在するか
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	bool bHasData = false;

	// --- ここから下は bHasData==true のときだけ意味を持つ ---

	// セーブ時にいた場所の表示名（GameInstanceのLevelDisplayNameMapで引く。未登録ならレベル名そのまま）
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FText LocationName;

	// プレイヤー名（セーブ時点）
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FString PlayerName;

	// プレイヤーレベル（セーブ時点）
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 PlayerLevel = 0;

	// 代行者ランクの表示名（セーブ時点）
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FText RankText;

	// 所持金（セーブ時点）
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 Gil = 0;

	// ゲーム内の暦（セーブ時点）
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 InGameYear = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 InGameMonth = 0;

	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 InGameDay = 0;

	// 通算経過日数（セーブ時点）
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	int32 TotalElapsedDays = 0;

	// 実時間のセーブ日時を整形済み文字列にしたもの（"2026/09/10 14:32"）。空データなら空文字。
	UPROPERTY(BlueprintReadOnly, Category = "Save")
	FString SavedAtText;
};

// --- 拘束具（足枷等）装備時の移動制限プリセット ---
UENUM(BlueprintType)
enum class ERestrainedSpeedPreset : uint8
{
	FastWalk      UMETA(DisplayName = "早歩き"),
	SlowWalk      UMETA(DisplayName = "遅い歩き")
};

UENUM(BlueprintType)
enum class ECableAttachType : uint8
{
	None          UMETA(DisplayName = "鎖なし"),
	WeaponToSub   UMETA(DisplayName = "武器本体からサブメッシュ/鉄球へ"),
	LeftToRight   UMETA(DisplayName = "左手足から右手足へ（左右連結）"),
	ToWorldObject UMETA(DisplayName = "装備からワールド上の別アクター/鉄球へ")
};

USTRUCT(BlueprintType)
struct FCableAttachmentSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cable")
	ECableAttachType AttachType = ECableAttachType::None;

	/** 鎖の見た目（マテリアル：鎖のテクスチャやタイリングを設定したもの） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cable")
	TSoftObjectPtr<UMaterialInterface> CableMaterial;

	/** 鎖の太さ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cable")
	float CableThickness = 2.0f;

	/** 鎖のセグメント数（多いほど滑らかですが物理負荷が上がります。10~20推奨） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cable", meta = (ClampMin = "1"))
	int32 NumSegments = 15;

	/** 鎖の本来の長さ（たるみ具合に影響します） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cable")
	float CableLength = 100.0f;

	/** 接続元のソケット名（例: "hand_l_socket", "Weapon_Handle"） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cable")
	FName SourceSocketName;

	/** 接続先のソケット名（例: "hand_r_socket", "Ball_Socket"） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cable")
	FName TargetSocketName;
};


// --- 装備1つ分のステータス増減設定（DT_ItemsのFItemEffectと同じ考え方の仕組み） ---
USTRUCT(BlueprintType)
struct FEquipmentStatModifier
{
	GENERATED_BODY()

	// どのステータスを増減させるか
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Stats")
	ETargetStat TargetStat = ETargetStat::None;

	// TargetStatが「カスタムステータス」の時だけ使う、ExtraStats側のキー名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Stats", meta = (EditCondition = "TargetStat == ETargetStat::CustomExtraStat"))
	FName ExtraStatName;

	/** 増減値（プラスなら上昇、マイナスなら低下） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Stats")
	float Amount = 0.0f;
};

// --- 月齢サイクルの各フェーズ設定（BP_MyGameInstanceのCyclePhaseRulesで使用） ---
USTRUCT(BlueprintType)
struct FCyclePhaseSettings
{
	GENERATED_BODY()

	/** どの状態にするか（状態A、状態B、状態C） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cycle")
	ECycleState TargetState = ECycleState::StateA;

	/** 開始日（例：1） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cycle", meta = (ClampMin = "1"))
	int32 MinDay = 1;

	/** 終了日（例：10） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cycle", meta = (ClampMin = "1"))
	int32 MaxDay = 10;

	/** この状態に切り替わった時にログへ表示するメッセージ（エディタで自由に変更可） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cycle", meta = (MultiLine = "true"))
	FText PhaseChangeMessage;

	/** メインウィンドウの状態表示（Text_ki）に出すフェーズ名（例：排卵期）。空なら通常サイクルは「状態A」等、妊娠中／産後は各段階の既定名を表示する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cycle")
	FText PhaseDisplayName;

	/** このフェーズの間だけ有効なステータス補正（装備と同じ仕組みで、フェーズが変わると自動的に元に戻る） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cycle")
	TArray<FEquipmentStatModifier> StatModifiers;

	// 💡将来の拡張：ここに「この状態の時の攻撃力補正倍率」などを足すことも可能です！
};

// --- 装備品データの構造体 ---
USTRUCT(BlueprintType)
struct FEquipmentData : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment", meta = (DisplayName = "開発用メモ（アイテム名）"))
	FString DevMemo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	EEquipmentSlot TargetSlot = EEquipmentSlot::Torso;

	// 柔らかい服や変形する装備用（Tシャツなど）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	TSoftObjectPtr<USkeletalMesh> EquipSkeletalMesh;

	// 固いアクセサリー用（ネックレス腕輪・足輪など）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment")
	TSoftObjectPtr<UStaticMesh> EquipStaticMesh;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Offset")
	float HeightOffset = 0.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Offset")
	FRotator AnkleRotationOffset = FRotator::ZeroRotator;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Offset")
	FRotator ToeRotationOffset = FRotator::ZeroRotator;


	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Cable")
	FCableAttachmentSettings CableSettings;

	// ============================================================================
	// 薄地装備（ボディテクスチャ重ね合わせ方式）用の設定
	// ============================================================================

	/** 薄地装備としてボディに直接重ねるテクスチャ（未設定なら通常のメッシュ装備として処理） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|BodyOverlay")
	TSoftObjectPtr<UTexture2D> OverlayTexture;

	/** マテリアル内のテクスチャパラメータ名（デフォルト: "Overlay_Tex"） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|BodyOverlay")
	FName TextureParamName = FName("Overlay_Tex");

	/** マテリアル内の不透明度（アルファ）パラメータ名（デフォルト: "Overlay_Opacity"） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|BodyOverlay")
	FName OpacityParamName = FName("Overlay_Opacity");

	/** 基本となる不透明度（0.0 〜 1.0） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|BodyOverlay", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DefaultOpacity = 1.0f;

	/** マテリアル内のカラー乗算パラメータ名（デフォルト: "Overlay_Color"） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|BodyOverlay")
	FName ColorParamName = FName("Overlay_Color");

	/** 装備の色を変更・乗算するためのカラー値 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|BodyOverlay")
	FLinearColor ColorMultiplier = FLinearColor::White;

	// ============================================================================
	// インナー透け防止用の非表示設定（胴装備・腰装備のみ使用）
	// ============================================================================

	/** この胴装備を着ている間、上半身インナーを非表示にする */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|InnerVisibility", meta = (EditCondition = "TargetSlot == EEquipmentSlot::Torso"))
	bool bHideInnerUpper = false;

	/** この胴装備・腰装備・脚装備を着ている間、下半身インナーを非表示にする */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|InnerVisibility", meta = (EditCondition = "TargetSlot == EEquipmentSlot::Torso || TargetSlot == EEquipmentSlot::Waist || TargetSlot == EEquipmentSlot::Legs"))
	bool bHideInnerLower = false;

	// ============================================================================
	// 装備ロック（手枷・拘束具・呪物など、装備者が自力で外せない装備）
	// bRestrictsMovement とは完全に独立。拘束具でも自由に外せる物を作れるし、
	// 移動制限のないピアス等でも「自力では外せない」設定にできる。
	// 解除は鍵アイテム／専門ショップ／破壊ポイント経由の
	// AMyProject1Character::ForceRemoveLockedEquipment() でのみ可能。
	// ============================================================================

	/** trueの場合、装備メニューの「外す」では外せなくなる（拘束・呪い共通） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Lock")
	bool bCannotUnequipManually = false;

	/** 専門ショップ（EShopModeCategory::Restraint）での解除費用。bCannotUnequipManually時のみ意味を持つ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Lock", meta = (EditCondition = "bCannotUnequipManually", ClampMin = "0"))
	int32 UnlockPrice = 500;

	/** ショップ解除に必要な職人レベル（AShopNPCBase::ShopLevelがこの値以上でないと解除できない） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Lock", meta = (EditCondition = "bCannotUnequipManually", ClampMin = "1"))
	int32 UnlockLevel = 1;

	/** trueにすると、医者ショップ（ピアス）で除去された時に壊れた扱いになり、インベントリからも1個消える。falseなら除去後もインベントリに残る */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Lock", meta = (EditCondition = "bCannotUnequipManually"))
	bool bDestroyOnShopRemoval = false;

	// ============================================================================
	// 拘束具（足枷等）による移動制限・アニメーション変更
	// 実際の速度数値／差し替え先ABPは GameInstance 側で一元管理する（ここではON/OFFと選択のみ）
	// ============================================================================

	/** この装備を着けている間、移動速度を制限する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Restraint")
	bool bRestrictsMovement = false;

	/** 制限する速度の種類（GameInstanceに設定した早歩き／遅い歩きのどちらを使うか） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Restraint", meta = (EditCondition = "bRestrictsMovement"))
	ERestrainedSpeedPreset SpeedPreset = ERestrainedSpeedPreset::FastWalk;

	/** この装備を着けている間、移動用アニメーション（ABP／ブレンドスペース）をGameInstance側の拘束用ABPに差し替える */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Restraint")
	bool bOverridesLocomotionAnim = false;

	/** 差し替え先ABPの番号（GameInstanceの Restrained Anim Blueprint Classes 配列のエレメント番号、0始まり） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Equipment|Restraint", meta = (EditCondition = "bOverridesLocomotionAnim", ClampMin = "0"))
	int32 LocomotionAnimIndex = 0;

};

// --- ExtraStatsとモーフターゲットを連動させるための設定 ---
USTRUCT(BlueprintType)
struct FExtraStatMorphConfig
{
	GENERATED_BODY()

	// 連動させたいメッシュ側のモーフターゲット名
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	FName MorphTargetName;

	// ステータスの数値をモーフ値(0.0〜1.0)に変換するための基準値（最大値）
	// 例：100.0 に設定すると、ステータスが 50 の時にモーフは 0.5 になります。
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Morph")
	float MaxStatValue = 100.0f;
};

// --- オーバーレイ（テクスチャ）のカテゴリ ---
UENUM(BlueprintType)
enum class EOverlayCategory : uint8
{
	Scar    UMETA(DisplayName = "傷（Scar）"),
	Tattoo  UMETA(DisplayName = "タトゥー（Tattoo）"),
	Makeup  UMETA(DisplayName = "化粧（Makeup）")
};

// ============================================================================
// ★ 病気専用（治すだけ：治療費用のみ、購入価格は不要）
// ============================================================================
USTRUCT(BlueprintType)
struct FDiseaseTreatmentDataRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Disease Treatment")
	FString DisplayName = TEXT("病気治療");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Disease Treatment", meta = (MultiLine = true))
	FText Description;

	/** 体から病気を取り除く（治療する）のに必要な費用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Disease Treatment|Economy")
	int32 TreatmentPrice = 500;

	/** ★新設：要求される医術レベル（普通の村医者では治せない奇病・死の呪いなど） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Disease Treatment|Requirements", meta = (ClampMin = "1"))
	int32 ItemLevel = 1;

	// ステータス補正値（罹患中だけ効く。装備と同じ仕組みで、＋ボタンで好きなステータスを好きな数だけ追加可能）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Disease Treatment|Stats")
	TArray<FEquipmentStatModifier> StatModifiers;
};

// ============================================================================
// ★ 刺青専用（売り買い両方：施術費と除去費）
// ============================================================================
USTRUCT(BlueprintType)
struct FSkinOverlayDataRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	EOverlayCategory Category = EOverlayCategory::Tattoo;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FString DisplayName = TEXT("新しい刺青");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Info", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	TSoftObjectPtr<UTexture2D> OverlayTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FName TextureParamName = FName("Overlay_Tex");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FName OpacityParamName = FName("Overlay_Opacity");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DefaultOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FLinearColor ColorMultiplier = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FName ColorParamName = FName("Overlay_Color");

	/** ショップでの施術（購入）価格 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Economy")
	int32 BuyPrice = 1000;

	/** 除去（消去）にかかる費用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Economy")
	int32 RemovePrice = 3000;

	/** 要求される技術レベル（呪いの強さなど。職人のShopLevelがこれ未満なら店に並ばない） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Requirements", meta = (ClampMin = "1"))
	int32 ItemLevel = 1;

	// ステータス補正値（刻まれている間だけ効く。装備と同じ仕組みで、＋ボタンで好きなステータスを好きな数だけ追加可能）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Stats")
	TArray<FEquipmentStatModifier> StatModifiers;
};


// --- キャラクターの「タトゥー箱（インベントリ枠）」に入れる要素の状態 ---
USTRUCT(BlueprintType)
struct FActiveSkinOverlayState
{
	GENERATED_BODY()

	/** データテーブルの行名（ID） */
	UPROPERTY(BlueprintReadOnly, Category = "Skin Overlay")
	FName RowName = NAME_None;

	/** 現在の不透明度（ゲーム中に傷が薄くなるなどの動的変化に対応用） */
	UPROPERTY(BlueprintReadWrite, Category = "Skin Overlay")
	float CurrentOpacity = 1.0f;
};

// ============================================================================
// ★ 傷跡専用（治すだけ：整形費用のみ、購入価格は不要）
// ============================================================================
USTRUCT(BlueprintType)
struct FScarDataRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FString DisplayName = TEXT("新しい傷跡");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Info", meta = (MultiLine = true))
	FText Description;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	TSoftObjectPtr<UTexture2D> OverlayTexture;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FName TextureParamName = FName("Overlay_Tex");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FName OpacityParamName = FName("Overlay_Opacity");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float DefaultOpacity = 1.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FLinearColor ColorMultiplier = FLinearColor::White;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay")
	FName ColorParamName = FName("Overlay_Color");

	/** 綺麗に整形（消去）するのにかかる費用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Economy")
	int32 RemovePrice = 1500;

	/** ★新設：要求される技術レベル（名医じゃないと消せない深い古傷など） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Requirements", meta = (ClampMin = "1"))
	int32 ItemLevel = 1;

	// ステータス補正値（残っている間だけ効く。装備と同じ仕組みで、＋ボタンで好きなステータスを好きな数だけ追加可能）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Skin Overlay|Stats")
	TArray<FEquipmentStatModifier> StatModifiers;
};

// ============================================================================
// ★ ピアス専用（売り買い両方：装着費と取り外し費）
// ============================================================================
USTRUCT(BlueprintType)
struct FPiercingDataRow : public FTableRowBase
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piercing")
	FString DisplayName = TEXT("ピアスの名前");

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piercing", meta = (MultiLine = true))
	FText Description;

	/** ピアスを新しく装着（購入）する価格 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piercing|Economy")
	int32 BuyPrice = 2000;

	/** ピアスを取り外す（除去）のにかかる費用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piercing|Economy")
	int32 RemovePrice = 500;

	/** ★新設：要求される技術レベル（呪いのピアスなど。職人のShopLevelがこれ未満なら店に並ばない） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piercing|Requirements", meta = (ClampMin = "1"))
	int32 ItemLevel = 1;

	// ステータス補正値（装着中だけ効く。装備と同じ仕組みで、＋ボタンで好きなステータスを好きな数だけ追加可能）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Piercing|Stats")
	TArray<FEquipmentStatModifier> StatModifiers;
};

USTRUCT(BlueprintType)
struct FOverlayShopItemInfo
{
	GENERATED_BODY()

	/** データテーブル上の共通ID（"1", "2" など） */
	UPROPERTY(BlueprintReadOnly, Category = "Shop Item")
	FName RowName = NAME_None;

	/** 表示用の日本語アイテム名 */
	UPROPERTY(BlueprintReadOnly, Category = "Shop Item")
	FString DisplayName = TEXT("");

	/** アイテムの説明テキスト */
	UPROPERTY(BlueprintReadOnly, Category = "Shop Item")
	FText Description = FText::GetEmpty();

	/** 施術（購入・追加）に必要な費用 */
	UPROPERTY(BlueprintReadOnly, Category = "Shop Item")
	int32 BuyPrice = 0;

	/** 除去（消去・治療）に必要な費用 */
	UPROPERTY(BlueprintReadOnly, Category = "Shop Item")
	int32 RemovePrice = 0;

	/** 【重要】現在プレイヤーが既にこれを施術・装着・感染しているかどうかのフラグ */
	UPROPERTY(BlueprintReadOnly, Category = "Shop Item")
	bool bIsOwned = false;
};

// ============================================================================
// ★ 代行者クラスの等級：昇格条件・昇格ボーナス（データテーブル用）
// 行名（RowName）は、昇格「先」のEAdventurerRankの名前（"Rank4"など）と一致させる想定。
// ============================================================================
USTRUCT(BlueprintType)
struct FAdventurerRankData : public FTableRowBase
{
	GENERATED_BODY()

	// UIに出す表示名（演出用に自由文言を入れられるよう、UENUMのDisplayNameとは別に持つ）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rank")
	FText DisplayName;

	/** 昇格に必要な最低レベル */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rank|Requirement", meta = (ClampMin = "1"))
	int32 RequiredLevel = 1;

	/** 昇格に必要な累計クエストクリア数 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rank|Requirement", meta = (ClampMin = "0"))
	int32 RequiredCompletedQuests = 0;

	/** 昇格に必要な名声値（FCharacterStats::Fame） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rank|Requirement")
	float RequiredFame = 0.0f;

	/** 昇格試験クエストの達成などを示すフラグ条件（空欄なら不要） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rank|Requirement")
	FName RequiredFlag;

	/** 昇格時に一度だけ加算されるステータス補正（装備と同じFEquipmentStatModifierの仕組みを再利用） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rank|Reward")
	TArray<FEquipmentStatModifier> RankUpBonuses;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Rank|Visual")
	UTexture2D* RankIcon = nullptr;
};