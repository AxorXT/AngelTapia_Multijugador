#include "OnlineMyAttributeSet.h"
#include "Net/UnrealNetwork.h"

UOnlineMyAttributeSet::UOnlineMyAttributeSet()
{
    InitHealth(100.f);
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
}

void UOnlineMyAttributeSet::OnRep_Health(
    const FGameplayAttributeData& OldHealth)
{
    GAMEPLAYATTRIBUTE_REPNOTIFY(
        UOnlineMyAttributeSet,
        Health,
        OldHealth
    );
}
