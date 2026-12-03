#include "GA_Melee.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "Abilities/Tasks/AbilityTask_WaitGameplayEvent.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Engine/Engine.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "GameplayEffect.h"
#include "DrawDebugHelpers.h"
#include "Engine/World.h"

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

    ActivationBlockedTags.AddTag(
        FGameplayTag::RequestGameplayTag(
            FName("State.Status.Dead")));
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
    // El dano solo se aplica en el servidor
    if (!HasAuthority(&CurrentActivationInfo))
        return;

    AActor* AvatarActor =
        GetAvatarActorFromActorInfo();

    UAbilitySystemComponent* SourceASC =
        GetAbilitySystemComponentFromActorInfo();

    if (!AvatarActor || !SourceASC || !DamageEffectClass)
        return;

    // Posicion y direccion del ataque
    FVector Start = AvatarActor->GetActorLocation();

    FVector End = Start +
        AvatarActor->GetActorForwardVector() * MeleeRange;

    FHitResult HitResult;
    FCollisionQueryParams QueryParams;
    QueryParams.AddIgnoredActor(AvatarActor);

    bool bHit = GetWorld()->SweepSingleByChannel(
        HitResult,
        Start,
        End,
        FQuat::Identity,
        ECC_Visibility,
        FCollisionShape::MakeSphere(MeleeRadius),
        QueryParams
    );

    // Visualizar la deteccion
    DrawDebugSphere(
        GetWorld(),
        bHit ? HitResult.Location : End,
        MeleeRadius,
        12,
        bHit ? FColor::Green : FColor::Red,
        false,
        2.f
    );

    if (!bHit || !HitResult.GetActor())
        return;

    UAbilitySystemComponent* TargetASC =
        UAbilitySystemBlueprintLibrary::
        GetAbilitySystemComponent(HitResult.GetActor());

    if (!TargetASC)
        return;

    // Crear el contexto del impacto
    FGameplayEffectContextHandle Context =
        SourceASC->MakeEffectContext();

    Context.AddSourceObject(AvatarActor);
    Context.AddHitResult(HitResult);
    Context.AddOrigin(HitResult.ImpactPoint);

    // Crear Gameplay Effect
    FGameplayEffectSpecHandle Spec =
        SourceASC->MakeOutgoingSpec(
            DamageEffectClass,
            GetAbilityLevel(),
            Context
        );

    if (!Spec.IsValid())
        return;

    Spec.Data->SetSetByCallerMagnitude(
        FGameplayTag::RequestGameplayTag(
            FName("Data.Damage")),
        MeleeDamage
    );

    // Aplicar el dano
    SourceASC->ApplyGameplayEffectSpecToTarget(
        *Spec.Data.Get(),
        TargetASC
    );

    UE_LOG(LogTemp, Warning,
        TEXT("Melee: impacto contra %s"),
        *GetNameSafe(HitResult.GetActor()));
}