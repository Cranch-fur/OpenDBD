// starts at line 692 in dbdplayer.h
TArray<ACollectable*> ADBDPlayer::GetPlayerInventory() const
{
    // Return a copy of the player's inventory.
    // The assembly performs a direct TArray copy (ResizeForCopy + memcpy).
    // The 'Inventory' member is located at offset 0xC58 based on the assembly (rcx+0C58h).
    return this->Inventory;
}

// starts at line 1482 in dbdplayer.h
float ADBDPlayer::GetMaximumMovementSpeed() const
{
    // Return the MaxWalkSpeed directly from the CharacterMovement component
    // This property controls the maximum speed for ground movement
    return this->CharacterMovement->MaxWalkSpeed;
}

bool ADBDPlayer::IsPartiallyHidden() const
{
    return false;
}

float ADBDPlayer::GetSpeedModifier() const
{
    return 1.0f;
}

float ADBDPlayer::GetLuck() const
{
    return 0.0f;
}

TArray<UItemAddon*> ADBDPlayer::GetItemAddons() const
{
    return TArray<UItemAddon*>();
}

// starts at line 225
ADBDPlayer::ADBDPlayer(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UDBDCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
    // Initialize constant loading time
    this->kLoadingTime = 2.0f;

    // Movement and input flags
    this->MinFallHeight = 50.0f;
    this->AllowNavigationInput = false;
    this->AllowNavigationBackwardInput = true;
    this->PitchLimitLower = -40.0f;
    this->PitchLimitUpper = 40.0f;
    this->PelvisHeight = 1.0f;
    this->PelvisHeightForPounceOnStandingCamper = 0.5f;
    this->PelvisHeightForPounceOnCrouchingCamper = 0.0f;

    this->CameraAnchor = nullptr;
    this->CameraBoom = nullptr;

    // Initialize IK Transforms to Identity (Identity Matrix/Transform)
    this->IKLeftHandTransform = FTransform::Identity;
    this->IKRightHandTransform = FTransform::Identity;

    this->CameraResetSpeed = 2.25f;

    // Debug and State flags
    this->_smLaunched = false;
    this->_isMontageMode = false;
    this->DebugInteractionPriorityEnabled = false;
    this->CheatIsInterruptable = true;
    this->DebugAutoInteractEnabled = false;
    this->DebugAutoInteractDuration = 0.0f;
    this->DebugAutoInteractPauseDelay = -1.0f;
    this->DebugAutoItemInteractEnabled = false;
    this->DebugAutoItemInteractPressed = false;
    this->DebugAutoItemInteractDuration = 0.0f;
    this->DebugAutoItemInteractPauseDelay = -1.0f;

    // Initialize Yaw Input Decay with specific bit pattern/float array
    // The ASM copies 0x18 bytes of specific float constants
    this->_emulatedYawInputDecay = 0.2f;
    this->_emulatedYawInputDecayWhenNoInput = 7.0f;
    this->_emulatedYawInputReleaseTime = 0.75f;
    this->_emulatedYawInputDeadZone = 0.075f;
    this->_emulatedYawMinimumInput = 0.1f;
    this->_emulatedYawInputStrength = 0.2f;

    this->AverageSpeedBufferTime = 0.75f;
    this->AlmostCurrentSpeedBufferTime = 0.1f;

    // Initialize Carry Joint Name
    this->CarryJointName = ASlasherPlayer::CAMPER_CARRY_SOCKET;

    this->_pitchOffsetForInteractionPriority = 0.0f;
    this->_cameraResetting = false;

    this->ClearPathTestRadiusMultiplier = 0.9f;
    this->ClearPathTestHeightMultiplier = 0.9f;
    this->LocationClearTestRadiusMultiplier = 0.9f;
    this->LocationClearTestHeightMultiplier = 0.9f;

    this->ClearPathTestStepHeight = 20.0f;
    this->MouseTurnSpeedMultiplier = 1.0f;
    this->MouseLookUpSpeedMultiplier = 1.0f;

    this->_isUsingGamepad = false;

    this->_updateCapsuleSize = false;
    this->_interactingPlayer = nullptr;

    this->_movementSpeedMultiplier = 1.0f;

    this->_emulateGamepadForMouseYaw = false;

    this->_strafeOffsetUpdateAlpha = 0.0f;
    this->kStrafeOffsetUpdateDuration = 0.3f;

    this->_isReadyToPlay = false;
    this->_feetAreOnGround = true;
    this->_invertLookUpAxis = false;
    this->_framesForSlasherAutoAttackOnCamperInteract = 0;

    this->_numMeathooksInZone = 0;
    this->_attackingMaxSpeedPercent = 1.0f;
    this->_isInterrupting = false;

    this->_printServerPositionUpdateEnabled = false;
    this->_inParadise = false;
    this->_debugInteractionInZone = false;
    
    // Initialize Authoritative Movement Flags
    this->_authoritativeMovementFlags._flags = 0;

    this->_forcedAuthoritativeUnmoveable = false;
    this->_windowFreeCam = false;
    this->_reverseTraverse = false;
    this->_runVault = true;
    this->_debugFailAllInteractions = false;
    this->_stamina = 1.0f;

    this->_wasLocallyObserved = false;
    
    this->_isHeadHidden = false;
    this->_isInFirstPerson = false;

    // Mesh Settings
    this->_screenAspectRatio = 16.0f / 9.0f; // 16:9 aspect ratio
    this->AutoPossessAI = EAutoPossessAI::Disabled;

    // Bitwise operation on Mesh->Bitfield
    this->Mesh->bReceivesDecals = false;

    // Collision Settings
    this->Mesh->SetCollisionObjectType(ECC_Pawn);
    this->Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    this->Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

    this->GamePadTurnRate = 45.0f;
    this->GamePadLookUpRate = 45.0f;

    // Create Default Subobjects
    this->_interactionHandler = CreateDefaultSubobject<UPlayerInteractionHandler>(TEXT("InteractionHandler"));
    this->_interactionHandler->OwningCharacter = this;

    this->_montagePlayer = CreateDefaultSubobject<UMontagePlayer>(TEXT("MontagePlayer"));

    this->_meatHookZoneDetector = CreateDefaultSubobject<UZoneDetectorComponent>(TEXT("MeatHookZoneDetector"));
    this->_meatHookZoneDetector->ComponentTags.Add(FName("MeatHookZone"));

    this->_perkManager = CreateDefaultSubobject<UPerkManager>(TEXT("PerkManager"));
    
    this->_eventListener = CreateDefaultSubobject<UPollableEventListener>(TEXT("EventListener"));

    this->_characterSnappingComponent = CreateDefaultSubobject<UCharacterSnappingComponent>(TEXT("SnappingComponent"));

    // Item Dropoff setup
    this->_itemDropOffPosition = CreateDefaultSubobject<USceneComponent>(TEXT("ItemDropOffPosition"));
    this->_itemDropOffPosition->SetupAttachment(this->RootComponent);

    this->_authoritativeMovementComponent = CreateDefaultSubobject<UAuthoritativeMovementComponent>(TEXT("AuthoritativeMovement"));

    this->_cameraHandlerComponent = CreateDefaultSubobject<UCameraHandlerComponent>(TEXT("CameraHandlerComponent"));

    // Create Blindness Component (Transient = 1)
    this->BlindingChargeableComponent = CreateDefaultSubobject<UChargeableComponent>(TEXT("BlindnessChargeableComponent"), true);
    this->BlindingChargeableComponent->ComponentTags.Add(UDBDTags::BLINDNESS);
    this->BlindingChargeableComponent->ChargeableComponentID = UDBDTags::BLINDNESS.ToString();
    this->BlindingChargeableComponent->OnInteractionEmptiedEvent.AddDynamic(this, &ADBDPlayer::OnBlindChargeEmptied);

    // Initialize Shared Pointers for Events
    this->AttackMontageEvent = MakeShareable(new ConsumableEvent<EAttackType>());
    this->MontageEndEvent = MakeShareable(new PollableEvent<bool>(this->_eventListener));
    this->AttackEvent = MakeShareable(new PollableEvent<EAttackType>(this->_eventListener));
    this->InteractionCancelledEvent = MakeShareable(new PollableEvent<bool>(this->_eventListener));
    this->MovementInputEvent = MakeShareable(new PollableEvent<FVector>(this->_eventListener));
    this->BlinkEvent = MakeShareable(new PollableEvent<bool>(this->_eventListener));

    // Reset Loading Timer
    this->_loadingTimer.Reset(this->kLoadingTime);

    // Setup Tick Prerequisites
    this->_authoritativeMovementComponent->PrimaryComponentTick.AddPrerequisite(this->CharacterMovement, this->CharacterMovement->PrimaryComponentTick);
    this->CharacterMovement->PrimaryComponentTick.AddPrerequisite(this->_characterSnappingComponent, this->_characterSnappingComponent->PrimaryComponentTick);

    // Debug Interaction Timers
    this->_debugAutoInteractPress = true;
    this->_debugAutoInteractTimer.Reset(this->DebugAutoInteractDuration);

    this->_debugAutoItemInteractPress = true;
    this->_debugAutoItemInteractTimer.Reset(this->DebugAutoItemInteractDuration);

    // Stamina Reset
    this->_staminaRechargeRate = 0.0f;
    this->_staminaRechargeDelayTimer.Reset(0.0f);
    this->_staminaRechargeDelayTimer.Stop();

    this->_secondsSinceLastSave = 0.0f;
    this->_lastSafePosition = FVector::ZeroVector;
    this->_previousPosition = FVector::ZeroVector;
    this->_secondsSinceLastFell = 3.0f;

    // Spawn Position Setup
    this->_spawnPosition = FVector(0.0f, 0.0f, 300.0f);

    // Build Keys
    this->BuildInteractionKeys();
}

// starts at line 290
void ADBDPlayer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    // 1. Call the parent class implementation first
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    // 2. Register variables for replication
    // The macro DOREPLIFETIME expands into the static lookup and array insertion logic seen in the ASM.
    // The condition value set in the assembly is 0, which corresponds to COND_None (Always replicate).
    DOREPLIFETIME(ADBDPlayer, _interactable);    
    DOREPLIFETIME(ADBDPlayer, _perks);    
    DOREPLIFETIME(ADBDPlayer, _statusEffects);    
    DOREPLIFETIME(ADBDPlayer, _blindnessRemainingTime);    
    DOREPLIFETIME(ADBDPlayer, _screenAspectRatio);
}

// starts at line 301
void ADBDPlayer::PostInitializeComponents()
{
    // Call parent class implementation
    Super::PostInitializeComponents();

    // Check if we are in a preview world (e.g. editor preview)
    if (this->IsPreviewWorld() == false)
    {
        // Retrieve and cast the game instance to UDBDGameInstance
        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (IsValid(DBDGameInstance) == true)
        {
            // Register this player with the game instance
            DBDGameInstance->AddPlayer(this);
        }
    }

    // Check if this actor has authority (Role == ROLE_Authority which is 3)
    if (this->Role == ROLE_Authority)
    {
        // The binary calls GetWorld() here and discards the result.
        this->GetWorld();

        // Check if an interactable class is defined
        if (IsValid(this->Interactable) == true)
        {
            // Setup spawn parameters
            FActorSpawnParameters SpawnParams;
            SpawnParams.Owner = this;
            SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

            // Spawn the interactable actor
            AInteractable* SpawnedInteractable = this->GetWorld()->SpawnActor<AInteractable>(this->Interactable, SpawnParams);
            this->_interactable = SpawnedInteractable;

            // If spawning was successful
            if (this->_interactable != nullptr && IsValid(this->_interactable) == true && this->_interactable->IsActorBeingDestroyed() == false && IsValid(this->_interactable) == true)
            {
                // Attach the interactable to this player
                this->_interactable->AttachToActor(this, FAttachmentTransformRules::KeepRelativeTransform);

                // Store the initial spawn position derived from the RootComponent
                if (this->RootComponent != nullptr)
                {
                    this->_spawnPosition = this->RootComponent->GetComponentLocation();
                }
                else
                {
                    this->_spawnPosition = FVector::ZeroVector;
                }
            }
        }

        // Set the actor as an autonomous proxy. 
        // In the disassembly, this is called at the end of the Authority block regardless of spawn success.
        this->SetAutonomousProxy(true);

        // Present in the binary (line 337), but not used afterwards.
        FActorSpawnParameters SpawnParameters;
    }

    // Store the original ground friction from the character movement component
    this->_originalGroundFriction = this->CharacterMovement->GroundFriction;

    // Initialize values based on tunable data.
    // Corresponds to virtual function call at offset 0x1000 found in disassembly.
    this->InitializeTunableValues();

    USkeletalMeshComponent* Mesh = this->Mesh;
    UAnimInstance* AnimInstance = nullptr;
    if (IsValid(Mesh) == true)
    {
        AnimInstance = Mesh->GetAnimInstance();
    }

    if (this->IsPreviewWorld() == true || AnimInstance == nullptr)
    {
        return;
    }

    if (IsValid(AnimInstance) == false)
    {
        return;
    }

    // Bind to OnMontageBlendingOut (Offset 0x80 in UAnimInstance)
    AnimInstance->OnMontageBlendingOut.AddDynamic(this, &ADBDPlayer::OnCurrentMontageBlendingOut);

    // Bind to OnMontageEnded (Offset 0xA0 in UAnimInstance)
    AnimInstance->OnMontageEnded.AddDynamic(this, &ADBDPlayer::OnCurrentMontageComplete);
}

// starts at line 353
void ADBDPlayer::InitializeTunableValues()
{
    // Retrieve the GameInstance and securely cast it to the custom Dead By Daylight GameInstance class
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    // Check if the casted GameInstance is invalid and return early if so
    if (IsValid(DBDGameInstance) == false)
    {
        return;
    }

    // Access the DesignTunables property from the game instance. 
    // The exact property name at offset 0xF0 is unknown as the UDBDGameInstance structure was not provided.
    UDBDDesignTunables* designTunables = DBDGameInstance->DesignTunables;

    // Validate that the design tunables object is valid and not pending kill
    if (IsValid(designTunables) == false)
    {
        return;
    }

    // Retrieve the tunable values and apply them to the player variables and components.
    // The 'false' parameter maps to the XOR'd r8d register ('warnIfRowMissing' boolean in GetTunableValue).
    this->_recentlyBlindedCooldown = designTunables->GetTunableValue(TunableValues::RECENTLY_BLINDED_DURATION, false);
    
    // Assign values to the BlindingChargeableComponent. 
    this->BlindingChargeableComponent->DechargeRate = designTunables->GetTunableValue(TunableValues::BLINDNESS_DECHARGE_RATE, false);
    this->BlindingChargeableComponent->DechargeDelay = designTunables->GetTunableValue(TunableValues::BLINDNESS_DECHARGE_DELAY, false);
}

// starts at line 369
void ADBDPlayer::Destroyed()
{
    // Check if the current world is a preview world (e.g., character selection screen)
    if (this->IsPreviewWorld() == false)
    {
        // Retrieve the generic GameInstance
        UGameInstance* GameInstance = this->GetGameInstance();

        // Cast to the specific UDBDGameInstance
        // The disassembly performs a manual class hierarchy check which is equivalent to Cast<>
        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

        if (IsValid(DBDGameInstance) == true)
        {
            // Remove the player from the game instance logic
            DBDGameInstance->RemovePlayer(this);
        }
    }

    // Call the parent Destroyed implementation
    // Note: Disassembly explicitly calls APawn::Destroyed, bypassing ACharacter::Destroyed if it exists
    Super::Destroyed();

    // Check if the network role is Authority (3 corresponds to ROLE_Authority)
    if (this->Role == ROLE_Authority)
    {
        // Access the _interactable member (Offset 0x0DA0)
        AInteractable* Interactable = this->_interactable;

        if (Interactable != nullptr)
        {
            // Check if the Interactable is valid and not currently being destroyed
            if (IsValid(Interactable) == true && Interactable->IsActorBeingDestroyed() == false && IsValid(Interactable) == true)
            {
                // Destroy the interactable actor
                // Arguments: bNetForce = false, bShouldModifyLevel = true
                this->GetWorld()->DestroyActor(Interactable, false, true);
            }
        }
    }

    // Access the StateMachine member (Offset 0x0CE8)
    UStateMachine* StateMachine = this->_SM;

    if (StateMachine != nullptr)
    {
        // Check if the StateMachine object is valid (GUObjectArray check)
        if (IsValid(StateMachine) == true)
        {
            // Stop the state machine logic
            StateMachine->Stop();
        }
    }
}

// starts at line 394
UAnimMontage* ADBDPlayer::GetMontage(FAnimationMontageDescriptor AnimMontageID) const
{
    // Check if the Montage ID is valid (Not None)
    if (AnimMontageID.MontageID.IsNone() == false)
    {
        // Cast to UMontagePlayer; Cast checks both the pointer and class hierarchy
        UMontagePlayer* MontagePlayerComp = Cast<UMontagePlayer>(this->_montagePlayer);

        // Verify the component is valid (not pending kill)
        if (IsValid(MontagePlayerComp) == true)
        {
            // Inject contextual tags (e.g. Injured, Crouching) into the descriptor
            this->GetAnimTags(AnimMontageID.Tags);

            // Retrieve the montage from the component
            return MontagePlayerComp->GetAnimationMontage(AnimMontageID, false);
        }
    }

    return nullptr;
}

// starts at line 411
float ADBDPlayer::GetMontageLength(FAnimationMontageDescriptor AnimMontageID) const
{
    UAnimMontage* Montage = this->GetMontage(AnimMontageID);

    if (IsValid(Montage) == true)
    {
        return Montage->CalculateSequenceLength();
    }

    return 0.0f;
}

// starts at line 423
FMontagePlaybackDefinition ADBDPlayer::GetMontagePlaybackDefinition(FAnimationMontageDescriptor AnimMontageID, float PlayRate, bool IsFollower)
{
    // Inject contextual tags into the descriptor
    this->GetAnimTags(AnimMontageID.Tags);

    // Construct the playback definition directly from the populated descriptor
    return FMontagePlaybackDefinition{ AnimMontageID, PlayRate, IsFollower };
}

// starts at line 429
UAnimMontage* ADBDPlayer::PlayMontage(FAnimationMontageDescriptor animMontageID, float playRate, bool isFollower)
{
    UMontagePlayer* LocalMontagePlayer = this->_montagePlayer;

    if (IsValid(LocalMontagePlayer) == true)
    {
        // Work on a local copy so contextual tags can be appended to the descriptor
        FAnimationMontageDescriptor DescriptorToPlay = animMontageID;
        this->GetAnimTags(DescriptorToPlay.Tags);

        return LocalMontagePlayer->Play(DescriptorToPlay, playRate, isFollower);
    }

    return nullptr;
}

// starts at line 442
void ADBDPlayer::StopMontage()
{
    UMontagePlayer* LocalMontagePlayer = this->_montagePlayer;

    if (IsValid(LocalMontagePlayer) == true)
    {
        LocalMontagePlayer->Stop(-1.0f);
    }
}

// starts at line 456
bool ADBDPlayer::IsPlayingMontage(FAnimationMontageDescriptor animMontageID) const
{
    return this->IsPlayingMontage(this->GetMontage(animMontageID));
}

// starts at line 461
bool ADBDPlayer::IsPlayingMontage(UAnimMontage* montage) const
{
    UAnimInstance* AnimInstance = IsValid(this->Mesh) == true ? this->Mesh->GetAnimInstance() : nullptr;

    if (IsValid(AnimInstance) == true && IsValid(montage) == true)
    {
        return AnimInstance->Montage_IsPlaying(montage);
    }

    return false;
}

USkeletalMeshComponent* ADBDPlayer::GetPawnMesh() const
{
    return this->Mesh;
}

// starts at line 475
bool ADBDPlayer::IsPlayingAnyMontage() const
{
    UAnimInstance* AnimInstance = IsValid(this->Mesh) == true ? this->Mesh->GetAnimInstance() : nullptr;

    if (IsValid(AnimInstance) == true)
    {
        return AnimInstance->Montage_IsPlaying(nullptr);
    }

    return false;
}

// starts at line 487
UMontagePlayer* ADBDPlayer::GetMontagePlayer() const
{
    return this->_montagePlayer;
}

// starts at line 492
UAnimInstance* ADBDPlayer::GetAnimInstance()
{
    if (IsValid(this->Mesh) == true)
    {
        return this->Mesh->GetAnimInstance();
    }

    return nullptr;
}

// starts at line 512
void ADBDPlayer::PawnClientRestart()
{
    Super::PawnClientRestart();
    this->OnClientRestart();
}

// starts at line 520
void ADBDPlayer::PossessedBy(AController* InController)
{
    Super::PossessedBy(InController);
    this->AuthorityHandleOfferingsOnSpawn();
}

// starts at line 526
void ADBDPlayer::BeginPlay()
{
    Super::BeginPlay();

    if (IsValid(this->GetWorld()) == false)
    {
        return;
    }

    ADBDGameState* dbdGameState = Cast<ADBDGameState>(this->GetWorld()->GetGameState());
    if (IsValid(dbdGameState) == true && dbdGameState->IsActorBeingDestroyed() == false && IsValid(dbdGameState) == true)
    {
        dbdGameState->OnEscapeDoorActivated.AddDynamic(this, &ADBDPlayer::OnEscapeDoorActivated);
        dbdGameState->OnLevelReadyToPlay.AddDynamic(this, &ADBDPlayer::OnLevelReadyToPlay);
        dbdGameState->AuthorityOnAllPlayerLoaded.AddDynamic(this, &ADBDPlayer::OnAllPlayerLoaded);
    }

    UDBDGameUserSettings* gameUserSettings = Cast<UDBDGameUserSettings>(GEngine->GetGameUserSettings());
    if (IsValid(gameUserSettings) == true)
    {
        this->_invertLookUpAxis = gameUserSettings->GetInvertY();
    }
}

// starts at line 548
const FPlayerPersistentData* ADBDPlayer::Local_GetPlayerPersistentData() const
{
    if (this->IsLocallyControlled())
    {
        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (IsValid(DBDGameInstance) == true)
        {
            return &DBDGameInstance->_persistentData->_localPlayerPersistentData;
        }
    }

    return nullptr;
}

// starts at line 564
const FPlayerPersistentData* ADBDPlayer::GetPlayerPersistentData() const
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
    if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false && IsValid(DBDPlayerState) == true)
    {
        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (IsValid(DBDGameInstance) == true)
        {
            return DBDGameInstance->_persistentData->GetPlayerPersistentData(DBDPlayerState->UniqueId);
        }
    }

    return nullptr;
}

// starts at line 594
void ADBDPlayer::UpdateCustomizationMesh(const TArray<FName>& customization)
{
    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    UCustomizedSkeletalMesh* meshCmp = Cast<UCustomizedSkeletalMesh>(this->GetComponentByClass(UCustomizedSkeletalMesh::StaticClass()));

    if (IsValid(gameInstance) == false || IsValid(meshCmp) == false)
    {
        return;
    }

    for (const FName& customizationItemID : customization)
    {
        FCustomizationItemData* itemData = gameInstance->DesignTunables->GetCustomizationItemData(customizationItemID, true);
        if (itemData != nullptr && (itemData->ItemMesh.IsValid() == true || itemData->ItemMesh.ToStringReference().IsValid() == true))
        {
            meshCmp->SwitchMesh(itemData->PartCategory, customizationItemID, true);
        }
    }
}

// starts at line 611
void ADBDPlayer::UpdateCustomizationMesh()
{
    ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
    if (IsValid(dbdPlayerState) == true && dbdPlayerState->IsActorBeingDestroyed() == false && IsValid(dbdPlayerState) == true)
    {
        this->UpdateCustomizationMesh(dbdPlayerState->PlayerData.CustomizationMesh);
    }
}

// starts at line 619
ACollectable* ADBDPlayer::SpawnCollectedItem(FName ItemID)
{
    UE_LOG(GameFlow, Verbose, TEXT("Spawn Item: %s"), *ItemID.ToString());

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(GameInstance) == true)
    {
        FItemData* ItemData = GameInstance->DesignTunables->GetItemData(ItemID, true);
        if (ItemData != nullptr && ItemData->ItemBlueprint.IsNull() == false)
        {
            UObject* o = GameInstance->AssetLoader.SynchronousLoad(ItemData->ItemBlueprint.ToStringReference());
            if (IsValid(o) == true)
            {
                FActorSpawnParameters SpawnInfo;
                SpawnInfo.ObjectFlags |= RF_Transient;
                SpawnInfo.Owner = this;
                return this->GetWorld()->SpawnActor<ACollectable>(static_cast<UClass*>(o), this->Mesh->GetSocketLocation(this->CollectableAttachPoint), this->Mesh->GetSocketRotation(this->CollectableAttachPoint), SpawnInfo);
            }
        }
    }

    return nullptr;
}

// starts at line 643
void ADBDPlayer::Local_SpawnCollectedItem(FName itemID)
{
    ACollectable* collectable = this->SpawnCollectedItem(itemID);
    collectable->Local_SetCollected(this);
    this->Inventory.AddUnique(collectable);
    this->UpdateLoadoutFromInventory();
}

// starts at line 652
void ADBDPlayer::Authority_SpawnLoadoutPerks()
{
    if (this->Role == ROLE_Authority)
    {
        ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
        if (IsValid(dbdPlayerState) == true && dbdPlayerState->IsActorBeingDestroyed() == false && IsValid(dbdPlayerState) == true)
        {
            UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
            if (IsValid(dbdGameInstance) == true)
            {
                FUniqueNetIdRepl uniqueNetId = dbdPlayerState->UniqueId;
                FPlayerPersistentData* playerPersistentData = dbdGameInstance->_persistentData->GetPlayerPersistentData(uniqueNetId);
                if (playerPersistentData != nullptr)
                {
                    if (dbdPlayerState->GameRole == EPlayerRole::VE_Camper)
                    {
                        if (playerPersistentData->CurrentLoadout.CamperPerks.Num() > 0)
                        {
                            for (int i = 0; i < playerPersistentData->CurrentLoadout.CamperPerks.Num(); i++)
                            {
                                if (i >= playerPersistentData->CurrentLoadout.CamperPerkLevels.Num())
                                {
                                    break;
                                }

                                FName perkId = playerPersistentData->CurrentLoadout.CamperPerks[i];
                                int perkLevel = playerPersistentData->CurrentLoadout.CamperPerkLevels[i];
                                this->Authority_SpawnPerk(perkId, perkLevel);
                            }
                        }
                    }
                    else
                    {
                        if (playerPersistentData->CurrentLoadout.SlasherPerks.Num() > 0)
                        {
                            for (int i = 0; i < playerPersistentData->CurrentLoadout.SlasherPerks.Num(); i++)
                            {
                                if (i >= playerPersistentData->CurrentLoadout.SlasherPerkLevels.Num())
                                {
                                    break;
                                }

                                FName perkId = playerPersistentData->CurrentLoadout.SlasherPerks[i];
                                int perkLevel = playerPersistentData->CurrentLoadout.SlasherPerkLevels[i];
                                this->Authority_SpawnPerk(perkId, perkLevel);
                            }
                        }
                    }
                }
            }
        }
    }
}

// starts at line 683
void ADBDPlayer::Authority_SpawnPerk(FName perkID, int perkLevel)
{
    if (this->Role == ROLE_Authority &&
        perkID != LoadoutSlotDefaultValue::LOCKED &&
        perkID != LoadoutSlotDefaultValue::EMPTY &&
        perkID != NAME_None)
    {
        UE_LOG(GameFlow, Log, TEXT("Spawn Perk: %s"), *perkID.ToString());

        UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (IsValid(dbdGameInstance) == true)
        {
            FPerkProperties* perkData = dbdGameInstance->DesignTunables->GetPerkData(perkID, true);
            if (perkData != nullptr && perkData->PerkBlueprint.IsNull() == false)
            {
                UObject* o = dbdGameInstance->AssetLoader.SynchronousLoad(perkData->PerkBlueprint.ToStringReference());
                UPerk* perk = NewObject<UPerk>(this, static_cast<UClass*>(o), NAME_None, RF_Transient, nullptr, true, nullptr);
                perk->Multicast_InitializePerk(perkID, perkLevel);
                perk->RegisterComponent();
                this->AddPerk(perk);
            }
        }
    }
}

// starts at line 714
void ADBDPlayer::Server_SpawnPerk_Implementation(FName perkID, int32 perkLevel)
{
    this->Authority_SpawnPerk(perkID, perkLevel);
}

// starts at line 730
void ADBDPlayer::Server_RemovePerks_Implementation()
{
    if (this->Role == ROLE_Authority)
    {
        this->_perks.Empty();
    }
}

// starts at line 735
void ADBDPlayer::Authority_RemoveStatusEffectByID(FName statusEffectId, bool bRemoveAllWithID)
{
    if (this->Role == ROLE_Authority)
    {
        for (int i = this->_statusEffects.Num() - 1; i >= 0; i--)
        {
            UStatusEffect* pStatusEffect = this->_statusEffects[i];
            if (pStatusEffect != nullptr && pStatusEffect->ID == statusEffectId)
            {
                this->_statusEffects.RemoveAt(i);
                pStatusEffect->DestroyComponent(false);
                if (bRemoveAllWithID == false)
                {
                    return;
                }
            }
        }
    }
}

// starts at line 761
void ADBDPlayer::Server_RemoveStatusEffectByID_Implementation(FName statusEffectId, bool bRemoveAllWithID)
{
    this->Authority_RemoveStatusEffectByID(statusEffectId, bRemoveAllWithID);
}

// starts at line 777
void ADBDPlayer::Server_RemoveStatusEffects_Implementation()
{
    if (this->Role == ROLE_Authority)
    {
        this->_statusEffects.Empty();
    }
}

// starts at line 788
void ADBDPlayer::Server_SpawnStatusEffect_Implementation(FName statusEffectID)
{
    this->Authority_SpawnStatusEffect(statusEffectID, this, 0.0f, nullptr);
}

// starts at line 794
UStatusEffect* ADBDPlayer::Authority_ImposeStatusEffect(FName statusEffectID, ADBDPlayer* originatingPlayer, float customParam, UGameplayModifierContainer* originatingEffect)
{
    UStatusEffect* statusEffect = nullptr;
    if (this->Role == ROLE_Authority)
    {
        statusEffect = this->Authority_SpawnStatusEffect(statusEffectID, originatingPlayer, customParam, originatingEffect);
    }

    return statusEffect;
}

// starts at line 804
UStatusEffect* ADBDPlayer::Authority_SpawnStatusEffect(FName statusEffectId, ADBDPlayer* originatingPlayer, float customParam, UGameplayModifierContainer* originatingEffect)
{
    if (this->Role == ROLE_Authority)
    {
        UE_LOG(GameFlow, Log, TEXT("Spawn Status Effect: %s"), *statusEffectId.ToString());

        UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (IsValid(dbdGameInstance) == true)
        {
            FStatusEffectProperties* statusData = dbdGameInstance->DesignTunables->GetStatusEffectData(statusEffectId);
            if (statusData != nullptr && statusData->StatusEffectBlueprint.IsNull() == false)
            {
                UObject* classObj = dbdGameInstance->AssetLoader.SynchronousLoad(statusData->StatusEffectBlueprint.ToStringReference());
                UStatusEffect* statusEffect = NewObject<UStatusEffect>(this, static_cast<UClass*>(classObj), NAME_None, RF_Transient, nullptr, true, nullptr);
                statusEffect->RegisterComponent();
                statusEffect->Multicast_InitializeStatusEffect(statusEffectId, originatingPlayer, customParam, originatingEffect);
                this->AddStatusEffect(statusEffect);
                return statusEffect;
            }
        }
    }

    return nullptr;
}

// starts at line 828
UStatusEffect* ADBDPlayer::Authority_ImposeDynamicStatusEffect(FName statusEffectID, ADBDPlayer* originatingPlayer, float customParam, UGameplayModifierContainer* originatingEffect)
{
    UStatusEffect* statusEffect = nullptr;
    if (this->Role == ROLE_Authority)
    {
        statusEffect = NewObject<UStatusEffect>(this);
        statusEffect->RegisterComponent();
        statusEffect->Multicast_InitializeStatusEffect(statusEffectID, originatingPlayer, customParam, originatingEffect);
        this->AddStatusEffect(statusEffect);
    }

    return statusEffect;
}

// starts at line 841
void ADBDPlayer::DispatchOnPostAddonsCreation()
{
    for (UItemAddon* itemAddon : static_cast<IPerkOwnerInterface*>(this)->GetItemAddons())
    {
        itemAddon->OnPostItemAddonsCreation(this, this->GetItem());
    }

    if (this->Inventory.Num() > 0)
    {
        ACollectable* item = this->Inventory[0];
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            item->OnPostItemAddonsCreation(this);
        }
    }
}

// starts at line 854
void ADBDPlayer::Authority_SpawnLoadoutItemAddons()
{
    if (this->Role == ROLE_Authority)
    {
        ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
        if (IsValid(dbdPlayerState) == true && dbdPlayerState->IsActorBeingDestroyed() == false && IsValid(dbdPlayerState) == true)
        {
            UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
            if (IsValid(dbdGameInstance) == true)
            {
                FUniqueNetIdRepl uniqueNetId = dbdPlayerState->UniqueId;
                FPlayerPersistentData* playerPersistentData = dbdGameInstance->_persistentData->GetPlayerPersistentData(uniqueNetId);
                if (playerPersistentData != nullptr)
                {
                    TArray<FName> addonNamesToSpawn;
                    if (playerPersistentData->GameRole == EPlayerRole::VE_Camper)
                    {
                        addonNamesToSpawn = playerPersistentData->CurrentLoadout.ItemAddOns;
                    }
                    else
                    {
                        addonNamesToSpawn = playerPersistentData->CurrentLoadout.PowerAddOns;
                    }

                    dbdGameInstance->GetLocalCharacterSavedProfileData();

                    for (FName addonName : addonNamesToSpawn)
                    {
                        this->Authority_SpawnItemAddon(addonName);

                        if (dbdGameInstance->GetCurrentGametypeAffectsProgression() == true)
                        {
                            dbdPlayerState->Client_RemoveItemFromInventory(addonName, false);
                        }
                    }

                    this->DispatchOnPostAddonsCreation();
                }
            }
        }
    }
}

// starts at line 887
void ADBDPlayer::Authority_SpawnItemAddon(FName addonID)
{
    if (this->Role == ROLE_Authority &&
        addonID != LoadoutSlotDefaultValue::LOCKED &&
        addonID != LoadoutSlotDefaultValue::EMPTY &&
        addonID != NAME_None)
    {
        UE_LOG(GameFlow, Log, TEXT("Spawn Addon: %s"), *addonID.ToString());

        UDBDGameInstance* gameInstance = SafeCast<UDBDGameInstance>(this->GetGameInstance());
        if (IsValid(gameInstance) == true)
        {
            FItemAddonProperties* itemAddonData = gameInstance->DesignTunables->GetItemAddonData(addonID);
            if (itemAddonData != nullptr && itemAddonData->ItemAddonBlueprint.IsNull() == false)
            {
                UObject* owner = nullptr;
                if (itemAddonData->Type == EInventoryItemType::PowerAddOn)
                {
                    owner = this;
                }
                else if (this->Inventory.Num() > 0)
                {
                    owner = this->Inventory[0];
                }

                if (IsValid(owner) == true)
                {
                    UItemAddon* itemAddon = NewObject<UItemAddon>(owner, static_cast<UClass*>(gameInstance->AssetLoader.SynchronousLoad(itemAddonData->ItemAddonBlueprint.ToStringReference())), NAME_None, RF_Transient, nullptr, true, nullptr);
                    itemAddon->ID = addonID;
                    itemAddon->InventoryItemType = itemAddonData->Type;
                    this->Authority_AddItemAddonToPlayer(itemAddon);
                    itemAddon->RegisterComponent();
                    itemAddon->Multicast_InitializeItemAddon();
                    itemAddon->Authority_OnCollectablePickedUp(this);
                }
            }
        }
    }
}

// starts at line 924
void ADBDPlayer::Server_SpawnItem_Implementation(FName itemID)
{
    this->SpawnCollectedItem(itemID);
}

// starts at line 934
void ADBDPlayer::Server_SpawnItemAddon_Implementation(FName addonID)
{
    this->Authority_SpawnItemAddon(addonID);
}

// starts at line 1002
void ADBDPlayer::SetupStamina(float rechargeRate, float rechargeDelay)
{
    this->_staminaRechargeRate = rechargeRate;
    this->_staminaRechargeDelayTimer.Reset(rechargeDelay);
    this->_staminaRechargeDelayTimer.Stop();
}

// starts at line 1010
float ADBDPlayer::GetStamina() const
{
    return this->_stamina;
}

// starts at line 1015
void ADBDPlayer::ConsumeStamina(float stamina)
{
    this->_stamina = FMath::Max(this->_stamina - stamina, 0.0f);
    this->_staminaRechargeDelayTimer.Reset();
}

// starts at line 1065
void ADBDPlayer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    this->UpdatePlayerCamera();

    if (this->IsLocallyObserved() != this->_wasLocallyObserved)
    {
        this->_wasLocallyObserved = this->IsLocallyObserved();
        this->OnLocallyObservedChanged(this->IsLocallyObserved());
    }

    if (IsValid(this->CharacterMovement) == true)
    {
        this->_averageVelocity = FMath::Lerp(this->_averageVelocity, this->CharacterMovement->Velocity, FMath::Clamp(DeltaSeconds / this->AverageSpeedBufferTime, 0.0f, 1.0f));
        this->_almostCurrentVelocity = FMath::Lerp(this->_almostCurrentVelocity, this->CharacterMovement->Velocity, FMath::Clamp(DeltaSeconds / this->AlmostCurrentSpeedBufferTime, 0.0f, 1.0f));
    }

    if (this->_staminaRechargeDelayTimer.IsDone() == true)
    {
        this->_stamina = FMath::Min(this->_stamina + this->_staminaRechargeRate * DeltaSeconds, 1.0f);
    }

    this->_staminaRechargeDelayTimer.Update(DeltaSeconds);
    this->_trapImmunityTimer.Update(DeltaSeconds);
    this->_postChaseTimer.Update(DeltaSeconds);

    if (this->IsLocallyControlled() == true)
    {
        float totalYaw = this->_yawRateInput;
        if (this->_emulateGamepadForMouseYaw != 0)
        {
            if (FMath::Abs(this->_emulatedYawInput) > this->_emulatedYawInputDeadZone)
            {
                totalYaw += this->_emulatedYawInput;
                this->_emulatedYawInput = FMath::Sign(this->_emulatedYawInput) * FMath::Max(FMath::Abs(this->_emulatedYawInput) - DeltaSeconds * this->_emulatedYawInputDecay, 0.0f);
                this->_emulatedYawInput = FMath::Sign(this->_emulatedYawInput) * FMath::Max(FMath::Abs(this->_emulatedYawInput) - this->_emulatedYawInputReleaseTimer.GetPercentTimeElapsed() * this->_emulatedYawInputDecayWhenNoInput * DeltaSeconds, 0.0f);
                this->_emulatedYawInputReleaseTimer.Update(DeltaSeconds);
            }
        }
        else
        {
            this->_emulatedYawInput = 0.0f;
        }

        totalYaw = FMath::Clamp(totalYaw, -1.0f, 1.0f);
        this->DBDAddControllerYawInput(totalYaw * this->GamePadTurnRate * DeltaSeconds, true);
        this->_yawRateInput = 0.0f;

        if (this->_fastInteractInputPersistence.IsDone() == false)
        {
            if (this->TryInteractionType(EInputInteractionType::VE_FastInteract, this))
            {
                this->_fastInteractInputPersistence.Stop();
            }
            this->_fastInteractInputPersistence.Update(DeltaSeconds);
        }

        if (this->_playerData->_useItemInputPressed)
        {
            if (IsValid(this->_interactionHandler->GetAvailableInteraction(EInputInteractionType::VE_ItemUse)) == true &&
                this->_interactionHandler->GetAvailableInteraction(EInputInteractionType::VE_ItemUse)->AllowStartInteractionFromHeldInput != 0)
            {
                this->TryInteractionType(EInputInteractionType::VE_ItemUse, this);
            }
        }
    }

    if (this->_isMontageMode != 0)
    {
        UAnimInstance* AnimInstance = nullptr;
        if (IsValid(this->Mesh) == true)
        {
            AnimInstance = this->Mesh->GetAnimInstance();
        }
        if (AnimInstance->Montage_IsPlaying(nullptr) == true)
        {
            this->UpdateMontageMode();
        }
    }

    if (this->GetWorld()->HasBegunPlay() == true &&
        IsValid(this->Controller) == true && this->Controller->IsActorBeingDestroyed() == false && IsValid(this->Controller) == true &&
        IsValid(this->GetWorld()->GetGameState()) == true && this->GetWorld()->GetGameState()->IsActorBeingDestroyed() == false && IsValid(this->GetWorld()->GetGameState()) == true &&
        this->GetWorld()->GetGameState()->MatchState == MatchState::InProgress)
    {
        if (this->_loadingTimer.IsDone() == false)
        {
            this->_loadingTimer.Update(DeltaSeconds);
        }
        if (this->_loadingTimer.IsDone() == true)
        {
            this->Server_PlayerReady();
        }
        if (this->_playerData->_loadoutSpawned == false && this->Local_IsLoadoutItemLoaded() == true)
        {
            UE_LOG(GameFlow, Log, TEXT("SetLoadoutSpawned."));
            this->_playerData->_loadoutSpawned = true;
            this->_playerData->Server_LoadoutSpawned();
        }
    }

    if (this->_smLaunched == 0 && IsValid(this->_SM) == true)
    {
        if (IsValid(this->Controller) == true && this->Controller->IsActorBeingDestroyed() == false && IsValid(this->Controller) == true)
        {
            this->StartStateMachine(this->IsLocallyControlled());
        }
        else if (this->Role == ROLE_SimulatedProxy)
        {
            this->StartStateMachine(false);
        }
    }

    this->_frameDisplacementAsSpeed = (this->GetActorLocation() - this->_previousPosition) / DeltaSeconds;
    this->SaveLastValidLocation(DeltaSeconds);
    this->_previousPosition = this->GetActorLocation();

    this->ClampPitch();
    this->UpdateRTPCValues();

    if (this->CharacterMovement != nullptr && Cast<UDBDCharacterMovementComponent>(this->CharacterMovement)->_allowNavigation == true)
    {
        this->UpdateStance();
    }

    if (this->IsLocallyControlled() == true && this->_cameraResetting != 0)
    {
        this->UpdateCameraReset(DeltaSeconds);
    }

    if (this->IsLocallyControlled() == true)
    {
        this->_playerData->Server_SetControlRotation(this->GetControlRotation());
    }

    this->UpdateStrafe();
    this->UpdateStrafeCamera(DeltaSeconds);

    if (this->CanCrouchGameSpecific() == false)
    {
        this->DBDUnCrouch();
    }

    if (this->_crouchPressed != 0 && this->bIsCrouched == false)
    {
        this->DBDCrouch();
    }

    this->_recentlyBlindedTimer.Update(DeltaSeconds);

    if (this->HasAuthority() == true)
    {
        this->Authority_UpdateBlinded(DeltaSeconds);

        if (this->_blindingEffectors.Num() > 0)
        {
            TArray<AActor*> toDelete;
            for (auto& pair : this->_blindingEffectors)
            {
                AActor* actor = pair.Key;
                UFlashLightComponent* flashlight = pair.Value;
                if (IsValid(actor) == true && actor->IsActorBeingDestroyed() == false && IsValid(actor) == true &&
                    IsValid(flashlight) == true && flashlight->IsInUse() == true)
                {
                    this->Authority_AddBlindCharge(DeltaSeconds / flashlight->GetEffectiveTimeToBlindModifier(), flashlight->GetEffectiveBlindnessDuration(), actor);
                }
                else
                {
                    toDelete.Add(actor);
                }
            }
            for (AActor* actor : toDelete)
            {
                this->_blindingEffectors.Remove(actor);
            }
        }
    }

    if (CVarTestSpawnLoadout.GetValueOnGameThread() != 0 && this->HasAuthority() == true)
    {
        this->AuthorityHandleLoadoutOnSpawn();
    }
}

// starts at line 1334
void ADBDPlayer::AuthorityHandleLoadoutOnSpawn()
{
    UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(dbdGameInstance) == true && this->Role == ROLE_Authority)
    {
        FPlayerPersistentData* playerPersistentData = dbdGameInstance->_persistentData->GetPlayerPersistentData(this->PlayerState->UniqueId);
        if (playerPersistentData != nullptr)
        {
            playerPersistentData->Local_UpdateCharacterDataFromGamePreset(dbdGameInstance->_persistentData->_gamePersistentData.GamePresetData);
        }
    }
}

// starts at line 1347
void ADBDPlayer::DBD_ToggleDebugInteractionInZone()
{
    this->_debugInteractionInZone = (this->_debugInteractionInZone == false);
}

// starts at line 1352
void ADBDPlayer::DBD_DebugStartInteraction()
{
    if (this->IsLocallyControlled() == true)
    {
        this->TryInteractionType(EInputInteractionType::VE_Interact, this);
        this->_playerData->_interactionInputPressed = true;
        this->Server_SendInteractionInput(true);
    }
}

// starts at line 1360
void ADBDPlayer::UpdateRTPCValues()
{
    if (this->IsLocallyObserved() == true)
    {
        FRotator rotation;
        if (this->IsLocallyControlled() == true || this->HasAuthority() == true)
        {
            rotation = this->GetControlRotation();
        }
        else
        {
            rotation = this->_playerData->_controlRotation._value;
        }

        rotation.Normalize();
        FAkAudioDevice::Get()->SetRTPCValue(TEXT("AudioRTPC_Listener_Angle_Absolute"), (float)FMath::FloorToInt(rotation.Yaw), 0, nullptr);
        this->UpdateExteriorProximity();
    }
}

// starts at line 1374
void ADBDPlayer::UpdateExteriorProximity()
{
    FVector closestPoint(FLT_MAX, FLT_MAX, FLT_MAX);
    FVector secondClosestPoint(FLT_MAX, FLT_MAX, FLT_MAX);

    for (TActorIterator<ABorderTile> BorderTileItr(this->GetWorld()); BorderTileItr; ++BorderTileItr)
    {
        FBox tileBounds2Test = BorderTileItr->GetComponentsBoundingBox(false);
        FVector location = this->GetActorLocation();
        FVector pointOnBox(
            FMath::Clamp(location.X, tileBounds2Test.Min.X, tileBounds2Test.Max.X),
            FMath::Clamp(location.Y, tileBounds2Test.Min.Y, tileBounds2Test.Max.Y),
            FMath::Clamp(location.Z, tileBounds2Test.Min.Z, tileBounds2Test.Max.Z));
        if (FVector::Dist(location, pointOnBox) <= FVector::Dist(location, closestPoint))
        {
            secondClosestPoint = closestPoint;
            closestPoint = pointOnBox;
        }
    }

    for (TActorIterator<AEscapeTile> EscapeTileItr(this->GetWorld()); EscapeTileItr; ++EscapeTileItr)
    {
        FBox tileBounds2Test = EscapeTileItr->GetComponentsBoundingBox(false);
        FVector location = this->GetActorLocation();
        FVector pointOnBox(
            FMath::Clamp(location.X, tileBounds2Test.Min.X, tileBounds2Test.Max.X),
            FMath::Clamp(location.Y, tileBounds2Test.Min.Y, tileBounds2Test.Max.Y),
            FMath::Clamp(location.Z, tileBounds2Test.Min.Z, tileBounds2Test.Max.Z));
        if (FVector::Dist(location, pointOnBox) <= FVector::Dist(location, closestPoint))
        {
            secondClosestPoint = closestPoint;
            closestPoint = pointOnBox;
        }
    }

    FRotator WorldRot = FRotationMatrix::MakeFromXZ(closestPoint, FVector::UpVector).Rotator();
    WorldRot -= this->GetActorRotation();
    WorldRot.Normalize();
    FAkAudioDevice::Get()->SetRTPCValue(TEXT("AudioRTPC_LimitPoint_Angle_01"), (float)FMath::FloorToInt(WorldRot.Yaw), 0, nullptr);
    FAkAudioDevice::Get()->SetRTPCValue(TEXT("AudioRTPC_LimitPoint_Distance_01"), FVector::Dist(this->GetActorLocation(), closestPoint), 0, nullptr);

    WorldRot = FRotationMatrix::MakeFromXZ(secondClosestPoint, FVector::UpVector).Rotator();
    WorldRot -= this->GetActorRotation();
    WorldRot.Normalize();
    FAkAudioDevice::Get()->SetRTPCValue(TEXT("AudioRTPC_LimitPoint_Angle_02"), (float)FMath::FloorToInt(WorldRot.Yaw), 0, nullptr);
    FAkAudioDevice::Get()->SetRTPCValue(TEXT("AudioRTPC_LimitPoint_Distance_02"), FVector::Dist(this->GetActorLocation(), secondClosestPoint), 0, nullptr);
}

// starts at line 1441
FRotator ADBDPlayer::GetRepControlRotation() const
{
    if (this->IsLocallyControlled() == true || this->HasAuthority() == true)
    {
        return this->GetControlRotation();
    }
    return this->_playerData->_controlRotation._value;
}

// starts at line 1465
FVector ADBDPlayer::GetCameraLocation() const
{
    if (IsValid(this->CameraAnchor) == true)
    {
        return this->CameraAnchor->GetComponentLocation();
    }
    if (this->GetRootComponent() != nullptr)
    {
        return this->GetRootComponent()->GetComponentLocation();
    }
    return FVector::ZeroVector;
}

// starts at line 1476
FVector ADBDPlayer::GetCameraAnchorLocation() const
{
    return this->GetCameraLocation();
}

// starts at line 1480
void ADBDPlayer::SetupPlayerInputComponent(UInputComponent* InputComponent)
{
    InputComponent->BindAxis("MoveForward", this, &ADBDPlayer::OnMoveForwardInput);
    InputComponent->BindAxis("MoveRight", this, &ADBDPlayer::OnMoveRightInput);
    InputComponent->BindAxis("MoveUp", this, &ADBDPlayer::OnMoveUpInput);
    InputComponent->BindAxis("Turn", this, &ADBDPlayer::Turn);
    InputComponent->BindAxis("TurnConstant", this, &ADBDPlayer::TurnAtRate);
    InputComponent->BindAxis("LookUp", this, &ADBDPlayer::LookUp);
    InputComponent->BindAxis("LookUpConstant", this, &ADBDPlayer::LookUpAtRate);
    InputComponent->BindAction("Crouch", IE_Pressed, this, &ADBDPlayer::CrouchInputPressed);
    InputComponent->BindAction("Crouch", IE_Released, this, &ADBDPlayer::CrouchInputReleased);
    InputComponent->BindAxis("SwitchToGamepadControlsFromAxis", this, &ADBDPlayer::SwitchToGamepadControlsFromAxis);
    InputComponent->BindAction("SwitchToGamepadControls", IE_Pressed, this, &ADBDPlayer::SwitchToGamepadControls);
    InputComponent->BindAction("SwitchToKeyboardControls", IE_Pressed, this, &ADBDPlayer::SwitchToKeyboardControls);
    InputComponent->BindAction("ToggleInvertY", IE_Pressed, this, &ADBDPlayer::ToggleInvertLookUpAxis);
}

// starts at line 1505
void ADBDPlayer::AddMovementInput(FVector WorldDirection, float ScaleValue, bool bForce)
{
    if (this->OnMovementInput.IsBound() == true)
    {
        this->Server_OnMovementInput(this);
    }

    APawn::AddMovementInput(WorldDirection, ScaleValue, bForce);

    if (IsValid(this->Controller) == true && this->Controller->IsActorBeingDestroyed() == false && IsValid(this->Controller) == true)
    {
        ADBDPlayerController* PlayerController = Cast<ADBDPlayerController>(this->Controller);
        if (PlayerController != nullptr)
        {
            PlayerController->_hasMoveInputThisFrame = true;
        }
    }
}

// starts at line 1528
void ADBDPlayer::Server_OnMovementInput_Implementation(ADBDPlayer* Player)
{
    this->OnMovementInput.Broadcast(Player);
}

// starts at line 1533
void ADBDPlayer::OnMoveForwardInput(float Val)
{
    if (this->AllowNavigationInput == true)
    {
        if (this->AllowNavigationBackwardInput == false)
        {
            Val = FMath::Max(Val, 0.0f);
        }
        this->MoveForward(Val);
    }

    if (FMath::Abs(Val) > 0.0001f)
    {
        FVector MovementVector = FVector::ForwardVector * Val;
        this->MovementInputEvent->_eventBuffer.Add(MovementVector);
    }
}

// starts at line 1550
void ADBDPlayer::MoveForward(float Val)
{
    if (this->Controller == nullptr || Val == 0.0f)
    {
        return;
    }

    FRotator Rotation;
    if (this->CharacterMovement->IsMovingOnGround() == true || this->CharacterMovement->IsFalling() == true)
    {
        Rotation = this->GetActorRotation();
    }
    else
    {
        Rotation = this->Controller->GetControlRotation();
    }

    FVector Direction = FRotationMatrix(Rotation).GetScaledAxis(EAxis::X);
    Direction *= this->_movementSpeedMultiplier;
    this->AddMovementInput(Direction, Val);
}

// starts at line 1562
void ADBDPlayer::OnMoveRightInput(float Val)
{
    if (this->AllowNavigationInput == true)
    {
        this->MoveRight(Val);
    }

    if (FMath::Abs(Val) > 0.0001f)
    {
        FVector MovementVector = FVector::RightVector * Val;
        this->MovementInputEvent->_eventBuffer.Add(MovementVector);
    }
}

// starts at line 1575
void ADBDPlayer::MoveRight(float Val)
{
    if (Val == 0.0f)
    {
        return;
    }

    FRotator Rotation = this->GetActorRotation();
    FVector Direction = FRotationMatrix(Rotation).GetScaledAxis(EAxis::Y);
    Direction *= this->_movementSpeedMultiplier;
    this->AddMovementInput(Direction, Val);
}

// starts at line 1585
void ADBDPlayer::OnMoveUpInput(float Val)
{
    if (Val != 0.0f)
    {
        this->AddMovementInput(FVector::UpVector, Val, false);
    }

    if (FMath::Abs(Val) > 0.0001f)
    {
        FVector MovementVector = FVector::UpVector * Val;
        this->MovementInputEvent->_eventBuffer.Add(MovementVector);
    }
}

// starts at line 1598
void ADBDPlayer::TurnAtRate(float Val)
{
    if (IsValid(this->GamepadYawCurve) == true)
    {
        this->_yawRateInput = this->GamepadYawCurve->GetFloatValue(FMath::Abs(Val)) * FMath::Sign(Val);
    }
    else
    {
        this->_yawRateInput = Val;
    }
}

// starts at line 1611
void ADBDPlayer::LookUpAtRate(float Val)
{
    if (IsValid(this->GamepadPitchCurve) == true)
    {
        Val = this->GamepadPitchCurve->GetFloatValue(FMath::Abs(Val)) * FMath::Sign(Val);
    }

    float InvertMult = this->_invertLookUpAxis ? 1.0f : -1.0f;
    float DeltaPitch = Val * this->GamePadLookUpRate * this->GetWorld()->GetDeltaSeconds() * InvertMult;
    if (DeltaPitch == 0.0f)
    {
        return;
    }

    AController* Ctrl = this->Controller;
    if (Ctrl == nullptr || Ctrl->IsLocalPlayerController() == false)
    {
        return;
    }

    ADBDPlayerController* DBDCtrl = SafeCast<ADBDPlayerController>(this->Controller);
    float FinalPitch = 0.0f;
    if (DBDCtrl->IsLookInputIgnored() == false)
    {
        FinalPitch = DeltaPitch * DBDCtrl->_constantPitchScale;
    }
    DBDCtrl->RotationInput.Pitch += FinalPitch;
}

// starts at line 1621
void ADBDPlayer::Turn(float Val)
{
    if (this->_cameraResetting != 0)
    {
        return;
    }

    if (this->_emulateGamepadForMouseYaw == 0)
    {
        this->DBDAddControllerYawInput(Val * this->MouseTurnSpeedMultiplier, false);
        return;
    }

    if (FMath::Abs(Val) > this->_emulatedYawMinimumInput * this->GetWorld()->GetDeltaSeconds())
    {
        this->_emulatedYawInputReleaseTimer.Reset(this->_emulatedYawInputReleaseTime);
        float NewInput = Val * this->MouseTurnSpeedMultiplier * this->_emulatedYawInputStrength + this->_emulatedYawInput;
        this->_emulatedYawInput = FMath::Min(FMath::Abs(NewInput), 1.0f) * FMath::Sign(NewInput);
    }
}

// starts at line 1651
void ADBDPlayer::LookUp(float Val)
{
    if (this->_cameraResetting != 0)
    {
        return;
    }

    if (this->_invertLookUpAxis == 0)
    {
        Val = -Val;
    }

    this->DBDAddControllerPitchInput(Val * this->MouseLookUpSpeedMultiplier, false);
}

// starts at line 1660
void ADBDPlayer::StopAllMovement()
{
    this->CharacterMovement->StopMovementImmediately();
    this->CharacterMovement->ConsumeInputVector();
    this->CharacterMovement->Velocity = FVector::ZeroVector;
}

// starts at line 1672
void ADBDPlayer::ItemUsePressed()
{
    this->DoItemUsePressed();
}

// starts at line 1694
void ADBDPlayer::ItemUseReleased()
{
    this->DoItemUseReleased();
}

// starts at line 1708
void ADBDPlayer::DoItemUseReleased()
{
    this->IsLocallyControlled();
    this->Server_SendItemUseInput(false);
    this->_playerData->_useItemInputPressed = false;
}

// starts at line 1715
void ADBDPlayer::DoItemUsePressed()
{
    this->TryInteractionType(EInputInteractionType::VE_ItemUse, this);
    this->_playerData->_useItemInputPressed = true;
    this->Server_SendItemUseInput(true);
}

// starts at line 1722
void ADBDPlayer::ItemDropPressed()
{
    this->TryInteractionType(EInputInteractionType::VE_ItemDrop, this);
    this->_playerData->_interactionInputPressed = true;
    this->Server_SendItemDropInput(true);
}

// starts at line 1729
void ADBDPlayer::ItemDropReleased()
{
    this->Server_SendItemDropInput(false);
    this->_playerData->_interactionInputPressed = false;
}

// starts at line 1768
ADBDPlayerCameraManager* ADBDPlayer::GetCameraManager()
{
    ADBDPlayerController* Controller = this->GetPlayerController();
    if (IsValid(Controller) == true && Controller->IsActorBeingDestroyed() == false && IsValid(Controller) == true)
    {
        APlayerCameraManager* CameraManager = this->GetPlayerController()->PlayerCameraManager;
        if (IsValid(CameraManager) == true && CameraManager->IsActorBeingDestroyed() == false && IsValid(CameraManager) == true)
        {
            ADBDPlayerCameraManager* DBDCameraManager = Cast<ADBDPlayerCameraManager>(this->GetPlayerController()->PlayerCameraManager);
            if (IsValid(DBDCameraManager) == true && DBDCameraManager->IsActorBeingDestroyed() == false && IsValid(DBDCameraManager) == true)
            {
                return DBDCameraManager;
            }
        }
    }

    return nullptr;
}

// starts at line 1784
ADBDPlayerController* ADBDPlayer::GetPlayerController() const
{
    AController* controller = this->Controller;
    if (IsValid(controller) == true && controller->IsActorBeingDestroyed() == false && IsValid(controller) == true)
    {
        ADBDPlayerController* dbdController = Cast<ADBDPlayerController>(controller);
        if (IsValid(dbdController) == true && dbdController->IsActorBeingDestroyed() == false && IsValid(dbdController) == true)
        {
            return dbdController;
        }
    }

    return nullptr;
}

// starts at line 1807
void ADBDPlayer::Server_CheatDispatchOnPostItemAddonsCreation_Implementation()
{
    this->DispatchOnPostAddonsCreation();
}

// starts at line 1817
void ADBDPlayer::Server_SendItemUseInput_Implementation(bool pressed)
{
    this->_playerData->_useItemInputPressed = pressed;
    this->DoUseItem(pressed);
}

// starts at line 1823
void ADBDPlayer::Server_SendItemUse_Implementation(bool pressed)
{
    this->DoUseItem(pressed);
}

// starts at line 1833
void ADBDPlayer::DoUseItem(bool use)
{
    if (this->GetItem() == nullptr || this->GetItem()->IsEquipped() == false)
    {
        return;
    }

    if (use && this->GetItem()->CanUse())
    {
        if (this->GetItem()->HasUseInteraction == false)
        {
            this->GetItem()->Use();
        }
    }
    else
    {
        this->GetItem()->UseReleased();
    }
}

// starts at line 1852
ACollectable* ADBDPlayer::GetItem() const
{
    if (this->Inventory.Num() > 0)
    {
        return this->Inventory[0];
    }

    return nullptr;
}

// starts at line 1857
FName ADBDPlayer::GetItemID() const
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* item = this->Inventory[0];
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            return item->ItemID;
        }
    }

    return LoadoutSlotDefaultValue::EMPTY;
}

// starts at line 1867
bool ADBDPlayer::IsUsingAimItem() const
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* item = this->Inventory[0];
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            if (item->AimOnUse == true && item->IsInUse == true)
            {
                return true;
            }
        }
    }

    return false;
}

// starts at line 1883
void ADBDPlayer::Server_SendItemDropInput_Implementation(bool pressed)
{
    this->_playerData->_interactionInputPressed = pressed;

    if (this->Inventory.Num() > 0)
    {
        ACollectable* item = this->Inventory[0];
        if (item != nullptr && item->IsEquipped() == true)
        {
            this->Multicast_ConfirmItemDrop(pressed);

            if (this->Inventory.Num() > 0)
            {
                item = this->Inventory[0];
                if (item != nullptr && pressed == false)
                {
                    item->UseReleased();
                }
            }
        }
    }
}

// starts at line 1906
void ADBDPlayer::Server_PlayerReady_Implementation()
{
    this->_playerData->_gameLevelLoaded = true;
}

// starts at line 1926
void ADBDPlayer::UpdateLoadoutFromInventory()
{
    if (this->IsControlled() == false || this->_isReadyToPlay == false)
    {
        return;
    }

    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(gameInstance) == false)
    {
        return;
    }

    APlayerState* playerState = this->PlayerState;
    if (IsValid(playerState) == false || playerState->IsActorBeingDestroyed() == true || IsValid(playerState) == false)
    {
        return;
    }

    FPlayerPersistentData* playerPersistentData = gameInstance->_persistentData->GetPlayerPersistentData(playerState->UniqueId);
    if (playerPersistentData == nullptr)
    {
        return;
    }

    if (this->Inventory.Num() <= 0 || IsValid(this->Inventory[0]) == false || this->Inventory[0]->IsActorBeingDestroyed() == true || IsValid(this->Inventory[0]) == false)
    {
        if (this->Inventory.Num() > 0)
        {
            UBHVRAnalytics::RecordEvent("Inventory_InvalidAddonRef", TArray<FAnalyticsEventAttribute>());

            FString LogMessage = this->Inventory[0] == nullptr
                ? TEXT("[ADBDPlayer::UpdateLoadoutFromInventory] Inventory contains a null pointer")
                : TEXT("[ADBDPlayer::UpdateLoadoutFromInventory] Inventory contains a pointer to an invalid ACollectable object");
            UDBDAnalytics::Log("Inventory_InvalidAddonRef", LogMessage, "D:\\Jenkins\\workspace\\DBD_DocCube_Ship\\UnrealEngine\\DeadByDaylight\\Source\\DeadByDaylight\\Player\\DBDPlayer.cpp", 1940);
        }

        playerPersistentData->CurrentLoadout.ClearItem();
    }
    else
    {
        playerPersistentData->CurrentLoadout.Item = this->Inventory[0]->ItemID;
        playerPersistentData->CurrentLoadout.ItemAddOns.Empty();

        TArray<UItemAddon*>& addOns = this->Inventory[0]->GetItemAddons();
        for (int32 i = 0; i < 2; ++i)
        {
            if (i < addOns.Num() && IsValid(addOns[i]) == false)
            {
                UBHVRAnalytics::RecordEvent("Inventory_InvalidAddonRef", TArray<FAnalyticsEventAttribute>());

                FString LogMessage = addOns[i] == nullptr
                    ? TEXT("[ADBDPlayer::UpdateLoadoutFromInventory] Inventory contains a null pointer")
                    : TEXT("[ADBDPlayer::UpdateLoadoutFromInventory] Inventory contains a pointer to an invalid ACollectable object");
                UDBDAnalytics::Log("Inventory_InvalidAddonRef", LogMessage, "D:\\Jenkins\\workspace\\DBD_DocCube_Ship\\UnrealEngine\\DeadByDaylight\\Source\\DeadByDaylight\\Player\\DBDPlayer.cpp", 1958);
            }

            playerPersistentData->CurrentLoadout.ItemAddOns.Add((i < addOns.Num() && IsValid(addOns[i]) == true) ? addOns[i]->ID : LoadoutSlotDefaultValue::EMPTY);
        }
    }

    if (playerPersistentData == gameInstance->GetLocalPlayerPersistentData())
    {
        FCharacterSavedProfileData* characterSavedProfileData = gameInstance->GetLocalCharacterSavedProfileData();
        if (characterSavedProfileData != nullptr)
        {
            characterSavedProfileData->CharacterLoadoutData = playerPersistentData->CurrentLoadout;
        }
    }
}

// starts at line 1979
void ADBDPlayer::Server_SetCustomization_Implementation(const TArray<FName>& customizationParts)
{
    this->Multicast_SetCustomization(customizationParts);
}

// starts at line 1989
void ADBDPlayer::Multicast_SetCustomization_Implementation(const TArray<FName>& customizationParts)
{
    ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
    if (IsValid(dbdPlayerState) == true && dbdPlayerState->IsActorBeingDestroyed() == false && IsValid(dbdPlayerState) == true)
    {
        dbdPlayerState->PlayerData.CustomizationMesh = customizationParts;
        this->UpdateCustomizationMesh();
    }
}

// starts at line 2004
FVector ADBDPlayer::GetMovementSpeed() const
{
    FVector Velocity = this->GetVelocity();
    Velocity.Z = 0.0f;
    return Velocity;
}

// starts at line 2021
FName ADBDPlayer::GetCollectableAttachPoint() const
{
    return this->CollectableAttachPoint;
}

// starts at line 2031
bool ADBDPlayer::IsLocallyObserved() const
{
    if (this->IsLocallyControlled() == true)
    {
        return true;
    }

    UGameInstance* GameInstance = this->GetGameInstance();
    if (GameInstance == nullptr)
    {
        return false;
    }

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);
    if (IsValid(DBDGameInstance) == false)
    {
        return false;
    }

    APlayerController* LocalController = DBDGameInstance->GetLocalPlayerController();
    if (LocalController == nullptr)
    {
        return false;
    }

    ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(LocalController);
    if (IsValid(DBDController) == false || DBDController->IsActorBeingDestroyed() == true || IsValid(DBDController) == false)
    {
        return false;
    }

    if (DBDController->_spectating == false)
    {
        return false;
    }

    ADBDPlayer* SpectatedPlayer = DBDController->GetSpectatedPlayer();
    if (SpectatedPlayer == this)
    {
        return true;
    }

    return false;
}

// starts at line 2052
bool ADBDPlayer::TryInteractionType(EInputInteractionType interactionInputType, ADBDPlayer* requester)
{
    UInteractionDefinition* currentInteraction = nullptr;
    if (this->IsInteracting != 0)
    {
        currentInteraction = this->_interactionHandler->_currentInteraction;
    }

    ADBDPlayer* interactingPlayer = this->_interactingPlayer;
    if (interactingPlayer != nullptr)
    {
        if (IsValid(interactingPlayer) == true && interactingPlayer->IsActorBeingDestroyed() == false && IsValid(interactingPlayer) == true && interactingPlayer->IsValidImpl() == true)
        {
            return false;
        }
    }

    if (IsValid(currentInteraction) == true)
    {
        UInteractionDefinition* available = this->_interactionHandler->GetAvailableInteraction(interactionInputType);
        if (IsValid(available) == true)
        {
            if (available->CanOverrideInteraction(currentInteraction) == true)
            {
                return this->TryInteraction(available, requester, true);
            }
        }
        return false;
    }

    return this->_interactionHandler->TryFirstAvailableInteractionOfType(interactionInputType, requester);
}

// starts at line 2078
bool ADBDPlayer::TryInteraction(UInteractionDefinition* interaction, ADBDPlayer* requester, bool force)
{
    if (IsValid(interaction) == false)
    {
        return false;
    }

    ADBDPlayer* interactingPlayer = this->_interactingPlayer;
    if (interactingPlayer != nullptr)
    {
        if (IsValid(interactingPlayer) == true && interactingPlayer->IsActorBeingDestroyed() == false && IsValid(interactingPlayer) == true && interactingPlayer->IsValidImpl() == true)
        {
            return false;
        }
    }

    if (this->IsInteracting == 0 || force == true)
    {
        return this->_interactionHandler->TryInteraction(interaction, interaction->InteractionInputType, requester, force);
    }

    return false;
}

// starts at line 2097
void ADBDPlayer::InteractionInputPressed()
{
    this->TryInteractionType(EInputInteractionType::VE_Interact, this);
    this->_playerData->_interactionInputPressed = true;
    this->Server_SendInteractionInput(true);
}

// starts at line 2104
void ADBDPlayer::InteractionInputReleased()
{
    this->_playerData->_interactionInputPressed = false;
    this->Server_SendInteractionInput(false);
}

// starts at line 2110
void ADBDPlayer::FastInteractionInputPressed()
{
    if (this->TryInteractionType(EInputInteractionType::VE_FastInteract, this) == true)
    {
        this->_fastInteractInputPersistence.Stop();
    }
    else if (this->IsInteracting == false)
    {
        this->_fastInteractInputPersistence.Reset(this->GetNonPlayerSpecificTunableValue(TunableValues::FAST_INTERACT_INPUT_PERSISTENCE_TIME));
    }

    this->_playerData->_fastInteractionInputPressed = true;
    this->Server_SendFastInteractionInput(true);
}

// starts at line 2128
void ADBDPlayer::FastInteractionInputReleased()
{
    this->_playerData->_fastInteractionInputPressed = false;
    this->Server_SendFastInteractionInput(false);
}

// starts at line 2135
void ADBDPlayer::CrouchInputPressed()
{
    this->_crouchPressed = true;
    this->DBDCrouch();

    if (this->IsUsingAimItem() == true)
    {
        this->Server_SendItemUse(false);
    }
}

// starts at line 2146
void ADBDPlayer::CrouchInputReleased()
{
    this->_crouchPressed = false;
    this->DBDUnCrouch();
}

// starts at line 2152
bool ADBDPlayer::IsDashing() const
{
    const IPerkManagerOwnerInterface* PerkOwnerInterface = static_cast<const IPerkManagerOwnerInterface*>(this);

    if (IsValid(PerkOwnerInterface->GetPerkManager()) == true)
    {
        TArray<UGameplayModifierContainer*> CombinedEffects;
        PerkOwnerInterface->GetPerkManager()->GetAllEffects(CombinedEffects, EGameplayModifierSource::VE_All);

        for (int32 i = 0; i < CombinedEffects.Num(); i++)
        {
            UGameplayModifierContainer* Effect = CombinedEffects[i];
            if (IsValid(Effect) == true && Effect->HasFlag(EGameplayModifierFlag::VE_Dash) == true && Effect->m_bIsApplicable == true)
            {
                return true;
            }
        }
    }

    return false;
}

// starts at line 2157
void ADBDPlayer::Server_SendFastInteractionInput_Implementation(bool pressed)
{
    this->_playerData->_fastInteractionInputPressed = pressed;
}

// starts at line 2167
void ADBDPlayer::Server_SendInteractionInput_Implementation(bool pressed)
{
    if (pressed != false)
    {
        if (this->_interactionHandler->_requestedInteraction != nullptr)
        {
            this->_interactionHandler->InteractionPressDelegate.ExecuteIfBound();
        }
    }

    this->_playerData->_interactionInputPressed = pressed;
}

// starts at line 2181
void ADBDPlayer::SecondaryActionInputPressed()
{
    if (this->HasActiveSkillCheck() == true)
    {
        this->_interactionHandler->_skillCheck->OnSkillCheckInput();
    }
    else
    {
        this->Server_SendSecondaryActionPressed();
    }
}

// starts at line 2194
bool ADBDPlayer::HasInInventory(TSubclassOf<ACollectable> item)
{
    return this->Inventory.FindByPredicate([item](ACollectable* InItem)
    {
        return InItem->IsA(item) == true;
    }) != nullptr;
}

// starts at line 2202
void ADBDPlayer::UseInventoryItem()
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* item = this->Inventory[0];
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            TArray<UGameplayModifierContainer*> CombinedEffects;
            static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager()->GetAllEffects(CombinedEffects, EGameplayModifierSource::VE_All);

            bool bDoNotLoseItem = false;
            for (int32 i = 0; i < CombinedEffects.Num(); i++)
            {
                UGameplayModifierContainer* Effect = CombinedEffects[i];
                if (IsValid(Effect) == true && Effect->HasFlag(EGameplayModifierFlag::VE_DoNotLoseItemOnUse) == true && Effect->m_bIsApplicable == true)
                {
                    bDoNotLoseItem = true;
                    break;
                }
            }

            if (bDoNotLoseItem == false)
            {
                this->Inventory.RemoveAt(0);
                item->Use();
            }
            else
            {
                TArray<UItemAddon*> addons = item->GetItemAddons().FilterByPredicate([](UItemAddon* Addon)
                {
                    if (Addon->HasFlag(EGameplayModifierFlag::VE_DoNotLoseItemOnUse) == true)
                    {
                        return true;
                    }
                    return false;
                });

                for (int32 i = 0; i < addons.Num(); i++)
                {
                    item->Authority_RemoveItemAddon(addons[i]);
                }
            }
        }
    }
}

// starts at line 2227
void ADBDPlayer::AddToInventory(ACollectable* item)
{
    if (item != nullptr)
    {
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            if (this->Role == ROLE_Authority)
            {
                this->Multicast_AddToInventory(item);
            }
        }
    }
}

// starts at line 2235
void ADBDPlayer::Multicast_AddToInventory_Implementation(ACollectable* item)
{
    if (item != nullptr)
    {
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            this->Inventory.AddUnique(item);
            this->UpdateLoadoutFromInventory();
        }
    }
}

// starts at line 2244
void ADBDPlayer::AddPerk(UPerk* perk)
{
    if (perk != nullptr)
    {
        if (IsValid(perk) == true)
        {
            this->_perks.Add(perk);
        }
    }
}

// starts at line 2252
void ADBDPlayer::AddStatusEffect(UStatusEffect* statusEffect)
{
    if (statusEffect != nullptr)
    {
        if (IsValid(statusEffect) == true)
        {
            this->_statusEffects.Add(statusEffect);
        }
    }
}

// starts at line 2260
void ADBDPlayer::RemoveStatusEffect(UStatusEffect* statusEffect)
{
    if (statusEffect != nullptr)
    {
        if (IsValid(statusEffect) == true)
        {
            this->_statusEffects.RemoveSwap(statusEffect);
            statusEffect->DestroyComponent(false);
        }
    }
}

// starts at line 2269
bool ADBDPlayer::HasStatusEffect(FName statusEffectID) const
{
    for (int32 i = 0; i < this->_statusEffects.Num(); ++i)
    {
        UStatusEffect* statusEffect = this->_statusEffects[i];
        if (statusEffect->ID == statusEffectID)
        {
            return true;
        }
    }

    return false;
}

// starts at line 2274
void ADBDPlayer::RemoveFromInventory(ACollectable* item)
{
    if (item != nullptr)
    {
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            if (this->Role == ROLE_Authority)
            {
                this->Multicast_RemoveFromInventory(item);
            }
        }
    }
}

// starts at line 2283
void ADBDPlayer::Multicast_RemoveFromInventory_Implementation(ACollectable* item)
{
    if (item != nullptr)
    {
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            if (item->IsInUse == true && this->Inventory.Num() > 0)
            {
                if (this->Inventory[0] != nullptr && this->Inventory[0]->IsEquipped() == true)
                {
                    this->Inventory[0]->UseReleased();
                }
            }

            this->Inventory.RemoveSingle(item);
            this->UpdateLoadoutFromInventory();
        }
    }
}

// starts at line 2297
void ADBDPlayer::ClearAndDestroyInventory()
{
    if (this->Role == ROLE_Authority)
    {
        this->Multicast_ClearAndDestroyInventory();
    }
}

// starts at line 2306
void ADBDPlayer::Multicast_ClearAndDestroyInventory_Implementation()
{
    for (ACollectable* Item : this->Inventory)
    {
        Item->Destroy(false, true);
    }

    this->Inventory.Empty();
    this->UpdateLoadoutFromInventory();
}

// starts at line 2318
void ADBDPlayer::Collect(ACollectable* item)
{
    if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
    {
        if (this->Role == ROLE_Authority)
        {
            if (this->Inventory.Num() > 0)
            {
                if (item->ItemID != BEARTRAP_ID || this->ArePlayersHandsFullOfBearTraps() == true)
                {
                    FVector DropLocation = item->_lastValidGroundAnchorPosition;
                    FRotator DropRotation = FRotator::ZeroRotator;

                    ACollectable* ItemToDrop = nullptr;
                    if (this->Inventory.Num() > 0)
                    {
                        ItemToDrop = this->Inventory[0];
                    }

                    this->Drop(ItemToDrop, DropLocation, DropRotation, false, false);
                }
            }

            item->Authority_Collected(this);
            this->AddToInventory(item);

            ACollectable* PrimaryItem = nullptr;
            if (this->Inventory.Num() > 0)
            {
                PrimaryItem = this->Inventory[0];
            }

            if (item != PrimaryItem)
            {
                item->Store();
            }
        }
    }
}

// starts at line 2340
void ADBDPlayer::Drop(ACollectable* item, const FVector& location, const FRotator& rotation, bool onDeath, bool adjustToGround)
{
    if (item != nullptr)
    {
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            if (this->Role == ROLE_Authority)
            {
                if (item->Authority_TryConsumeAddonDropProtection(onDeath) == false)
                {
                    item->Authority_Dropped(location, rotation, this, adjustToGround);
                    this->RemoveFromInventory(item);
                }
            }
        }
    }
}

// starts at line 2349
void ADBDPlayer::StartDrop(ACollectable* item)
{
    if (item != nullptr)
    {
        if (this->Role == ROLE_Authority)
        {
            item->Authority_StartDrop();
        }
    }
}

// starts at line 2357
void ADBDPlayer::TryDropCurrentItemOnDeath(const FVector& location, const FRotator& rotation)
{
    if (this->Role == ROLE_Authority)
    {
        if (this->Inventory.Num() > 0)
        {
            ACollectable* CurrentItem = this->Inventory[0];
            if (IsValid(CurrentItem) == true && CurrentItem->IsActorBeingDestroyed() == false && IsValid(CurrentItem) == true)
            {
                this->Drop(CurrentItem, location, rotation, true, true);
            }
        }
    }
    else
    {
        if (this->Inventory.Num() > 0)
        {
            ACollectable* CurrentItem = this->Inventory[0];
            if (IsValid(CurrentItem) == true && CurrentItem->IsActorBeingDestroyed() == false && IsValid(CurrentItem) == true)
            {
                this->Server_Drop(CurrentItem, location, rotation, true);
            }
        }
    }
}

// starts at line 2375
void ADBDPlayer::Server_Drop_Implementation(ACollectable* item, const FVector& location, const FRotator& rotation, bool onDeath)
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* ItemToDrop = this->Inventory[0];
        if (ItemToDrop != nullptr)
        {
            if (IsValid(ItemToDrop) == true && ItemToDrop->IsActorBeingDestroyed() == false && IsValid(ItemToDrop) == true)
            {
                this->Drop(ItemToDrop, location, rotation, onDeath, true);
            }
        }
    }
}

// starts at line 2393
void ADBDPlayer::Server_SendSecondaryActionPressed_Implementation()
{
    if (this->_interactionHandler->_requestedInteraction != nullptr)
    {
        this->_interactionHandler->SecondaryActionInteractionPressDelegate.ExecuteIfBound();
    }
}

// starts at line 2406
void ADBDPlayer::ClientCheatGhost()
{
    if (this->CharacterMovement != nullptr)
    {
        this->Server_Ghost(this->CharacterMovement->bCheatFlying == 0);
    }
}

// starts at line 2415
void ADBDPlayer::Server_Ghost_Implementation(bool ghost)
{
    this->Multicast_Ghost_Implementation(ghost);
    this->Multicast_Ghost(ghost);
}

// starts at line 2425
void ADBDPlayer::Multicast_Ghost_Implementation(bool ghost)
{
    this->SetActorEnableCollision(!ghost);

    if (this->CharacterMovement != nullptr)
    {
        this->CharacterMovement->bCheatFlying = ghost;
        this->CharacterMovement->SetMovementMode(ghost ? MOVE_Flying : MOVE_Walking, 0);
    }
}

// starts at line 2439
bool ADBDPlayer::TryFireScoreEvent(EDBDScoreTypes scoreType, float percentToAward, bool redirectToGameEventSystem)
{
    ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (this->Role == ROLE_Authority)
    {
        if (dbdPlayerState != nullptr)
        {
            if (IsValid(dbdPlayerState) == true && dbdPlayerState->IsActorBeingDestroyed() == false && IsValid(dbdPlayerState) == true)
            {
                dbdPlayerState->FireScoreEvent(scoreType, percentToAward, redirectToGameEventSystem);
                return true;
            }
        }
    }

    return false;
}

// starts at line 2450
bool ADBDPlayer::Authority_TryForceEndOngoingScoreEvent(EDBDScoreTypes scoreType)
{
    ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (this->Role == ROLE_Authority)
    {
        if (dbdPlayerState != nullptr)
        {
            if (IsValid(dbdPlayerState) == true && dbdPlayerState->IsActorBeingDestroyed() == false && IsValid(dbdPlayerState) == true)
            {
                dbdPlayerState->Authority_ForceEndOngoingScoreEvent(scoreType);
                return true;
            }
        }
    }

    return false;
}

// starts at line 2461
bool ADBDPlayer::Authority_TryForceCancelOngoingScoreEvent(EDBDScoreTypes scoreType)
{
    ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (this->Role == ROLE_Authority && dbdPlayerState != nullptr && IsValid(dbdPlayerState) == true && dbdPlayerState->IsActorBeingDestroyed() == false && IsValid(dbdPlayerState) == true)
    {
        dbdPlayerState->_ongoingScoreEvents.RemoveAll([scoreType](const FOngoingScoreData& scoreData)
        {
            return scoreData.ScoreType == scoreType;
        });

        return true;
    }

    return false;
}

// starts at line 2472
UPlayerInteractionHandler* ADBDPlayer::GetPlayerInteractionHandler() const
{
    return this->_interactionHandler;
}

// starts at line 2477
UPerkManager* ADBDPlayer::GetPerkManager() const
{
    return this->_perkManager;
}

// starts at line 2482
bool ADBDPlayer::HasAnimMontageEnded() const
{
    return this->MontageEndEvent->_events.Num() > 0;
}

// starts at line 2487
bool ADBDPlayer::HasInteractionCancelledEvent() const
{
    return this->InteractionCancelledEvent->_events.Num() > 0;
}

// starts at line 2492
EAttackType ADBDPlayer::GetAttackMontageEvent() const
{
    TArray<EAttackType> attackEvents;

    if (this->AttackMontageEvent->_eventBuffer.Num() > 0)
    {
        attackEvents = this->AttackMontageEvent->_eventBuffer;
        this->AttackMontageEvent->_eventBuffer.Empty();
        return attackEvents[0];
    }

    return EAttackType::VE_None;
}

// starts at line 2503
EInteractionAnimation ADBDPlayer::GetCurrentInteractionAnimation() const
{
    return this->_interactionAnimation;
}

// starts at line 2508
UInteractionDefinition* ADBDPlayer::GetCurrentInteraction() const
{
    if (IsValid(this->_interactionHandler) == true)
    {
        return this->_interactionHandler->_currentInteraction;
    }

    return nullptr;
}

// starts at line 2517
void ADBDPlayer::SetCurrentInteractionAnimation(EInteractionAnimation anim)
{
    this->_interactionAnimation = anim;
}

// starts at line 2522
void ADBDPlayer::OnCurrentMontageComplete(UAnimMontage* MontageAsset, bool interrupted)
{
    this->OnMontageEndDelegate.ExecuteIfBound(MontageAsset, interrupted);
    this->MontageEndEvent->Send(true);
}

// starts at line 2528
void ADBDPlayer::OnCurrentMontageBlendingOut(UAnimMontage* MontageAsset, bool interrupted)
{
    this->OnMontageBlendingOutDelegate.ExecuteIfBound(MontageAsset, interrupted);
}

// starts at line 2533
void ADBDPlayer::DebugPrint(const FString& InString) const
{
    UE_LOG(Interaction, Verbose, TEXT("___ %s ____ "), *InString);
}

// starts at line 2538
bool ADBDPlayer::IsStrafing() const
{
    if (this->CharacterMovement != nullptr)
    {
        UDBDCharacterMovementComponent* DBDMovement = Cast<UDBDCharacterMovementComponent>(this->CharacterMovement);
        if (DBDMovement->_allowNavigation == true && this->IsUsingStrafeItem() == true)
        {
            return true;
        }
    }

    return false;
}

// starts at line 2543
bool ADBDPlayer::IsUsingStrafeItem() const
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* item = this->Inventory[0];
        if (IsValid(item) == true && item->IsActorBeingDestroyed() == false && IsValid(item) == true)
        {
            if (item->StrafeOnUse == true && item->IsInUse == true)
            {
                return true;
            }
        }
    }

    return false;
}

// starts at line 2553
void ADBDPlayer::UpdateStrafeCamera(float DeltaSeconds)
{
    USpringArmComponent* CameraBoom = this->CameraBoom;
    if (IsValid(CameraBoom) == false)
    {
        return;
    }

    if (this->_strafeOffsetUpdateAlpha <= 0.0f)
    {
        CameraBoom->SocketOffset = this->_targetStrafeOffset;
    }
    else
    {
        float CurrentFraction = this->_strafeOffsetUpdateAlpha / this->kStrafeOffsetUpdateDuration;
        float Progress = 1.0f - CurrentFraction;
        float EasedAlpha = 0.0f;
        float ScaledProgress = Progress * 2.0f;

        if (ScaledProgress < 1.0f)
        {
            EasedAlpha = 0.5f * powf(ScaledProgress, 2.0f);
        }
        else
        {
            float InvProgress = 1.0f - (ScaledProgress - 1.0f);
            EasedAlpha = 0.5f * ((1.0f - powf(InvProgress, 2.0f)) + 1.0f);
        }

        FVector NewSocketOffset;
        NewSocketOffset.X = FMath::Lerp(this->_startStrafeOffset.X, this->_targetStrafeOffset.X, EasedAlpha);
        NewSocketOffset.Y = FMath::Lerp(this->_startStrafeOffset.Y, this->_targetStrafeOffset.Y, EasedAlpha);
        NewSocketOffset.Z = FMath::Lerp(this->_startStrafeOffset.Z, this->_targetStrafeOffset.Z, EasedAlpha);

        CameraBoom->SocketOffset = NewSocketOffset;
        this->_strafeOffsetUpdateAlpha = FMath::Max(this->_strafeOffsetUpdateAlpha - DeltaSeconds, 0.0f);
    }
}

// starts at line 2574
bool ADBDPlayer::CheckTransitionInteraction()
{
    UPlayerInteractionHandler* InteractionHandler = this->_interactionHandler;

    if (InteractionHandler->_hasInteractionRequest == true)
    {
        UInteractionDefinition* RequestedInteraction = InteractionHandler->_requestedInteraction;
        if (IsValid(RequestedInteraction) == true)
        {
            return RequestedInteraction->IsInteractionPossible(this, InteractionHandler->_requestedInteractionType, true);
        }
    }

    return false;
}

// starts at line 2592
bool ADBDPlayer::CheckTransitionInterrupting() const
{
    UPlayerInteractionHandler* InteractionHandler = this->_interactionHandler;

    if (InteractionHandler->_hasInterruptionRequest == true)
    {
        UInterruptionDefinition* RequestedInterruption = InteractionHandler->_requestedInterruptionDefinition;
        if (IsValid(RequestedInterruption) == true)
        {
            return true;
        }
    }

    return false;
}

// starts at line 2601
bool ADBDPlayer::CheckTransitionAttack(EAttackType attackType) const
{
    PollableEvent<EAttackType>* EventPtr = this->AttackEvent.Get();

    if (EventPtr->_events.Num() <= 0)
    {
        return false;
    }

    if (EventPtr->_events[0] == attackType)
    {
        return true;
    }

    return false;
}

// starts at line 2612
bool ADBDPlayer::CheckTransitionBlink() const
{
    PollableEvent<bool>* EventPtr = this->BlinkEvent.Get();

    if (EventPtr->_events.Num() <= 0)
    {
        return false;
    }

    return EventPtr->_events[0];
}

// starts at line 2623
void ADBDPlayer::SetPawnAuthoritativeMovement(bool enabled)
{
    UE_LOG(AuthoritativeMovement, Log, TEXT("%s AuthoritativeMovement set to %s"), *this->GetName(), dbd::ToTCHAR(enabled));
    this->SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag::INTERACTION, enabled);
}

// starts at line 2630
void ADBDPlayer::SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag flagIndex, bool enabled)
{
    int32 flagMask = 1 << (int32)flagIndex;

    if (enabled == false)
    {
        this->_authoritativeMovementFlags._flags &= ~flagMask;
    }
    else
    {
        this->_authoritativeMovementFlags._flags |= flagMask;
    }

    for (int32 i = 0; i < 5; i++)
    {
        if (UE_LOG_ACTIVE(AuthoritativeMovement, Verbose))
        {
            bool bIsSet = (this->_authoritativeMovementFlags._flags & (1 << i)) != 0;
            UE_LOG(AuthoritativeMovement, Verbose, TEXT("[%s] %s set to %s"),
                *this->GetName(),
                *Enum::ToString((EAuthoritativeMovementFlag)i),
                dbd::ToTCHAR(bIsSet));
        }
    }

    this->_authoritativeMovementComponent->SetEnabled(this->_authoritativeMovementFlags._flags != 0);

    ECollisionResponse newResponse = this->GetPawnCollisionChannel();
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_Pawn, newResponse);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel3, newResponse);
}

// starts at line 2653
void ADBDPlayer::OnInteractionZoneOverlap(UInteractionDefinition* interactionDef, bool overlapping)
{
    if (this->IsLocallyControlled() == true)
    {
        if (overlapping == false)
        {
            this->_interactionHandler->RemoveInteraction(interactionDef);
        }
        else
        {
            this->_interactionHandler->AddInteraction(interactionDef);
        }
    }

    this->OnInteractionZoneOverlapDelegate.ExecuteIfBound(interactionDef, overlapping);
}

// starts at line 2670
UCustomizedSkeletalMesh* ADBDPlayer::GetCustomizedSkeletalMesh_Implementation()
{
    return nullptr;
}

// starts at line 2675
void ADBDPlayer::SetGuidingPlayer(ADBDPlayer* guidingPlayer)
{
    this->_guidingPlayer = guidingPlayer;

    if (UE_LOG_ACTIVE(Interaction, Log))
    {
        UE_LOG(Interaction, Log, TEXT("[%s] SetGuidingPlayer [%s]"),
            *this->GetName(),
            (IsValid(guidingPlayer) == true && guidingPlayer->IsActorBeingDestroyed() == false && IsValid(guidingPlayer) == true && guidingPlayer->IsValidImpl() == true)
                ? *this->_guidingPlayer->GetName()
                : TEXT("Null"));
    }
}

// starts at line 2681
ADBDPlayer* ADBDPlayer::GetGuidingPlayer() const
{
    return this->_guidingPlayer;
}

// starts at line 2686
float ADBDPlayer::GetPercentMovementSpeed() const
{
    float maxSpeed = this->GetMaximumMovementSpeed();

    if (this->_inParadise)
    {
        return 1.0f;
    }

    if (maxSpeed > 0.0f)
    {
        return this->GetVelocity().Size2D() / maxSpeed;
    }

    return 0.0f;
}

// starts at line 2702
bool ADBDPlayer::GetIsBeyondCrouchWalkSpeed() const
{
    return this->GetPercentMovementSpeed() > 0.2f;
}

// starts at line 2707
bool ADBDPlayer::ShouldFall() const
{
    FCollisionShape CollisionHitShape = this->CapsuleComponent->GetCollisionShape();
    FVector collisionStart = this->GetActorLocation();
    FVector collisionEnd = collisionStart - (this->GetActorUpVector() * this->MinFallHeight);

    FCollisionQueryParams CollisionParams;
    CollisionParams.AddIgnoredActor(this);

    FHitResult OutHit;

    return !this->GetWorld()->SweepSingleByChannel(
        OutHit,
        collisionStart,
        collisionEnd,
        this->GetActorQuat(),
        ECollisionChannel::ECC_GameTraceChannel18,
        CollisionHitShape,
        CollisionParams,
        FCollisionResponseParams::DefaultResponseParam
    );
}

// starts at line 2742
FRotator ADBDPlayer::GetPlayerDirection() const
{
    return this->RootComponent->GetComponentRotation();
}

// starts at line 2746
void ADBDPlayer::SetPlayerDirection(FRotator rotation)
{
    this->SetActorRotation(rotation, ETeleportType::None);

    if (this->bUseControllerRotationYaw)
    {
        if (IsValid(this->GetPlayerController()) == true && this->GetPlayerController()->IsActorBeingDestroyed() == false && IsValid(this->GetPlayerController()) == true)
        {
            FRotator controlRotation = this->GetPlayerController()->GetControlRotation();
            controlRotation.Yaw = rotation.Yaw;
            this->GetPlayerController()->SetControlRotation(controlRotation);
        }
    }
}

// starts at line 2760
void ADBDPlayer::UpdatePlayerCamera()
{
    if (this->IsLocallyControlled() == false)
    {
        this->_cachedPlayerCamera.Reset();
        return;
    }

    int32 SizeX;
    int32 SizeY;
    this->GetPlayerController()->GetViewportSize(SizeX, SizeY);

    if ((float)SizeX / (float)SizeY != this->_screenAspectRatio)
    {
        this->Server_UpdateScreenAspectRatio((float)SizeX / (float)SizeY);
    }

    TInlineComponentArray<UCameraComponent*> Cameras;
    this->GetComponents(Cameras);

    for (UCameraComponent* CameraComponent : Cameras)
    {
        if (CameraComponent != nullptr && CameraComponent->bIsActive == true)
        {
            this->_cachedPlayerCamera = CameraComponent;
            return;
        }
    }

    this->_cachedPlayerCamera.Reset();
}

// starts at line 2785
UCameraComponent* ADBDPlayer::GetPlayerCamera() const
{
    return this->_cachedPlayerCamera.Get();
}

// starts at line 2790
void ADBDPlayer::Server_UpdateScreenAspectRatio_Implementation(const float value)
{
    this->_screenAspectRatio = value;
}

// starts at line 2800
float ADBDPlayer::GetCameraAspectRatio() const
{
    return this->_screenAspectRatio;
}

// starts at line 2805
void ADBDPlayer::SetMontageMode(bool montageMode)
{
    this->_isMontageMode = montageMode;
}

// starts at line 2820
bool ADBDPlayer::CanAuthoritativePush() const
{
    return (this->_authoritativeMovementFlags._flags & 0x0F) != 0;
}

// starts at line 2827
bool ADBDPlayer::CanBeAuthoritativePushed() const
{
    return (this->_authoritativeMovementFlags._flags == 0)
        && (this->GetPawnCollisionChannel() == ECR_Block)
        && (this->IsInteracting == false)
        && (this->IsSnapping() == false)
        && (this->_isInterrupting == false);
}

// starts at line 2832
void ADBDPlayer::ClampPitch()
{
    if (this->IsLocallyControlled() == false)
    {
        return;
    }

    if (this->Controller == nullptr)
    {
        return;
    }

    FRotator controlRotation = this->Controller->GetControlRotation();
    float clampedPitch = FMath::ClampAngle(controlRotation.Pitch, this->PitchLimitLower, this->PitchLimitUpper);
    controlRotation.Pitch = clampedPitch;
    this->Controller->SetControlRotation(controlRotation);
}

// starts at line 2849
FAnimData& ADBDPlayer::GetAnimData()
{
    return this->_animData;
}

// starts at line 2854
void ADBDPlayer::Server_TeleportTo_Implementation(const FVector& DestLocation, const FRotator& DestRotation, bool bIsATest, bool bNoCheck)
{
    this->TeleportTo(DestLocation, DestRotation, bIsATest, bNoCheck);
}

void ADBDPlayer::OnLocallyObservedChanged_Implementation(bool IsLocallyObserved)
{
}

// starts at line 2864
void ADBDPlayer::SetCapsuleSize(float NewRadius, float NewHalfHeight, bool bUpdateOverlaps)
{
    NewHalfHeight = FMath::Max(NewHalfHeight, NewRadius);

    float previousHalfHeight = this->CapsuleComponent->GetUnscaledCapsuleHalfHeight();
    float halfHeightAdjust = this->GetClass()->GetDefaultObject<ADBDPlayer>()->CapsuleComponent->GetUnscaledCapsuleHalfHeight() - NewHalfHeight;

    this->RecalculateBaseEyeHeight();

    if (this->Mesh != nullptr)
    {
        halfHeightAdjust += this->GetClass()->GetDefaultObject<ADBDPlayer>()->Mesh->RelativeLocation.Z;
        this->Mesh->RelativeLocation.Z = halfHeightAdjust;
        this->BaseTranslationOffset.Z = this->Mesh->RelativeLocation.Z;
    }

    this->CapsuleComponent->SetCapsuleSize(NewRadius, NewHalfHeight, bUpdateOverlaps);

    FVector newLocation = this->GetActorLocation();
    newLocation.Z -= (previousHalfHeight - NewHalfHeight);
    this->SetActorLocation(newLocation, false, nullptr, ETeleportType::None);
}

// starts at line 2951
void ADBDPlayer::ResetCapsuleSize()
{
    if (this->_updateCapsuleSize != false)
    {
        ADBDPlayer* DefaultObject = this->GetClass()->GetDefaultObject<ADBDPlayer>();
        this->SetCapsuleSize(DefaultObject->CapsuleComponent->GetUnscaledCapsuleRadius(), DefaultObject->CapsuleComponent->GetUnscaledCapsuleHalfHeight(), true);
    }
}

// starts at line 2960
FVector ADBDPlayer::GetVelocity() const
{
    return Super::GetVelocity();
}

// starts at line 2980
FVector ADBDPlayer::GetFeetPosition() const
{
    return this->GetActorLocation() - FVector::UpVector * (this->CapsuleComponent->CapsuleHalfHeight * FMath::Min(FMath::Abs(this->CapsuleComponent->GetComponentScale().X), FMath::Min(FMath::Abs(this->CapsuleComponent->GetComponentScale().Y), FMath::Abs(this->CapsuleComponent->GetComponentScale().Z))));
}

// starts at line 2985
FVector ADBDPlayer::GetFeetPositionAtTargetLocation(FVector location) const
{
    return location - FVector::UpVector * (this->CapsuleComponent->CapsuleHalfHeight * FMath::Min(FMath::Abs(this->CapsuleComponent->GetComponentScale().X), FMath::Min(FMath::Abs(this->CapsuleComponent->GetComponentScale().Y), FMath::Abs(this->CapsuleComponent->GetComponentScale().Z))));
}

// starts at line 2990
FVector ADBDPlayer::GetMeshFeetPosition() const
{
    FVector Result = this->GetMesh()->GetComponentLocation();
    FVector CapsuleFeetPos = this->GetFeetPosition();
    Result.Z = CapsuleFeetPos.Z;
    return Result;
}

// starts at line 2997
void ADBDPlayer::ToggleInvertLookUpAxis()
{
    this->_invertLookUpAxis = !this->_invertLookUpAxis;
}

// starts at line 3003
void ADBDPlayer::SetInvertLookUpAxis(bool invert)
{
    this->_invertLookUpAxis = invert;
}

// starts at line 3041
UInterruptionDefinition* ADBDPlayer::FindPossibleInterruption(const ADBDPlayer* interruptor) const
{
    if (IsValid(this->_interactionHandler->_currentInteraction) == true && IsValid(this->_interactionHandler->_currentInteraction->GetInteractor()) == true && IsValid(this->_interactionHandler->_currentInteraction) == true)
    {
        return this->_interactionHandler->_currentInteraction->FindPossibleInterruption(interruptor, this);
    }

    return nullptr;
}

// starts at line 3051
bool ADBDPlayer::RequestInterruption(ADBDPlayer* OtherParty)
{
    // Delegate the interruption request to the player's interaction handler component.
    // The pseudo-code maps the call UPlayerInteractionHandler::TryInterruption(this->_interactionHandler, otherParty) 
    // to a member function call on the _interactionHandler instance.
    return this->_interactionHandler->TryInterruption(OtherParty);
}

// starts at line 3056
void ADBDPlayer::SetInParadise(bool inParadise)
{
    this->_inParadise = inParadise;
}

// starts at line 3061
bool ADBDPlayer::IsIncapacitated() const
{
    return this->_inParadise;
}

// starts at line 3066
void ADBDPlayer::Server_SetEnableCapsuleDynamicResize_Implementation(bool enabled)
{
    // If dynamic resizing is being disabled, immediately reset the capsule to its default size.
    if (enabled == false)
    {
        this->ResetCapsuleSize();
    }

    // Update the state flag (offset 0xE10 in the disassembly)
    this->_updateCapsuleSize = enabled;

    // Propagate the change to all clients via a multicast RPC
    this->Multicast_SetEnableCapsuleDynamicResize(enabled);
}

// starts at line 3077
void ADBDPlayer::Server_SetSlasherAutoAttackOnCamperInteractFrameDelay_Implementation(int frames)
{
    this->_framesForSlasherAutoAttackOnCamperInteract = frames;
}

// starts at line 3088
void ADBDPlayer::Multicast_SetEnableCapsuleDynamicResize_Implementation(bool enabled)
{
    // Check if dynamic resizing is being enabled or disabled.
    if (enabled == true)
    {
        // Set the flag at offset 0xE10 to true to allow dynamic updates.
        this->_updateCapsuleSize = enabled;
    }
    else
    {
        // If disabling, first reset the capsule size to its default configuration.
        this->ResetCapsuleSize();

        // Set the flag at offset 0xE10 to false to stop dynamic updates.
        this->_updateCapsuleSize = enabled;
    }
}

// starts at line 3107
void ADBDPlayer::AttachInteractor(UInteractor* interactor)
{
    // Assign the provided interactor to the interaction handler's weak pointer.
    // The C++ assignment operator directly compiles into FWeakObjectPtr::operator=.
    this->_interactionHandler->_attachedInteractor = interactor;
}

// starts at line 3112
void ADBDPlayer::DetachInteractor()
{
    this->_interactionHandler->_attachedInteractor = nullptr;
}

// starts at line 3117
bool ADBDPlayer::IsValidImpl() const
{
    if (IsValid(this->_interactionHandler) == false)
    {
        return false;
    }

    if (IsValid(this->_playerData) == false)
    {
        return false;
    }

    if (IsValid(this->GetMovementComponent()) == false)
    {
        return false;
    }

    if (IsValid(this->Mesh) == false)
    {
        return false;
    }

    if (IsValid(this->Mesh->GetAnimInstance()) == false)
    {
        return false;
    }

    return true;
}

// starts at line 3126
bool ADBDPlayer::CanCrouch()
{
    // Call the virtual function located at VTable offset 0x1028.
    // Based on previous contexts and the pseudo-code, this is the 'CanCrouchGameSpecific' check.
    // This handles logic like "Are we dashing?" or "Are we in an interaction that forbids crouching?".
    if (this->CanCrouchGameSpecific() == false)
    {
        return false;
    }

    // Call the parent class implementation.
    // The disassembly explicitly calls ACharacter::CanCrouch.
    // This handles standard engine checks (e.g., not swimming, not flying, RootComponent valid).
    if (Super::CanCrouch() == false)
    {
        return false;
    }

    // If both checks pass, the player is allowed to crouch.
    return true;
}

// starts at line 3131
bool ADBDPlayer::CanCrouchGameSpecific()
{
    if (this->IsInteracting != false)
    {
        if (IsValid(this->_interactionHandler) == false)
        {
            return false;
        }

        if (IsValid(this->_interactionHandler->_currentInteraction) == false)
        {
            return false;
        }

        if (IsValid(this->_interactionHandler) == false)
        {
            return false;
        }

        if (this->_interactionHandler->_currentInteraction->CanCrouch == false)
        {
            return false;
        }
    }

    if (this->IsDashing() != false)
    {
        return false;
    }

    return true;
}

// starts at line 3136
void ADBDPlayer::DBDCrouch()
{
    // Check the 'bIsCrouched' bit-flag at offset 0x48C.
    // The disassembly tests the first bit. If it is already set (1), the player is already crouched, 
    // so we jump to the end (loc_140374E4F) and do nothing.
    if ((this->bIsCrouched & 1) == 0)
    {
        // Check if the game-specific logic allows crouching.
        // Calls virtual function at offset 0x1028 (CanCrouchGameSpecific).
        if (this->CanCrouchGameSpecific())
        {
            // Check if the parent Character class logic allows crouching.
            // Calls ACharacter::CanCrouch.
            if (Super::CanCrouch())
            {
                // Execute the actual crouch logic.
                // Calls the virtual function at offset 0x798, which corresponds to ACharacter::Crouch(bool bClientSimulation).
                // The disassembly passes 0 (false) for the bClientSimulation argument.
                this->Crouch(false);
            }
        }
    }
}

// starts at line 3144
void ADBDPlayer::DBDUnCrouch()
{
    // Check the 'bIsCrouched' bit-flag at offset 0x48C (Bit 1).
    // If the bit is 0 (jz), the player is not currently crouched, so we do nothing and return.
    if ((this->bIsCrouched & 1) != 0)
    {
        // Execute the standard UnCrouch logic.
        // The disassembly jumps to the virtual function at offset 0x7A0.
        // In ACharacter, UnCrouch(bool bClientSimulation) usually follows Crouch(bool bClientSimulation) in the VTable.
        // The argument passed in EDX is 0 (false).
        this->UnCrouch(false);
    }
}

// starts at line 3152
bool ADBDPlayer::IsCrouching() const
{
    return (this->bIsCrouched & 1) != 0;
}

// starts at line 3162
bool ADBDPlayer::IsUnintentionallyIncapacitated() const
{
    // Call the virtual function IsIncapacitated()
    return this->IsIncapacitated();
}

// starts at line 3167
void ADBDPlayer::SwitchToGamepadControlsFromAxis(float Val)
{
    // Only switch if the input value is positive (indicating active usage)
    // and if the player is not already using gamepad controls (Offset 0xD20).
    if (Val > 0.0f && !this->_isUsingGamepad)
    {
        // Update the state to indicate a Gamepad is being used.
        this->_isUsingGamepad = true;

        // Broadcast the delegate to notify other systems of the input change.
        // Offset 0xD30 corresponds to the OnSwitchedInputControlsEvent delegate.
        // The parameter 'true' indicates switching TO gamepad.
        this->_onSwitchedInputControlsEvent.Broadcast(true);
    }
}

// starts at line 3175
void ADBDPlayer::SwitchToGamepadControls()
{
    // Check if the input method is currently set to something other than Gamepad (Offset 0xD20).
    if (!this->_isUsingGamepad)
    {
        // Update the state to indicate a Gamepad is being used.
        this->_isUsingGamepad = true;

        // Broadcast the delegate to notify other systems (e.g., UI prompts) of the input change.
        // Offset 0xD30 corresponds to the OnSwitchedInputControlsEvent multicast delegate.
        // The parameter 'true' indicates switching TO gamepad.
        this->_onSwitchedInputControlsEvent.Broadcast(true);
    }
}

// starts at line 3184
void ADBDPlayer::SwitchToKeyboardControls()
{
    // Check if the input method is currently set to Gamepad (Offset 0xD20).
    // If it is true, we need to switch it off.
    if (this->_isUsingGamepad)
    {
        // Update the state to indicate Gamepad is NOT being used (i.e., Keyboard/Mouse).
        this->_isUsingGamepad = false;

        // Broadcast the delegate to notify other systems of the input change.
        // Offset 0xD30 corresponds to the OnSwitchedInputControlsEvent delegate.
        // The parameter 'false' indicates switching AWAY from gamepad (to keyboard).
        this->_onSwitchedInputControlsEvent.Broadcast(false);
    }
}

// starts at line 3193
void ADBDPlayer::SetGroundFriction(float groundFriction)
{
    // Access the CharacterMovement component (Offset 0x3E8)
    if (this->CharacterMovement != nullptr)
    {
        // Update the ground friction property on the movement component.
        this->CharacterMovement->GroundFriction = groundFriction;
    }
}

// starts at line 3201
void ADBDPlayer::ResetGroundFriction()
{
    this->CharacterMovement->GroundFriction = this->_originalGroundFriction;
}

// starts at line 3206
bool ADBDPlayer::GetEnableServerPositionUpdates() const
{
    // Return the boolean flag. 
    // The disassembly ((&this->AActor + 0x7C) & 0x20) indicates this is a bitfield member.
    // It is likely the 6th bit in a pack of booleans at offset 0x7C (relative to AActor base).
    return this->bReplicateMovement;
}

// starts at line 3211
void ADBDPlayer::SetEnableServerPositionUpdates(bool Enable)
{
    if (this->CharacterMovement != nullptr)
    {
        if (this->bReplicateMovement != Enable)
        {
            this->CharacterMovement->ClearSavedMoves();
            this->ResetMeshRelativePosition();
        }

        if (this->Role == ROLE_Authority)
        {
            this->SetReplicateMovement(Enable);

            if (this->IsLocallyControlled() == false)
            {
                USkeletalMeshComponent* mesh = this->Mesh;
                if (IsValid(mesh) == true)
                {
                    mesh->bAutonomousTickPose = Enable;
                }
            }
        }
        else
        {
            this->bReplicateMovement = Enable;

            if (this->IsLocallyControlled() == false)
            {
                this->Role = Enable ? ROLE_SimulatedProxy : ROLE_AutonomousProxy;
                this->CharacterMovement->bIgnoreClientMovementErrorChecksAndCorrection = !Enable;
            }
        }
    }
}

// starts at line 3258
void ADBDPlayer::SetIgnoreActorCollision(AActor* ActorToIgnore, bool Ignore)
{
    if (Ignore)
    {
        if (IsValid(ActorToIgnore) == true && ActorToIgnore->IsActorBeingDestroyed() == false && IsValid(ActorToIgnore) == true)
        {
            this->MoveIgnoreActorAdd(ActorToIgnore);
            UE_LOG(AuthoritativeMovement, Log, TEXT(">>> MoveIgnoreActorAdd %s."), *ActorToIgnore->GetName());
        }
    }
    else
    {
        if (IsValid(ActorToIgnore) == true && ActorToIgnore->IsActorBeingDestroyed() == false && IsValid(ActorToIgnore) == true)
        {
            this->MoveIgnoreActorRemove(ActorToIgnore);
            UE_LOG(AuthoritativeMovement, Log, TEXT("<<< MoveIgnoreActorRemove %s."), *ActorToIgnore->GetName());
        }
    }
}

// starts at line 3278
bool ADBDPlayer::IsInteractionInputPressed(EInputInteractionType interactionType) const
{
    switch (interactionType)
    {
        case EInputInteractionType::VE_Interact:
        case EInputInteractionType::VE_ItemInteract:
        case EInputInteractionType::VE_ItemDrop:
            return this->_playerData->_interactionInputPressed;

        case EInputInteractionType::VE_AttackInteract:
            return this->_playerData->_attackInputPressed;

        case EInputInteractionType::VE_ItemUse:
            return this->_playerData->_useItemInputPressed;

        case EInputInteractionType::VE_InteractMash:
            return this->_interactInputMasher->IsMashing();

        case EInputInteractionType::VE_LeftRightMash:
            return this->_wiggleAxisFlickMasher->IsMashing();

        case EInputInteractionType::VE_FastInteract:
            return this->_playerData->_fastInteractionInputPressed;

        case EInputInteractionType::VE_Action:
            return this->_playerData->_actionInputPressed;

        default:
            return false;
    }
}

// starts at line 3304
void ADBDPlayer::TriggerAnimNotify(EAnimNotifyType animNotifyType)
{
    // The function handles specific animation notification types by broadcasting corresponding delegates.
    // Based on the assembly, it specifically looks for Enum values 1 and 2.

    // Case 1: Pickup (Mapped from Offset 0x8E0 usage in pseudocode)
    if (animNotifyType == EAnimNotifyType::VE_Pickup) 
    {
        // Check if the multicast delegate has any bound functions (InvocationList.Num() > 0).
        // Offset 0x8E8 represents the ArrayNum of the delegate's invocation list.
        if (this->OnAnimNotify_Pickup.IsBound())
        {
            // Broadcast the event, passing 'this' (the player) as the parameter.
            this->OnAnimNotify_Pickup.Broadcast(this);
        }
    }
    // Case 2: Release (Mapped from Offset 0x8F0 usage in pseudocode)
    else if (animNotifyType == EAnimNotifyType::VE_Release)
    {
        // Offset 0x8F8 represents the ArrayNum of this delegate.
        if (this->OnAnimNotify_Release.IsBound())
        {
            this->OnAnimNotify_Release.Broadcast(this);
        }
    }
}

// starts at line 3327
bool ADBDPlayer::HasItem() const
{
    return this->Inventory.Num() > 0;
}

// starts at line 3332
int32 ADBDPlayer::GetItemCount() const
{
    // Return the number of items currently in the inventory array
    // Corresponds to TArray::Num()
    return this->Inventory.Num();
}

// starts at line 3337
int32 ADBDPlayer::GetItemCountByID(FName itemID) const
{
    int32 count = 0;

    for (ACollectable* inventoryItem : this->Inventory)
    {
        if (IsValid(inventoryItem) == true && inventoryItem->IsActorBeingDestroyed() == false && IsValid(inventoryItem) == true && inventoryItem->ItemID == itemID)
        {
            count++;
        }
    }

    return count;
}

// starts at line 3350
bool ADBDPlayer::CanCollectExtraItem(ACollectable* item) const
{
    return item->ItemID == BEARTRAP_ID && this->ArePlayersHandsFullOfBearTraps() == false;
}

// starts at line 3362
bool ADBDPlayer::HasEquippedItem() const
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* item = this->Inventory[0];
        if (item != nullptr && item->IsEquipped() == true)
        {
            return true;
        }
    }

    return false;
}

// starts at line 3368
void ADBDPlayer::EquipItem()
{
    if (this->Role == ROLE_Authority && this->Inventory.Num() > 0 && this->Inventory[0] != nullptr)
    {
        this->Inventory[0]->Equip();
    }
}

// starts at line 3376
void ADBDPlayer::StoreItem()
{
    if (this->HasAuthority() && this->Inventory.Num() > 0 && this->Inventory[0] != nullptr)
    {
        this->Inventory[0]->Store();
    }
}

// starts at line 3384
void ADBDPlayer::SetAllowNavigation(bool enable)
{
    if (this->CharacterMovement != nullptr)
    {
        Cast<UDBDCharacterMovementComponent>(this->CharacterMovement)->_allowNavigation = enable;
    }
}

// starts at line 3392
bool ADBDPlayer::IsAllowedNavigation() const
{
    if (this->CharacterMovement != nullptr)
    {
        return Cast<UDBDCharacterMovementComponent>(this->CharacterMovement)->_allowNavigation;
    }

    return false;
}

// starts at line 3401
float ADBDPlayer::GetMaxSpeed() const
{
    if (this->CharacterMovement != nullptr)
    {
        return Cast<UDBDCharacterMovementComponent>(this->CharacterMovement)->GetMaxSpeed();
    }

    return 0.0f;
}

// starts at line 3410
bool ADBDPlayer::HasMoveInput() const
{
    if (IsValid(this->Controller) == true && this->Controller->IsActorBeingDestroyed() == false && IsValid(this->Controller) == true)
    {
        return Cast<ADBDPlayerController>(this->Controller)->_hasMoveInputThisFrame;
    }

    return false;
}

// starts at line 3419
FString ADBDPlayer::GetCharacterAudioSurfaceName() const
{
    // The function implementation delegates directly to getting the left foot's audio surface.
    // This implies the character's general audio surface is defined by where their left foot is standing.
    return this->GetLeftFootAudioSurfaceName();
}

// starts at line 3424
void ADBDPlayer::SetCharacterAudioSurfaceName(FString name)
{
    this->SetLeftFootAudioSurfaceName(name);
}

// starts at line 3429
FString ADBDPlayer::GetLeftFootAudioSurfaceName() const
{
    // Return the cached surface name string.
    // The assembly code performs a deep copy of the FString's internal TArray<TCHAR> data.
    // Offsets 0xFF0 (Data) and 0xFF8 (ArrayNum) correspond to the member variable _leftFootSurface.
    return this->_leftFootSurface;
}

// starts at line 3434
void ADBDPlayer::SetLeftFootAudioSurfaceName(FString name)
{
    // Assign the provided string to the left foot surface member (Offset 0xFF0).
    // The disassembly calls the assignment operator (TArray::operator=) to copy the data.
    // The memory management code at the end represents the destructor of the 'name' parameter (passed by value) cleaning up its allocation.
    this->_leftFootSurface = name;
}

// starts at line 3439
FString ADBDPlayer::GetRightFootAudioSurfaceName() const
{
    return this->_rightFootSurface;
}

// starts at line 3444
void ADBDPlayer::SetRightFootAudioSurfaceName(FString name)
{
    this->_rightFootSurface = name;
}

// starts at line 3476
void ADBDPlayer::OnPickupStart(ADBDPlayer* target)
{
    if (IsValid(target) == true && target->IsActorBeingDestroyed() == false && IsValid(target) == true && target->IsValidImpl() == true)
    {
        target->OnPickedupStart(this);
    }
}

// starts at line 3485
void ADBDPlayer::OnPickupEnd(ADBDPlayer* target)
{
    if (IsValid(target) == true && target->IsActorBeingDestroyed() == false && IsValid(target) == true && target->IsValidImpl() == true)
    {
        target->OnPickedupEnd(this);
    }
}

// starts at line 3503
void ADBDPlayer::Server_FailInterruption_Implementation(ADBDPlayer* interruptee)
{
    this->AuthorityFailInterruption(interruptee);
}

// starts at line 3552
bool ADBDPlayer::IsInMeathookZone() const
{
    if (IsValid(this->_meatHookZoneDetector) == true)
    {
        return this->_meatHookZoneDetector->_zones.Num() > 0;
    }
    return false;
}

// starts at line 3562
void ADBDPlayer::Client_SendCancelInteraction_Implementation()
{
    UE_LOG(Interaction, Log, TEXT("Client_SendCancelInteraction_Implementation"));
    this->InteractionCancelledEvent->Send(true);
}

// starts at line 3573
AInteractable* ADBDPlayer::GetInteractable() const
{
    return this->_interactable;
}

// starts at line 3581
FVector ADBDPlayer::GetBoneRelativeLocation(FName targetBone, FName relativeBone) const
{
    USkeletalMeshComponent* mesh = this->Mesh;

    if (IsValid(mesh) == true)
    {
        FVector locationTo = mesh->GetBoneLocation(targetBone, EBoneSpaces::WorldSpace);
        FVector locationFrom = mesh->GetBoneLocation(relativeBone, EBoneSpaces::WorldSpace);
        return locationTo - locationFrom;
    }

    return FVector::ZeroVector;
}

// starts at line 3595
FVector ADBDPlayer::GetBoneLocation(FName name, EBoneSpaces::Type space) const
{
    USkeletalMeshComponent* mesh = this->Mesh;

    if (IsValid(mesh) == true)
    {
        return mesh->GetBoneLocation(name, space);
    }

    return FVector::ZeroVector;
}

// starts at line 3605
void ADBDPlayer::SetWorldCollisionResponse(ECollisionResponse response)
{
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_WorldStatic, response);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, response);
}

// starts at line 3611
void ADBDPlayer::DisplayDebug(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{
    ACharacter::DisplayDebug(Canvas, DebugDisplay, YL, YPos);

    UWorld* World = this->GetWorld();
    if (World != nullptr)
    {
        for (TActorIterator<AActor> ActorItr(this->GetWorld()); ActorItr; ++ActorItr)
        {
            ADBDPlayer* character = Cast<ADBDPlayer>(*ActorItr);
            if (character != nullptr && character != this)
            {
                TInlineComponentArray<USkeletalMeshComponent*, 24> Components;
                character->GetComponents(Components, false);
                for (USkeletalMeshComponent* Component : Components)
                {
                    Component->DebugDrawBones(Canvas, true);
                }
            }
        }
    }
}

// starts at line 3639
bool ADBDPlayer::HasActiveSkillCheck() const
{
    if (IsValid(this->_interactionHandler) == true && IsValid(this->_interactionHandler->_skillCheck) == true && this->_interactionHandler->_skillCheck->_activated == true)
    {
        return true;
    }
    return false;
}

// starts at line 3644
void ADBDPlayer::DeactivateSkillChecks()
{
    if (IsValid(this->_interactionHandler) == true && IsValid(this->_interactionHandler) == true && IsValid(this->_interactionHandler->_skillCheck) == true && this->_interactionHandler->_skillCheck->_activated == true)
    {
        this->_interactionHandler->_skillCheck->DeactivateSkillCheck(0.25f);
    }
}

// starts at line 3664
void ADBDPlayer::AddDetectionZone(EDetectionZone detectionZoneID, UPrimitiveComponent* zone)
{
    // Add the provided detection zone component and its corresponding ID to the detection zone map
    // We use Emplace here to match the underlying TSet::Emplace operation seen in the disassembly
    this->_detectionZoneMap.Emplace(detectionZoneID, zone);
}

// starts at line 3669
UPrimitiveComponent* ADBDPlayer::GetDetectionZone(EDetectionZone detectionZoneID) const
{
    // Look up the requested detection zone in the internal map
    // The map is likely defined as TMap<EDetectionZone, UPrimitiveComponent*> _detectionZoneMap;
    // The disassembly contains the inlined logic of TMap::FindRef:
    // 1. Check if map is empty
    // 2. Hash the key (detectionZoneID)
    // 3. Traverse the linked list in the bucket
    // 4. Return the value if found, or nullptr
    
    return this->_detectionZoneMap.FindRef(detectionZoneID);
}

// starts at line 3679
void ADBDPlayer::SetAllDetectionZonesEnabled(bool enabled)
{
    for (int32 i = 0; i < 13; i++)
    {
        UPrimitiveComponent* shape = this->GetDetectionZone((EDetectionZone)i);
        if (IsValid(shape) == true)
        {
            if (shape->bGenerateOverlapEvents != enabled)
            {
                shape->bGenerateOverlapEvents = enabled;
                shape->UpdateOverlaps(nullptr, true, nullptr);
            }
        }
    }
}

// starts at line 3695
void ADBDPlayer::SetDetectionZoneEnabled(EDetectionZone detectionZoneID, bool enabled)
{
    UPrimitiveComponent* shape = this->GetDetectionZone(detectionZoneID);
    if (IsValid(shape) == true)
    {
        if (shape->bGenerateOverlapEvents != enabled)
        {
            shape->bGenerateOverlapEvents = enabled;
            shape->UpdateOverlaps(nullptr, true, nullptr);
        }
    }
}

// starts at line 3726
bool ADBDPlayer::HasLineOfSightToTarget(ADBDPlayer* target) const
{
    if (IsValid(target) == true && target->IsActorBeingDestroyed() == false && IsValid(target) == true && target->IsValidImpl() == true)
    {
        FVector camPos = this->Mesh->GetBoneLocation(FName("joint_Cam_01"), EBoneSpaces::WorldSpace);
        FVector targetPosition = target->Mesh->GetBoneLocation(FName("joint_TorsoC_01"), EBoneSpaces::WorldSpace);

        FCollisionObjectQueryParams CollisionObjectTypes;
        CollisionObjectTypes.ObjectTypesToQuery = 0x10000003;

        FCollisionQueryParams CollisionParams;

        TArray<FHitResult> OutHits;
        bool hasLineOfSight = true;
        bool hit = this->GetWorld()->LineTraceMultiByObjectType(OutHits, camPos, targetPosition, CollisionObjectTypes, CollisionParams);

        if (hit == true)
        {
            for (const FHitResult& Hit : OutHits)
            {
                UPrimitiveComponent* hitComponent = Hit.Component.Get();
                if (this->FilterAttackBlockers(target, hitComponent) == true)
                {
                    hasLineOfSight = false;
                }
            }
        }

        return hasLineOfSight;
    }

    return false;
}

// starts at line 3760
ADBDPlayer* ADBDPlayer::FindClosestSlashablePlayerInDetectionZone(EDetectionZone detectionZoneID) const
{
    UPrimitiveComponent* shape = this->GetDetectionZone(detectionZoneID);
    return this->FindClosestSlashablePlayerInShape(shape);
}

// starts at line 3766
ADBDPlayer* ADBDPlayer::FindClosestSlashablePlayerInShape(UPrimitiveComponent* shape) const
{
    ADBDPlayer* closestPlayerInShape = nullptr;

    if (IsValid(shape) == true)
    {
        float distanceOfClosestTarget = FLT_MAX;

        TArray<AActor*> overlappingActors;
        shape->GetOverlappingActors(overlappingActors, ADBDPlayer::StaticClass());

        TArray<UPrimitiveComponent*> overlappingComponents;
        shape->GetOverlappingComponents(overlappingComponents);

        for (UPrimitiveComponent* component : overlappingComponents)
        {
            if (component->ComponentHasTag(UDBDTags::SLASHABLE) == true)
            {
                ADBDPlayer* player = Cast<ADBDPlayer>(component->GetOwner());

                if (IsValid(player) == true &&
                    player->IsActorBeingDestroyed() == false &&
                    IsValid(player) == true &&
                    player->IsValidImpl() == true &&
                    player != this &&
                    this->CanSlash(player) == true)
                {
                    if (this->HasLineOfSightToTarget(player) == true)
                    {
                        ACamperPlayer* closestCamper = Cast<ACamperPlayer>(closestPlayerInShape);
                        bool unhookedPriorityCheck = Cast<ACamperPlayer>(closestPlayerInShape) == nullptr ||
                            IsValid(closestCamper) == false ||
                            closestCamper->IsActorBeingDestroyed() == true ||
                            IsValid(closestCamper) == false ||
                            closestCamper->IsValidImpl() == false ||
                            closestCamper->IsHooked() == true;

                        if (unhookedPriorityCheck == true ||
                            FVector::DistSquared(this->GetActorLocation(), player->GetActorLocation()) < distanceOfClosestTarget)
                        {
                            closestPlayerInShape = player;
                            distanceOfClosestTarget = FMath::Min(distanceOfClosestTarget, FVector::DistSquared(this->GetActorLocation(), player->GetActorLocation()));
                        }
                    }
                }
            }
        }
    }

    return closestPlayerInShape;
}

// starts at line 3816
bool ADBDPlayer::FilterAttackBlockers(const ADBDPlayer* target, UPrimitiveComponent* blocker) const
{
    if (blocker != nullptr && IsValid(blocker) == true)
    {
        ECollisionResponse response = blocker->GetCollisionResponseToChannel(ECC_Pawn);
        if (response == ECR_Block)
        {
            return this->IsBlockerValid(target, blocker);
        }
    }

    return false;
}

// starts at line 3830
bool ADBDPlayer::IsBlockerValid(const ADBDPlayer* target, UPrimitiveComponent* blocker) const
{
    bool result = true;

    if (IsValid(target) == true &&
        target->IsActorBeingDestroyed() == false &&
        IsValid(target) == true &&
        target->IsValidImpl() == true)
    {
        UPlayerInteractionHandler* interactionHandler = target->_interactionHandler;

        if (IsValid(interactionHandler) == true)
        {
            UInteractionDefinition* interactionDefinition = interactionHandler->_currentInteraction;

            if (IsValid(interactionDefinition) == true &&
                interactionDefinition->OwnerBlocksAttack == false &&
                IsValid(blocker->GetOwner()) == true &&
                blocker->GetOwner()->IsActorBeingDestroyed() == false &&
                IsValid(blocker->GetOwner()) == true)
            {
                for (UActorComponent* component : blocker->GetOwner()->OwnedComponents)
                {
                    if (component == interactionDefinition)
                    {
                        result = false;
                    }
                }
            }
        }
    }

    return result;
}

// starts at line 3858
bool ADBDPlayer::CanInteract()
{
    return this->IsInteracting == false &&
        (IsValid(this->_interactingPlayer) == false ||
         this->_interactingPlayer->IsActorBeingDestroyed() == true ||
         IsValid(this->_interactingPlayer) == false ||
         this->_interactingPlayer->IsValidImpl() == false);
}

// starts at line 3864
bool ADBDPlayer::HasGameEnded() const
{
    if (IsValid(this->GetWorld()) == true &&
        IsValid(Cast<ADBDGameState>(this->GetWorld()->GameState)) == true &&
        Cast<ADBDGameState>(this->GetWorld()->GameState)->IsActorBeingDestroyed() == false &&
        IsValid(Cast<ADBDGameState>(this->GetWorld()->GameState)) == true)
    {
        return Cast<ADBDGameState>(this->GetWorld()->GameState)->IsGameEnded;
    }

    return false;
}

// starts at line 3873
bool ADBDPlayer::CanAttack()
{
    return this->CanAttack_BP() == true && this->CanAttack_Internal() == true;
}

// starts at line 3917
void ADBDPlayer::Authority_OnSlashed(ADBDPlayer* attacker)
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        if (this->IsInteracting == true)
        {
            UInteractionDefinition* interactionDef = this->_interactionHandler->_currentInteraction;

            if (IsValid(interactionDef) == true)
            {
                if (interactionDef->CancelOnHit == true)
                {
                    this->Client_SendCancelInteraction(); /* UNREAL AUTO GENERATED FUNCTION */
                }
            }
        }

        if (IsValid(this->_guidingPlayer) == true &&
            this->_guidingPlayer->IsActorBeingDestroyed() == false &&
            IsValid(this->_guidingPlayer) == true &&
            this->_guidingPlayer->IsValidImpl() == true &&
            IsValid(this->_guidingPlayer->_interactionHandler) == true &&
            IsValid(this->_guidingPlayer->_interactionHandler->_currentInteraction) == true)
        {
            UInteractionDefinition* interactionDef = this->_guidingPlayer->GetCurrentInteraction();
            if (interactionDef->CancelOnHit == true)
            {
                this->_guidingPlayer->Client_SendCancelInteraction(); /* UNREAL AUTO GENERATED FUNCTION */
            }
        }
    }
}

// starts at line 3950
void ADBDPlayer::AppendPerksTo(TArray<UPerk*>& OutPerks) const
{
    for (UPerk* perk : this->_perks)
    {
        if (IsValid(perk) == true)
        {
            OutPerks.Add(perk);
        }
    }
}

// starts at line 3962
void ADBDPlayer::AppendOfferingsTo(TArray<FOffering>& OutOfferings) const
{
    for (const FOffering& offering : this->_offerings)
    {
        OutOfferings.Add(offering);
    }
}

// starts at line 3974
void ADBDPlayer::AppendStatusEffectsTo(TArray<UStatusEffect*>& OutStatusEffects) const
{
    for (UStatusEffect* statusEffect : this->_statusEffects)
    {
        if (IsValid(statusEffect) == true)
        {
            OutStatusEffects.Add(statusEffect);
        }
    }
}

// starts at line 3992
TArray<UItemModifier*> ADBDPlayer::GetItemModifiers() const
{
    if (this->Inventory.Num() > 0 &&
        IsValid(this->Inventory[0]) == true &&
        this->Inventory[0]->IsActorBeingDestroyed() == false &&
        IsValid(this->Inventory[0]) == true)
    {
        return this->Inventory[0]->GetItemModifiers();
    }

    return TArray<UItemModifier*>();
}

// starts at line 4003
void ADBDPlayer::AuthorityTriggerSprint()
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        this->Multicast_TriggerSprint(); /* UNREAL AUTO GENERATED FUNCTION */
    }
}

// starts at line 4013
void ADBDPlayer::AuthorityTriggerSprintWithParams(float duration, float cooldown, UCurveFloat* curve, FName effector)
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        this->Multicast_TriggerSprintWithParams(duration, curve, effector); /* UNREAL AUTO GENERATED FUNCTION */
    }
}

// starts at line 4027
void ADBDPlayer::Multicast_TriggerSprintWithParams_Implementation(float duration, UCurveFloat* curve, FName effector)
{
    UDBDCharacterMovementComponent* movementComponent = Cast<UDBDCharacterMovementComponent>(this->GetMovementComponent());
    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetWorld()->GetGameInstance());

    if (IsValid(movementComponent) == true && IsValid(gameInstance) == true)
    {
        movementComponent->_sprintSpeedBoostDurationTimer.Reset((static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager()->GetPerkModifier(EGameplayModifierType::VE_ModifySprintDuration, EGameplayModifierSource::VE_All) + 1.0f) * duration);
        movementComponent->OnSprintMaxSpeedCurve = curve;
        movementComponent->SprintEffector = effector;
    }
}

// starts at line 4042
void ADBDPlayer::Multicast_TriggerSprint_Implementation()
{
    UDBDCharacterMovementComponent* movementComponent = Cast<UDBDCharacterMovementComponent>(this->GetMovementComponent());
    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetWorld()->GetGameInstance());

    if (IsValid(movementComponent) == true && IsValid(gameInstance) == true)
    {
        movementComponent->_sprintSpeedBoostDurationTimer.Reset((static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager()->GetPerkModifier(EGameplayModifierType::VE_ModifySprintDuration, EGameplayModifierSource::VE_All) + 1.0f) * gameInstance->DesignTunables->GetTunableValue(TunableValues::CAMPER_SPRINT_DURATION, true));
        movementComponent->SprintEffector = FName("");
    }
}

// starts at line 4133
bool ADBDPlayer::HasClearPathToTarget(FVector targetPosition) const
{
    FHitResult hit;

    UDBDUtilities::FCapsuleParams params;
    params.StepHeight = this->ClearPathTestStepHeight;
    params.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    params.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;
    params.Player = this;

    return UDBDUtilities::HasClearPathToTarget(this->GetWorld(), params, this->GetActorLocation(), targetPosition, hit);
}

// starts at line 4139
bool ADBDPlayer::HasClearPathToTargetWithIgnore(FVector targetPosition, const TArray<AActor*>& ignoreActors) const
{
    FHitResult hit;
    TSet<AActor*> ignoreActorSet;

    for (AActor* actor : ignoreActors)
    {
        ignoreActorSet.Emplace(actor);
    }

    UDBDUtilities::FCapsuleParams params;
    params.StepHeight = this->ClearPathTestStepHeight;
    params.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    params.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;
    params.IgnoreActors.Append(ignoreActorSet);
    params.Player = this;

    return UDBDUtilities::HasClearPathToTarget(this->GetWorld(), params, this->GetActorLocation(), targetPosition, hit);
}

// starts at line 4150
bool ADBDPlayer::HasClearPathToTarget(FVector targetPosition, const TSet<AActor*>* ignoreActors) const
{
    FHitResult hit;
    return this->HasClearPathToTarget(this->GetActorLocation(), targetPosition, ignoreActors, hit);
}

// starts at line 4156
bool ADBDPlayer::HasClearPathToTarget(FVector targetPosition, const TSet<AActor*>* ignoreActors, FHitResult& outHitResult) const
{
    return this->HasClearPathToTarget(this->GetActorLocation(), targetPosition, ignoreActors, outHitResult);
}

// starts at line 4161
bool ADBDPlayer::HasClearPathToTarget(FVector startPosition, FVector endPosition, const TSet<AActor*>* ignoreActors, FHitResult& outHitResult) const
{
    UDBDUtilities::FCapsuleParams params;
    params.StepHeight = this->ClearPathTestStepHeight;
    params.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    params.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;

    if (ignoreActors != nullptr)
    {
        params.IgnoreActors.Append(*ignoreActors);
    }

    params.Player = this;

    return UDBDUtilities::HasClearPathToTarget(this->GetWorld(), params, startPosition, endPosition, outHitResult);
}

// starts at line 4176
bool ADBDPlayer::HasClearPathToTarget(FVector startPosition, FVector endPosition, const TSet<AActor*>* ignoreActors, FHitResult& outHitResult, const TArray<FDBDResponseChannel>& additionalCollisionResponses) const
{
    UDBDUtilities::FCapsuleParams params;
    params.StepHeight = this->ClearPathTestStepHeight;
    params.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;
    params.HeightMultiplier = this->ClearPathTestHeightMultiplier;

    if (ignoreActors != nullptr)
    {
        params.IgnoreActors.Append(*ignoreActors);
    }

    params.AdditionalCollisionResponses.Append(additionalCollisionResponses);
    params.Player = this;

    return UDBDUtilities::HasClearPathToTarget(this->GetWorld(), params, startPosition, endPosition, outHitResult);
}

// starts at line 4193
bool ADBDPlayer::IsLocationClear(FVector targetPosition) const
{
    FHitResult hit;

    UDBDUtilities::FCapsuleParams params;
    params.RadiusMultiplier = this->LocationClearTestRadiusMultiplier;
    params.HeightMultiplier = this->LocationClearTestHeightMultiplier;
    params.Player = this;

    return UDBDUtilities::IsLocationClear(this->GetWorld(), params, targetPosition, hit);
}

// starts at line 4199
bool ADBDPlayer::IsLocationClear(FVector targetPosition, const TSet<AActor*>* ignoreActors, const TArray<FDBDResponseChannel>& additionalCollisionResponses) const
{
    FHitResult hit;
    return this->IsLocationClear(targetPosition, ignoreActors, additionalCollisionResponses, hit);
}

// starts at line 4204
bool ADBDPlayer::IsLocationClear(FVector targetPosition, const TSet<AActor*>* ignoreActors, const TArray<FDBDResponseChannel>& additionalCollisionResponses, FHitResult& outHitResult) const
{
    UDBDUtilities::FCapsuleParams params;
    params.RadiusMultiplier = this->LocationClearTestRadiusMultiplier;
    params.HeightMultiplier = this->LocationClearTestHeightMultiplier;

    if (ignoreActors != nullptr)
    {
        params.IgnoreActors.Append(*ignoreActors);
    }

    params.AdditionalCollisionResponses.Append(additionalCollisionResponses);
    params.Player = this;

    return UDBDUtilities::IsLocationClear(this->GetWorld(), params, targetPosition, outHitResult);
}

// starts at line 4220
FVector ADBDPlayer::FindFurthestClearLocationBetweenPoints(FVector startPosition, FVector targetPosition) const
{
    FHitResult hit;

    UDBDUtilities::FCapsuleParams params;
    params.StepHeight = this->ClearPathTestStepHeight;
    params.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;
    params.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    params.Player = this;

    return UDBDUtilities::FindFurthestClearLocationBetweenPoints(this->GetWorld(), params, startPosition, targetPosition, hit);
}

// starts at line 4226
FVector ADBDPlayer::FindFurthestClearLocationBetweenPoints(FVector startPosition, FVector targetPosition, const TSet<AActor*>* ignoreActors, const TArray<FDBDResponseChannel>& additionalCollisionResponses) const
{
    FHitResult hit;
    return this->FindFurthestClearLocationBetweenPoints(startPosition, targetPosition, ignoreActors, additionalCollisionResponses, hit);
}

// starts at line 4233
FVector ADBDPlayer::FindFurthestClearLocationBetweenPoints(FVector startPosition, FVector targetPosition, const TSet<AActor*>* ignoreActors, const TArray<FDBDResponseChannel>& additionalCollisionResponses, FHitResult& outHitResult) const
{
    UDBDUtilities::FCapsuleParams params;
    params.StepHeight = this->ClearPathTestStepHeight;
    params.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;
    params.HeightMultiplier = this->ClearPathTestHeightMultiplier;

    if (ignoreActors != nullptr)
    {
        params.IgnoreActors.Append(*ignoreActors);
    }

    params.AdditionalCollisionResponses.Append(additionalCollisionResponses);
    params.Player = this;

    return UDBDUtilities::FindFurthestClearLocationBetweenPoints(this->GetWorld(), params, startPosition, targetPosition, outHitResult);
}

// starts at line 4249
float ADBDPlayer::GetClearPathTestCapsuleRadius() const
{
    UCapsuleComponent* capsule = this->CapsuleComponent;

    if (IsValid(capsule) == true)
    {
        return FMath::Min(FMath::Min(FMath::Abs(capsule->GetComponentScale().X), FMath::Abs(capsule->GetComponentScale().Y)), FMath::Abs(capsule->GetComponentScale().Z)) * capsule->CapsuleRadius * this->ClearPathTestRadiusMultiplier;
    }

    return 0.0f;
}

// starts at line 4257
bool ADBDPlayer::IsUsingGamepad() const
{
    return this->_isUsingGamepad;
}

// starts at line 4262
float ADBDPlayer::GetSprintDurationTimerPercentage() const
{
    UDBDCharacterMovementComponent* movementComponent = Cast<UDBDCharacterMovementComponent>(this->GetMovementComponent());

    if (IsValid(movementComponent) == true)
    {
        return movementComponent->_sprintSpeedBoostDurationTimer.GetPercentTimeLeft();
    }

    return 0.0f;
}

// starts at line 4272
bool ADBDPlayer::IsSprinting() const
{
    UDBDCharacterMovementComponent* movementComponent = Cast<UDBDCharacterMovementComponent>(this->GetMovementComponent());

    if (IsValid(movementComponent) == true)
    {
        return movementComponent->_sprintSpeedBoostDurationTimer.IsDone() == false;
    }

    return false;
}

// starts at line 4282
bool ADBDPlayer::CanSprint() const
{
    UDBDCharacterMovementComponent* movementComponent = Cast<UDBDCharacterMovementComponent>(this->GetMovementComponent());

    if (IsValid(movementComponent) == false)
    {
        return false;
    }

    if (movementComponent->CanSprint() == false || this->IsExhausted() == true)
    {
        return false;
    }

    return true;
}

// starts at line 4292
bool ADBDPlayer::IsExhausted() const
{
    if (IsValid(static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager()) == true)
    {
        TArray<UGameplayModifierContainer*> combinedEffects;
        static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager()->GetAllEffects(combinedEffects, EGameplayModifierSource::VE_All);

        for (UGameplayModifierContainer* effect : combinedEffects)
        {
            if (IsValid(effect) == true && effect->HasFlag(EGameplayModifierFlag::VE_IsExhausted) == true && effect->m_bIsApplicable != false)
            {
                return true;
            }
        }
    }

    return false;
}

// starts at line 4297
FName ADBDPlayer::GetSprintEffector() const
{
    UDBDCharacterMovementComponent* movementComponent = Cast<UDBDCharacterMovementComponent>(this->GetMovementComponent());

    if (IsValid(movementComponent) == true)
    {
        return movementComponent->SprintEffector;
    }

    return FName("");
}

// starts at line 4308
void ADBDPlayer::SetFeetOnGround(bool feetOnGround)
{
    this->_feetAreOnGround = feetOnGround;
}

// starts at line 4313
bool ADBDPlayer::GetFeetOnGround() const
{
    return this->_feetAreOnGround;
}

// starts at line 4318
float ADBDPlayer::GetNonPlayerSpecificTunableValue(FName key) const
{
    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(gameInstance) == true)
    {
        UDBDDesignTunables* designTunables = gameInstance->DesignTunables;

        if (IsValid(designTunables) == true)
        {
            return designTunables->GetTunableValue(key, false);
        }
    }

    return 0.0f;
}

// starts at line 4333
float ADBDPlayer::GetTunableValue(FName key, float defaultValue, bool warnIfRowMissing) const
{
    float tunableValue = 0.0f;

    if (UDBDDesignTunables::GetTunableValue(this->TunableDB.Get(), key, tunableValue) == true)
    {
        return tunableValue;
    }

    if (UDBDDesignTunables::GetTunableValue(this->GlobalTunableDB.Get(), key, tunableValue) == true)
    {
        return tunableValue;
    }

    return this->GetMasterTunableValue(key, defaultValue, warnIfRowMissing);
}

// starts at line 4357
float ADBDPlayer::GetMasterTunableValue(FName& key, float defaultValue, bool warnIfRowMissing) const
{
    float result = defaultValue;
    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(gameInstance) == true)
    {
        UDBDDesignTunables* designTunables = gameInstance->DesignTunables;
        result = designTunables->GetTunableValue(FName(*(this->CharacterName + TEXT("_") + key.ToString())), defaultValue, warnIfRowMissing);
    }

    return result;
}

// starts at line 4369
bool ADBDPlayer::CanInteractWith(const UInteractionDefinition* interaction)
{
    return !this->GetCharacterMovement()->IsFalling();
}

// starts at line 4374
void ADBDPlayer::NotifyEquipedItemUpdated()
{
    this->OnEquippedItemUpdated.ExecuteIfBound();
}

// starts at line 4379
ADBDPlayerState* ADBDPlayer::GetDBDPlayerState() const
{
    return SafeCast<ADBDPlayerState>(this->PlayerState);
}

// starts at line 4384
void ADBDPlayer::OnLevelReadyToPlay()
{
    if (this->Role == ROLE_Authority)
    {
        this->Authority_SpawnLoadoutPerks();
        this->Authority_SpawnLoadoutItemAddons();
    }

    ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
    if (IsValid(dbdPlayerState) == true &&
        dbdPlayerState->IsActorBeingDestroyed() == false &&
        IsValid(dbdPlayerState) == true)
    {
        dbdPlayerState->OnPlayerPawnBecomingActive();
    }

    this->_isReadyToPlay = true;
}

// starts at line 4401
void ADBDPlayer::OnAllPlayerLoaded()
{
    if (this->Role == ROLE_Authority)
    {
        const FPlayerPersistentData* persistentData = this->GetPlayerPersistentData();
        if (persistentData != nullptr && persistentData->SavedData.SharedData.SelectedCharacterCustomization.Num() != 0)
        {
            this->Multicast_SetCustomization(persistentData->SavedData.SharedData.SelectedCharacterCustomization);
        }
    }
}

// starts at line 4409
void ADBDPlayer::DBD_TogglePrintServerPositionUpdateEnabled()
{
    this->_printServerPositionUpdateEnabled = !this->_printServerPositionUpdateEnabled;
}

// starts at line 4414
bool ADBDPlayer::GetIsInteracting() const
{
    return this->IsInteracting;
}

// starts at line 4419
bool ADBDPlayer::IsSnapping() const
{
    UCharacterSnappingComponent* SnappingComponent = this->_characterSnappingComponent;

    if (IsValid(SnappingComponent) == true)
    {
        return SnappingComponent->IsSnapping();
    }

    return false;
}

// starts at line 4429
bool ADBDPlayer::IsSnappingPosition() const
{
    UCharacterSnappingComponent* SnappingComponent = this->_characterSnappingComponent;

    if (IsValid(SnappingComponent) == true)
    {
        return SnappingComponent->_snapPosition;
    }

    return false;
}

// starts at line 4439
bool ADBDPlayer::IsSnappingRotation() const
{
    UCharacterSnappingComponent* SnappingComponent = this->_characterSnappingComponent;

    if (IsValid(SnappingComponent) == true)
    {
        return SnappingComponent->_snapRotation;
    }

    return false;
}

// starts at line 4449
void ADBDPlayer::SetIsInteracting(bool value)
{
    this->IsInteracting = value;
}

// starts at line 4459
void ADBDPlayer::SetIsSwappingInteraction(bool value)
{
    this->_isSwappingInteraction = value;
}

// starts at line 4464
void ADBDPlayer::OnFinishedPlaying()
{
    if (IsValid(this->_interactionHandler) == true)
    {
        this->_interactionHandler->_scanForInteractions = false;

        if (IsValid(this->InputComponent) == true)
        {
            this->InputComponent->ClearActionBindings();
        }
    }
}

// starts at line 4488
bool ADBDPlayer::GetIsInterrupting() const
{
    return this->_isInterrupting;
}

// starts at line 4492
void ADBDPlayer::SetIsInterrupting(bool isInterrupting)
{
    this->_isInterrupting = isInterrupting;
}

// starts at line 4498
bool ADBDPlayer::ArePlayersHandsFullOfBearTraps() const
{
    return this->GetItemCountByID(BEARTRAP_ID) >= FMath::RoundToInt(static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager()->GetPerkModifier(EGameplayModifierType::VE_ModifyMaximumBearTrapCapacity, EGameplayModifierSource::VE_All)) + 1;
}

// starts at line 4503
USceneComponent* ADBDPlayer::GetItemDropOffTransform() const
{
    return this->_itemDropOffPosition;
}

// starts at line 4507
bool ADBDPlayer::HasClearPathToItemDropOffPosition() const
{
    return this->HasClearPathToTarget(this->_itemDropOffPosition->GetComponentLocation());
}

// starts at line 4512
void ADBDPlayer::DBD_ToggleForceAuthoritativeMovement()
{
    this->Server_SetForceAuthoritativeMovement(((this->_authoritativeMovementFlags._flags >> 2) & 1) == 0);
}

// starts at line 4517
void ADBDPlayer::Server_SetForceAuthoritativeMovement_Implementation(bool value)
{
    this->Multicast_SetForceAuthoritativeMovement(value);
}

// starts at line 4527
void ADBDPlayer::Multicast_SetForceAuthoritativeMovement_Implementation(bool value)
{
    this->SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag::CHEAT, value);
}

bool ADBDPlayer::Multicast_SetForceAuthoritativeMovement_Validate(bool Value)
{
    return true;
}

// starts at line 4543
void ADBDPlayer::UpdateCharacterCollisions()
{
    ECollisionResponse collisionResponse = this->GetPawnCollisionChannel();

    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_Pawn, collisionResponse);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel3, collisionResponse);
}

// starts at line 4550
void ADBDPlayer::Server_SetEthereal_Implementation(bool enabled)
{
    this->Multicast_SetEthereal(enabled);
}

// starts at line 4559
void ADBDPlayer::Multicast_SetEthereal_Implementation(bool enabled)
{
    this->SetEthereal(enabled);
}

// starts at line 4568
void ADBDPlayer::SetEthereal(bool enabled)
{
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_Pawn, enabled ? ECR_Ignore : ECR_Block);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel3, enabled ? ECR_Ignore : ECR_Block);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_WorldStatic, enabled ? ECR_Ignore : ECR_Block);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, enabled ? ECR_Ignore : ECR_Block);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel1, enabled ? ECR_Ignore : ECR_Block);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel15, enabled ? ECR_Ignore : ECR_Block);
}

// starts at line 4578
void ADBDPlayer::Server_SetWindowFreeCam_Implementation(bool enabled)
{
    this->Multicast_SetWindowFreeCam(enabled);
}

// starts at line 4587
void ADBDPlayer::Multicast_SetWindowFreeCam_Implementation(bool enabled)
{
    this->_windowFreeCam = enabled;
}

// starts at line 4596
void ADBDPlayer::Server_SetReverseTraverseEnabled_Implementation(bool enabled)
{
    this->Multicast_SetReverseTraverseEnabled(enabled);
}

// starts at line 4605
void ADBDPlayer::Multicast_SetReverseTraverseEnabled_Implementation(bool enabled)
{
    this->_reverseTraverse = enabled;
}

// starts at line 4615
void ADBDPlayer::Server_SetRunVaultEnabled_Implementation(bool enabled)
{
    this->Multicast_SetRunVaultEnabled(enabled);
}

// starts at line 4624
void ADBDPlayer::Multicast_SetRunVaultEnabled_Implementation(bool enabled)
{
    this->_runVault = enabled;
}

// starts at line 4633
void ADBDPlayer::Server_SetAuthoritativeMovement_Implementation(bool enabled)
{
    this->Multicast_SetAuthoritativeMovement(enabled);
}

// starts at line 4642
void ADBDPlayer::Multicast_SetAuthoritativeMovement_Implementation(bool enabled)
{
    this->SetPawnAuthoritativeMovement(enabled);
}

// starts at line 4656
bool ADBDPlayer::LineTraceSingleForFootIK(FVector start, FVector end, bool traceComplex, FHitResult& outHit)
{
    FCollisionQueryParams queryParams;
    queryParams.bTraceComplex = traceComplex;
    queryParams.AddIgnoredActor(this);
    queryParams.AddIgnoredActors(this->CapsuleComponent->MoveIgnoreActors);

    ECollisionChannel channel = this->CapsuleComponent->GetCollisionObjectType();
    FCollisionResponseParams responseParams;
    responseParams.CollisionResponse = this->CapsuleComponent->GetCollisionResponseToChannels();

    return this->GetWorld()->LineTraceSingleByChannel(outHit, start, end, channel, queryParams, responseParams);
}

// starts at line 4676
void ADBDPlayer::SetEmulateGamepadForMouseYaw(bool emulate)
{
    if (this->IsLocallyControlled() == true && this->_emulateGamepadForMouseYaw != emulate)
    {
        this->_emulateGamepadForMouseYaw = emulate;
        this->_emulatedYawInput = 0.0f;
    }
}

// starts at line 4688
void ADBDPlayer::SetYawScale(float yawScale, float adjustTime)
{
    if (this->IsLocallyControlled() == true)
    {
        this->GetPlayerController()->SetYawScale(yawScale, adjustTime);
    }
}

// starts at line 4695
void ADBDPlayer::ResetYawScale(float adjustTime)
{
    if (this->IsLocallyControlled() == true)
    {
        this->GetPlayerController()->_yawInputScalingTimer.Reset(adjustTime);
        this->GetPlayerController()->_previousConstantYawScale = this->GetPlayerController()->_constantYawScale;
        this->GetPlayerController()->_previousAbsoluteYawScale = this->GetPlayerController()->_absoluteYawScale;
        this->GetPlayerController()->_resettingYawScaling = true;

        if (adjustTime <= 0.0f)
        {
            this->GetPlayerController()->UpdateAxisScaling(0.0f, true);
        }
    }
}

// starts at line 4703
void ADBDPlayer::SetPitchScale(float PitchScale, float adjustTime)
{
    if (this->IsLocallyControlled() == true)
    {
        this->GetPlayerController()->SetPitchScale(PitchScale, adjustTime);
    }
}

// starts at line 4710
void ADBDPlayer::ResetPitchScale(float adjustTime)
{
    if (this->IsLocallyControlled() == true)
    {
        this->GetPlayerController()->_pitchInputScalingTimer.Reset(adjustTime);
        this->GetPlayerController()->_previousConstantPitchScale = this->GetPlayerController()->_constantPitchScale;
        this->GetPlayerController()->_previousAbsolutePitchScale = this->GetPlayerController()->_absolutePitchScale;
        this->GetPlayerController()->_resettingPitchScaling = true;

        if (adjustTime <= 0.0f)
        {
            this->GetPlayerController()->UpdateAxisScaling(0.0f, true);
        }
    }
}

// starts at line 4719
bool ADBDPlayer::IsAuthoritativeMoveable() const
{
    return this->_forcedAuthoritativeUnmoveable == false && this->_authoritativeMovementFlags._flags == 0;
}

// starts at line 4724
void ADBDPlayer::Client_TryInteractionType_Implementation(EInputInteractionType interactionType, ADBDPlayer* requester)
{
    this->TryInteractionType(interactionType, requester);
}

// starts at line 4734
void ADBDPlayer::Local_RequestBlink(FTransform destination)
{
    if (this->IsLocallyControlled())
    {
        this->BlinkEvent->Send(true);
        this->Broadcast_BlinkDestination(destination.GetTranslation(), destination.GetRotation().Rotator());
        this->_blinkDestinationRotation = destination.GetRotation().Rotator();
        this->_blinkDestinationPosition = destination.GetTranslation();
    }
}

// starts at line 4745
void ADBDPlayer::Broadcast_BlinkDestination_Implementation(FVector position, FRotator rotation)
{
    if (this->Role == ROLE_Authority)
    {
        this->Broadcast_Multicast_BlinkDestination(position, rotation); /* UNREAL AUTO GENERATED FUNCTION */
    }
}

// starts at line 4758
void ADBDPlayer::Broadcast_Multicast_BlinkDestination_Implementation(FVector position, FRotator rotation)
{
    if (this->IsLocallyControlled() == false)
    {
        this->_blinkDestinationPosition = position;
        this->_blinkDestinationRotation = rotation;
    }
}

// starts at line 4777
void ADBDPlayer::SetReverseMontage(bool reverse)
{
    if (IsValid(this->GetCurrentMontage()) == true)
    {
        if (reverse == true)
        {
            if (this->GetCurrentMontage()->RateScale >= 0.0f)
            {
                this->GetCurrentMontage()->RateScale = -this->GetCurrentMontage()->RateScale;
            }
        }
        else
        {
            if (this->GetCurrentMontage()->RateScale <= 0.0f)
            {
                this->GetCurrentMontage()->RateScale = -this->GetCurrentMontage()->RateScale;
            }
        }
    }
}

// starts at line 4792
FInteractionPlayerProperties& ADBDPlayer::GetInteractionPlayerProperties()
{
    return this->_interactionHandler->_currentInteractionPlayerProperties;
}

// starts at line 4797
void ADBDPlayer::Server_SetDebugFailAllInteractions_Implementation(bool enabled)
{
    this->_debugFailAllInteractions = enabled;
}

// starts at line 4806
bool ADBDPlayer::IsInTerrorRadius() const
{
    if (IsValid(Cast<ADBDGameState>(this->GetWorld()->GameState)) == true &&
        Cast<ADBDGameState>(this->GetWorld()->GameState)->IsActorBeingDestroyed() == false &&
        IsValid(Cast<ADBDGameState>(this->GetWorld()->GameState)) == true)
    {
        if (IsValid(Cast<ADBDGameState>(this->GetWorld()->GameState)->Slasher) == true &&
            Cast<ADBDGameState>(this->GetWorld()->GameState)->Slasher->IsActorBeingDestroyed() == false &&
            IsValid(Cast<ADBDGameState>(this->GetWorld()->GameState)->Slasher) == true &&
            Cast<ADBDGameState>(this->GetWorld()->GameState)->Slasher->IsValidImpl() == true)
        {
            return Cast<ADBDGameState>(this->GetWorld()->GameState)->Slasher->_terrorRadius >
                this->GetDistanceTo(Cast<ADBDGameState>(this->GetWorld()->GameState)->Slasher);
        }
    }

    return false;
}

// starts at line 4816
bool ADBDPlayer::K2_SetActorLocationByBottomCapsule(FVector NewLocation, bool bSweep, FHitResult& SweepHitResult)
{
    return this->SetActorLocationByCapsuleBottom(NewLocation, bSweep, bSweep ? &SweepHitResult : nullptr);
}

// starts at line 4821
bool ADBDPlayer::SetActorLocationByCapsuleBottom(const FVector& NewLocation, bool bSweep, FHitResult* OutSweepHitResult)
{
    return this->SetActorLocation(
        NewLocation + FVector::UpVector * (this->CapsuleComponent->CapsuleHalfHeight * FMath::Min(FMath::Abs(this->CapsuleComponent->GetComponentScale().X), FMath::Min(FMath::Abs(this->CapsuleComponent->GetComponentScale().Y), FMath::Abs(this->CapsuleComponent->GetComponentScale().Z)))),
        bSweep, OutSweepHitResult, ETeleportType::None);
}

// starts at line 4826
FVector ADBDPlayer::GetActorLocationFromFeetLocation(FVector FeetLocation) const
{
    return FeetLocation + FVector::UpVector * (this->CapsuleComponent->CapsuleHalfHeight * FMath::Min(FMath::Abs(this->CapsuleComponent->GetComponentScale().X), FMath::Min(FMath::Abs(this->CapsuleComponent->GetComponentScale().Y), FMath::Abs(this->CapsuleComponent->GetComponentScale().Z))));
}

// starts at line 4832
UDBDGameInstance* ADBDPlayer::GetDBDGameInstance()
{
    return Cast<UDBDGameInstance>(this->GetGameInstance());
}

// starts at line 4853
void ADBDPlayer::BuildInteractionKeys()
{
    for (int32 iit = 0; iit < 31; ++iit)
    {
        FName key;
        if (IsValid(Cast<UDBDGameInstance>(this->GetGameInstance())) == true &&
            IsValid(Cast<UDBDGameInstance>(this->GetGameInstance())->KeyDisplayInfo) == true &&
            IsValid(this->GetPlayerController()) == true && this->GetPlayerController()->IsActorBeingDestroyed() == false && IsValid(this->GetPlayerController()) == true &&
            IsValid(SafeCast<ADBDPlayerState>(this->PlayerState)) == true && SafeCast<ADBDPlayerState>(this->PlayerState)->IsActorBeingDestroyed() == false && IsValid(SafeCast<ADBDPlayerState>(this->PlayerState)) == true)
        {
            FName actionName = Cast<UDBDGameInstance>(this->GetGameInstance())->KeyDisplayInfo->GetActionForInteractionType(
                SafeCast<ADBDPlayerState>(this->PlayerState)->GameRole,
                static_cast<EInputInteractionType>(iit),
                this->_isUsingGamepad,
                false);
            FKey inputKey = Cast<UDBDGameInstance>(this->GetGameInstance())->KeyDisplayInfo->GetFirstKeyForAction(
                this->GetPlayerController()->PlayerInput,
                actionName,
                this->_isUsingGamepad);
            if (inputKey.GetFName().IsNone() == false)
            {
                key = inputKey.GetFName();
            }
        }

        if (key.IsNone() == true)
        {
            key = FName(*Enum::ToString(static_cast<EInputInteractionType>(iit)));
        }

        this->InteractionKeys[iit] = key;
    }
}

// starts at line 4865
float ADBDPlayer::GetBlinkTime() const
{
    float blinkTime = 0.01f;
    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(gameInstance) == true)
    {
        blinkTime = gameInstance->DesignTunables->GetTunableValue(TunableValues::SLASHER_BLINK_REAPPEARANCE_TIME, false) * (1.0f + static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager()->GetPerkModifier(EGameplayModifierType::VE_ModifyNurseReappearanceTimeMultiplicative, EGameplayModifierSource::VE_All));
        blinkTime *= (1.0f / gameInstance->DesignTunables->GetTunableValue(TunableValues::SLASHER_BLINK_BASE_RANGE, false)) * this->CurrentBlinkDistance;
        blinkTime = FMath::Max(blinkTime, gameInstance->DesignTunables->GetTunableValue(TunableValues::SLASHER_BLINK_REAPPEARANCE_TIME_MINIMUM, false));
    }
    return blinkTime;
}

// starts at line 4879
void ADBDPlayer::DBDLog(FString logText)
{
    UE_LOG(LogInteraction, Log, TEXT("%s"), *logText);
}

// starts at line 4884
UActorComponent* ADBDPlayer::GetFirstComponentByClass(TSubclassOf<UActorComponent> ComponentClass) const
{
    return this->GetComponentByClass(ComponentClass);
}

// starts at line 4889
bool ADBDPlayer::HasDamageImmunity() const
{
    if (static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager() != nullptr)
    {
        TArray<UGameplayModifierContainer*> combinedEffects;
        static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager()->GetAllEffects(combinedEffects, EGameplayModifierSource::VE_All);
        for (UGameplayModifierContainer* effect : combinedEffects)
        {
            if (IsValid(effect) == true && effect->HasFlag(EGameplayModifierFlag::VE_ImmuneToDamageAndTraps) == true && effect->m_bIsApplicable != false)
            {
                return true;
            }
        }
    }
    return false;
}

// starts at line 4894
void ADBDPlayer::TriggerTrapImmunity(float duration)
{
    if (duration > this->_trapImmunityTimer.GetTimeLeft())
    {
        this->_trapImmunityTimer.Reset(duration);
    }
}

// starts at line 4902
float ADBDPlayer::GetRemainingTrapImmunityDuration() const
{
    return this->_trapImmunityTimer.GetTimeLeft();
}

// starts at line 4907
bool ADBDPlayer::HasTrapImmunity() const
{
    return this->_trapImmunityTimer.IsDone() == false || this->HasDamageImmunity() == true;
}

// starts at line 4913
void ADBDPlayer::MoveIgnoreActorAdd(AActor* ActorToIgnore)
{
    if (this->IgnoreActors.Contains(ActorToIgnore) == false)
    {
        this->IgnoreActors.AddUnique(ActorToIgnore);
        Super::MoveIgnoreActorAdd(ActorToIgnore);
    }
}

// starts at line 4923
void ADBDPlayer::MoveIgnoreActorRemove(AActor* ActorToIgnore)
{
    if (this->IgnoreActors.Contains(ActorToIgnore) == true)
    {
        this->IgnoreActors.Remove(ActorToIgnore);
        if (this->_authoritativeMovementComponent->IsIgnoringActor(ActorToIgnore) == false)
        {
            Super::MoveIgnoreActorRemove(ActorToIgnore);
        }
    }
}

// starts at line 4935
void ADBDPlayer::AuthoritativeMovementIgnoreActorAdd(AActor* ActorToIgnore)
{
    Super::MoveIgnoreActorAdd(ActorToIgnore);
}

// starts at line 4940
void ADBDPlayer::AuthoritativeMovementIgnoreActorRemove(AActor* ActorToIgnore)
{
    if (this->IgnoreActors.Contains(ActorToIgnore) == false)
    {
        Super::MoveIgnoreActorRemove(ActorToIgnore);
    }
}

// starts at line 4966
void ADBDPlayer::ResetMeshRelativePosition()
{
    this->Mesh->SetRelativeLocation(this->BaseTranslationOffset, false, nullptr, ETeleportType::None);
}

// starts at line 4971
void ADBDPlayer::ResetMeshRelativeRotation()
{
    this->Mesh->SetRelativeRotation(this->GetClass()->GetDefaultObject<ADBDPlayer>()->Mesh->RelativeRotation, false, nullptr, ETeleportType::None);
}

// starts at line 4977
void ADBDPlayer::Server_SetDebugSnapPoint_Implementation(bool enabled)
{
    this->Multicast_SetDebugSnapPoint(enabled);
}

// starts at line 5020
void ADBDPlayer::Server_SetDebugCarry_Implementation(bool enabled)
{
    this->Multicast_SetDebugCarry(enabled);
}

// starts at line 5040
EPlayerRole ADBDPlayer::GetPlayerRole() const
{
    if (IsValid(SafeCast<ADBDPlayerState>(this->PlayerState)) == true && SafeCast<ADBDPlayerState>(this->PlayerState)->IsActorBeingDestroyed() == false && IsValid(SafeCast<ADBDPlayerState>(this->PlayerState)) == true)
    {
        return SafeCast<ADBDPlayerState>(this->PlayerState)->GameRole;
    }
    return EPlayerRole::VE_None;
}

// starts at line 5049
UCharacterSnappingComponent* ADBDPlayer::GetCharacterSnappingComponent() const
{
    return this->_characterSnappingComponent;
}

// starts at line 5054
void ADBDPlayer::SnapCharacter(bool snapPosition, FVector position, float stopSnapDistance, bool snapRotation, FRotator rotation, float time, bool useZCoord, bool sweepOnFinalSnap)
{
    if (IsValid(this->_characterSnappingComponent) == true)
    {
        this->_characterSnappingComponent->SnapCharacter(snapPosition, position, stopSnapDistance, snapRotation, rotation, time, useZCoord, sweepOnFinalSnap);
    }
}

// starts at line 5062
void ADBDPlayer::StopSnap(bool snap)
{
    if (IsValid(this->_characterSnappingComponent) == true)
    {
        this->_characterSnappingComponent->Stop(snap);
    }
}

// starts at line 5070
void ADBDPlayer::ServerResetMeshRelativeOffSet_Implementation()
{
    this->Multicast_ServerResetMeshRelativeOffSet();
}

// starts at line 5080
void ADBDPlayer::Multicast_ServerResetMeshRelativeOffSet_Implementation()
{
    this->ResetMeshRelativePosition();
}

// starts at line 5089
bool ADBDPlayer::IsAnyEditorWorld() const
{
    if (IsValid(this->GetWorld()) == true)
    {
        if (this->GetWorld()->WorldType == EWorldType::PIE ||
            this->GetWorld()->WorldType == EWorldType::Editor ||
            this->GetWorld()->WorldType == EWorldType::Preview)
        {
            return true;
        }
    }
    return false;
}

// starts at line 5101
bool ADBDPlayer::IsPreviewWorld() const
{
    if (IsValid(this->GetWorld()) == true)
    {
        if (this->GetWorld()->WorldType == EWorldType::Editor ||
            this->GetWorld()->WorldType == EWorldType::Preview)
        {
            return true;
        }
    }
    return false;
}

// starts at line 5112
ECollisionResponse ADBDPlayer::GetPawnCollisionChannel() const
{
    return this->_authoritativeMovementFlags._flags == 0 && CVarEnablePawnCollision.GetValueOnGameThread() != 0 ? ECR_Block : ECR_Overlap;
}

// starts at line 5117
void ADBDPlayer::Multicast_SetInteractingPlayer_Implementation(ADBDPlayer* interactingPlayer)
{
    this->_interactingPlayer = interactingPlayer;
}

// starts at line 5122
void ADBDPlayer::SetFirstPersonModelEnabled(bool enabled, bool force)
{
    if (this->_isInFirstPerson == enabled && force == false)
    {
        return;
    }

    this->_isInFirstPerson = enabled;
    this->OnFirstPersonModeChanged.Broadcast(enabled);

    if (this->_isHeadHidden != enabled)
    {
        this->_isHeadHidden = enabled;
        this->OnHeadHidden(enabled);
    }

    UCustomizedSkeletalMesh* mesh = this->GetCustomizedSkeletalMesh();
    if (IsValid(mesh) == false)
    {
        return;
    }

    for (int32 i = 0; i < this->EffectCameraTypeSettings.Num(); ++i)
    {
        bool visible = false;
        if (enabled == true)
        {
            visible = this->EffectCameraTypeSettings[i].VisibilityInFirstPerson;
        }
        else
        {
            visible = this->EffectCameraTypeSettings[i].VisibilityInThirdPerson;
        }
        mesh->SetVfxsVisibility(this->EffectCameraTypeSettings[i].CategoryName, visible);
    }
}

// starts at line 5158
bool ADBDPlayer::IsRootMotionAllowed() const
{
    if (CVarEnableRootMotionDuringSnap.GetValueOnGameThread() == 0 &&
        IsValid(this->_characterSnappingComponent) == true &&
        this->_characterSnappingComponent->IsSnapping() == true)
    {
        return false;
    }
    return Super::IsRootMotionAllowed();
}

// starts at line 5170
void ADBDPlayer::HideHead(bool hidden)
{
    if (this->_isHeadHidden == hidden)
    {
        return;
    }
    this->_isHeadHidden = hidden;
    this->OnHeadHidden(hidden);
}

// starts at line 5179
bool ADBDPlayer::IsHeadHidden() const
{
    return this->_isHeadHidden;
}

// starts at line 5184
void ADBDPlayer::FellOutOfWorld(const UDamageType& dmgType)
{
    if (this->_inParadise == true)
    {
        return;
    }

    UE_LOG(LogActor, Warning, TEXT("ADBDPlayer: Actor falling out of world."));

    UBHVRAnalytics::RecordEvent(TEXT("FellOutOfWorld"), TArray<FAnalyticsEventAttribute>());

    FVector destPos;
    if (this->_secondsSinceLastFell < 2.0f ||
        FVector::Dist(this->GetActorLocation(), this->_lastSafePosition) > 1000.0f)
    {
        UE_LOG(LogActor, Warning, TEXT("ADBDPlayer: Actor falling out of world: trying to find collision"));

        FVector nearbyGroundLocation;
        if (this->GetNearbyGroundLocation(nearbyGroundLocation) == true)
        {
            destPos = nearbyGroundLocation;
            destPos.Z += 300.0f;
        }
        else
        {
            destPos = this->_spawnPosition;
        }
    }
    else
    {
        UE_LOG(LogActor, Warning, TEXT("ADBDPlayer: Actor falling out of world: Using lastSafePosition"));
        destPos = this->_lastSafePosition;
    }

    FRotator destRot = FRotator::ZeroRotator;
    this->_secondsSinceLastFell = 0.0f;
    this->TeleportTo(destPos, destRot, false, false);
}

// starts at line 5231
bool ADBDPlayer::GetNearbyGroundLocation(FVector& groundLocation)
{
    if (this->GetWorld() != nullptr)
    {
        bool foundHit = false;
        FHitResult hitResult;
        FCollisionQueryParams collisionParams;
        int32 attempts = 0;
        FCollisionResponseParams responseParams;

        while (attempts < 10)
        {
            attempts++;
            int32 randX = FMath::Rand();
            int32 randY = FMath::Rand();
            FVector rayEnd = FVector(
                this->GetActorLocation().X + ((float)randX / (float)RAND_MAX) * ((attempts + 1) * 100.0f),
                this->GetActorLocation().Y + ((float)randY / (float)RAND_MAX) * ((attempts + 1) * 100.0f),
                300.0f);
            FVector rayStart = FVector(
                this->GetActorLocation().X + ((float)randX / (float)RAND_MAX) * ((attempts + 1) * 100.0f),
                this->GetActorLocation().Y + ((float)randY / (float)RAND_MAX) * ((attempts + 1) * 100.0f),
                -300.0f);

            foundHit = this->GetWorld()->LineTraceSingleByChannel(hitResult, rayStart, rayEnd, ECollisionChannel::ECC_GameTraceChannel18, collisionParams, responseParams);
            if (foundHit == true)
            {
                break;
            }
        }

        if (foundHit == true)
        {
            groundLocation = hitResult.Location;
        }
        return foundHit;
    }
    return false;
}

// starts at line 5264
void ADBDPlayer::SaveLastValidLocation(float DeltaSeconds)
{
    this->_secondsSinceLastSave += DeltaSeconds;

    if (this->_secondsSinceLastFell <= 2.0f)
    {
        this->_secondsSinceLastFell += DeltaSeconds;
    }

    if (this->_secondsSinceLastSave > 5.0f)
    {
        if (this->CharacterMovement->IsFalling() == false)
        {
            if (this->_secondsSinceLastFell > 2.0f)
            {
                this->_lastSafePosition = this->_previousPosition;
                this->_secondsSinceLastSave = 0.0f;
            }
        }
    }
}

// starts at line 5285
void ADBDPlayer::Authority_UpdateBlinded(float deltaTime)
{
    if (this->Role != ROLE_Authority)
    {
        return;
    }

    if (this->_blindnessRemainingTime <= 0.0f)
    {
        return;
    }

    this->_blindnessRemainingTime = FMath::Max(this->_blindnessRemainingTime - deltaTime, 0.0f);
    this->BlindingChargeableComponent->AddCharge(0.0f, nullptr);

    bool blinded = this->_blindnessRemainingTime > 0.0f;
    if (IsValid(this->_playerData) == true)
    {
        this->_playerData->Blinded = blinded;
    }

    if (blinded == false)
    {
        this->_maxBlindnessDuration = 0.0f;
    }
}

// starts at line 5309
void ADBDPlayer::Authority_Blinded(EBlindType blindType, float coolDown, AActor* effector)
{
    if (this->Role == ROLE_Authority)
    {
        this->_blindnessRemainingTime = coolDown;
        this->_recentlyBlindedTimer.Reset(this->_recentlyBlindedCooldown);
        this->BlindingChargeableComponent->SetComplete(effector);
    }
}

// starts at line 5320
bool ADBDPlayer::Authority_AddBlindCharge(float charge, float blindnessDuration, AActor* effector)
{
    if (this->Role == ROLE_Authority)
    {
        if (IsValid(this->BlindingChargeableComponent) == true)
        {
            bool blinded = this->_blindnessRemainingTime > 0.0f;
            float modifiedCharge = 3.4e38f;
            if (charge < 3.4e38f)
            {
                modifiedCharge = this->GetBlindnessSusceptability() * charge;
            }

            this->BlindingChargeableComponent->AddCharge(modifiedCharge, effector);
            float effectiveBlindnessDuration = (this->GetPerkManager()->GetPerkModifier(EGameplayModifierType::VE_ModifyBlindnessDuration, EGameplayModifierSource::VE_All) + 1.0f) * blindnessDuration;
            this->_maxBlindnessDuration = FMath::Max(effectiveBlindnessDuration, this->_maxBlindnessDuration);

            if (blinded == false)
            {
                if (this->BlindingChargeableComponent->GetPercentComplete() >= 1.0f)
                {
                    this->Authority_Blinded(EBlindType::VE_Flashlight, this->_maxBlindnessDuration, effector);
                    return true;
                }
            }
        }
    }
    return false;
}

// starts at line 5350
void ADBDPlayer::Authority_StartBlindCharge(AActor* effector, UFlashLightComponent* flashlight)
{
    if (this->Role == ROLE_Authority)
    {
        if (IsValid(effector) == true && effector->IsActorBeingDestroyed() == false && IsValid(effector) == true)
        {
            if (IsValid(flashlight) == true)
            {
                this->_blindingEffectors.Add(effector, flashlight);
            }
        }
    }
}

// starts at line 5361
void ADBDPlayer::Authority_StopBlindCharge(AActor* effector)
{
    if (this->Role == ROLE_Authority)
    {
        if (IsValid(effector) == true && effector->IsActorBeingDestroyed() == false && IsValid(effector) == true)
        {
            this->_blindingEffectors.Remove(effector);
        }
    }
}

// starts at line 5372
float ADBDPlayer::GetPercentBlinded() const
{
    return this->BlindingChargeableComponent->GetPercentComplete();
}

// starts at line 5377
bool ADBDPlayer::IsBlinded() const
{
    return this->_blindnessRemainingTime > 0.0f;
}

// starts at line 5382
bool ADBDPlayer::WasRecentlyBlinded() const
{
    return this->_blindnessRemainingTime > 0.0f || this->_recentlyBlindedTimer.IsDone() == false;
}

// starts at line 5387
float ADBDPlayer::GetBlindnessSusceptability() const
{
    UPerkManager* perkManager = static_cast<const IPerkManagerOwnerInterface*>(this)->GetPerkManager();
    float result = 1.0f;
    if (IsValid(perkManager) == true)
    {
        result = perkManager->GetPerkModifier(EGameplayModifierType::VE_ModifyBlindnessSusceptability, EGameplayModifierSource::VE_All) + 1.0f;
    }
    return result;
}

// starts at line 5410
void ADBDPlayer::Broadcast_LockOnTarget(ADBDPlayer* target)
{
    if (this->IsLocallyControlled() == true)
    {
        this->_lockOnTarget = target;
        this->OnLockOnTarget(target);
        this->Broadcast_LockOnTarget_Server(target); /* UNREAL AUTO GENERATED FUNCTION */
    }
}

// starts at line 5418
void ADBDPlayer::Broadcast_LockOnTarget_Server_Implementation(ADBDPlayer* target)
{
    this->Broadcast_LockOnTarget_Multicast(target);
}

// starts at line 5426
void ADBDPlayer::Broadcast_LockOnTarget_Multicast_Implementation(ADBDPlayer* target)
{
    if (this->IsLocallyControlled() == false)
    {
        this->_lockOnTarget = target;
        this->OnLockOnTarget(target);
    }
}

// starts at line 5442
void ADBDPlayer::Multicast_LockOnTarget_Implementation(ADBDPlayer* target)
{
    this->_lockOnTarget = target;
    this->OnLockOnTarget(target);
}

// starts at line 5450
ADBDPlayer* ADBDPlayer::GetLockOnTarget() const
{
    return this->_lockOnTarget.Get();
}

// starts at line 5456
void ADBDPlayer::Broadcast_DamageTarget(ADBDPlayer* target, EAttackType attackType)
{
    if (this->IsLocallyControlled() == true)
    {
        this->Receive_DamageTarget(target, attackType);
        this->Broadcast_DamageTarget_Server(target, attackType); /* UNREAL AUTO GENERATED FUNCTION */
    }
}

// starts at line 5464
void ADBDPlayer::Broadcast_DamageTarget_Server_Implementation(ADBDPlayer* target, EAttackType attackType)
{
    this->Broadcast_DamageTarget_Multicast(target, attackType);
}

// starts at line 5472
void ADBDPlayer::Broadcast_DamageTarget_Multicast_Implementation(ADBDPlayer* target, EAttackType attackType)
{
    if (this->IsLocallyControlled() == false)
    {
        this->Receive_DamageTarget(target, attackType);
    }
}

// starts at line 5483
void ADBDPlayer::Receive_DamageTarget(ADBDPlayer* target, EAttackType attackType)
{
    this->_damageTarget = target;

    UCustomizedSkeletalMesh* CustomizedSkeletalMesh = Cast<UCustomizedSkeletalMesh>(this->GetComponentByClass(UCustomizedSkeletalMesh::StaticClass()));
    if (IsValid(CustomizedSkeletalMesh) == true)
    {
        CustomizedSkeletalMesh->OnAttackEnd();
    }

    this->OnAttackEvent.ExecuteIfBound(target, attackType);
}

// starts at line 5494
void ADBDPlayer::Multicast_DamageTarget_Implementation(ADBDPlayer* target, EAttackType attackType)
{
    this->Receive_DamageTarget(target, attackType);
}

// starts at line 5503
ADBDPlayer* ADBDPlayer::GetDamageTarget() const
{
    return this->_damageTarget.Get();
}

// starts at line 5509
void ADBDPlayer::Broadcast_AttackSubstate(EAttackSubstate attackSubstate)
{
    if (this->IsLocallyControlled() == true)
    {
        this->_nextAttackSubstate = attackSubstate;
        this->Broadcast_AttackSubstate_Server(attackSubstate); /* UNREAL AUTO GENERATED FUNCTION */
    }
}

// starts at line 5517
void ADBDPlayer::Broadcast_AttackSubstate_Server_Implementation(EAttackSubstate attackSubstate)
{
    this->Broadcast_AttackSubstate_Multicast(attackSubstate);
}

// starts at line 5525
void ADBDPlayer::Broadcast_AttackSubstate_Multicast_Implementation(EAttackSubstate attackSubstate)
{
    if (this->IsLocallyControlled() == false)
    {
        this->_nextAttackSubstate = attackSubstate;
    }
}

// starts at line 5540
void ADBDPlayer::Multicast_AttackSubstate_Implementation(EAttackSubstate attackSubstate)
{
    this->_nextAttackSubstate = attackSubstate;
}

// starts at line 5550
void ADBDPlayer::Broadcast_PlayMontage(FAnimationMontageDescriptor animMontageID, float playRate)
{
    if (this->IsLocallyControlled() == true)
    {
        this->PlayMontage(animMontageID, playRate, false);
        this->Broadcast_PlayMontage_Server(animMontageID, playRate); /* UNREAL AUTO GENERATED FUNCTION */
    }
}

// starts at line 5558
void ADBDPlayer::Broadcast_PlayMontage_Server_Implementation(FAnimationMontageDescriptor animMontageID, float playRate)
{
    this->Broadcast_PlayMontage_Multicast(animMontageID, playRate);
}

// starts at line 5566
void ADBDPlayer::Broadcast_PlayMontage_Multicast_Implementation(FAnimationMontageDescriptor animMontageID, float playRate)
{
    if (this->IsLocallyControlled() == false)
    {
        this->PlayMontage(animMontageID, playRate, false);
    }
}

// starts at line 5573
bool ADBDPlayer::Broadcast_PlayMontage_Multicast_Validate(FAnimationMontageDescriptor animMontageID, float playRate)
{
    return true;
}

// starts at line 5581
void ADBDPlayer::Multicast_PlayMontage_Implementation(FAnimationMontageDescriptor animMontageID, float playRate)
{
    this->PlayMontage(animMontageID, playRate, false);
}

// starts at line 5591
void ADBDPlayer::Multicast_AttackBegin_Implementation(EAttackType attackType)
{
    UCustomizedSkeletalMesh* CustomizedMesh = Cast<UCustomizedSkeletalMesh>(this->GetComponentByClass(UCustomizedSkeletalMesh::StaticClass()));
    if (IsValid(CustomizedMesh) == true)
    {
        CustomizedMesh->OnAttackBegin();
    }
}

// starts at line 5604
FVector ADBDPlayer::GetManualMoveInput() const
{
    FVector result = FVector::ZeroVector;

    for (int32 i = 0; i < this->MovementInputEvent->_events.Num(); ++i)
    {
        result += this->MovementInputEvent->_events[i];
    }

    return result;
}

// starts at line 5622
bool ADBDPlayer::Local_IsLoadoutItemLoaded() const
{
    if (this->IsLocallyControlled())
    {
        if (this->IsAnyEditorWorld())
        {
            if (GameFlow.Verbosity >= 5)
            {
                UE_LOG(GameFlow, Log, TEXT("Loadout Item Is Loaded because we are in editor (we do not wait for real)."));
            }
            return true;
        }

        const FPlayerPersistentData* persistentData = this->Local_GetPlayerPersistentData();

        if (persistentData != nullptr)
        {
            if (persistentData->CurrentLoadout.Item == LoadoutSlotDefaultValue::LOCKED ||
                persistentData->CurrentLoadout.Item == LoadoutSlotDefaultValue::EMPTY ||
                persistentData->CurrentLoadout.Item == NAME_None)
            {
                if (GameFlow.Verbosity >= 5)
                {
                    UE_LOG(GameFlow, Log, TEXT("Loadout Item Is Loaded because there is no loadout item."));
                }
                return true;
            }

            if (this->Inventory.Num() > 0 && this->Inventory[0] != nullptr)
            {
                if (GameFlow.Verbosity >= 5)
                {
                    UE_LOG(GameFlow, Log, TEXT("Loadout Item Is Loaded because the item has been created."));
                }
                return true;
            }
        }
        else
        {
            if (GameFlow.Verbosity >= 5)
            {
                UE_LOG(GameFlow, Log, TEXT("Loadout Item has not yet been loaded because the persistent data is null."));
            }
        }
    }

    return false;
}

// starts at line 5657
bool ADBDPlayer::IsBeingInterrupted() const
{
    return this->_isBeingInterrupted;
}

// starts at line 5662
void ADBDPlayer::SetIsBeingInterrupted(bool value)
{
    if (this->_isBeingInterrupted == value)
    {
        return;
    }

    this->_isBeingInterrupted = value;

    if (value != false)
    {
        this->OnInterruptedStart();
    }
}

// starts at line 5674
FString ADBDPlayer::GetNameDebugString() const
{
    FString Result = this->GetName();

    if (IsValid(this->PlayerState) == true && this->PlayerState->IsActorBeingDestroyed() == false && IsValid(this->PlayerState) == true)
    {
        Result += TEXT(" - ");
        Result += this->PlayerState->PlayerName;
    }

    return Result;
}

// starts at line 5685
FString ADBDPlayer::GetMachineTypeString() const
{
    FString Result = (this->Role == ROLE_Authority) ? TEXT("SERVER") : TEXT("CLIENT");
    Result += TEXT(" ");
    Result += (this->IsLocallyControlled() == true) ? TEXT("MASTER") : TEXT("SLAVE");

    return Result;
}

// starts at line 5708
void ADBDPlayer::DBDAddControllerPitchInput(float Val, bool constant)
{
    if (Val == 0.0f)
    {
        return;
    }

    if (this->Controller != nullptr && this->Controller->IsPlayerController() == true && this->Controller->IsLocalController() == true)
    {
        ADBDPlayerController* PC = SafeCast<ADBDPlayerController>(this->Controller);
        PC->DBDAddPitchInput(Val, constant);
    }
}

// starts at line 5717
void ADBDPlayer::DBDAddControllerYawInput(float Val, bool constant)
{
    if (Val == 0.0f)
    {
        return;
    }

    if (this->Controller != nullptr && this->Controller->IsPlayerController() == true && this->Controller->IsLocalController() == true)
    {
        ADBDPlayerController* PC = SafeCast<ADBDPlayerController>(this->Controller);
        PC->DBDAddYawInput(Val, constant);
    }
}

// starts at line 5726
void ADBDPlayer::Server_SetMaxWalkSpeed_Implementation(float maxWalkSpeed)
{
    this->Multicast_SetMaxWalkSpeed(maxWalkSpeed);
}

// starts at line 5736
void ADBDPlayer::Multicast_SetMaxWalkSpeed_Implementation(float maxWalkSpeed)
{
    this->CharacterMovement->MaxWalkSpeed = maxWalkSpeed;
}

// starts at line 5746
void ADBDPlayer::StartStateMachine(bool isDriver)
{
    this->_SM->SetDrivingStateMachine(isDriver);
    this->_SM->Start();
    this->CharacterMovement->PrimaryComponentTick.AddPrerequisite(this->_SM, this->_SM->PrimaryComponentTick);
    this->_smLaunched = true;
}

// starts at line 5759
void ADBDPlayer::Server_OnInsaneSkillCheck_Implementation()
{
    this->Multicast_OnInsaneSkillCheck();
}

// starts at line 5769
void ADBDPlayer::Multicast_OnInsaneSkillCheck_Implementation()
{
    this->OnInsaneSkillCheck();
}
