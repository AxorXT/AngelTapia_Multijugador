// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Logging/LogMacros.h"
#include "AbilitySystemInterface.h"
#include "GameplayTagContainer.h"
#include "MULTIJUGADORCharacter.generated.h"

class USpringArmComponent;
class UCameraComponent;
class UInputAction;
struct FInputActionValue;
class UAbilitySystemComponent;
class UOnlineMyAttributeSet;

DECLARE_LOG_CATEGORY_EXTERN(LogTemplateCharacter, Log, All);

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(
	FOnAttributeChangedSignature,
	float, NewValue,
	float, MaxValue);

/**
 *  A simple player-controllable third person character
 *  Implements a controllable orbiting camera
 */
UCLASS(abstract)
class AMULTIJUGADORCharacter : public ACharacter, public IAbilitySystemInterface
{
	GENERATED_BODY()

	/** Camera boom positioning the camera behind the character */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	USpringArmComponent* CameraBoom;

	/** Follow camera */
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category="Components", meta = (AllowPrivateAccess = "true"))
	UCameraComponent* FollowCamera;

public:

	virtual UAbilitySystemComponent*
		GetAbilitySystemComponent() const override;
	
protected:

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
		Category = "GAS")
	TObjectPtr<UAbilitySystemComponent> AbilitySystemComponent;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
		Category = "GAS")
	TObjectPtr<UOnlineMyAttributeSet> AttributeSet;

	virtual void BeginPlay() override;

	virtual void PossessedBy(
		AController* NewController) override;

	virtual void OnRep_Controller() override;

protected:

	/** Jump Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* JumpAction;

	/** Move Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MoveAction;

	/** Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* LookAction;

	/** Mouse Look Input Action */
	UPROPERTY(EditAnywhere, Category="Input")
	UInputAction* MouseLookAction;

public:

	/** Constructor */
	AMULTIJUGADORCharacter();	

protected:

	/** Initialize input action bindings */
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

protected:

	/** Called for movement input */
	void Move(const FInputActionValue& Value);

	/** Called for looking input */
	void Look(const FInputActionValue& Value);

public:

	/** Handles move inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoMove(float Right, float Forward);

	/** Handles look inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoLook(float Yaw, float Pitch);

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpStart();

	/** Handles jump pressed inputs from either controls or UI interfaces */
	UFUNCTION(BlueprintCallable, Category="Input")
	virtual void DoJumpEnd();

public:

	/** Returns CameraBoom subobject **/
	FORCEINLINE class USpringArmComponent* GetCameraBoom() const { return CameraBoom; }

	/** Returns FollowCamera subobject **/
	FORCEINLINE class UCameraComponent* GetFollowCamera() const { return FollowCamera; }

public:

	UFUNCTION(BlueprintCallable, Category = "GAS | Tags")
	void StartSprinting();

	UFUNCTION(BlueprintCallable, Category = "GAS | Tags")
	void StopSprinting();

	UFUNCTION(BlueprintCallable, Category = "GAS | Tags")
	void ToggleStun(bool bIsStunned);

	UFUNCTION(BlueprintCallable, Category = "GAS | Tags")
	bool HasStateTag(FGameplayTag TagToCheck) const;

	UPROPERTY(BlueprintAssignable, Category = "GAS | UI")
	FOnAttributeChangedSignature OnHealthChanged;

	UPROPERTY(BlueprintAssignable, Category = "GAS | UI")
	FOnAttributeChangedSignature OnArmorChanged;

	UFUNCTION(BlueprintCallable, Category = "GAS | UI")
	void BroadcastInitialAttributes();

protected:

	void ToggleStunDebug();

	UFUNCTION(Server, Reliable)
	void ServerSetSprint(bool bSprint);

	UFUNCTION(Server, Reliable)
	void ServerToggleStun(bool bIsStunned);

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
		Category = "GAS | Tags")
	FGameplayTag SprintingTag;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly,
		Category = "GAS | Tags")
	FGameplayTag StunnedTag;

	UPROPERTY(EditAnywhere, BlueprintReadOnly,
		Category = "Movement")
	float WalkSpeed = 500.f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly,
		Category = "Movement")
	float SprintSpeed = 900.f;


public:

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void Fire();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void DoMelee();

	UFUNCTION(BlueprintCallable, Category = "Combat")
	void HandleDeath();

	UFUNCTION(NetMulticast, Reliable)
	void Multicast_OnDeath();

protected:

	UFUNCTION(Server, Reliable)
	void ServerFire();

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
		Category = "Combat")
	TSubclassOf<class UGameplayEffect> DamageEffect;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
		Category = "Combat")
	float BaseDamage = 20.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
		Category = "Combat")
	float FireRange = 3000.f;

	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly,
		Category = "Abilities")
	TArray<TSubclassOf<class UGameplayAbility>>
		DefaultAbilities;

	void BindAttributeCallbacks();

	void RespawnPlayer();

	bool bIsDead = false;

	UPROPERTY(EditDefaultsOnly, Category = "Respawn")
	float RespawnDelay = 5.f;

	FTimerHandle RespawnTimerHandle;
};

