#pragma once

#include "CoreMinimal.h"
#include "AttributeSet.h"
#include "AbilitySystemComponent.h"
#include "OnlineMyAttributeSet.generated.h"

#define ATTRIBUTE_ACCESSORS(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_PROPERTY_GETTER(ClassName, PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_GETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_SETTER(PropertyName) \
    GAMEPLAYATTRIBUTE_VALUE_INITTER(PropertyName)

UCLASS()
class MULTIJUGADOR_API UOnlineMyAttributeSet : public UAttributeSet
{
    GENERATED_BODY()

public:

    UOnlineMyAttributeSet();

    virtual void GetLifetimeReplicatedProps(
        TArray<FLifetimeProperty>& OutLifetimeProps
    ) const override;

    virtual void PostGameplayEffectExecute(
        const FGameplayEffectModCallbackData& Data
    ) override;

    // Vida actual
    UPROPERTY(BlueprintReadOnly, Category = "Attributes | Health",
        ReplicatedUsing = OnRep_Health)
    FGameplayAttributeData Health;

    ATTRIBUTE_ACCESSORS(UOnlineMyAttributeSet, Health)

        // Vida maxima
        UPROPERTY(BlueprintReadOnly, Category = "Attributes | Health",
            ReplicatedUsing = OnRep_MaxHealth)
    FGameplayAttributeData MaxHealth;

    ATTRIBUTE_ACCESSORS(UOnlineMyAttributeSet, MaxHealth)

        // Energia
        UPROPERTY(BlueprintReadOnly, Category = "Attributes | Stamina",
            ReplicatedUsing = OnRep_Stamina)
    FGameplayAttributeData Stamina;

    ATTRIBUTE_ACCESSORS(UOnlineMyAttributeSet, Stamina)

        UPROPERTY(BlueprintReadOnly, Category = "Attributes | Armor",
            ReplicatedUsing = OnRep_Armor)
    FGameplayAttributeData Armor;

    ATTRIBUTE_ACCESSORS(UOnlineMyAttributeSet, Armor)

protected:

    UFUNCTION()
    virtual void OnRep_Health(
        const FGameplayAttributeData& OldHealth
    );

    UFUNCTION()
    virtual void OnRep_MaxHealth(
        const FGameplayAttributeData& OldMaxHealth
    );

    UFUNCTION()
    virtual void OnRep_Stamina(
        const FGameplayAttributeData& OldStamina
    );

    UFUNCTION()
    virtual void OnRep_Armor(
        const FGameplayAttributeData& OldArmor);
};
