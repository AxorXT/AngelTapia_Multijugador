#include "ExecCalc_Damage.h"
#include "AbilitySystemComponent.h"
#include "OnlineMyAttributeSet.h"

struct FDamageStatics
{
    DECLARE_ATTRIBUTE_CAPTUREDEF(Armor);
    DECLARE_ATTRIBUTE_CAPTUREDEF(Health);

    FDamageStatics()
    {
        DEFINE_ATTRIBUTE_CAPTUREDEF(
            UOnlineMyAttributeSet, Armor, Target, false);

        DEFINE_ATTRIBUTE_CAPTUREDEF(
            UOnlineMyAttributeSet, Health, Target, false);
    }
};

static const FDamageStatics& DamageStatics()
{
    static FDamageStatics Statics;
    return Statics;
}

UExecCalc_Damage::UExecCalc_Damage()
{
    RelevantAttributesToCapture.Add(
        DamageStatics().ArmorDef);

    RelevantAttributesToCapture.Add(
        DamageStatics().HealthDef);
}

void UExecCalc_Damage::Execute_Implementation(
    const FGameplayEffectCustomExecutionParameters& ExecutionParams,
    FGameplayEffectCustomExecutionOutput& OutExecutionOutput
) const
{
    const FGameplayEffectSpec& Spec =
        ExecutionParams.GetOwningSpec();

    FAggregatorEvaluateParameters EvaluationParameters;

    EvaluationParameters.SourceTags =
        Spec.CapturedSourceTags.GetAggregatedTags();

    EvaluationParameters.TargetTags =
        Spec.CapturedTargetTags.GetAggregatedTags();

    // Obtener el dano base
    const float BaseDamage =
        Spec.GetSetByCallerMagnitude(
            FGameplayTag::RequestGameplayTag(
                FName("Data.Damage")),
            false,
            0.f
        );

    // Obtener la armadura del objetivo
    float Armor = 0.f;

    ExecutionParams.AttemptCalculateCapturedAttributeMagnitude(
        DamageStatics().ArmorDef,
        EvaluationParameters,
        Armor
    );

    Armor = FMath::Max(Armor, 0.f);

    // Calcular el dano final
    const float FinalDamage =
        FMath::Max(BaseDamage - Armor, 0.f);

    UE_LOG(LogTemp, Warning,
        TEXT("ExecCalc | Base: %.1f | Armor: %.1f | Final: %.1f"),
        BaseDamage, Armor, FinalDamage);

    // Restar el dano a la vida
    if (FinalDamage > 0.f)
    {
        OutExecutionOutput.AddOutputModifier(
            FGameplayModifierEvaluatedData(
                DamageStatics().HealthProperty,
                EGameplayModOp::Additive,
                -FinalDamage
            )
        );
    }
}
