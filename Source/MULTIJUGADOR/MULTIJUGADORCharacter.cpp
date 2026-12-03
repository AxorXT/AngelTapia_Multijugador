// Copyright Epic Games, Inc. All Rights Reserved.

#include "MULTIJUGADORCharacter.h"
#include "Engine/LocalPlayer.h"
#include "Camera/CameraComponent.h"
#include "Components/CapsuleComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/SpringArmComponent.h"
#include "GameFramework/Controller.h"
#include "EnhancedInputComponent.h"
#include "EnhancedInputSubsystems.h"
#include "InputActionValue.h"
#include "MULTIJUGADOR.h"
#include "AbilitySystemComponent.h"
#include "OnlineMyAttributeSet.h"
#include "GameplayTagsManager.h"
#include "InputCoreTypes.h"
#include "GameplayEffect.h"
#include "AbilitySystemBlueprintLibrary.h"
#include "DrawDebugHelpers.h"
#include "Components/InputComponent.h"
#include "Abilities/GameplayAbility.h"
#include "GameFramework/GameModeBase.h"
#include "TimerManager.h"
#include "Components/SkeletalMeshComponent.h"

AMULTIJUGADORCharacter::AMULTIJUGADORCharacter()
{
	// Set size for collision capsule
	GetCapsuleComponent()->InitCapsuleSize(42.f, 96.0f);
		
	// Don't rotate when the controller rotates. Let that just affect the camera.
	bUseControllerRotationPitch = false;
	bUseControllerRotationYaw = false;
	bUseControllerRotationRoll = false;

	// Configure character movement
	GetCharacterMovement()->bOrientRotationToMovement = true;
	GetCharacterMovement()->RotationRate = FRotator(0.0f, 500.0f, 0.0f);

	// Note: For faster iteration times these variables, and many more, can be tweaked in the Character Blueprint
	// instead of recompiling to adjust them
	GetCharacterMovement()->JumpZVelocity = 500.f;
	GetCharacterMovement()->AirControl = 0.35f;
	GetCharacterMovement()->MaxWalkSpeed = 500.f;
	GetCharacterMovement()->MinAnalogWalkSpeed = 20.f;
	GetCharacterMovement()->BrakingDecelerationWalking = 2000.f;
	GetCharacterMovement()->BrakingDecelerationFalling = 1500.0f;

	// Create a camera boom (pulls in towards the player if there is a collision)
	CameraBoom = CreateDefaultSubobject<USpringArmComponent>(TEXT("CameraBoom"));
	CameraBoom->SetupAttachment(RootComponent);
	CameraBoom->TargetArmLength = 400.0f;
	CameraBoom->bUsePawnControlRotation = true;

	// Create a follow camera
	FollowCamera = CreateDefaultSubobject<UCameraComponent>(TEXT("FollowCamera"));
	FollowCamera->SetupAttachment(CameraBoom, USpringArmComponent::SocketName);
	FollowCamera->bUsePawnControlRotation = false;

	// Note: The skeletal mesh and anim blueprint references on the Mesh component (inherited from Character) 
	// are set in the derived blueprint asset named ThirdPersonCharacter (to avoid direct content references in C++)

	AbilitySystemComponent =
		CreateDefaultSubobject<UAbilitySystemComponent>(
			TEXT("AbilitySystemComponent"));

	AbilitySystemComponent->SetIsReplicated(true);

	AbilitySystemComponent->SetReplicationMode(
		EGameplayEffectReplicationMode::Mixed);

	AttributeSet =
		CreateDefaultSubobject<UOnlineMyAttributeSet>(
			TEXT("AttributeSet"));

	GetCapsuleComponent()->SetCollisionResponseToChannel(
		ECC_Visibility, ECR_Block);
}

void AMULTIJUGADORCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	PlayerInputComponent->BindKey(
		EKeys::LeftShift, IE_Pressed,
		this, &AMULTIJUGADORCharacter::StartSprinting);

	PlayerInputComponent->BindKey(
		EKeys::LeftShift, IE_Released,
		this, &AMULTIJUGADORCharacter::StopSprinting);

	PlayerInputComponent->BindKey(
		EKeys::T, IE_Pressed,
		this, &AMULTIJUGADORCharacter::ToggleStunDebug);
	
	PlayerInputComponent->BindKey(
		EKeys::LeftMouseButton, IE_Pressed,
		this, &AMULTIJUGADORCharacter::Fire);

	PlayerInputComponent->BindKey(
		EKeys::F, IE_Pressed,
		this, &AMULTIJUGADORCharacter::DoMelee);

	// Set up action bindings
	if (UEnhancedInputComponent* EnhancedInputComponent = Cast<UEnhancedInputComponent>(PlayerInputComponent)) {
		
		// Jumping
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Started, this, &ACharacter::Jump);
		EnhancedInputComponent->BindAction(JumpAction, ETriggerEvent::Completed, this, &ACharacter::StopJumping);

		// Moving
		EnhancedInputComponent->BindAction(MoveAction, ETriggerEvent::Triggered, this, &AMULTIJUGADORCharacter::Move);
		EnhancedInputComponent->BindAction(MouseLookAction, ETriggerEvent::Triggered, this, &AMULTIJUGADORCharacter::Look);

		// Looking
		EnhancedInputComponent->BindAction(LookAction, ETriggerEvent::Triggered, this, &AMULTIJUGADORCharacter::Look);
	}
	else
	{
		UE_LOG(LogMULTIJUGADOR, Error, TEXT("'%s' Failed to find an Enhanced Input component! This template is built to use the Enhanced Input system. If you intend to use the legacy system, then you will need to update this C++ file."), *GetNameSafe(this));
	}
}

void AMULTIJUGADORCharacter::Move(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D MovementVector = Value.Get<FVector2D>();

	// route the input
	DoMove(MovementVector.X, MovementVector.Y);
}

void AMULTIJUGADORCharacter::Look(const FInputActionValue& Value)
{
	// input is a Vector2D
	FVector2D LookAxisVector = Value.Get<FVector2D>();

	// route the input
	DoLook(LookAxisVector.X, LookAxisVector.Y);
}

void AMULTIJUGADORCharacter::DoMove(float Right, float Forward)
{
	if (GetController() != nullptr)
	{
		// find out which way is forward
		const FRotator Rotation = GetController()->GetControlRotation();
		const FRotator YawRotation(0, Rotation.Yaw, 0);

		// get forward vector
		const FVector ForwardDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::X);

		// get right vector 
		const FVector RightDirection = FRotationMatrix(YawRotation).GetUnitAxis(EAxis::Y);

		// add movement 
		AddMovementInput(ForwardDirection, Forward);
		AddMovementInput(RightDirection, Right);
	}
}

void AMULTIJUGADORCharacter::DoLook(float Yaw, float Pitch)
{
	if (GetController() != nullptr)
	{
		// add yaw and pitch input to controller
		AddControllerYawInput(Yaw);
		AddControllerPitchInput(Pitch);
	}
}

void AMULTIJUGADORCharacter::DoJumpStart()
{
	// signal the character to jump
	Jump();
}

void AMULTIJUGADORCharacter::DoJumpEnd()
{
	// signal the character to stop jumping
	StopJumping();
}


UAbilitySystemComponent*
AMULTIJUGADORCharacter::GetAbilitySystemComponent() const
{
	return AbilitySystemComponent;
}

void AMULTIJUGADORCharacter::BeginPlay()
{
	Super::BeginPlay();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(
			this, this);
	}

	SprintingTag = FGameplayTag::RequestGameplayTag(
		FName("State.Movement.Sprinting"));

	StunnedTag = FGameplayTag::RequestGameplayTag(
		FName("State.Debuff.Stunned"));

	BindAttributeCallbacks();
}

void AMULTIJUGADORCharacter::PossessedBy(
	AController* NewController)
{
	Super::PossessedBy(NewController);

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(
			this, this);

		if (HasAuthority())
		{
			for (TSubclassOf<UGameplayAbility> AbilityClass
				: DefaultAbilities)
			{
				if (AbilityClass &&
					!AbilitySystemComponent->
					FindAbilitySpecFromClass(AbilityClass))
				{
					FGameplayAbilitySpec AbilitySpec(
						AbilityClass, 1, INDEX_NONE, this);

					AbilitySystemComponent->
						GiveAbility(AbilitySpec);
				}
			}
		}
	}
}

void AMULTIJUGADORCharacter::OnRep_Controller()
{
	Super::OnRep_Controller();

	if (AbilitySystemComponent)
	{
		AbilitySystemComponent->InitAbilityActorInfo(
			this, this);
	}
}


bool AMULTIJUGADORCharacter::HasStateTag(
	FGameplayTag TagToCheck) const
{
	return AbilitySystemComponent &&
		AbilitySystemComponent->HasMatchingGameplayTag(
			TagToCheck);
}

void AMULTIJUGADORCharacter::StartSprinting()
{
	if (bIsDead)
		return;

	if (!AbilitySystemComponent)
		return;

	if (HasStateTag(StunnedTag))
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Sprint bloqueado por Stunned"));
		return;
	}

	FGameplayTag ActionSprintTag =
		FGameplayTag::RequestGameplayTag(
			FName("Ability.Action.Sprint"));

	AbilitySystemComponent->TryActivateAbilitiesByTag(
		FGameplayTagContainer(ActionSprintTag));
}

void AMULTIJUGADORCharacter::StopSprinting()
{
	if (!AbilitySystemComponent)
		return;

	FGameplayTag ActionSprintTag =
		FGameplayTag::RequestGameplayTag(
			FName("Ability.Action.Sprint"));

	FGameplayTagContainer SprintTags(ActionSprintTag);

	AbilitySystemComponent->CancelAbilities(&SprintTags);

	if (!HasAuthority())
	{
		ServerSetSprint(false);
	}
}

void AMULTIJUGADORCharacter::ToggleStun(bool bIsStunned)
{
	if (bIsDead)
		return;

	if (!AbilitySystemComponent)
		return;

	if (!HasAuthority())
	{
		ServerToggleStun(bIsStunned);
		return;
	}

	if (bIsStunned)
	{
		if (!HasStateTag(StunnedTag))
		{
			AbilitySystemComponent->AddLooseGameplayTag(
				StunnedTag, 1,
				EGameplayTagReplicationState::TagOnly);
		}

		StopSprinting();

		UE_LOG(LogTemp, Warning,
			TEXT("Personaje aturdido"));
	}
	else
	{
		if (HasStateTag(StunnedTag))
		{
			AbilitySystemComponent->RemoveLooseGameplayTag(
				StunnedTag, 1,
				EGameplayTagReplicationState::TagOnly);
		}

		UE_LOG(LogTemp, Warning,
			TEXT("Aturdimiento eliminado"));
	}
}

void AMULTIJUGADORCharacter::ToggleStunDebug()
{
	ToggleStun(!HasStateTag(StunnedTag));

	GetCharacterMovement()->MaxWalkSpeed = WalkSpeed;
}

void AMULTIJUGADORCharacter::ServerSetSprint_Implementation(
	bool bSprint)
{
	if (bSprint)
	{
		StartSprinting();
	}
	else
	{
		StopSprinting();
	}
}

void AMULTIJUGADORCharacter::ServerToggleStun_Implementation(
	bool bIsStunned)
{
	ToggleStun(bIsStunned);
}

void AMULTIJUGADORCharacter::Fire()
{
	if (bIsDead)
		return;

	if (!HasAuthority())
	{
		ServerFire();
		return;
	}

	if (!AbilitySystemComponent || !DamageEffect)
	{
		UE_LOG(LogTemp, Warning,
			TEXT("Falta configurar DamageEffect"));
		return;
	}

	// Origen y direccion del disparo
	FVector Start = GetPawnViewLocation();

	FVector Direction = GetBaseAimRotation().Vector();

	FVector End = Start + Direction * FireRange;

	FHitResult Hit;
	FCollisionQueryParams Params;
	Params.AddIgnoredActor(this);

	bool bHit = GetWorld()->LineTraceSingleByChannel(
		Hit,
		Start,
		End,
		ECC_Visibility,
		Params
	);

	// Mostrar el disparo
	DrawDebugLine(
		GetWorld(),
		Start,
		bHit ? Hit.ImpactPoint : End,
		bHit ? FColor::Green : FColor::Red,
		false,
		2.f,
		0,
		2.f
	);

	if (!bHit || !Hit.GetActor())
		return;

	// Obtener el ASC del objetivo
	UAbilitySystemComponent* TargetASC =
		UAbilitySystemBlueprintLibrary::
		GetAbilitySystemComponent(Hit.GetActor());

	if (!TargetASC)
		return;

	// Crear el contexto del Gameplay Effect
	FGameplayEffectContextHandle Context =
		AbilitySystemComponent->MakeEffectContext();

	Context.AddSourceObject(this);
	Context.AddHitResult(Hit);

	// Crear el Gameplay Effect Spec
	FGameplayEffectSpecHandle Spec =
		AbilitySystemComponent->MakeOutgoingSpec(
			DamageEffect, 1.f, Context);

	if (!Spec.IsValid())
		return;

	// Asignar la magnitud del dano
	FGameplayTag DamageTag =
		FGameplayTag::RequestGameplayTag(
			FName("Data.Damage"));

	Spec.Data->SetSetByCallerMagnitude(
		DamageTag, BaseDamage);

	// Aplicar el efecto al otro jugador
	AbilitySystemComponent->
		ApplyGameplayEffectSpecToTarget(
			*Spec.Data.Get(), TargetASC);

	UE_LOG(LogTemp, Warning,
		TEXT("Dano aplicado: %f a %s"),
		BaseDamage,
		*GetNameSafe(Hit.GetActor()));
}

void AMULTIJUGADORCharacter::
ServerFire_Implementation()
{
	Fire();
}


void AMULTIJUGADORCharacter::DoMelee()
{
	if (bIsDead)
		return;

	if (!AbilitySystemComponent)
		return;

	if (HasStateTag(StunnedTag))
		return;

	FGameplayTag ActionMeleeTag =
		FGameplayTag::RequestGameplayTag(
			FName("Ability.Action.Melee"));

	AbilitySystemComponent->TryActivateAbilitiesByTag(
		FGameplayTagContainer(ActionMeleeTag));
}


void AMULTIJUGADORCharacter::BroadcastInitialAttributes()
{
	if (!AbilitySystemComponent)
		return;

	const float Health =
		AbilitySystemComponent->GetNumericAttribute(
			UOnlineMyAttributeSet::GetHealthAttribute());

	const float MaxHealth =
		AbilitySystemComponent->GetNumericAttribute(
			UOnlineMyAttributeSet::GetMaxHealthAttribute());

	const float Armor =
		AbilitySystemComponent->GetNumericAttribute(
			UOnlineMyAttributeSet::GetArmorAttribute());

	OnHealthChanged.Broadcast(Health, MaxHealth);
	OnArmorChanged.Broadcast(Armor, 100.f);
}

void AMULTIJUGADORCharacter::BindAttributeCallbacks()
{
	if (!AbilitySystemComponent)
		return;

	AbilitySystemComponent->
		GetGameplayAttributeValueChangeDelegate(
			UOnlineMyAttributeSet::GetHealthAttribute()
		).AddWeakLambda(this,
			[this](const FOnAttributeChangeData& Data)
			{
				BroadcastInitialAttributes();
			});

	AbilitySystemComponent->
		GetGameplayAttributeValueChangeDelegate(
			UOnlineMyAttributeSet::GetMaxHealthAttribute()
		).AddWeakLambda(this,
			[this](const FOnAttributeChangeData& Data)
			{
				BroadcastInitialAttributes();
			});

	AbilitySystemComponent->
		GetGameplayAttributeValueChangeDelegate(
			UOnlineMyAttributeSet::GetArmorAttribute()
		).AddWeakLambda(this,
			[this](const FOnAttributeChangeData& Data)
			{
				BroadcastInitialAttributes();
			});
}

void AMULTIJUGADORCharacter::HandleDeath()
{
	// Solo el servidor puede procesar la muerte
	if (!HasAuthority() || bIsDead)
		return;

	bIsDead = true;

	if (AbilitySystemComponent)
	{
		FGameplayTag DeadTag =
			FGameplayTag::RequestGameplayTag(
				FName("State.Status.Dead"));

		AbilitySystemComponent->AddLooseGameplayTag(
			DeadTag,
			1,
			EGameplayTagReplicationState::TagOnly
		);

		// Cancelar las habilidades activas
		AbilitySystemComponent->CancelAllAbilities();
	}

	// Mostrar la muerte en todos los jugadores
	Multicast_OnDeath();

	// Iniciar temporizador de respawn
	GetWorldTimerManager().SetTimer(
		RespawnTimerHandle,
		this,
		&AMULTIJUGADORCharacter::RespawnPlayer,
		RespawnDelay,
		false
	);

	UE_LOG(LogTemp, Warning,
		TEXT("MUERTE: %s | Respawn en %.1f segundos"),
		*GetName(), RespawnDelay);
}


void AMULTIJUGADORCharacter::Multicast_OnDeath_Implementation()
{
	bIsDead = true;

	// Detener el movimiento
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();

	// Desactivar la colision de la capsula
	GetCapsuleComponent()->SetCollisionEnabled(
		ECollisionEnabled::NoCollision);

	// Activar fisicas del personaje
	GetMesh()->SetCollisionProfileName(
		TEXT("Ragdoll"));

	GetMesh()->SetSimulatePhysics(true);
	GetMesh()->WakeAllRigidBodies();

	UE_LOG(LogTemp, Warning,
		TEXT("Ragdoll activado: %s"),
		*GetName());
}


void AMULTIJUGADORCharacter::RespawnPlayer()
{
	if (!HasAuthority())
		return;

	AController* SavedController = GetController();

	AGameModeBase* GameMode =
		GetWorld()->GetAuthGameMode();

	if (!SavedController || !GameMode)
		return;

	// Desvincular el controlador
	DetachFromControllerPendingDestroy();

	// Eliminar el personaje muerto
	Destroy();

	// Crear un nuevo personaje
	GameMode->RestartPlayer(SavedController);

	UE_LOG(LogTemp, Warning,
		TEXT("RESPAWN: Jugador reaparecido"));
}
