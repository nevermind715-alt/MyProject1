#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "MyProject1Types.h"
#include "QuestItemPoint.generated.h"

// このアクタでアイテムを渡す（Acquire）か回収する（Absorb）か、アイテムを一切介さずインタラクトのみ扱う（InteractOnly）かの選択
UENUM(BlueprintType)
enum class EItemInteractMode : uint8
{
	Acquire      UMETA(DisplayName = "取得させる（渡す）"),
	Absorb       UMETA(DisplayName = "回収する（奪う/消費させる）"),
	InteractOnly UMETA(DisplayName = "アイテムなし（インタラクトのみ）")
};

/**
 * レベルに置いて、インタラクトするとアイテムを渡す/回収する汎用ギミック。
 * 「お供え物をする」「ゴミを拾う」といったお使いクエストの目的地として使う想定。
 *
 * - Acquireモードは InventoryComponent::AddItem が内部で QuestComponent::UpdateGatherObjective を
 *   自動的に呼ぶため、収集(Gather)クエストと特別な連携コードなしにそのまま連動する。
 * - Absorbモードで TalkProgressQuestID を設定すると、成功時に QuestComponent::UpdateTalkObjective を呼ぶ。
 *   これはNPCと会話した時と全く同じ経路（Delivery型クエストのRequiredTalkNPCIDsが見るのはNPCではなく
 *   AActor*とTagsの一致だけ）なので、このアクタ自身のTagsにRequiredTalkNPCIDsと同じ名前を1つ追加しておけば、
 *   「話す」代わりに「供える」でクエストチェーンを進められる。
 * - InteractOnlyモードはアイテムのやり取りを一切せず、インタラクトした時点で常に成功扱いになる。
 *   墓に手を合わせる、神社にお参りする、といった「アイテムを介さないが台詞とクエスト進捗だけ発生させたい」場面向け。
 */
UCLASS()
class MYPROJECT1_API AQuestItemPoint : public AActor
{
	GENERATED_BODY()

public:
	AQuestItemPoint();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

public:
	// --- 見た目 ---
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UStaticMeshComponent* Mesh;

	/** 将来、アニメ付き（スケルタル）モデルを使いたい場合用。Meshと同時に存在するが、
	    実際に使うのは基本どちらか片方だけで、使わない方はメッシュ未設定のまま空にしておけばよい */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class USkeletalMeshComponent* SkeletalMesh;

	/** 落書きを壁に貼り付ける等、平面の見た目だけを表示したい時に使う（例：落書き消しクエスト） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class UDecalComponent* Decal;

	/** プレイヤーの接近を検知するための当たり判定（インタラクト用のMesh側コリジョンとは別。ApproachSound専用） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Components")
	class USphereComponent* ApproachTrigger;

	// --- 表示名 ---
	/** このポイントの名前（WBP_NPCNameに渡して表示する用）。空欄なら名前表示をしない想定 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Display")
	FString PointName;

	/** このポイントをターゲットできる距離(cm)。0以下ならプレイヤーのInteractRangeを使う。
	    壁越しに隣の部屋/家から選ばれてしまう時に、小さい値（例：100〜150）を設定する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Display")
	float TargetRangeOverride = 0.0f;

	// --- 会話（インタラクトで会話を開く） ---
	/** 会話データテーブル（DT_Dialogs）。DialogRowNameまたはSuccessDialogRowNameとセットで設定する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Dialog")
	class UDataTable* DialogTable = nullptr;

	/** 空欄でなければ、インタラクトした時にDialogTableのこの行から会話を開始する。
	    会話を開始した場合、このアクタ自身のアイテム授受・クエスト連携・成功ログ・使用済み化などは一切実行しない
	    （お金・フラグ・ワープなどは会話の選択肢側のアクションで行う）。話者名は、会話行のSpeakerNameがあればそれ、無ければPointNameを使う。
	    宿屋のドア等で「泊まりますか？」の選択肢（PayGil＋GrantFlag/Warp）を出す用途を想定 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Dialog")
	FName DialogRowName;

	/** 空欄でなければ、インタラクトが成功した後にDialogTableのこの行から会話を開始する。
	    DialogRowNameと違い、アイテム授受・クエスト連携・使用済み化などを先に実行してから会話を開く（失敗時は開かない）。
	    会話側のアクション（AcceptQuest／TriggerEvent等）でクエストやイベントプールを起動する用途を想定。
	    TriggerEventを使う場合は、このアクタにEventDistributorComponentを付けてEventPoolDataTableを設定する。
	    この欄を設定したポイントは、EventDistributorComponentがあっても成功時の自動抽選はしない（会話側で起動する）。
	    暗転セリフは会話行のActionType=ShowTextDuringFadeで出す（bShowSuccessLogAsFadeNarrationは無効になり、SuccessLogTextは通常のログになる）。
	    DialogRowNameが設定されている場合はそちらが優先され、この欄は使われない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Dialog")
	FName SuccessDialogRowName;

	// --- アイテム設定 ---
	/** 取得させるか、回収するか、アイテムなしのインタラクトのみか */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact")
	EItemInteractMode Mode = EItemInteractMode::Acquire;

	/** 対象アイテム（DT_ItemDataの行名）。空欄（None）ならアイテムのやり取りをせず、お金だけのポイントにできる。InteractOnlyモードでは未使用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact", meta = (EditCondition = "Mode != EItemInteractMode::InteractOnly"))
	FName ItemID;

	/** 個数。InteractOnlyモードでは未使用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact", meta = (ClampMin = "1", EditCondition = "Mode != EItemInteractMode::InteractOnly"))
	int32 Amount = 1;

	/** 増減するお金（ギル）。Acquireなら渡す、Absorbなら回収する。0ならお金のやり取りなし。InteractOnlyモードでは未使用 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact", meta = (ClampMin = "0", EditCondition = "Mode != EItemInteractMode::InteractOnly"))
	int32 GilAmount = 0;

	// --- ログ ---
	/** インタラクト成功時にログへ流す台詞（空欄なら何も流さない） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Log")
	FString SuccessLogText;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Log")
	ELogMessageType SuccessLogType = ELogMessageType::System;

	/** trueなら、SuccessLogTextをログではなく暗転セリフ（会話の「暗転中にセリフを表示する」と同じ演出：暗転→クリックで読み進め→明転）で出す。
	    改行で複数ページに分かれる。成功ログ以外の成功後処理（クエスト連携・イベント分岐・効果音・使用済み化）は、
	    暗転セリフを読み終えた直後（まだ画面が真っ暗な間。明転が始まる前）に行う。SuccessLogTextが空欄、または暗転を始められない場合は通常のログ表示になる。
	    AnimEventIDとの併用は未検証（アニメーション再生完了後に暗転セリフが始まる） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Log")
	bool bShowSuccessLogAsFadeNarration = false;

	/** 失敗時（Absorbでアイテム不足/カバンが満杯/使用済み）に流す台詞。空欄なら既定の文言を使う */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Log")
	FString FailureLogText;

	// --- クエスト連携 ---
	/** 空欄でなければ、インタラクト成功時にこのQuestIDのクエストを受注する（UQuestComponent::AcceptQuest。
	    会話のEDialogActionType::AcceptQuestと同じ処理なので、受注ログ・AcceptFlag付与・受注音も同様に発生する）。
	    受注できない状態（受注済み/クリア済み/クールダウン中/受注条件未達）の時は、アイテムの授受や使用済み化を行う前に
	    その理由をシステムログに出してインタラクト自体を失敗扱いにする（FailureLogText・FailureRemoveFlagは使わない）。
	    InteractOnlyモードと組み合わせれば「掲示物や依頼人の置き手紙を調べると受注できる」ポイントになる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Quest")
	FName AcceptQuestID;

	/** 空欄でなければ、成功時にこのQuestIDのUpdateTalkObjectiveを呼ぶ（Delivery型クエストの「話した」扱いにする）。
	    このアクタのTagsに、そのクエストのRequiredTalkNPCIDsと同じ名前を1つ追加しておくこと */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Quest")
	FName TalkProgressQuestID;

	/** 空欄でなければ、プレイヤーがこのフラグを持つまで非表示・当たり判定OFFにしておく
	    （NPCと会話してAddFlagされるまでこの供物台/回収ポイントの存在自体を隠したい時に使う） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Quest")
	FName RequiredFlag;

	/** 空欄でなければ、プレイヤーがこのフラグを持っている間はインタラクトできなくする（ターゲット対象から外れる）。
	    見た目と当たり判定はそのままなので、ドアのメッシュ等は消えない。フラグが外れると再びインタラクトできる。
	    宿屋の会話で支払い後にフラグを立て、泊まっている間は再度話しかけられないようにする用途を想定
	    （AWarpPortalのRequiredFlag/bAutoClearFlagと同じフラグ名を指定する） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Quest")
	FName InteractDisabledWhileFlag;

	/** 空欄でなければ、インタラクト成功時にプレイヤーからこのフラグを消去する。
	    AnimEventID再生ありの場合は、他の成功後処理と同じくアニメーション再生完了後に消去する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Quest")
	FName SuccessRemoveFlag;

	/** 空欄でなければ、インタラクト失敗時（Absorbでアイテム不足/カバンが満杯/使用済み）にプレイヤーからこのフラグを消去する。
	    成功率つき追加抽選（Chance Outcome）の失敗はここには含まれない（ChanceFailureActionsで指定する） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Quest")
	FName FailureRemoveFlag;

	// --- 使用回数 ---
	/** trueなら成功後に使用済みとなり、以後インタラクトできなくなる（ゴミ拾いなど）。
	    falseなら何度でも使える（賽銭箱など） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact")
	bool bOneTimeUse = false;

	/** 使用済みかどうか（bOneTimeUse時のみ意味を持つ） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Item Interact")
	bool bUsed = false;

	/** 空欄でなければ、bOneTimeUseで使用した瞬間にプレイヤーへこのフラグを付与する。
	    称号フラグはセーブ／レベル遷移をまたいで復元されるため、別レベルへ行って戻っても「使用済み」を維持できる。
	    空欄の場合は従来どおりセッション内のみ有効（レベル再ロードで復活する）。
	    周回させたい場合はクエストのCompletionRemoveFlag等でこのフラグを消すこと */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact", meta = (EditCondition = "bOneTimeUse"))
	FName UsedFlag;

	// --- 成功率つき結果分岐（情報収集ポイント等、施設内で完結する成功/失敗判定向け） ---
	// 通常の成功判定（Acquire/Absorb/InteractOnly）が成功した後に、さらにChanceSuccessPercentで
	// 成功/失敗を追加抽選する。ワープやGameInstanceのイベント状態を新たに作らず、
	// 「今アクティブなイベント」の枠内でその場完結の成功報酬／失敗退場を行うための仕組み。

	/** trueにすると、この下の追加抽選（成功率）を有効にする。falseなら従来通り評価されない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Chance Outcome")
	bool bUseChanceOutcome = false;

	/** 追加抽選の成功率（0〜100%） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Chance Outcome", meta = (EditCondition = "bUseChanceOutcome", ClampMin = "0.0", ClampMax = "100.0"))
	float ChanceSuccessPercent = 100.0f;

	/** 追加抽選に成功した時に実行するアクション（お金/フラグ付与など）。その場で完結し、施設からは出ない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Chance Outcome", meta = (EditCondition = "bUseChanceOutcome"))
	TArray<FEventAction> ChanceSuccessActions;

	/** trueなら、追加抽選に失敗した時にUMyProject1GameInstance::ResolveActiveEvent(false)を呼ぶ。
	 *  このItemPointが置かれている施設イベント（FEventDefinition）のFailureActionsが実行され、
	 *  ReturnWarpIDへ自動的に戻される（退場）。falseなら、代わりにChanceFailureActionsをその場で実行するだけで退場しない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Chance Outcome", meta = (EditCondition = "bUseChanceOutcome"))
	bool bResolveActiveEventOnChanceFailure = true;

	/** 追加抽選に失敗し、かつbResolveActiveEventOnChanceFailure=falseの時に実行するアクション */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Chance Outcome", meta = (EditCondition = "bUseChanceOutcome && !bResolveActiveEventOnChanceFailure"))
	TArray<FEventAction> ChanceFailureActions;

	/** 追加抽選に失敗した時にログへ流す台詞（空欄なら何も流さない）。鍵開けの失敗など、失敗しても施設から退場させない箱向け */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Chance Outcome", meta = (EditCondition = "bUseChanceOutcome"))
	FString ChanceFailureLogText;

	// --- アニメーションイベント ---
	/** 空欄でなければ、インタラクト成功時にDT_AnimEvents（UMyProject1GameInstance::AnimEventDataTable）のこの行を
	    再生する（GameplayActionLibraryのEDialogActionType::PlayAnimSequenceと同じ経路。イベント抽選・ワープは経由しない）。
	    再生対象はFAnimEventStep::PlayTargetで決まる（Player想定。このアクタ自身はSecondaryContextActorとして渡すが、
	    ACharacterではないためPlayTarget=NPCを対象にしても再生されない）。
	    設定した場合、下のSuccessLogText等（成功ログ・クエスト連携・イベント分岐・効果音・使用済み化）は
	    アニメーション再生完了まで遅延される。再生中、このアクタ自身は非表示になる（完了後に元の表示へ戻る）。
	    空欄なら従来通り即座に実行する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Animation")
	FName AnimEventID;

	/** trueなら、AnimEventID再生の開始前暗転が明けるまでの間（画面が真っ暗な間）に、プレイヤーの位置（XY）と向き（Yaw）を
	    このアクタのものへ合わせてから再生する。高さ（Z）は変えない。再生後もプレイヤーはその位置・向きのまま残る。
	    falseならインタラクトした時の位置・向きのまま再生する（従来通り）。AnimEventIDが空欄なら無効 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Animation")
	bool bAlignPlayerToPointOnAnimEvent = false;

	// --- 接近でフラグを立てる（見えない踏み込みトリガーとして使う） ---
	/** 空欄でなければ、プレイヤー（Playerタグ）がApproachTrigger（球。半径はApproachTriggerのSphere Radiusで調整）に
	    入った時に、プレイヤーへこのフラグを付与する。ANPCSpawnerのRequiredFlagにこのフラグを指定すれば、
	    「範囲に踏み込むと敵が湧く」になる。RequiredFlagが未達の間はActorごと当たり判定がOFFなので、
	    RequiredFlag（例：QuestNPCのHostileFlag）を持つまでは踏み込んでも発動しない */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Approach Trigger")
	FName ApproachGrantFlag;

	/** trueなら、このポイントをインタラクト対象（ターゲットカーソル）から外す（"NPC"タグを外す）。
	    メッシュ等を空にして見えなくしたトリガー専用ポイント向け。外さないと、見えないのに近づくとターゲットされてしまう */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Approach Trigger")
	bool bApproachTriggerOnly = false;

	// --- 演出 ---
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Audio")
	class USoundBase* InteractSound = nullptr;

	// --- 接近音 ---
	/** 空欄でなければ、プレイヤーがApproachTrigger（当たり判定の球）に入った時にこの音を鳴らす */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Approach Sound")
	class USoundBase* ApproachSound = nullptr;

	/** trueなら最初の1回だけ鳴らし、以後同じプレイができるまで鳴らさない。falseなら範囲に入るたびに毎回鳴らす */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Item Interact|Approach Sound")
	bool bApproachSoundOnce = true;

	/** プレイヤーがインタラクトした時に呼ぶ */
	UFUNCTION(BlueprintCallable, Category = "Item Interact")
	void TryInteract(class AMyProject1Character* Interactor);

private:
	/** RequiredFlag運用時の初期化。プレイヤー生成と、別レベルからのステータス復元(ApplyPendingCharacterLoad)を
	    待ってからRequiredFlagを評価する。復元はAddFlagを経由せずUnlockedFlagsを一括代入するためOnFlagAddedが
	    飛ばず、BeginPlay一度きりの判定ではレベル遷移後に取りこぼす。成立するまで短間隔でリトライする
	    （ANPCSpawner::InitFlagSpawnWhenReady / AQuestNPCBase::InitFlagVisibilityWhenReadyと同じ対策） */
	void InitFlagVisibilityWhenReady();

	/** RequiredFlag / UsedFlag の所持状況に応じて、表示/当たり判定のON・OFFを切り替える */
	void UpdateFlagVisibility(const class AMyProject1Character* PlayerChar);

	/** InteractDisabledWhileFlagの所持状況に応じて、ターゲット対象（"NPC"タグ）のON・OFFを切り替える。
	    bApproachTriggerOnlyの場合は、もともと対象外なので常にタグ無しのまま */
	void UpdateInteractableByFlag(const class AMyProject1Character* PlayerChar);

	/** bOneTimeUse使用済みの見た目（メッシュ非表示・当たり判定OFF）を適用する。
	    ライブ消費時と、UsedFlag復元による「戻ってきたら既に使用済み」時の両方から呼ぶ */
	void ApplyUsedState();

	/** プレイヤーがフラグを獲得した時に呼ばれる（OnFlagAddedの購読先）。RequiredFlag一致時のみ表示を更新する */
	UFUNCTION()
	void OnPlayerFlagAdded(FName FlagName);

	/** プレイヤーがフラグを失った時に呼ばれる（OnFlagRemovedの購読先）。RequiredFlag一致時のみ再び非表示に戻す。
	    クエストのCompletionRemoveFlagをRequiredFlag（＝AcceptFlag）と同じ名前にしておくと、報告＝クリアで消える */
	UFUNCTION()
	void OnPlayerFlagRemoved(FName FlagName);

	/** InitFlagVisibilityWhenReadyのリトライ用タイマー・試行回数、および購読済みフラグ */
	FTimerHandle FlagInitTimerHandle;
	int32 FlagInitAttempts = 0;
	bool bFlagDelegatesBound = false;

	/** ApproachTriggerにプレイヤーが入った時に呼ばれる。ApproachSoundを鳴らす */
	UFUNCTION()
	void OnApproachTriggerBeginOverlap(class UPrimitiveComponent* OverlappedComp, class AActor* OtherActor, class UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult);

	/** ApproachSoundを既に鳴らしたか（bApproachSoundOnce用） */
	bool bApproachSoundPlayed = false;

	/** インタラクト成功時（アニメーションなし）はTryInteractから直接、AnimEventID再生ありの場合は
	    OnInteractAnimEventFinishedから呼ぶ、成功後処理（ログ・クエスト連携・イベント分岐・効果音・使用済み化）の本体 */
	void FinalizeInteractSuccess(class AMyProject1Character* Interactor);

	/** FinalizeInteractSuccessの、成功ログ以外の成功後処理（クエスト連携・イベント分岐・効果音・使用済み化）。
	    暗転セリフで成功ログを出す場合は、読了直後・明転前（OnSuccessNarrationClosed）から呼ぶ */
	void FinalizeInteractSuccessAfterLog(class AMyProject1Character* Interactor);

	/** 成功ログを暗転セリフで出している間だけ、そのUDialogComponent::OnDialogClosedを購読する先。
	    暗転セリフの全行読了（OnFadeNarrationClosed。まだ真っ暗で、この直後に明転が始まる）の時に、残りの成功後処理を進めて購読を解除する */
	UFUNCTION()
	void OnSuccessNarrationClosed();

	/** 暗転セリフの完了待ち中のプレイヤーと、購読中のDialogComponent（OnSuccessNarrationClosedで解除するため保持） */
	TWeakObjectPtr<class AMyProject1Character> NarrationInteractor;
	TWeakObjectPtr<class UDialogComponent> NarrationDialogComp;

	/** AnimEventID再生完了後にFinalizeInteractSuccessへ渡すためのInteractorの記憶 */
	TWeakObjectPtr<class AMyProject1Character> PendingAnimEventInteractor;

	/** AnimEventIDの再生をこのアクタが開始して完了待ちしている間だけtrue。
	    UMyProject1GameInstance::OnAnimSequenceEventFinishedは全アクタ共通のグローバル通知のため、
	    他のアクタ（NPCとの会話等）が開始したアニメーションイベントの完了通知を誤って拾わないためのガード */
	bool bWaitingForAnimEventCompletion = false;

	/** UMyProject1GameInstance::OnAnimSequenceEventFinishedの購読先。
	    bWaitingForAnimEventCompletion=trueの時だけFinalizeInteractSuccessを呼ぶ */
	UFUNCTION()
	void OnInteractAnimEventFinished(bool bCompletedNormally);
};
