#include "GA_Sprint.h"
#include "AbilitySystemComponent.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

UGA_Sprint::UGA_Sprint()
{
    InstancingPolicy =
        EGameplayAbilityInstancingPolicy::InstancedPerActor;

    NetExecutionPolicy =
        EGameplayAbilityNetExecutionPolicy::LocalPredicted;

    SetAssetTags(FGameplayTagContainer(
        FGameplayTag::RequestGameplayTag(
            FName("Ability.Action.Sprint"))));

    ActivationOwnedTags.AddTag(
        FGameplayTag::RequestGameplayTag(
            FName("State.Movement.Sprinting")));

    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(
            FName("State.Debuff.Stunned")));

    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(
            FName("State.Status.Dead")));
}

bool UGA_Sprint::CanActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayTagContainer* SourceTags,
    const FGameplayTagContainer* TargetTags,
    FGameplayTagContainer* OptionalRelevantTags
) const
{
    if (!Super::CanActivateAbility(
        Handle, ActorInfo, SourceTags,
        TargetTags, OptionalRelevantTags))
    {
        return false;
    }

    const ACharacter* Character = ActorInfo
        ? Cast<ACharacter>(ActorInfo->AvatarActor.Get())
        : nullptr;

    if (!Character ||
        Character->GetCharacterMovement()->IsFalling())
    {
        return false;
    }

    return true;
}

void UGA_Sprint::ActivateAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    const FGameplayEventData* TriggerEventData
)
{
    Super::ActivateAbility(
        Handle, ActorInfo,
        ActivationInfo, TriggerEventData);

    if (!CommitAbility(
        Handle, ActorInfo, ActivationInfo))
    {
        EndAbility(
            Handle, ActorInfo,
            ActivationInfo, true, true);

        return;
    }

    ACharacter* Character =
        Cast<ACharacter>(ActorInfo->AvatarActor.Get());

    if (Character)
    {
        Character->GetCharacterMovement()
            ->MaxWalkSpeed = 900.f;
    }

    UE_LOG(LogTemp, Warning,
        TEXT("GA_Sprint activada"));
}

void UGA_Sprint::EndAbility(
    const FGameplayAbilitySpecHandle Handle,
    const FGameplayAbilityActorInfo* ActorInfo,
    const FGameplayAbilityActivationInfo ActivationInfo,
    bool bReplicateEndAbility,
    bool bWasCancelled
)
{
    ACharacter* Character = ActorInfo
        ? Cast<ACharacter>(ActorInfo->AvatarActor.Get())
        : nullptr;

    if (Character)
    {
        Character->GetCharacterMovement()
            ->MaxWalkSpeed = 500.f;
    }

    UE_LOG(LogTemp, Warning,
        TEXT("GA_Sprint finalizada"));

    Super::EndAbility(
        Handle, ActorInfo, ActivationInfo,
        bReplicateEndAbility, bWasCancelled);
}
