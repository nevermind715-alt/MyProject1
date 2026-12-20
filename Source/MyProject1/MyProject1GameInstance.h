#pragma once

#include "CoreMinimal.h"
#include "Engine/GameInstance.h"
#include "Engine/DataTable.h"
#include "MyProject1Types.h" // ★ワープ先の構造体を使うために追加
#include "MyProject1GameInstance.generated.h"


class UAnimMontage;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnWarpFadeOutRequested);
// ShowTextDuringFadeのナレーション全行読了後、WBP_LoadingScreen側へ「今から明転を開始してよい」と合図する。
// WBP_LoadingScreenは通常OnAnimationFinishedで自動的に明転するが、ナレーション中はその自動遷移を止め、
// このイベントを受けて初めてStartFadeIn相当の処理を呼ぶ必要がある（BP側の対応が必須）
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnNarrationReadyToFadeIn);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_FiveParams(FOnInGameTimeChanged, int32, Year, int32, Month, int32, Day, int32, Hour, int32, Minute);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnDayChangedSignature);
// 状態表示（フェーズ名）が変わりうるタイミング（日付変更／妊娠開始）で鳴る。メインウィンドウの状態表示の更新用
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnCycleDisplayChangedSignature);

// PlayAnimSequenceEventの完了通知。bCompletedNormally=trueは全ステップ再生完了、falseは対象/アセット不備などで開始できなかった場合
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnAnimSequenceEventFinished, bool, bCompletedNormally);

UCLASS()
class MYPROJECT1_API UMyProject1GameInstance : public UGameInstance
{
	GENERATED_BODY()

public:

	UPROPERTY(BlueprintAssignable, Category = "Time")
	FOnInGameTimeChanged OnInGameTimeChanged;

	UPROPERTY(BlueprintAssignable, Category = "Time")
	FOnDayChangedSignature OnDayChangedDelegate;

	// 現在のゲーム内時間を「分」だけで持つ（0〜1439） 例：8時間 * 60 = 480
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Time")
	int32 CurrentTimeInMinutes = 480;

	// 現実時間の何秒で、ゲーム内の1分を進めるか（初期値5.0秒 ＝ 現実2時間でゲーム内1日）
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time")
	float RealSecondsPerGameMinute = 5.0f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Calendar")
	int32 CurrentYear = 2026;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Calendar")
	int32 CurrentMonth = 4;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Calendar")
	int32 CurrentDay = 11;

	
	// （ゲーム内時間が1日進むたびに+1される絶対的なカウンター）
	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Time|Calendar")
	int32 TotalElapsedDays = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Calendar")
	TArray<FCyclePhaseSettings> CyclePhaseRules;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Time|Calendar")
	ECycleState CurrentCycleState;

	// --- 妊娠サイクル（通常の月齢サイクル → 妊娠10ヶ月 → 産後の回復期 → 通常に戻って抽選再開） ---

	/** 現在のサイクルの段階。Normal以外の間は月齢サイクルの進行と妊娠抽選が止まる */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Time|Pregnancy")
	ECycleMode CycleMode = ECycleMode::Normal;

	/** 現在の段階（CycleMode）が始まった日のTotalElapsedDays。Normalの月齢サイクルの起点も兼ねる（0＝ゲーム開始日） */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Time|Pregnancy")
	int32 CycleStartDay = 0;

	/** 妊娠中／産後の回復期が終わる日のTotalElapsedDays（この日になったら次の段階へ進む）。Normalの間は-1 */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Time|Pregnancy")
	int32 CycleModeEndDay = -1;

	/** 妊娠中に使うフェーズ表（MinDay/MaxDayは妊娠開始日を1日目とした日数）。空でも進行自体は動く */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy")
	TArray<FCyclePhaseSettings> PregnancyPhaseRules;

	/** 産後の回復期に使うフェーズ表（MinDay/MaxDayは回復期開始日を1日目とした日数）。空でも進行自体は動く */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy")
	TArray<FCyclePhaseSettings> PostpartumPhaseRules;

	/** 妊娠期間（ゲーム内カレンダーの月数） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy", meta = (ClampMin = "1"))
	int32 PregnancyDurationMonths = 10;

	/** 産後の回復期間（日数） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy", meta = (ClampMin = "1"))
	int32 PostpartumRecoveryDays = 30;

	/** 妊娠抽選：状態Aの日の午前1時に、ExStats17がこの値以上なら抽選する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy")
	float ConceptionRequiredExStat17 = 20.0f;

	/** 妊娠抽選の当選確率（0.07＝7％） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy", meta = (ClampMin = "0.0", ClampMax = "1.0"))
	float ConceptionChance = 0.07f;

	/** 妊娠中にプレイヤーへ付与するフラグ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy")
	FName PregnantFlagName = TEXT("Pregnant");

	/** 産後の回復期にプレイヤーへ付与するフラグ */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy")
	FName PostpartumFlagName = TEXT("Postpartum");

	/** 妊娠中のフェーズ名が未設定（FCyclePhaseSettings::PhaseDisplayNameが空）の時に、状態表示へ出す名前 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy")
	FText PregnancyModeDisplayName = FText::FromString(TEXT("妊娠中"));

	/** 産後の回復期のフェーズ名が未設定の時に、状態表示へ出す名前 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Time|Pregnancy")
	FText PostpartumModeDisplayName = FText::FromString(TEXT("産後"));

	UPROPERTY(BlueprintAssignable, Category = "Time|Pregnancy")
	FOnCycleDisplayChangedSignature OnCycleDisplayChanged;

	/** 現在のサイクル日数（通常＝CycleStartDayからの経過日を周期で折り返した1〜N、妊娠中／産後＝開始日を1日目とした経過日数） */
	int32 GetCurrentCycleDay() const;

	/** メインウィンドウの状態表示に出す名前。現在の段階と日数に一致するルールのPhaseDisplayNameを返す */
	FText GetCurrentCycleDisplayName() const;

	/** 現在のCycleModeに対応するフェーズ表（Normal＝CyclePhaseRules） */
	const TArray<FCyclePhaseSettings>& GetActiveCyclePhaseRules() const;

	/** 現在のCycleModeに合わせて、妊娠中／産後の回復期フラグをプレイヤーに付与・削除する（Character::UpdateCycleStateから呼ぶ） */
	void SyncCycleModeFlags(class AMyProject1Character* Character) const;

	/** 待機/睡眠などで時間を一気に進める。日をまたぐ場合は日数分だけAdvanceDayを個別に呼ぶので、
	 *  日付ベースの仕組み（月齢/CurrentCycleStateやOnDayChangedDelegate依存のクエスト等）も正しく動く。
	 *  UI更新の通知（OnInGameTimeChanged）は進めた後に1回だけ行う。 */
	UFUNCTION(BlueprintCallable, Category = "Time")
	void AdvanceTimeBy(int32 MinutesToAdd);

	// ゲーム開始時に呼ばれる関数（ここでタイマーを動かします）
	virtual void Init() override;

	// --- ワープ設定 ---

	UPROPERTY(BlueprintAssignable, Category = "Warp")
	FOnWarpFadeOutRequested OnWarpFadeOutRequested;

	// UI側でこれにイベントバインドする（ShowTextDuringFade用。WBP_LoadingScreen側で、
	// ナレーション中に止めていた自動明転をここで再開させるために使う）
	UPROPERTY(BlueprintAssignable, Category = "Warp")
	FOnNarrationReadyToFadeIn OnNarrationReadyToFadeIn;

	// ShowTextDuringFadeのナレーション表示中（暗転を維持すべき区間）かどうか。
	// WBP_LoadingScreen側で、暗転アニメーション終了時の自動明転をこの間だけ止めるために使う
	UFUNCTION(BlueprintPure, Category = "Warp")
	bool IsWaitingForNarrationCompletion() const { return bWaitingForNarrationCompletion; }

	/** 暗転セリフ（ShowTextDuringFade）の読了時に実行した追加アクション（TriggerEvent等）が、真っ暗な画面を別の暗転セリフ
	 *  （イベント開始ナレーション等）へ引き継いだ場合にtrue。UDialogComponent::AdvanceFadeNarrationLineが、その場合は
	 *  自分の暗転セリフの「閉じる」通知（引き継ぎ先のセリフまで消してしまう）を出さないために参照する（C++専用） */
	bool IsNarrationHandedOver() const { return bNarrationHandedOver; }

	// IsWaitingForNarrationCompletionと異なり、暗転要求が来た瞬間（RequestFadeThenShowNarration呼び出し直後、
	// まだExecuteWarpProcessが実行されておらずbWaitingForNarrationCompletionがfalseの間）からtrueを返す。
	// BP側のPlay Animation終了イベント（WarpFadeOutDuration秒のC++タイマーとは別系統で走る）が、
	// C++側がbWaitingForNarrationCompletionをtrueにするより先に発火することがあるため、
	// WBP_LoadingScreen側のBranch判定にはこちらを使う（自動明転を止めるべきかの判定がタイマー競合の影響を受けない）
	UFUNCTION(BlueprintPure, Category = "Warp")
	bool IsNarrationFadePending() const { return ReservedNarrationComponent.IsValid() || bWaitingForNarrationCompletion; }

	/** ワープ先名簿（データテーブル）をセットする場所 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp")
	UDataTable* WarpDataTable;

	// --- ワープの記憶領域 ---

	/** 暗転アニメーションの長さ（秒）。WBP_LoadingScreen側の暗転Widgetアニメーションと同じ秒数に合わせること。
	 *  この秒数が経過した時点でExecuteWarpProcess()が自動的に呼ばれる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp")
	float WarpFadeOutDuration = 1.0f;

	/** 明転アニメーションの長さ（秒）。この秒数が経過した時点で入力（EnableInput）が戻る */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Warp")
	float WarpFadeInDuration = 1.0f;

	/** マップ移動を伴うワープの待機中（ロード中）か？ */
	UPROPERTY(BlueprintReadOnly, Category = "Warp")
	bool bHasPendingWarp = false;

	/** 移動先の座標と向きの記憶 */
	UPROPERTY(BlueprintReadOnly, Category = "Warp")
	FTransform PendingWarpTransform;

	// --- ワープ実行関数 ---

	/** ワープを要求する（同じマップなら即移動、別マップならロードを挟む）
	 *  bBypassRequiredFlag: trueにするとRequiredFlagの所持チェックを無視する（デバッグワープメニュー用） */
	UFUNCTION(BlueprintCallable, Category = "Warp")
	void RequestWarp(FName WarpID, class ACharacter* PlayerCharacter, bool bBypassRequiredFlag = false);

	UFUNCTION(BlueprintCallable, Category = "Warp")
	void ExecuteWarpProcess();

	/** エリアChangeと同じ暗転（OnWarpFadeOutRequested）を再利用して、画面が真っ暗になった瞬間にFlagNameを
	 *  TargetCharacterへ付与する。ワープを伴わない「NPCの表示切替を暗転の裏で行いたい」時に使う */
	UFUNCTION(BlueprintCallable, Category = "Warp")
	void RequestFadeThenGrantFlag(FName FlagName, class AMyProject1Character* TargetCharacter);

	/** RequestFadeThenGrantFlagの消去版。既にWarp/WallWarpの暗転が同フレームで予約済みなら、
	 *  そちらに相乗りして二重に暗転させず、フラグの消去だけをExecuteWarpProcess側で一緒に反映する */
	UFUNCTION(BlueprintCallable, Category = "Warp")
	void RequestFadeThenRemoveFlag(FName FlagName, class AMyProject1Character* TargetCharacter);

	/** 待機/睡眠による時間スキップの前に暗転を挟む要求。エリアChangeと全く同じOnWarpFadeOutRequestedを
	 *  使うので、画面が真っ暗になった瞬間にExecuteWarpProcess側でAdvanceTimeByが実行される。
	 *  bIsSleepがtrueの場合、疲労度は増える代わりに睡眠時間に応じて回復する */
	UFUNCTION(BlueprintCallable, Category = "Time")
	void RequestFadeThenAdvanceTime(int32 MinutesToAdd, class ACharacter* TargetCharacter, bool bIsSleep = false);

	/** AWallWarpLinkからの要求。同一レベル内の軽量ワープにも、エリアChangeと同じ暗転演出を挟む。
	 *  暗転が終わった瞬間にSourceLink->ExecuteWarpNow()を呼び、実際のテレポートを行う */
	UFUNCTION(BlueprintCallable, Category = "Warp")
	void RequestFadeThenWallWarp(class AWallWarpLink* SourceLink, class ACharacter* TargetCharacter);

	/** AWallWarpLinkのフラグ自動OFF用：フラグ名 → 自動で外す「ゲーム内絶対分」（TotalElapsedDays*1440+CurrentTimeInMinutes）。
	 *  レベルをまたいでも期限が消えないようGameInstanceに持つ（セーブには含めない） */
	TMap<FName, int32> FlagAutoClearDeadlines;

	/** UDialogComponentからの要求（ActionType=ShowTextDuringFade用）。エリアChangeと同じ暗転
	 *  （OnWarpFadeOutRequested）を挟み、画面が真っ暗になった瞬間にNarrationComponent->BeginFadeNarration()を呼ぶ。
	 *  通常のRequestFadeThen〇〇と異なり、明転はプレイヤーが全行読み終えるまで自動では始まらない
	 *  （ResumeFadeInAfterNarrationが呼ばれるまでHandleWarpFadeOutCompleteがFadeInタイマーを保留する） */
	void RequestFadeThenShowNarration(class UDialogComponent* NarrationComponent, class ACharacter* TargetCharacter);

	/** ShowTextDuringFadeの全行を読み終えた後、UDialogComponent::AdvanceFadeNarrationLineから呼ばれる。
	 *  保留していた明転タイマーをここで開始し、明転完了後はHandleWarpFadeInCompleteが
	 *  NarrationComponent->ResumeAfterFadeNarration(NextDialogID)を呼んで会話を継続させる */
	void ResumeFadeInAfterNarration(class UDialogComponent* NarrationComponent, FName NextDialogID);

	/** 直前のRequestWarpで予約されたワープの明転完了後に、DialogComponentをNextDialogIDから再開させる予約をする
	 *  （ActionType=Warpの選択肢/行にNextDialogIDが設定されている場合用。HandleWarpFadeInCompleteが
	 *  ShowTextDuringFadeと同じ経路でResumeAfterFadeNarrationを呼ぶ）。
	 *  RequiredFlag未達などでワープが予約されていない場合は何もせずfalseを返す */
	bool ReserveDialogResumeAfterWarp(class UDialogComponent* DialogComponent, FName NextDialogID);

	// --- ASleepPointの睡眠イベント専用の暗転セリフ ---
	// 新しいUIを追加せず、既存の暗転セリフ表示（UDialogComponent::OnFadeNarrationLine/OnFadeNarrationClosed。
	// ActionType=ShowTextDuringFadeで使っているのと同じUI）をそのまま鳴らして流用する。
	// TryStartDialog等の会話開始フロー自体は経由しない（UDialogComponentの内部状態は変更しない）ため、
	// 会話システムとの不整合は発生しない。クリック/決定入力での読み進めも行わず、一定時間表示したら自動的に
	// OnFadeNarrationClosedを鳴らして閉じ、イベントを発動する

	/** ASleepPoint::BeginPendingSleepEventから、既に画面が真っ暗な状態で呼ばれる。PlayerCharacterの
	 *  UDialogComponent::OnFadeNarrationLineへNarrationTextをそのまま送り、DisplaySeconds秒後に自動で
	 *  OnFadeNarrationClosedを鳴らし、ASleepPoint::OnSleepEventNarrationFinishedを呼んでイベントを発動する */
	void BeginSleepEventNarration(const FText& NarrationText, float DisplaySeconds, class ASleepPoint* SleepPointContext, class AMyProject1Character* PlayerCharacter);

	/** ASleepPoint::StartPendingSleepEventから、睡眠イベント（暗転セリフ→イベント発動）がClearCondition=Instant
	 *  等で既に完了した場合に呼ばれる。ResumeFadeInAfterNarrationと同様、保留していた明転タイマーをここで開始する */
	void ResumeFadeInAfterSleepEvent();

	/** DT_WarpDestinationsの全行を、UI表示用の軽量データ一覧として取得する（デバッグメニュー等がBP側で一覧を組み立てる際に使う） */
	UFUNCTION(BlueprintCallable, Category = "Warp")
	TArray<FWarpDestinationInfo> GetAllWarpDestinations() const;

	/** マップのロード完了後に呼ばれ、記憶した座標にプレイヤーを動かす */
	UFUNCTION(BlueprintCallable, Category = "Warp")
	void ApplyPendingWarp(class ACharacter* PlayerCharacter);

	// --- 傷・タトゥー・ピアス・病気の記憶領域 ---
	// レベル移動（OpenLevel）でキャラクターが再生成されても消えないよう、
	// GameInstance側に「箱の中身」のコピーを保持しておく（PendingWarpTransformと同じ仕組み）。

	UPROPERTY(BlueprintReadOnly, Category = "Skin Overlay")
	TMap<FName, FActiveSkinOverlayState> SavedActiveTattoos;

	UPROPERTY(BlueprintReadOnly, Category = "Skin Overlay")
	TMap<FName, FActiveSkinOverlayState> SavedActiveScars;

	UPROPERTY(BlueprintReadOnly, Category = "Skin Overlay")
	TMap<FName, FActiveSkinOverlayState> SavedActivePiercings;

	UPROPERTY(BlueprintReadOnly, Category = "Skin Overlay")
	TMap<FName, FActiveSkinOverlayState> SavedActiveDiseases;

	// --- 拘束具（足枷等）による移動制限の一元設定 ---
	// DT_equipments側の各行はON/OFFと種類の選択のみを持ち、実際の速度・ABPはここで一括管理する。

	/** 「早歩き」プリセット選択時の移動速度上限 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Restrained Movement")
	float RestrainedFastWalkSpeed = 300.0f;

	/** 「遅い歩き」プリセット選択時の移動速度上限 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Restrained Movement")
	float RestrainedSlowWalkSpeed = 150.0f;

	/** 拘束具装備中に差し替えるAnimBlueprintの一覧（ブレンドスペースを差し替えたABPを複製して登録）。DT_Equipmentsの LocomotionAnimIndex がこの配列のエレメント番号を指す */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Restrained Movement")
	TArray<TSoftClassPtr<class UAnimInstance>> RestrainedAnimBlueprintClasses;

	/** プリセットに対応する移動速度上限を取得する */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Restrained Movement")
	float GetRestrainedSpeed(ERestrainedSpeedPreset Preset) const
	{
		return Preset == ERestrainedSpeedPreset::SlowWalk ? RestrainedSlowWalkSpeed : RestrainedFastWalkSpeed;
	}

	// --- セーブ/ロード ---

	/** ロード予約データ。LoadSavedGameでセットされ、レベル移動後にキャラクターのBeginPlayから読み込まれてクリアされる */
	UPROPERTY()
	class UMyProject1SaveGame* PendingLoadSaveGame = nullptr;

	/** 別マップへのワープでキャラクターが作り直される間だけ、時限バフ（アイコンと期限管理）を預かる。
	 *  新しいキャラクターのBeginPlay（RestoreTimedBuffsFromLevelTravel）が引き取ってクリアする。セーブ対象ではない */
	UPROPERTY()
	TArray<FActiveBuff> CarriedActiveBuffs;

	TArray<FPendingBuffExpiry> CarriedBuffExpiries;

	/** 手動セーブスロットの数（"SaveSlot1"〜"SaveSlot8"）。オートセーブスロットはこれとは別に1つ持つ。 */
	static constexpr int32 NumManualSaveSlots = 8;

	/** オートセーブ専用スロットの内部名 */
	static const FString AutoSaveSlotName;

	/** 手動スロット番号（1〜NumManualSaveSlots）から内部スロット名（"SaveSlot3"等）を作る */
	UFUNCTION(BlueprintPure, Category = "Save")
	static FString GetManualSaveSlotName(int32 SlotIndex);

	/** レベル名（PlayerLevelName）→ セーブ画面に出す場所の表示名の対応表。未登録のレベルはレベル名をそのまま表示する。 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Save")
	TMap<FName, FText> LevelDisplayNameMap;

	/** 現在のプレイヤー状態をまとめてスロットに保存する */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool SaveCurrentGame(const FString& SlotName = TEXT("SaveSlot1"));

	/** オートセーブスロットへ保存する（呼び出しタイミングは呼ぶ側で決める。SaveCurrentGame(AutoSaveSlotName)の薄いラッパー） */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool AutoSaveGame();

	/** スロットからセーブデータを読み込み、既存のワープ着地機構に相乗りしてプレイヤーへ反映する */
	UFUNCTION(BlueprintCallable, Category = "Save")
	bool LoadSavedGame(const FString& SlotName = TEXT("SaveSlot1"));

	/** 指定したスロットにセーブデータが存在するか（UIの「つづきから」表示用） */
	UFUNCTION(BlueprintPure, Category = "Save")
	bool DoesSaveGameExist(const FString& SlotName = TEXT("SaveSlot1")) const;

	/** セーブ画面の一覧用：手動スロット1〜5＋オートセーブの計(NumManualSaveSlots+1)件の見出し情報を返す。
	 *  先頭がオートセーブ、続いて手動スロット1〜5の順で並ぶ。 */
	UFUNCTION(BlueprintCallable, Category = "Save")
	TArray<FSaveSlotDisplayInfo> GetAllSaveSlotInfos() const;

	/** 指定した1スロット分の見出し情報を返す（セーブ直後にその行だけ更新したい時に使う）。 */
	UFUNCTION(BlueprintCallable, Category = "Save")
	FSaveSlotDisplayInfo GetSaveSlotInfo(const FString& SlotName) const;

	/** レベル移動後、新しく生成されたキャラクターのBeginPlayから呼ばれ、PendingLoadSaveGameの中身を実際に適用する。
	 *  スナップショット（セーブロード or 別マップワープ）を実際に消費して復元したときだけ true を返す。
	 *  false のときは「完全新規開始」なので、呼び出し側がデフォルト装備などの初期化を行ってよい。 */
	bool ApplyPendingCharacterLoad(class AMyProject1Character* Character);

	// --- ログウィンドウの履歴 ---
	// レベル移動（OpenLevel）でWBP_LogWindowが再生成されても消えないよう、
	// GameInstance側に「箱の中身」のコピーを保持しておく（SavedActiveTattoos等と同じ仕組み）。

	/** 保持する最大件数（超えたら古いものから削除する） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Log")
	int32 MaxLogHistoryEntries = 100;

	UPROPERTY(BlueprintReadOnly, Category = "Log")
	TArray<FLogHistoryEntry> LogHistory;

	/** ログウィンドウに新しい1件が表示された時、BP側（WBP_LogWindowのAddLogEntry）から呼んで履歴に積む */
	UFUNCTION(BlueprintCallable, Category = "Log")
	void AddLogHistoryEntry(const FString& Message, ELogMessageType InLogType);

	// --- イベント分岐システム ---
	// UEventDistributorComponentの抽選で決まったEventID（DT_EventDefinitionsの行名）を受け取り、
	// 対応する施設（WarpID）へワープさせてイベントを開始する。WarpDataTableと同じ「単一の参照をここに設定する」方式。

	/** イベント定義（DT_EventDefinitions）のデータテーブル */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	UDataTable* EventDefinitionDataTable;

	/** 会話データ（DT_Dialogs）のデータテーブル。イベントのActionType=StartDialogが、ActionPayloadの行名を
	 *  この中から探してプレイヤーの会話として始める（NPC経由の会話は各NPCのDialogTableを使うため無関係） */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Event")
	UDataTable* DialogDataTable;

	/** 現在イベント進行中か（各トリガーが二重にイベントを発生させないためのガードにも使う） */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	bool bHasActiveEvent = false;

	/** 進行中のイベントID（DT_EventDefinitionsの行名） */
	UPROPERTY(BlueprintReadOnly, Category = "Event")
	FName ActiveEventID;

	/** EventDistributorComponentの抽選で決まったEventIDを渡し、対応する施設（WarpID）へワープしてイベントを開始する。
	 *  ClearCondition=TimeElapsed/Bothの場合はTimeLimitSeconds後に自動でResolveActiveEvent(true)を呼ぶ。
	 *  ClearCondition=AnimationSequenceの場合は暗転明け後にAnimEventIDのステップ再生を開始し、完走で自動成立する。
	 *  ClearCondition=Instantの場合はワープを一切経由せず、その場でSuccessActionsだけを即時実行してすぐ終了する
	 *  （bHasActiveEventも立てない。睡眠中に金品を盗まれる等、施設への強制送致を伴わない即時イベント用）。
	 *  EventContextActorはTriggerEventPoolを呼び出したOwnerActor（NPC/敵など）。FAnimEventStep::PlayTarget=NPC時の再生対象になる。
	 *  ExtraParticipantMeshOverrideは、ClearCondition=AnimationSequenceで再生するAnimEventIDのExtra参加者
	 *  （ExtraPairings）のメッシュ差し替えに使う（BeginAnimEventSequenceIfNeeded→PlayAnimSequenceEventへそのまま渡す）。
	 *  bHideContextActorDuringAnimEventが設定されていれば、そのAnimEvent再生中だけEventContextActor自身を
	 *  非表示にする（同じくBeginAnimEventSequenceIfNeeded→PlayAnimSequenceEventへそのまま渡す）。
	 *  FEventDefinition::bShowNarrationOnStartが設定されていれば、実際のワープ要求より先にBeginEventStartNarrationで
	 *  暗転セリフを表示し、その完了後にワープする（ClearCondition=Instantは対象外） */
	UFUNCTION(BlueprintCallable, Category = "Event")
	void StartEvent(FName EventID, class ACharacter* PlayerCharacter, class AActor* EventContextActor = nullptr, TSoftObjectPtr<class USkeletalMesh> ExtraParticipantMeshOverride = nullptr, bool bHideContextActorDuringAnimEvent = false);

	/** 施設側のクリア判定（インタラクト等）、または制限時間切れから呼ばれる。bSuccess=trueなら成立、falseなら不成立として
	 *  対応するアクション群（SuccessActions/FailureActions）を実行し、ReturnWarpIDへ戻す。
	 *  FEventDefinition::bShowNarrationOnEndが設定されていれば、戻り先への実際のワープ要求より先に
	 *  BeginEventEndNarrationで暗転セリフを表示し、その完了後に戻り先へワープする */
	UFUNCTION(BlueprintCallable, Category = "Event")
	void ResolveActiveEvent(bool bSuccess);

	/** StartEvent実行後にWarpIDが別レベルを指していた場合、OpenLevelで旧レベルのPlayerCharacterが破棄され
	 *  新しいCharacterが生成されるため、StartEvent時点で記憶したActiveEventPlayer（TWeakObjectPtr）が
	 *  無効なまま残ってしまう（結果、BeginAnimEventSequenceIfNeeded以降が全てPlayerCharacter=nullptrとして
	 *  失敗し、AnimEventが再生されないままResolveActiveEventがSuccessActions/ReturnWarpIDを実行できず、
	 *  プレイヤーが施設に取り残される）。AMyProject1Character::BeginPlayの、新レベル到着時にbHasActiveEvent
	 *  を見てRevive(1.0f)を呼ぶのと同じタイミングから呼び、ActiveEventPlayerをこの新しいCharacterへ
	 *  差し替える。bHasActiveEventがfalseの間（イベント進行中でない通常のBeginPlay）は何もしない。
	 *  ActiveEventContextActor（倒した敵など）は別レベルには存在しないため差し替え対象外（対応する
	 *  PlayTarget=NPCのAnimEventステップは、そのレベルではNPC不在として扱われる） */
	UFUNCTION(BlueprintCallable, Category = "Event")
	void RebindActiveEventPlayer(class ACharacter* NewPlayerCharacter);

	// --- アニメーションシーケンス再生（イベント分岐システムとは独立） ---
	// DT_AnimSequences（行名=個別ID、Tagでカテゴリ分類）とDT_AnimEvents（行名=AnimEventID、Steps列）の2テーブルで管理する。
	// PlayAnimSequenceEventはbHasActiveEvent等のイベント状態を一切見ないため、会話アクションやQuestItemPointのインタラクトなど
	// イベントを経由しない箇所からも単体で呼び出せる。イベント分岐システム側（ClearCondition=AnimationSequence）は
	// このPlayAnimSequenceEventを呼ぶ薄いラッパー（BeginAnimEventSequenceIfNeeded）になっている。

	/** アニメーション本体（DT_AnimSequences）のデータテーブル。行名は個別ID、Tagでカテゴリ分類する */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	UDataTable* AnimSequenceDataTable;

	/** アニメーションイベント（DT_AnimEvents）のデータテーブル。行名がAnimEventIDになる */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "AnimEvent")
	UDataTable* AnimEventDataTable;

	/** PlayAnimSequenceEventの完了通知（全ステップ再生完了、または開始できず即失敗のどちらでもBroadcastされる） */
	UPROPERTY(BlueprintAssignable, Category = "AnimEvent")
	FOnAnimSequenceEventFinished OnAnimSequenceEventFinished;

	/** AnimEventID（DT_AnimEventsの行名）のStepsを先頭から順に再生する。イベント分岐システムを経由せず単体で呼び出せる。
	 *  PrimaryCharacterはFAnimEventStep::PlayTarget=Player時の再生対象。SecondaryContextActorはPlayTarget=NPC時の再生対象
	 *  （例：会話中のNPCや、EventDistributorComponentが付いているOwnerActor）。完了時にOnAnimSequenceEventFinishedをBroadcastする。
	 *  bFadeInBeforeStart=trueなら、Step0の再生前にもステップ切り替えと同じ暗転を挟む。
	 *  イベント分岐システム経由（BeginAnimEventSequenceIfNeeded）は既にワープ暗転明け直後なのでfalseのまま呼ぶ想定。
	 *  会話・QuestItemPointなどワープを経由しない直接呼び出しはtrueを渡すことで開始時にも暗転させられる。
	 *  ExtraParticipantMeshOverrideが設定されていれば、このAnimEventID再生中にスポーンするExtra参加者
	 *  （FAnimSequenceEntry::ExtraPairings）のメッシュを、Pairing.Meshの代わりにこれで差し替える
	 *  （FDialogData::AnimSequenceNPCMeshOverride参照。同じDT_AnimEventsを複数種のNPC見た目で使い回すための機能）。
	 *  bHideSecondaryContextActorDuringAnimが設定されていれば、このAnimEventID再生中だけSecondaryContextActor
	 *  自身を非表示にし、全Step完了・強制終了のどちらでも自動的に再表示する（FDialogChoice::bHideTalkingNPCDuringAnimEvent参照。
	 *  ExtraPairingsが話しかけた相手と同じ見た目を演じる演出で、フィールド上の本体と重なって「分身」に見えるのを防ぐ用途） */
	UFUNCTION(BlueprintCallable, Category = "AnimEvent")
	void PlayAnimSequenceEvent(FName AnimEventID, class ACharacter* PrimaryCharacter, class AActor* SecondaryContextActor = nullptr, bool bFadeInBeforeStart = false, TSoftObjectPtr<class USkeletalMesh> ExtraParticipantMeshOverride = nullptr, bool bHideSecondaryContextActorDuringAnim = false);

	/** 再生中のPlayAnimSequenceEvent（Stepチェーン）を、全Step完了を待たずに即座に終わらせる（C++専用）。
	 *  ループ中のモンタージュを止めたうえで、全Step完了時と同じ後片付け（入力ロック・BGM・表情モーフ・位置・Extra参加者・Prop・装備表示の復元）を行い、
	 *  OnAnimSequenceEventFinished(true)をBroadcastする。ステップ切り替えの暗転は挟まないため、画面が真っ暗な間に呼ぶ想定
	 *  （FDialogData::LoopAnimEventIDで会話と並行再生しているループを、暗転ナレーション中や会話終了時に止める用途）。
	 *  再生中のStepチェーンが無ければ何もしない */
	void StopAnimSequenceEventImmediately();

	/** 再生中のPlayAnimSequenceEvent（Stepチェーン）の現在のStepを、設定時間（Duration/モンタージュ終了）を待たずに
	 *  切り上げて次のStepへ進める（C++専用。スペース/クリックでのスキップ用）。通常のStep切り替えと同じ暗転を挟む。
	 *  最終Stepで呼ぶと、通常の全Step完了と同じ経路でイベント全体を終わらせる。
	 *  連打対策として、以下の場合は何もしない：再生中でない・保持再生（LoopAnimEventID）中・既に次Step（または終了）への暗転が
	 *  始まっている・Step開始直後で、BP側の明転がまだ続いている間（暗転の再要求で暗転演出が崩れるのを防ぐ） */
	void SkipCurrentAnimEventStep();

	/** PlayAnimSequenceEventの「止められるまで保持」版（C++専用。開始前の暗転は挟まない）。
	 *  DT_AnimEventsのStep設定（bLoop/Duration）に関わらず、先頭ステップのモンタージュ（Extra参加者を含む）を止められるまで
	 *  ループし続け、時間切れや再生終了による暗転・次ステップ遷移・待機姿勢への復帰を一切行わない。
	 *  会話中に姿勢を保つ用途（FDialogData::LoopAnimEventID）向けで、止めるのはStopAnimSequenceEventImmediately。
	 *  ステップ遷移の暗転（OnWarpFadeOutRequested）を起こさないため、暗転ナレーション中に呼んでも暗転が解除されない */
	void PlayAnimSequenceEventHeld(FName AnimEventID, class ACharacter* PrimaryCharacter, class AActor* SecondaryContextActor = nullptr);

	/** PlayAnimSequenceEvent(bFadeInBeforeStart=true)を呼んだ直後に呼ぶ（C++専用）。開始前の暗転が完了して画面が真っ暗になった
	 *  タイミングで、PrimaryCharacterの固定位置（XY）と向き（Yaw）をこの値へ差し替える（Z・Pitch・Rollは再生開始時のまま）。
	 *  暗転開始前に動かすと明るい画面でテレポートが見えてしまうため、QuestItemPointのbAlignPlayerToPointOnAnimEvent用に
	 *  暗転完了まで保留する。暗転待ちの状態でない（PlayAnimSequenceEventが開始できなかった等）場合は何もしない */
	void AlignAnimEventPrimaryAtFadeEnd(const FVector& WorldLocation, float WorldYaw);

	/** Characterが現在PlayAnimSequenceEventのPrimaryCharacterとして再生中（開始〜完了通知の間）かどうか。
	 *  会話終了処理など、他システムがアニメ再生中の入力ロック（SetInputLocked）を誤って解除しないためのガードに使う */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "AnimEvent")
	bool IsPlayingAnimSequenceEventFor(const class ACharacter* Character) const;

	/** Actorが現在PlayAnimSequenceEvent/PlayAnimSequenceRowDirectのSecondaryContextActor（NPC側再生対象）として
	 *  使われているかどうか。AQuestNPCBase::OnTalkDialogClosedが、これからAnimEventの対象になるNPCの
	 *  「会話前の向きへ戻す」処理を開始してしまわないようにするガードに使う */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "AnimEvent")
	bool IsAnimEventSecondaryContextActor(const class AActor* Actor) const;

	/** Actorが現在PlayAnimSequenceEvent/PlayAnimSequenceRowDirectのPrimary/Secondaryとして再生中なら、
	 *  再生開始した瞬間（暗転前）のワールドTransformをOutLocation/OutRotationへ返しtrueを返す。
	 *  AMyProject1Character::Tickが毎フレームこのTransformへ強制的に固定し直すことで、ターゲット追従回転や
	 *  移動処理など他のTickロジックがアニメーション再生中に位置・向きをズラしてしまうのを防ぐために使う */
	bool GetAnimSequenceLockedTransform(const class AActor* Actor, FVector& OutLocation, FRotator& OutRotation) const;

	/** 進行中イベント（StartEvent〜ResolveActiveEvent）のClearConditionがAnimationSequenceかどうか。
	 *  StartEventはワープの暗転を挟んでからPlayAnimSequenceEventを開始するため、ワープ待ち～暗転中の間は
	 *  まだIsPlayingAnimSequenceEventForがtrueにならない。会話終了処理（CloseDialog）が、この間に
	 *  誤って入力ロックを解除してしまわないよう、そちらのガードにも使う */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Event")
	bool IsActiveEventPendingAnimationSequence() const;

	/** Actorが進行中イベント（StartEvent〜ResolveActiveEvent）のEventContextActor（TriggerEventPoolを
	 *  呼んだNPC自身）であり、かつそのイベントのClearConditionがAnimationSequenceかどうか。
	 *  StartEvent（TriggerEventPool経由）はワープの暗転を挟んでからPlayAnimSequenceEventでこのNPCの
	 *  基準値をキャッシュするため、CloseDialogが呼ばれる時点（暗転前）ではIsAnimEventSecondaryContextActorは
	 *  まだtrueにならない。AQuestNPCBase::OnTalkDialogClosedが、この間に向き戻しを開始してしまわないよう、
	 *  ActiveEventContextActor基準で先んじて判定するためのガードに使う */
	UFUNCTION(BlueprintCallable, BlueprintPure, Category = "Event")
	bool IsActiveEventContextActorPendingAnimationSequence(const class AActor* Actor) const;

private:
	// 進行中イベントの制限時間タイマー、および対象プレイヤーの記憶（StartEvent/ResolveActiveEvent用）
	FTimerHandle ActiveEventTimeLimitTimerHandle;
	TWeakObjectPtr<class ACharacter> ActiveEventPlayer;

	// StartEventに渡されたEventContextActor（TriggerEventPoolを呼んだOwnerActor）の記憶。FAnimEventStep::PlayTarget=NPC用
	TWeakObjectPtr<class AActor> ActiveEventContextActor;

	// StartEventに渡されたExtraParticipantMeshOverrideの記憶。ClearCondition=AnimationSequence時、
	// BeginAnimEventSequenceIfNeededがPlayAnimSequenceEventへそのまま渡す（FDialogChoice::AnimSequenceNPCMeshOverride用）
	TSoftObjectPtr<class USkeletalMesh> ActiveEventExtraMeshOverride;

	// StartEventに渡されたbHideContextActorDuringAnimEventの記憶。BeginAnimEventSequenceIfNeededが
	// PlayAnimSequenceEventへそのまま渡す（FDialogChoice::bHideTalkingNPCDuringAnimEvent用）
	bool bActiveEventHideContextActorDuringAnimEvent = false;

	/** ActiveEventTimeLimitTimerHandleから呼ばれ、制限時間経過による成立（ResolveActiveEvent(true)）を行う */
	void HandleActiveEventTimeUp();

	/** FEventDefinition::SuccessActions/FailureActionsの1件分（FEventAction）を順に実行する共通処理。
	 *  ResolveActiveEvent（ワープ経由イベントの成立/失敗時）と、StartEvent（ClearCondition=Instant時）の
	 *  両方から呼ぶ。PlayerCharaがIRpgCharacterInterfaceを実装していない場合は何もしない */
	void ExecuteEventActionList(const TArray<struct FEventAction>& Actions, class ACharacter* PlayerChar);

	// 進行中イベントがClearCondition=AnimationSequenceの場合に、既にPlayAnimSequenceEventを開始済みか
	// （BeginAnimEventSequenceIfNeededの二重起動ガード。アニメーション再生自体の進行状態ではない）
	bool bAnimEventSequenceStarted = false;

	/** HandleWarpFadeInCompleteから呼ばれる。進行中イベントのClearConditionがAnimationSequenceで、
	 *  まだ再生を開始していない場合のみPlayAnimSequenceEventを開始し、完了通知（OnAnimSequenceEventFinished）を
	 *  HandleAnimSequenceEventFinishedForActiveEventで受けてResolveActiveEvent(true)へつなぐ */
	void BeginAnimEventSequenceIfNeeded();

	/** OnAnimSequenceEventFinishedのハンドラ。bHasActiveEvent中にBeginAnimEventSequenceIfNeeded経由で開始された
	 *  再生が完了した時だけResolveActiveEvent(true)を呼ぶ（単体でのPlayAnimSequenceEvent呼び出し時は何もしない） */
	UFUNCTION()
	void HandleAnimSequenceEventFinishedForActiveEvent(bool bCompletedNormally);

	// --- アニメーションシーケンス再生（PlayAnimSequenceEvent）自体の進行状態。イベント分岐システムの状態とは独立 ---
	FName CurrentAnimEventID;
	TWeakObjectPtr<class ACharacter> AnimEventPrimaryCharacter;
	TWeakObjectPtr<class AActor> AnimEventSecondaryContextActor;
	int32 CurrentAnimEventStepIndex = INDEX_NONE;
	bool bAnimEventStepLooping = false;

	// PlayAnimSequenceEventHeld経由の再生中true。Step設定に関わらず先頭ステップを止められるまでループさせる
	bool bAnimEventHoldUntilStopped = false;
	FTimerHandle AnimEventStepDurationTimerHandle;

	// 現在のステップで実際に再生中のモンタージュ（PlayAnimEventStepで抽選した1本）。
	// Montage_Stopで打ち切った古いステップのモンタージュから遅延して届くOnMontageEndedを、
	// HandleAnimEventStepMontageEndedが新しいステップの状態と誤って結びつけないための照合に使う
	TWeakObjectPtr<class UAnimMontage> CurrentAnimEventMontage;

	// FAnimSequenceEntry::Soundで現在再生中のサウンド（メイン参加者のみ。ExtraPairingsにはSound設定がない）。
	// ステップ開始時、直前のCurrentAnimEventSoundと同じSoundWaveかつ再生中なら再生し直さず継続し、異なる場合や再生終了済みの場合は
	// CurrentAnimEventAudioComponentを止めてから新しいサウンドを再生する（PlayAnimEventStep参照）。
	// 全Step完了・強制終了のどちらでもDestroyAnimEventExtraActorsで停止・クリアする
	TWeakObjectPtr<class UAudioComponent> CurrentAnimEventAudioComponent;
	TWeakObjectPtr<class USoundBase> CurrentAnimEventSound;

	// O・Gauge発動SE(OGaugeTriggerSound)の再生中、CurrentAnimEventAudioComponentを無音へ下げている間true。
	// OGaugeTriggerSoundの終わり際にAnimEventSoundFadeInTimerHandleでフェードインして戻す。
	// この間に別ステップで新しいサウンドが始まった場合も無音から始めて同じタイミングで戻す
	bool bAnimEventSoundDucked = false;
	FTimerHandle AnimEventSoundFadeInTimerHandle;
	void DuckAnimEventSoundForOGaugeTrigger(const class AMyProject1Character* TriggerCharacter);

	// FAnimEventPairing::ParticipantID → そのIDのためにスポーンした表示専用Character（AAnimEventActor）。
	// AnimEventの開始時は空。抽選で選ばれたFAnimSequenceEntry::ExtraPairingsにそのIDが初登場したStepで
	// スポーンし、全Step完了・イベント強制終了のどちらでもDestroyAnimEventExtraActorsで破棄してクリアする
	TMap<FName, TWeakObjectPtr<class AAnimEventActor>> AnimEventExtraActors;

	// 現在のステップで各Extra参加者が実際に再生中のモンタージュ（AnimEventExtraActorsと同じKey）。
	// CurrentAnimEventMontageのExtra参加者版
	TMap<FName, TWeakObjectPtr<class UAnimMontage>> CurrentAnimEventExtraMontages;

	// PlayAnimSequenceEventがbHideSecondaryContextActorDuringAnim=trueで非表示にしたSecondaryContextActorの記憶。
	// 有効な間だけ、DestroyAnimEventExtraActors（全Step完了・強制終了どちらの後片付けからも呼ばれる）で再表示する
	TWeakObjectPtr<class ACharacter> AnimEventHiddenSecondaryNPC;

	// SyncAnimEventEquipmentVisibilityがFAnimSequenceEntry::bHideAllEquipmentDuringPlay=trueで装備を非表示にした
	// キャラクターの記憶。有効な間だけ、DestroyAnimEventExtraActors（全Step完了・強制終了どちらの後片付けからも呼ばれる）で再表示する
	TWeakObjectPtr<class ACharacter> AnimEventHiddenEquipmentCharacter;

	// AnimEventHiddenEquipmentCharacterの頭装備を、FAnimSequenceEntry::bKeepHeadEquipmentDuringPlayで表示したままにしているか
	bool bAnimEventKeepHeadEquipment = false;

	// SyncAnimEventTemporaryEquipmentがFAnimSequenceEntry::TemporaryEquipItemIDsで一時装備を上書きした
	// キャラクターの記憶。有効な間だけ、DestroyAnimEventExtraActors（全Step完了・強制終了どちらの後片付けからも呼ばれる）で元へ戻す
	TWeakObjectPtr<class ACharacter> AnimEventTemporaryEquipCharacter;

	// AnimEventTemporaryEquipCharacterへ一時装備を上書きする直前、スロットごとに元々装備していたRowName
	// （未装備だったスロットはNAME_None）。RestoreAnimEventTemporaryEquipmentで元の状態へ戻すために使う
	TMap<EEquipmentSlot, FName> AnimEventTemporaryEquipPreviousItems;

	// FAnimSequenceEntry::PropMeshでスポーンした小道具（椅子等、Player側のみ）。
	// 行の再生開始時にSpawnOrUpdateAnimSequencePropでスポーン/更新し、DestroyAnimEventExtraActorsで一緒に破棄する
	TWeakObjectPtr<class AStaticMeshActor> CurrentAnimSequencePropActor;

	// PlayAnimSequenceEventがFAnimEventDefinition::EventBGMでBGMをオーバーライドしたか
	// （trueの場合のみ、全ステップ完了時にAMyProject1Character::MusicComp->ExitRoomMusic()で元のBGMへ戻す）
	bool bAnimEventOverrodeMusic = false;

	// PlayAnimSequenceEventがFAnimEventDefinition::EventFaceMorphsで上書きしたモーフターゲット1件分の、
	// 適用前の元の値。RestoreAnimEventFaceMorphsが全ステップ完了・強制終了のどちらでもこの値へ戻す
	struct FAnimEventAppliedMorph
	{
		TWeakObjectPtr<class USkeletalMeshComponent> MeshComp;
		FName MorphTargetName;
		float OriginalValue = 0.0f;
	};
	TArray<FAnimEventAppliedMorph> AnimEventAppliedMorphs;

	// PlayAnimSequenceEventの引数ExtraParticipantMeshOverrideのキャッシュ。設定されている間は、
	// このAnimEventID再生中にGetOrSpawnAnimEventExtraActorがスポーンするExtra参加者（FAnimEventPairing）の
	// メッシュとして、Pairing.Meshの代わりにこちらを使う。全ステップ完了・強制終了時にリセットする
	TSoftObjectPtr<class USkeletalMesh> CurrentAnimEventExtraMeshOverride;

	// PlayAnimSequenceEvent開始時点でのPrimary/SecondaryのMesh相対Transform（FAnimSequenceEntry::MeshLocationOffset/
	// MeshRotationOffset適用前の基準値）。各ステップ開始時はこの基準値+Offsetを都度設定し、全ステップ完了時にこの値へ戻す
	FVector AnimEventPrimaryBaseMeshLocation = FVector::ZeroVector;

	// AnimEventPrimaryBaseMeshLocationを記録した時点でPrimaryが履いていた靴の高さ補正（AMyProject1Character::CurrentShoesOffset）。
	// 基準値には靴の補正が含まれるため、メッシュ位置を決める時にここで引いて素足の高さにする（GetAnimEventMeshBaseLocation参照）
	float AnimEventPrimaryShoesOffsetAtStart = 0.0f;

	/** AnimEvent再生中のメッシュ位置の基準値（MeshLocationOffsetを足す前）を返す。
	 *  Secondary（NPC）は従来通りキャッシュした基準値そのまま。Primary（プレイヤー）は靴の高さ補正を除いた素足の高さを返す
	 *  （靴を履き替えても、MeshLocationOffsetを調整した時と同じ高さになる）。
	 *  再生終了時の復元にはこれではなく、キャッシュした基準値そのものを使うこと */
	FVector GetAnimEventMeshBaseLocation(bool bIsSecondaryTarget) const;
	FRotator AnimEventPrimaryBaseMeshRotation = FRotator::ZeroRotator;
	FVector AnimEventSecondaryBaseMeshLocation = FVector::ZeroVector;
	FRotator AnimEventSecondaryBaseMeshRotation = FRotator::ZeroRotator;

	// PlayAnimSequenceEvent/PlayAnimSequenceRowDirect開始時点でのPrimary/SecondaryのワールドActor Transform。
	// GetAnimSequenceLockedTransform経由でAMyProject1Character::Tickが毎フレーム参照し、この位置・向きへ
	// 強制的に固定し直す（ターゲット追従回転等、他のTickロジックによる位置ズレを防ぐため）
	FVector AnimEventPrimaryLockedActorLocation = FVector::ZeroVector;
	FRotator AnimEventPrimaryLockedActorRotation = FRotator::ZeroRotator;
	FVector AnimEventSecondaryLockedActorLocation = FVector::ZeroVector;
	FRotator AnimEventSecondaryLockedActorRotation = FRotator::ZeroRotator;

	// AlignAnimEventPrimaryAtFadeEndで予約された、開始前の暗転完了時にPrimaryの固定位置・向きへ反映する値
	bool bHasPendingAnimEventPrimaryAlign = false;
	FVector PendingAnimEventPrimaryAlignLocation = FVector::ZeroVector;
	float PendingAnimEventPrimaryAlignYaw = 0.0f;

	// 再生中、Primary/SecondaryのCapsuleがPawnチャンネルに対して持っていた元のコリジョン応答。
	// AnimEvent再生中はPawn同士の押し出しを防ぐため一時的にECR_Ignoreにし、終了時にこの値へ戻す
	// （Capsuleのコリジョン自体は切らないため、CharacterMovementComponentの地面判定・MovementModeには影響しない）
	ECollisionResponse AnimEventPrimaryOriginalPawnResponse = ECR_Block;
	ECollisionResponse AnimEventSecondaryOriginalPawnResponse = ECR_Block;

	// 再生中、Primary/SecondaryのCharacterMovementComponentが元々持っていたMovementMode（およびCustomMovementMode）。
	// アニメーション再生専用の演出中は重力・床判定・RootMotionによる位置ズレ/めり込みが起きないよう、CharacterMovement
	// 自体を一時的にMOVE_None（DisableMovementと同じ、移動を完全に止める標準モード）にし、終了時にこの値へ戻す
	// （AnimEventPrimaryBaseMeshLocation等と同じく、PlayAnimSequenceEvent/PlayAnimSequenceRowDirect共通で使う）
	TEnumAsByte<EMovementMode> AnimEventPrimaryOriginalMovementMode = MOVE_Walking;
	uint8 AnimEventPrimaryOriginalCustomMovementMode = 0;
	TEnumAsByte<EMovementMode> AnimEventSecondaryOriginalMovementMode = MOVE_Walking;
	uint8 AnimEventSecondaryOriginalCustomMovementMode = 0;

	// ステップ切り替え時の暗転演出（試験実装）。ワープと同じOnWarpFadeOutRequestedをUIへBroadcastし、
	// WarpFadeOutDuration秒後（画面が真っ暗になったタイミング）でPendingAnimEventNextStepIndexへ切り替える
	int32 PendingAnimEventNextStepIndex = INDEX_NONE;
	FTimerHandle AnimEventStepTransitionTimerHandle;

	// SkipCurrentAnimEventStepを受け付けない期限（FPlatformTime::Seconds基準）。PlayAnimEventStepで各Stepの開始時に
	// 「今 + WarpFadeInDuration」へ更新する。Step切り替え後の明転が終わる前にスキップされて、明転中に暗転を再要求するのを防ぐ
	double AnimEventSkipBlockedUntilSeconds = 0.0;

	// 非ループステップ用：Montage自体の残り再生時間がWarpFadeOutDuration秒を切ったタイミングで暗転を
	// 開始するためのタイマー。Montage_SetBlendingOutDelegate（Montage自身の短いBlendOutTime基準）だと、
	// 画面が完全に暗くなるまでの時間（WarpFadeOutDuration）の方が長い場合に暗転完了前にIdleが透けて見えるため、
	// 「暗転にちょうどWarpFadeOutDuration秒かかる」ことを見越して、その分だけ早く暗転を開始する
	FTimerHandle AnimEventStepFadeLeadTimerHandle;

	/** AnimEventStepFadeLeadTimerHandleから呼ばれ、Montageの残りがWarpFadeOutDuration秒を切った
	 *  タイミングで次のステップへの暗転（TransitionToAnimEventStep）を開始する。ループ中、または
	 *  既に他経路（BlendingOut/End）で暗転済みの場合は何もしない */
	UFUNCTION()
	void HandleAnimEventStepFadeLeadTimeUp();

	/** 現在のステップ再生を終えて次のステップへ進む際に、直接PlayAnimEventStepを呼ぶ代わりに使う。
	 *  OnWarpFadeOutRequestedをBroadcastしてから、WarpFadeOutDuration秒後にPlayAnimEventStep(NextStepIndex)を呼ぶ */
	void TransitionToAnimEventStep(int32 NextStepIndex);

	/** AnimEventStepTransitionTimerHandleから呼ばれ、暗転済みのタイミングで次のステップの再生を開始する */
	void HandleAnimEventStepTransitionFadeComplete();

	/** AnimEventDataTableのStepsをStepIndexから再生する。範囲外（=全ステップ再生完了）ならOnAnimSequenceEventFinished(true)をBroadcastする */
	void PlayAnimEventStep(int32 StepIndex);

	/** FAnimEventDefinition::EventFaceMorphsに従って表情モーフを上書きし、適用前の値をAnimEventAppliedMorphsへ
	 *  キャッシュする（PlayAnimSequenceEvent開始時に呼ぶ） */
	void ApplyAnimEventFaceMorphs(const FAnimEventDefinition& AnimEvent);

	/** ApplyAnimEventFaceMorphsで上書きしたモーフターゲットをAnimEventAppliedMorphsの値へ戻し、空にする。
	 *  全ステップ完了時（PlayAnimEventStep）・強制終了時（AbortCurrentAnimEventStepChain）の両方から呼ぶ */
	void RestoreAnimEventFaceMorphs();

	/** bLoop=trueのステップでAnimEventStepDurationTimerHandleから呼ばれる。タイマー自体はStep.Durationから
	 *  WarpFadeOutDuration分を差し引いた時点で発火するようセットされており、ここではまだモンタージュを止めず
	 *  次のステップへの暗転（TransitionToAnimEventStep）を開始するだけにする。実際にモンタージュを止めるのは
	 *  暗転が完全に終わった後（HandleAnimEventStepTransitionFadeComplete）。これによりトータルの再生時間は
	 *  Step.Durationのまま、打ち切り自体は暗転で隠された状態で行われる */
	void HandleAnimEventStepDurationTimeUp();

	/** Montage_SetEndDelegateで張った動的デリゲート。bLoop=trueの場合はループの継ぎ目の再生し直しを
	 *  HandleAnimEventStepMontageBlendingOut側に任せるため何もせず、bLoop=falseの場合のみ次のステップへ進む */
	UFUNCTION()
	void HandleAnimEventStepMontageEnded(UAnimMontage* Montage, bool bInterrupted);

	/** Montage_SetBlendingOutDelegateで張った動的デリゲート。bLoop=true中、Montageが自然終了して
	 *  ブレンドアウトを開始した瞬間（＝ウェイトがまだ高いうち）に同じモンタージュを再生し直すことで、
	 *  HandleAnimEventStepMontageEnded（ブレンドアウト完了＝Idleに一度戻ってから発火）を使うより
	 *  ループの継ぎ目でIdleへ一瞬戻って見える現象を防ぐ。bInterrupted=true（Duration経過等による
	 *  明示的なMontage_Stop）の場合は再生し直さない */
	UFUNCTION()
	void HandleAnimEventStepMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);

	/** TargetのAnimInstanceでMontageを再生し、End/BlendingOutの両デリゲートを結び直す共通処理。
	 *  PlayAnimEventStepでの初回再生と、HandleAnimEventStepMontageBlendingOutでのループ再生し直しの両方から呼ぶ */
	void PlayAnimEventStepMontage(class UAnimInstance* AnimInst, UAnimMontage* Montage);

	/** Pairing.ParticipantIDのAAnimEventActorが未スポーンならAnimEventPrimaryCharacter基準の位置・回転でスポーンする。
	 *  スポーン済みならそれを返し、AnimEventPrimaryCharacter不在等で失敗した場合はnullptrを返す */
	class AAnimEventActor* GetOrSpawnAnimEventExtraActor(const FAnimEventPairing& Pairing);

	/** 抽選で選ばれたFAnimSequenceEntry::ExtraPairingsの1件分を再生する
	 *  （未登場ならスポーン→Tagから抽選→オフセット適用→モンタージュ再生→セリフ表示）。
	 *  再生できればそのモンタージュの長さを、Tag未設定・アセット不備等で再生できなければ負値を返す。
	 *  bLoopUntilStopped=true（PlayAnimSequenceRowDirect専用）の場合、Stepシステムのデリゲートの代わりに
	 *  HandleAnimSequenceRowDirectExtraMontageBlendingOutを使い、明示的に止める（Destroy）までループし続ける */
	float PlayAnimEventPairing(const FAnimEventPairing& Pairing, bool bLoopUntilStopped = false);

	/** AnimEventExtraActorsに残っている全Extra参加者と、CurrentAnimSequencePropActorを破棄してクリアする。
	 *  全Step再生完了時、およびResolveActiveEventによるイベント強制終了時（アニメ再生中の時間切れ等）の両方から呼ぶ */
	void DestroyAnimEventExtraActors();

	/** FAnimSequenceEntry::bHideAllEquipmentDuringPlayに従って、TargetCharacterの装備表示状態を同期する。
	 *  bWantHidden=trueならTargetCharacterの装備を非表示化して記憶する。falseの場合や、前回とは異なる
	 *  キャラクターが指定された場合は、前回非表示にしたキャラクターがいればそちらを先に再表示してから切り替える。
	 *  PlayAnimSequenceRowDirect（単発再生）とPlayAnimEventStep（Stepごとの抽選再生）の両方から、
	 *  再生対象を解決した直後に呼ぶ想定。
	 *  bKeepHead=trueなら、非表示中でも頭装備だけは表示したままにする */
	void SyncAnimEventEquipmentVisibility(class ACharacter* TargetCharacter, bool bWantHidden, bool bKeepHead);

	/** FAnimSequenceEntry::TemporaryEquipItemIDsに従って、TargetCharacterへ再生中だけの一時装備を反映する。
	 *  ItemIDsが空、または前回とは異なるキャラクターが指定された場合は、前回一時装備を上書きしたキャラクターが
	 *  いればRestoreAnimEventTemporaryEquipmentで元の装備へ戻してから切り替える。
	 *  PlayAnimSequenceRowDirect（単発再生）とPlayAnimEventStep（Stepごとの抽選再生）の両方から、
	 *  再生対象を解決した直後に呼ぶ想定 */
	void SyncAnimEventTemporaryEquipment(class ACharacter* TargetCharacter, const TArray<FName>& ItemIDs);

	/** SyncAnimEventTemporaryEquipmentがAnimEventTemporaryEquipCharacterへ上書きした一時装備を、
	 *  AnimEventTemporaryEquipPreviousItemsの記録を使って元へ戻す（DestroyAnimEventExtraActorsからも呼ばれる） */
	void RestoreAnimEventTemporaryEquipment();

	/** 進行中のAnimSequenceEvent（PlayAnimEventStepのStepチェーン）を、全Step完了を待たずに強制的に中断する。
	 *  タイマー解除・入力ロック解除・NPCのAIロジック再開・Extra参加者破棄・状態リセットまでをまとめて行う。
	 *  ResolveActiveEventの強制終了パスと、PlayAnimSequenceEventが前回のStepチェーン実行中に呼ばれた場合の
	 *  再入防止（古いExtra参加者が新しいイベントのMesh/位置設定を受けずに使い回されてしまうのを防ぐ）の両方から呼ぶ */
	void AbortCurrentAnimEventStepChain();

	/** Entry.PropMeshが設定されていれば、PrimaryCharacter基準のPropRelativeLocation/Rotationへ
	 *  CurrentAnimSequencePropActorをスポーン（未スポーンの場合）またはメッシュ差し替え・位置更新する。
	 *  PropMesh未設定なら何もしない。PlayAnimEventStep・PlayAnimSequenceRowDirectの両方（Player再生時のみ）から呼ぶ */
	void SpawnOrUpdateAnimSequenceProp(const FAnimSequenceEntry& Entry);

	/** Montageがメイン参加者（CurrentAnimEventMontage）またはExtra参加者（CurrentAnimEventExtraMontages）のいずれかで
	 *  現在再生中として記録されているかを判定する。End/BlendingOutデリゲートが古いステップの残骸を誤って処理しないためのガード */
	bool IsTrackedAnimEventMontage(UAnimMontage* Montage) const;

	/** IsTrackedAnimEventMontageで一致したMontageについて、それを再生しているAnimInstanceを解決する
	 *  （ループ継ぎ目の再生し直しで、どのキャラクターのAnimInstanceにMontage_Playし直すか決めるために使う） */
	class UAnimInstance* ResolveAnimInstanceForTrackedMontage(UAnimMontage* Montage) const;

	// --- DT_AnimSequencesの1行を直接再生するテスト用機能（位置調整確認用。DT_AnimEvents/Steps/Tag抽選/
	// BGM切替/暗転演出は一切経由しない）。PlayAnimSequenceEvent系の状態（AnimEventPrimaryCharacter等）を
	// 一部共有するため、DT_AnimEventsのStepが進行中（CurrentAnimEventStepIndex != INDEX_NONE）の間は使えない ---
public:
	/** DT_AnimSequencesの指定行（RowName）のMontageを、PlayTargetで指定したPrimary(Player)/Secondary(NPC)側で
	 *  再生する。位置調整中はポーズを保てるよう、明示的に止める（StopAnimSequenceRowDirect）までループし続ける。
	 *  行のExtraPairingsも通常のイベント再生と同じ処理で同時にスポーン・再生するため（こちらは1回のみ）、
	 *  Player/NPCのMeshLocationOffset/MeshRotationOffsetと、追加参加者のSpawnRelativeLocation/Rotationによる
	 *  位置関係をまとめて確認できる。再生中に呼び直すと、前回のテスト再生（Extra参加者・位置オフセット）を片付けてから再生し直す */
	UFUNCTION(BlueprintCallable, Category = "AnimEvent")
	void PlayAnimSequenceRowDirect(FName RowName, class ACharacter* PrimaryCharacter, class AActor* SecondaryContextActor, EStatTargetActor PlayTarget);

	/** PlayAnimSequenceRowDirectでの再生中に、メイン対象のMeshLocationOffset/MeshRotationOffsetを
	 *  その場で加算調整する（現在値に累積）。BP側でキー入力に割り当てて使うことを想定。
	 *  再生中でなければ何もしない。調整後の値を画面にデバッグ表示する */
	UFUNCTION(BlueprintCallable, Category = "AnimEvent")
	void NudgeAnimSequenceRowDirectOffset(FVector LocationDelta, FRotator RotationDelta);

	/** DT_AnimSequencesの全行を、UI表示用の軽量データ一覧として取得する
	 *  （デバッグメニュー等がBP側で一覧を組み立てる際に使う。GetAllWarpDestinationsと同じ用途） */
	UFUNCTION(BlueprintCallable, Category = "AnimEvent")
	TArray<FAnimSequenceRowInfo> GetAllAnimSequenceRows() const;

private:
	/** PlayAnimSequenceRowDirectで動かしたPrimary/Secondaryのメッシュ位置を基準値へ戻し、ループ再生中の
	 *  モンタージュを止め、スポーンしたExtra参加者を破棄する。次のPlayAnimSequenceRowDirect呼び出し時の
	 *  後片付けと、PlayAnimSequenceEventが割り込む場合の両方から呼ぶ */
	void StopAnimSequenceRowDirect();

	/** PlayAnimSequenceRowDirectで再生したメイン対象のモンタージュのBlendingOutデリゲート。
	 *  位置調整中はポーズを保つため、ブレンドアウトが完了しきる前（bInterrupted=false）に
	 *  同じモンタージュを再生し直してループを継続する。StopAnimSequenceRowDirectによる明示的な
	 *  Montage_Stop（bInterrupted=true）の場合はループし直さない */
	UFUNCTION()
	void HandleAnimSequenceRowDirectMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);

	/** PlayAnimEventPairing(bLoopUntilStopped=true)で再生したExtra参加者のモンタージュのBlendingOutデリゲート。
	 *  HandleAnimSequenceRowDirectMontageBlendingOutのExtra参加者版で、同じ理屈でループし続ける。
	 *  対象のExtra参加者はStopAnimSequenceRowDirect（DestroyAnimEventExtraActors）でActorごと破棄されるため、
	 *  破棄後はResolveAnimInstanceForTrackedMontageがnullptrを返して自然にループが止まる */
	UFUNCTION()
	void HandleAnimSequenceRowDirectExtraMontageBlendingOut(UAnimMontage* Montage, bool bInterrupted);

	// PlayAnimSequenceRowDirectで現在ループ再生中のメイン対象モンタージュ。
	// 有効な間＝テスト再生中の判定にも使う（PlayAnimSequenceEventとの状態競合ガード、Nudgeの有効判定）
	TWeakObjectPtr<class UAnimMontage> CurrentAnimSequenceRowDirectMontage;

	// CurrentAnimSequenceRowDirectMontageをPrimary(Player)/Secondary(NPC)のどちらで再生しているか
	// （Nudge・ループ再生し直しの際にどちらのメッシュ・基準値を使うか判定するため）
	EStatTargetActor CurrentAnimSequenceRowDirectPlayTarget = EStatTargetActor::Player;

	// NudgeAnimSequenceRowDirectOffsetで累積調整中の値（初期値はFAnimSequenceEntry::MeshLocationOffset/
	// MeshRotationOffset）。基準値（AnimEventPrimary/SecondaryBaseMeshLocation/Rotation）に加算して適用する
	FVector CurrentAnimSequenceRowDirectLocationOffset = FVector::ZeroVector;
	FRotator CurrentAnimSequenceRowDirectRotationOffset = FRotator::ZeroRotator;


	// ★追加：暗転が終わるまで待機している「ワープID」と「プレイヤー」の記憶
	FName ReservedWarpID;
	TWeakObjectPtr<class ACharacter> ReservedPlayer;

	// ★追加：暗転演出（暗転→ExecuteWarpProcess→明転→入力復帰）を自走させるためのタイマーと記憶領域
	FTimerHandle WarpFadeOutTimerHandle;
	FTimerHandle WarpFadeInTimerHandle;

	/** 暗転中に入力を止めた対象（明転後にEnableInputで戻す用）。
	 *  レベル跨ぎワープでOpenLevelにより対象が破棄された場合はGet()がnullを返すため、
	 *  HandleWarpFadeInComplete側で安全にスキップされる（新しいPawnはbBlockInput=falseがデフォルトなので対応不要） */
	TWeakObjectPtr<class ACharacter> InputDisabledCharacter;

	/** 暗転開始の共通処理：入力停止＋暗転タイマー予約＋UIへ合図。各Request系関数から呼ぶ */
	void BeginWarpFade(class ACharacter* TargetCharacter);

	/** 暗転が終わった（＝画面が真っ暗になった）タイミングでタイマーから呼ばれ、実際の移動処理を実行する */
	void HandleWarpFadeOutComplete();

	/** 明転が終わったタイミングでタイマーから呼ばれ、入力を戻す */
	void HandleWarpFadeInComplete();

	/** 別マップへのワープ（OpenLevel）でDialogComponentごと破棄された会話を、新しいレベルのプレイヤーで
	 *  PendingCrossLevelDialogRowNameから再開する。新しいプレイヤーがまだ生成されていなければ少し待って再試行する */
	void ResumeDialogAfterCrossLevelWarp();

	/** 暗転セリフの追加アクション（TriggerEvent）で始まったAnimationSequenceのイベントが終わるまで保留していた
	 *  会話の継続（NextDialogID）を、イベント終了後に再開する。保留する会話が無い、またはイベントがまだ進行中なら何もしない。
	 *  明転を伴わずにイベントが終わるタイミング（ContinueEventAfterEndNarrationの保険経路）から呼ぶ。
	 *  明転を伴う通常の経路はHandleWarpFadeInCompleteが同じ予約を再開する */
	void ResumeDialogAfterEventIfNeeded();

	/** ExecuteEventActionListがActionType=StartDialogで予約した会話（PendingEventDialogRowName）を、
	 *  今のプレイヤーの会話として始める。予約が無ければ何もしない。戻り先への移動・明転が終わるタイミング
	 *  （HandleWarpFadeInComplete）と、暗転を伴わずにイベントが終わるタイミングから呼ぶ。
	 *  別マップへ戻る場合は新しいプレイヤーがまだ生成されていないことがあるため、少し待って再試行する */
	void StartPendingEventDialogIfNeeded();

	/** bPendingSleepTimeAdvanceApplyがtrueで、かつイベント（bHasActiveEvent）が進行中でなければ、
	 *  保留していたAdvanceTimeBy・ApplyFatigueForSkippedMinutesをここで確定させる。
	 *  HandleWarpFadeInComplete（通常の最後の明転）と、ResolveActiveEvent（イベント後にワープが
	 *  発生しない場合の保険）の両方から呼ぶ（冪等） */
	void ApplyPendingSleepTimeAdvanceIfNeeded();

	// 暗転が終わるまで待機している「付与予定のフラグ」と「付与対象」の記憶（RequestFadeThenGrantFlag用）
	FName ReservedFlagToGrant;
	TWeakObjectPtr<class AMyProject1Character> ReservedFlagGrantTarget;

	// 暗転が終わるまで待機している「消去予定のフラグ」と「消去対象」の記憶（RequestFadeThenRemoveFlag用）
	FName ReservedFlagToRemove;
	TWeakObjectPtr<class AMyProject1Character> ReservedFlagRemoveTarget;

	// 暗転が終わるまで待機している「進める分数」と「対象」の記憶（RequestFadeThenAdvanceTime用）
	int32 ReservedTimeSkipMinutes = 0;
	TWeakObjectPtr<class ACharacter> ReservedTimeSkipCharacter;
	bool ReservedTimeSkipIsSleep = false;

	/** AdvanceTimeBy・ApplyFatigueForSkippedMinutesの適用待ち状態（ApplyPendingSleepTimeAdvanceIfNeeded用）。
	 *  睡眠でイベントが当選した場合、暗転直後にまだ時計を進めてしまうと、AnimEvent演出中なのに時計表示だけ
	 *  起床時間になってしまうため、実際に画面へ戻る最後の明転まで適用を保留する */
	bool bPendingSleepTimeAdvanceApply = false;
	int32 PendingSleepTimeAdvanceMinutes = 0;
	TWeakObjectPtr<class ACharacter> PendingSleepTimeAdvanceCharacter;
	bool PendingSleepTimeAdvanceIsSleep = false;

	// ASleepPointの睡眠イベント専用の暗転セリフ（BeginSleepEventNarration用）の表示中タイマーと対象の記憶
	FTimerHandle SleepEventNarrationTimerHandle;
	TWeakObjectPtr<class ASleepPoint> SleepEventNarrationSource;
	TWeakObjectPtr<class AMyProject1Character> SleepEventNarrationPlayer;

	/** SleepEventNarrationTimerHandleがDisplaySeconds経過で発火した時に呼ばれる。
	 *  PlayerCharacterのUDialogComponent::OnFadeNarrationClosedをBroadcastし、
	 *  SleepEventNarrationSource->OnSleepEventNarrationFinishedを呼ぶ */
	void HandleSleepEventNarrationTimerComplete();

	/** StartEventでFEventDefinition::bShowNarrationOnStartが真だった場合にtrueにし、BeginWarpFadeで
	 *  新規に暗転を要求する。暗転が完了した（画面が真っ暗になった）タイミングでExecuteWarpProcessがこれを見て
	 *  消化し、BeginEventStartNarrationへつなぐ（ReservedNarrationComponentと同じ「暗転後に処理を差し込む」パターン） */
	bool bPendingEventStartNarration = false;

	// FEventDefinition::bShowNarrationOnStart用の暗転セリフ（BeginEventStartNarration）の表示中タイマー
	FTimerHandle EventStartNarrationTimerHandle;

	/** StartEventでClearCondition=Instantかつ bShowNarrationOnStart/bShowNarrationOnEnd の行が当選した場合にtrueにし、BeginWarpFadeで
	 *  暗転を要求する。暗転完了後にExecuteWarpProcessがこれを消化してBeginInstantEventNarrationへつなぐ。
	 *  InstantはbHasActiveEventを立てない（ActiveEventIDを使わない）ため、対象のEventID/プレイヤーはここに別途記憶する */
	bool bPendingInstantEventNarration = false;
	FName PendingInstantEventID;
	TWeakObjectPtr<class ACharacter> PendingInstantEventPlayer;
	FTimerHandle InstantEventNarrationTimerHandle;

	/** ExecuteWarpProcessから、暗転済みのタイミングで呼ばれる。PendingInstantEventIDのEventStartNarrationTextを
	 *  UDialogComponent::OnFadeNarrationLineへ送り、表示秒数後にHandleInstantEventNarrationTimerCompleteを呼ぶ */
	void BeginInstantEventNarration();

	/** 開始セリフ（無ければ最短待機）の後に呼ばれる。SuccessActionsを実行し、bShowNarrationOnEndなら終了セリフを表示して
	 *  HandleInstantEventEndNarrationTimerCompleteを待ち、無ければそのまま明転を開始する */
	void HandleInstantEventNarrationTimerComplete();

	/** 終了セリフを閉じて明転を開始する */
	void HandleInstantEventEndNarrationTimerComplete();

	/** Instantイベントの予約情報を片付けて明転を開始する */
	void FinishInstantEventNarration();

	/** ExecuteWarpProcessから、暗転済み（画面が真っ暗）のタイミングで呼ばれる。ActiveEventIDからDefinitionを
	 *  引き直し、EventStartNarrationTextをUDialogComponent::OnFadeNarrationLineへ送ってEventStartNarrationDisplaySeconds
	 *  秒間表示する（ASleepPoint::BeginSleepEventNarrationと同じUI流用）。Definition/UDialogComponentが
	 *  取得できない異常系は演出なしで即座にContinueEventAfterStartNarrationへ進む（bWaitingForNarrationCompletionは
	 *  trueのままにしておくことで、その中のBeginWarpFadeが「既に暗転済み」として二重暗転せずそのまま続行する） */
	void BeginEventStartNarration();

	/** EventStartNarrationTimerHandleがEventStartNarrationDisplaySeconds経過で発火した時に呼ばれる。
	 *  ActiveEventPlayerのUDialogComponent::OnFadeNarrationClosedをBroadcastしてから、
	 *  ContinueEventAfterStartNarrationで元々行うはずだったワープ要求を実行する */
	void HandleEventStartNarrationTimerComplete();

	/** StartEventで暗転セリフ表示（bShowNarrationOnStart）が不要な場合、または暗転セリフの表示完了後に、
	 *  StartEventで既にセット済みのActiveEventID/ActiveEventPlayer/ActiveEventContextActorを元に
	 *  実際のワープ要求（RequestWarp/RequestWarpToTransform）を行う */
	void ContinueEventAfterStartNarration();

	/** ResolveActiveEventでFEventDefinition::bShowNarrationOnEndが真だった場合にtrueにし、BeginWarpFadeで
	 *  新規に暗転を要求する。暗転が完了した（画面が真っ暗になった）タイミングでExecuteWarpProcessがこれを見て
	 *  消化し、BeginEventEndNarrationへつなぐ（bPendingEventStartNarrationと同じ「暗転後に処理を差し込む」パターン） */
	bool bPendingEventEndNarration = false;

	// FEventDefinition::bShowNarrationOnEnd用の暗転セリフ（BeginEventEndNarration）の表示中タイマー
	FTimerHandle EventEndNarrationTimerHandle;

	// 暗転が終わるまで待機している「イベント終了後の戻り先」と「表示するセリフ」の記憶
	// （ResolveActiveEvent→ContinueEventAfterEndNarration用）。ActiveEventID等はナレーション表示前に
	// ResolveActiveEventで既にクリアされてしまうため、ここに個別に退避しておく
	TWeakObjectPtr<class ACharacter> PendingEventEndReturnPlayer;
	FName PendingEventEndReturnWarpID;
	TWeakObjectPtr<class ASleepPoint> PendingEventEndReturnSleepPoint;
	FText PendingEventEndNarrationText;
	float PendingEventEndNarrationDisplaySeconds = 3.0f;
	float PendingEventEndTimeAdvanceHours = 0.0f;

	// アクティブイベント中のAnimEventでO・Gaugeが発動した回数（FEventDefinition::EventEndNarrationText2・SuccessActions2のルート2条件。
	// StartEventで0にし、ResolveActiveEventでセリフ選択後に0へ戻す）。回数でセリフを増やす将来拡張用に回数で保持する
	int32 ActiveEventOGaugeTriggerCount = 0;

	/** ExecuteWarpProcessから、暗転済み（画面が真っ暗）のタイミングで呼ばれる。PendingEventEndNarrationTextを
	 *  UDialogComponent::OnFadeNarrationLineへ送ってPendingEventEndNarrationDisplaySeconds秒間表示する
	 *  （BeginEventStartNarrationと同じUI流用）。UDialogComponentが取得できない異常系は演出なしで即座に
	 *  ContinueEventAfterEndNarrationへ進む（bWaitingForNarrationCompletionはtrueのままにしておくことで、
	 *  その中のBeginWarpFadeが「既に暗転済み」として二重暗転せずそのまま続行する） */
	void BeginEventEndNarration();

	/** EventEndNarrationTimerHandleがPendingEventEndNarrationDisplaySeconds経過で発火した時に呼ばれる。
	 *  PendingEventEndReturnPlayerのUDialogComponent::OnFadeNarrationClosedをBroadcastしてから、
	 *  ContinueEventAfterEndNarrationで元々行うはずだった戻り先へのワープ要求を実行する */
	void HandleEventEndNarrationTimerComplete();

	/** ResolveActiveEventで暗転セリフ表示（bShowNarrationOnEnd）が不要な場合、または暗転セリフの表示完了後に、
	 *  PendingEventEndReturnPlayer/PendingEventEndReturnWarpID/PendingEventEndReturnSleepPointを元に
	 *  実際の戻り先ワープ要求（RequestWarp/RequestWarpToTransform）を行う。戻り先が無い場合は、
	 *  ナレーションのために暗転していた画面をここで明転させて終える */
	void ContinueEventAfterEndNarration();

	/** RequestWarpでFWarpDestination::bShowFadeNarrationOnWarpが真だった場合にtrueにし、BeginWarpFadeで
	 *  新規に暗転を要求する。暗転が完了した（画面が真っ暗になった）タイミングでExecuteWarpProcessがこれを見て
	 *  消化し、BeginWarpDestinationNarrationへつなぐ（bPendingEventStartNarrationと同じパターン） */
	bool bPendingWarpDestinationNarration = false;

	// FWarpDestination::bShowFadeNarrationOnWarp用の暗転セリフ（BeginWarpDestinationNarration）の表示中タイマー
	FTimerHandle WarpDestinationNarrationTimerHandle;

	/** ExecuteWarpProcessから、暗転済み（画面が真っ暗）のタイミングで呼ばれる。ReservedWarpIDからWarpDestination
	 *  行を引き直し、FadeNarrationTextをUDialogComponent::OnFadeNarrationLineへ送って表示する
	 *  （ASleepPoint::BeginSleepEventNarration/BeginEventStartNarrationと同じUI流用）。行/UDialogComponentが
	 *  取得できない異常系は演出なしで即座にContinueWarpAfterDestinationNarrationへ進む
	 *  （bWaitingForNarrationCompletionはtrueのままにしておくことで、その中のBeginWarpFadeが
	 *  「既に暗転済み」として二重暗転せずそのまま続行する） */
	void BeginWarpDestinationNarration();

	/** WarpDestinationNarrationTimerHandleが表示秒数経過で発火した時に呼ばれる。ReservedPlayerの
	 *  UDialogComponent::OnFadeNarrationClosedをBroadcastしてから、ContinueWarpAfterDestinationNarrationで
	 *  元々行うはずだったReservedWarpIDへの実移動を続行させる */
	void HandleWarpDestinationNarrationTimerComplete();

	/** RequestWarpで暗転セリフ表示（bShowFadeNarrationOnWarp）が不要な場合、または暗転セリフの表示完了後に、
	 *  RequestWarpで既にセット済みのReservedWarpID/ReservedPlayerを使い、BeginWarpFadeを呼び直して
	 *  ExecuteWarpProcess側の実際の移動処理（ReservedWarpID分岐）へ進ませる */
	void ContinueWarpAfterDestinationNarration();

	// 暗転が終わるまで待機している「ワープ元のWallWarpLink」と「対象キャラクター」の記憶（RequestFadeThenWallWarp用）
	TWeakObjectPtr<class AWallWarpLink> ReservedWallWarpLink;
	TWeakObjectPtr<class ACharacter> ReservedWallWarpCharacter;

	// 暗転が終わるまで待機している「ナレーション表示開始を通知する相手」の記憶（RequestFadeThenShowNarration用）
	TWeakObjectPtr<class UDialogComponent> ReservedNarrationComponent;

	// 暗転が終わるまで待機している「直接指定のワープ先Transform」と「対象」の記憶（RequestWarpToTransform用）
	FTransform ReservedDirectWarpTransform;
	TWeakObjectPtr<class ACharacter> ReservedDirectWarpCharacter;

	/** 直接指定ワープの予約が「イベント用（寝る位置等へのテレポート）」か。falseの場合（戦闘敗北時のPlayerStartへの
	 *  復帰など）は、重力0・CameraBoom衝突無効化といったイベント専用の一時変更を行わない */
	bool bReservedDirectWarpIsEventContext = true;

	/** RequestWarpToTransformでのテレポート直後～PlayAnimSequenceEventがMovementModeを止めるまでの間、
	 *  床が近くに見つからずFalling状態になって重力で落下して見えるのを防ぐために0へ変更した、元のGravityScale。
	 *  MovementMode自体はPlayAnimSequenceEvent側の「元のモードを記憶して戻す」処理と衝突するため触らない。
	 *  ResolveActiveEventで元に戻す（FEventDefinition::bUseContextActorLocationInsteadOfWarp用） */
	float ReservedDirectWarpOriginalGravityScale = 1.0f;

	/** RequestWarpToTransformでのテレポート直後、CameraBoom（SpringArm）がEventContextActor（BP_SleepPoint等）
	 *  やその周囲の壁等と衝突判定してカメラを引き寄せてしまう（カメラがキャラに埋まる）のを防ぐために
	 *  falseへ変更した、元のbDoCollisionTest。ResolveActiveEventで元に戻す
	 *  （FEventDefinition::bUseContextActorLocationInsteadOfWarp用） */
	bool bReservedDirectWarpOriginalCameraCollisionTest = true;

	/** 上記bReservedDirectWarpOriginalCameraCollisionTestへ復元すべき無効化がまだ済んでいないか。
	 *  AnimEvent再生開始時点（BeginAnimEventSequenceIfNeeded）でtrueならすぐ復元する。ClearCondition=
	 *  AnimationSequence以外（AnimEvent再生を経由しない）の場合はResolveActiveEventでの復元に任せる */
	bool bReservedDirectWarpCameraCollisionOverrideActive = false;

	/** WarpIDでDT_WarpDestinationsを引く代わりに、DestinationTransformを直接ワープ先として暗転を挟んで移動する。
	 *  FEventDefinition::bUseContextActorLocationInsteadOfWarp時のStartEvent、およびその戻り先
	 *  （ASleepPointへインタラクトした時点の座標）への復帰（ResolveActiveEvent）から使う。
	 *  bIsEventContext=falseは戦闘敗北時のPlayerStartへの復帰用（AMyProject1Character::HandleDefeatWithoutEvent、
	 *  外部から呼ぶためここだけpublic） */
public:
	void RequestWarpToTransform(const FTransform& DestinationTransform, class ACharacter* PlayerCharacter, bool bIsEventContext = true);
private:

	/** bReservedDirectWarpCameraCollisionOverrideActiveがtrueならCameraBoomのbDoCollisionTestを元へ戻す。
	 *  AnimEvent再生開始時（BeginAnimEventSequenceIfNeeded）とResolveActiveEventの両方から呼ぶ（冪等） */
	void RestoreDirectWarpCameraCollisionTestIfNeeded(class ACharacter* PlayerCharacter);

	/** ShowTextDuringFadeのナレーション表示中（BeginFadeNarration実行後〜ResumeFadeInAfterNarrationまで）true。
	 *  HandleWarpFadeOutCompleteはこれがtrueの間、通常なら自動セットするFadeInタイマーを保留する */
	bool bWaitingForNarrationCompletion = false;

	/** 会話の暗転セリフを表示中に、BeginWarpFadeが暗転を引き継いだ結果、別の暗転セリフ（bWaitingForNarrationCompletionが
	 *  再びtrue）が始まった場合にtrue。ResumeFadeInAfterNarrationはこの間、明転を始めず会話の継続先の予約だけを行う。
	 *  会話の暗転セリフを始める時（ExecuteWarpProcess）と、ResumeFadeInAfterNarrationで消費する時にfalseへ戻す */
	bool bNarrationHandedOver = false;

	// 明転完了後にResumeAfterFadeNarrationを呼び戻す相手と、続ける会話ID（ResumeFadeInAfterNarration用）
	TWeakObjectPtr<class UDialogComponent> ReservedNarrationResumeComponent;
	FName ReservedNarrationResumeNextDialogID;

	// 別マップへのワープでは会話中のDialogComponentがOpenLevelで破棄されるため、再開に必要な会話テーブルと
	// 続きの行名（空なら会話を閉じるだけ）をここへ移し、新しいレベルのHandleWarpFadeInCompleteが再開／終了する
	// （StashDialogForCrossLevelResume参照）
	bool bPendingCrossLevelDialogResume = false;
	TSoftObjectPtr<class UDataTable> PendingCrossLevelDialogTable;
	FName PendingCrossLevelDialogRowName;
	FString PendingCrossLevelDialogSpeakerName;

	// イベントのActionType=StartDialogで予約された会話の行名（DialogDataTableの行）。StartPendingEventDialogIfNeededが消費する
	FName PendingEventDialogRowName;
	// 話しかけていたNPCのEventDistributorComponentの抽選プール情報（再開後の会話のTriggerEventで使う。UDialogComponent::GetEventPoolSourceForResume参照）
	TSoftObjectPtr<class UDataTable> PendingCrossLevelEventPoolTable;
	FName PendingCrossLevelEventPoolID;

	/** 別マップへのワープでDialogComponentが破棄される前に、会話の再開／終了に必要な情報をGameInstanceへ移す */
	void StashDialogForCrossLevelResume(class UDialogComponent* DialogComponent, FName NextDialogID);

	/** 現在のプレイヤー状態を新しいUMyProject1SaveGameへ複製する（ディスクへは書き込まない一時オブジェクト）。
	 *  ディスクへのセーブ（SaveCurrentGame）と、別マップへのワープでキャラクターが再生成される際の
	 *  状態引き継ぎ（ExecuteWarpProcess）の両方から使う共通処理。 */
	class UMyProject1SaveGame* CapturePlayerStateSnapshot(class AMyProject1Character* Character);

protected:
	// 時間を計算して進めるタイマーの本体
	void UpdateInGameTime();
	FTimerHandle TimeUpdateTimerHandle;

	// 日付を1日進める内部処理
	void AdvanceDay();

	// 午前1時を通過した時に呼ぶ。状態A・通常段階・ExStats17条件を満たせば妊娠抽選を行う
	void RollConception();

	// 妊娠開始／出産（産後の回復期へ）／回復期終了（通常へ）の段階切り替え。
	// フラグの付け外しはここでは行わず、Character::UpdateCycleState → SyncCycleModeFlags が段階に合わせて同期する
	// （日付変更中などプレイヤーが存在しないタイミングで段階が切り替わってもフラグがズレないようにするため）
	void BeginPregnancy();
	void BeginPostpartum();
	void EndPostpartum();

	// プレイヤーキャラクターを取得（見つからなければnullptr）
	class AMyProject1Character* FindPlayerCharacter() const;

	// その月が何日あるか（月末）を判定する計算関数
	int32 GetDaysInMonth(int32 Year, int32 Month);

};