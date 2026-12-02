#pragma once

#include "CoreMinimal.h"
#include "Abilities/GameplayAbility.h"
#include "GA_Melee.generated.h"

class UAnimMontage;

UCLASS()
class MULTIJUGADOR_API UGA_Melee : public UGameplayAbility
{
    GENERATED_BODY()

public:

    UGA_Melee();

    virtual void ActivateAbility(
        const FGameplayAbilitySpecHandle Handle,
        const FGameplayAbilityActorInfo* ActorInfo,
        const FGameplayAbilityActivationInfo ActivationInfo,
        const FGameplayEventData* TriggerEventData
    ) override;


    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "Damage")
    TSubclassOf<class UGameplayEffect> DamageEffectClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "Damage")
    float MeleeDamage = 25.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "Damage")
    float MeleeRange = 150.f;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
        Category = "Damage")
    float MeleeRadius = 45.f;

protected:

    UPROPERTY(EditDefaultsOnly, Category="Animation")
    TObjectPtr<UAnimMontage> MeleeMontage;

    UFUNCTION()
    void OnMontageCompleted();

    UFUNCTION()
    void OnMontageInterrupted();

    UFUNCTION()
    void OnEventReceived(FGameplayEventData Payload);
};
