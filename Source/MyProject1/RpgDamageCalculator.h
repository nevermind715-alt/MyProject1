#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "MyProject1Types.h"
#include "RpgDamageCalculator.generated.h"

UCLASS()
class MYPROJECT1_API URpgDamageCalculator : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "RPG Logic")
	static FDamageResult CalculateDamage(
		const FCharacterStats& AttackerStats,
		const FCharacterStats& DefenderStats,
		float SkillDamageMultiplier = 1.0f,
		float SkillCriticalBonus = 0.0f,
		float AbilityDValue = 0.0f
	);

	// CalculateDamageの本体。bForceHitがtrueなら命中判定を飛ばして必ず命中する（カウンターの反撃用）。
	// 既存のCalculateDamage（Blueprintから呼ばれている可能性がある）のピンを変えないよう、C++専用の別関数にしている
	static FDamageResult CalculateDamageEx(
		const FCharacterStats& AttackerStats,
		const FCharacterStats& DefenderStats,
		float SkillDamageMultiplier,
		float SkillCriticalBonus,
		float AbilityDValue,
		bool bForceHit
	);
};