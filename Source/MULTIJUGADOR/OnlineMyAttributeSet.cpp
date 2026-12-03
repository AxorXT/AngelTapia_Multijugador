#include "OnlineMyAttributeSet.h"
#include "Net/UnrealNetwork.h"
#include "GameplayEffectExtension.h"
#include "MULTIJUGADORCharacter.h"

UOnlineMyAttributeSet::UOnlineMyAttributeSet()
{
    InitHealth(100.f);
    InitMaxHealth(100.f);
    InitStamina(100.f);
    InitArmor(5.f);
}

void UOnlineMyAttributeSet::GetLifetimeReplicatedProps(
    TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME_CONDITION_NOTIFY(
        UOnlineMyAttributeSet,
        Health,
        COND_None,
        REPNOTIFY_Always
    );

    DOREPLIFETIME_CONDITION_NOTIFY(
        UOnlineMyAttributeSet,
        MaxHealth,
        COND_None,
        REPNOTIFY_Always
    );

    DOREPLIFETIME_CONDITION_NOTIFY(
        UOnlineMyAttributeSet,
        Stamina,
        COND_None,
        REPNOTIFY_Always
    );

    DOREPLIFETIME_CONDITION_NOTIFY(
        UOnlineMyAttributeSet,
        Armor,
        COND_None,
        REPNOTIFY_Always
    );
}

void UOnlineMyAttributeSet::OnRep_Health(
    const FGameplayAttributeData& OldHealth)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(
        UOnlineMyAttributeSet, Health, OldHealth);
}

void UOnlineMyAttributeSet::OnRep_MaxHealth(
    const FGameplayAttributeData& OldMaxHealth)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(
        UOnlineMyAttributeSet, MaxHealth, OldMaxHealth);
}

void UOnlineMyAttributeSet::OnRep_Stamina(
    const FGameplayAttributeData& OldStamina)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(
        UOnlineMyAttributeSet, Stamina, OldStamina);
}

void UOnlineMyAttributeSet::PostGameplayEffectExecute(
    const FGameplayEffectModCallbackData& Data)
{
    Super::PostGameplayEffectExecute(Data);

    if (Data.EvaluatedData.Attribute == GetHealthAttribute())
    {
        // Limitar la vida entre 0 y MaxHealth
        SetHealth(FMath::Clamp(
            GetHealth(),
            0.f,
            GetMaxHealth()
        ));

        // Detectar muerte
        if (GetHealth() <= 0.f)
        {
            AActor* TargetActor =
                Data.Target.GetAvatarActor();

            AMULTIJUGADORCharacter* TargetCharacter =
                Cast<AMULTIJUGADORCharacter>(TargetActor);

            if (TargetCharacter &&
                TargetCharacter->HasAuthority())
            {
                TargetCharacter->HandleDeath();
            }
        }
    }
}

void UOnlineMyAttributeSet::OnRep_Armor(
    const FGameplayAttributeData& OldArmor)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(
        UOnlineMyAttributeSet, Armor, OldArmor);
}