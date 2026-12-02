#include "GA_Melee.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Engine/Engine.h"

UGA_Melee::UGA_Melee()
{
    InstancingPolicy =
        EGameplayAbilityInstancingPolicy::InstancedPerActor;

    NetExecutionPolicy =
        EGameplayAbilityNetExecutionPolicy::LocalPredicted;

    SetAssetTags(FGameplayTagContainer(
        FGameplayTag::RequestGameplayTag(
            FName("Ability.Action.Melee"))));

    ActivationOwnedTags.AddTag(
        FGameplayTag::RequestGameplayTag(
            FName("State.Combat.InCombat")));

    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(
            FName("State.Debuff.Stunned")));
}

void UGA_Melee::ActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData
)
{
    Super::ActivateAbility(
        Handle, ActorInfo,
        ActivationInfo, TriggerEventData);

    if (!MeleeMontage ||
        !CommitAbility(Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(
            Handle, ActorInfo,
            ActivationInfo, true, true);
        return;
    }

    // Esperar el evento de impacto
    UAbilityTask_WaitGameplayEvent* WaitEventTask =
        UAbilityTask_WaitGameplayEvent::WaitGameplayEvent(
            this,
            FGameplayTag::RequestGameplayTag(
                FName("Event.Montage.MeleeHit")),
            nullptr,
            true,
            true
        );

    if (WaitEventTask)
    {
        WaitEventTask->EventReceived.AddDynamic(
            this, &UGA_Melee::OnEventReceived);

        WaitEventTask->ReadyForActivation();
    }

    // Reproducir la animacion
    UAbilityTask_PlayMontageAndWait* MontageTask =
        UAbilityTask_PlayMontageAndWait::
        CreatePlayMontageAndWaitProxy(
            this,
            NAME_None,
            MeleeMontage,
            1.f
        );

    if (!MontageTask)
    {
        EndAbility(
            Handle, ActorInfo,
            ActivationInfo, true, true);
        return;
    }

    MontageTask->OnCompleted.AddDynamic(
        this, &UGA_Melee::OnMontageCompleted);

    MontageTask->OnInterrupted.AddDynamic(
        this, &UGA_Melee::OnMontageInterrupted);

    MontageTask->OnCancelled.AddDynamic(
        this, &UGA_Melee::OnMontageInterrupted);

    UE_LOG(LogTemp, Warning,
        TEXT("GA_Melee activada"));

    MontageTask->ReadyForActivation();
}

void UGA_Melee::OnMontageCompleted()
{
    UE_LOG(LogTemp, Warning,
        TEXT("GA_Melee: Animacion completada"));

    EndAbility(
        CurrentSpecHandle,
        CurrentActorInfo,
        CurrentActivationInfo,
        true,
        false
    );
}

void UGA_Melee::OnMontageInterrupted()
{
    UE_LOG(LogTemp, Warning,
        TEXT("GA_Melee: Animacion interrumpida"));

    EndAbility(
        CurrentSpecHandle,
        CurrentActorInfo,
        CurrentActivationInfo,
        true,
        true
    );
}

void UGA_Melee::OnEventReceived(
    FGameplayEventData Payload)
{
    UE_LOG(LogTemp, Warning,
        TEXT("GA_Melee: Evento de impacto recibido"));

    if (GEngine)
    {
        GEngine->AddOnScreenDebugMessage(
            -1,
            2.f,
            FColor::Red,
            TEXT("MELEE HIT EVENT")
        );
    }
}
