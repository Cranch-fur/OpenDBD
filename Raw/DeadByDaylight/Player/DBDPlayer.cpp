TArray<ACollectable*> ADBDPlayer::GetPlayerInventory() const
{
    return this->Inventory;
}
float ADBDPlayer::GetMaximumMovementSpeed() const
{
    return this->CharacterMovement->MaxWalkSpeed;
}
ADBDPlayer::ADBDPlayer(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UDBDCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
{
    this->kLoadingTime = 2.0f;

    this->MinFallHeight = 50.0f;
    this->AllowNavigationInput = false;
    this->AllowNavigationBackwardInput = true;
    this->PitchLimitLower = -40.0f;
    this->PitchLimitUpper = 40.0f;
    this->PelvisHeight = 1.0f;
    this->PelvisHeightForPounceOnStandingCamper = 0.5f;

    this->CameraAnchor = nullptr;
    this->CameraBoom = nullptr;

    this->IKLeftHandTransform = FTransform::Identity;
    this->IKRightHandTransform = FTransform::Identity;

    this->CameraResetSpeed = 2.25f;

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

    this->_emulatedYawInputDecay = 0.2f;
    this->_emulatedYawInputDecayWhenNoInput = 7.0f;
    this->_emulatedYawInputReleaseTime = 0.75f;
    this->_emulatedYawInputDeadZone = 0.075f;
    this->_emulatedYawMinimumInput = 0.1f;
    this->_emulatedYawInputStrength = 0.2f;

    this->AverageSpeedBufferTime = 0.75f;
    this->AlmostCurrentSpeedBufferTime = 0.1f;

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

    this->_screenAspectRatio = 16.0f / 9.0f;
    this->AutoPossessAI = EAutoPossessAI::Disabled;

    this->Mesh->bOwnerNoSee = false;

    this->Mesh->SetCollisionObjectType(ECC_Pawn);
    this->Mesh->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
    this->Mesh->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);

    this->GamePadTurnRate = 45.0f;
    this->GamePadLookUpRate = 45.0f;

    this->_interactionHandler = CreateDefaultSubobject<UPlayerInteractionHandler>(TEXT("InteractionHandler"));
    this->_interactionHandler->OwningCharacter = this;

    this->_montagePlayer = CreateDefaultSubobject<UMontagePlayer>(TEXT("MontagePlayer"));

    this->_meatHookZoneDetector = CreateDefaultSubobject<UZoneDetectorComponent>(TEXT("MeatHookZoneDetector"));
    this->_meatHookZoneDetector->ComponentTags.Add(FName("MeatHookZone"));

    this->_perkManager = CreateDefaultSubobject<UPerkManager>(TEXT("PerkManager"));

    this->_eventListener = CreateDefaultSubobject<UPollableEventListener>(TEXT("EventListener"));

    this->_characterSnappingComponent = CreateDefaultSubobject<UCharacterSnappingComponent>(TEXT("SnappingComponent"));

    this->_itemDropOffPosition = CreateDefaultSubobject<USceneComponent>(TEXT("ItemDropOffPosition"));
    this->_itemDropOffPosition->SetupAttachment(this->RootComponent);

    this->_authoritativeMovementComponent = CreateDefaultSubobject<UAuthoritativeMovementComponent>(TEXT("AuthoritativeMovement"));

    this->_cameraHandlerComponent = CreateDefaultSubobject<UCameraHandlerComponent>(TEXT("CameraHandlerComponent"));

    this->BlindingChargeableComponent = CreateDefaultSubobject<UChargeableComponent>(TEXT("BlindnessChargeableComponent"));
    this->BlindingChargeableComponent->ComponentTags.Add(UDBDTags::BLINDNESS);
    this->BlindingChargeableComponent->ChargeableComponentID = UDBDTags::BLINDNESS.ToString();
    this->BlindingChargeableComponent->OnInteractionEmptiedEvent.AddDynamic(this, &ADBDPlayer::OnBlindChargeEmptied);

    this->AttackMontageEvent = MakeShareable(new ConsumableEvent<EAttackType>());
    this->MontageEndEvent = MakeShareable(new PollableEvent<bool>(this->_eventListener));
    this->AttackEvent = MakeShareable(new PollableEvent<EAttackType>(this->_eventListener));
    this->InteractionCancelledEvent = MakeShareable(new PollableEvent<bool>(this->_eventListener));
    this->MovementInputEvent = MakeShareable(new PollableEvent<FVector>(this->_eventListener));
    this->BlinkEvent = MakeShareable(new PollableEvent<bool>(this->_eventListener));

    this->_loadingTimer.Reset(this->kLoadingTime);

    if (this->_authoritativeMovementComponent && this->CharacterMovement)
    {
        this->_authoritativeMovementComponent->PrimaryComponentTick.AddPrerequisite(this->CharacterMovement, this->CharacterMovement->PrimaryComponentTick);
    }

    if (this->_characterSnappingComponent && this->CharacterMovement)
    {
        this->CharacterMovement->PrimaryComponentTick.AddPrerequisite(this->_characterSnappingComponent, this->_characterSnappingComponent->PrimaryComponentTick);
    }

    this->_debugAutoInteractPress = true;
    this->_debugAutoInteractTimer.Reset(this->DebugAutoInteractDuration);

    this->_debugAutoItemInteractPress = true;
    this->_debugAutoItemInteractTimer.Reset(this->DebugAutoItemInteractDuration);

    this->_staminaRechargeRate = 0.0f;
    this->_staminaRechargeDelayTimer.Reset(0.0f);
    this->_staminaRechargeDelayTimer.Stop();

    this->_secondsSinceLastSave = 0.0f;
    this->_secondsSinceLastFell = 3.0f;

    this->_spawnPosition = FVector(0.0f, 0.0f, 300.0f);

    this->BuildInteractionKeys();
}
void ADBDPlayer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ADBDPlayer, _interactable);
    DOREPLIFETIME(ADBDPlayer, _perks);
    DOREPLIFETIME(ADBDPlayer, _statusEffects);
    DOREPLIFETIME(ADBDPlayer, _blindnessRemainingTime);
    DOREPLIFETIME(ADBDPlayer, _screenAspectRatio);
}
void ADBDPlayer::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    if (this->IsPreviewWorld() == false)
    {
        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (DBDGameInstance != nullptr)
        {
            DBDGameInstance->AddPlayer(this);
        }
    }

    if (this->Role == ROLE_Authority)
    {
        if (this->Interactable != nullptr)
        {
            FActorSpawnParameters SpawnParams;
            SpawnParams.Owner = this;
            SpawnParams.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

            AInteractable* SpawnedInteractable = this->GetWorld()->SpawnActor<AInteractable>(this->Interactable, SpawnParams);
            this->_interactable = SpawnedInteractable;

            if (this->_interactable != nullptr)
            {
                this->_interactable->AttachToActor(this, FAttachmentTransformRules::KeepRelativeTransform);

                if (this->RootComponent != nullptr)
                {
                    this->_spawnPosition = this->RootComponent->GetComponentLocation();
                }
            }
        }

        this->SetAutonomousProxy(true);
    }

    if (this->CharacterMovement != nullptr)
    {
        this->_originalGroundFriction = this->CharacterMovement->GroundFriction;
    }

    this->InitializeTunableValues();

    if (this->IsPreviewWorld() == false)
    {
        if (this->Mesh != nullptr)
        {
            UAnimInstance* AnimInstance = this->Mesh->GetAnimInstance();
            if (AnimInstance != nullptr)
            {
                AnimInstance->OnMontageBlendingOut.AddDynamic(this, &ADBDPlayer::OnCurrentMontageBlendingOut);

                AnimInstance->OnMontageEnded.AddDynamic(this, &ADBDPlayer::OnCurrentMontageComplete);
            }
        }
    }
}
void ADBDPlayer::InitializeTunableValues()
{
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (DBDGameInstance == nullptr)
    {
        return;
    }

    UDBDDesignTunables* designTunables = DBDGameInstance->DesignTunables;

    if (IsValid(designTunables) == false)
    {
        return;
    }

    this->_recentlyBlindedCooldown = designTunables->GetTunableValue(TunableValues::RECENTLY_BLINDED_DURATION, false);

    this->BlindingChargeableComponent->DechargeRate = designTunables->GetTunableValue(TunableValues::BLINDNESS_DECHARGE_RATE, false);
    this->BlindingChargeableComponent->DechargeDelay = designTunables->GetTunableValue(TunableValues::BLINDNESS_DECHARGE_DELAY, false);
}
void ADBDPlayer::Destroyed()
{
    if (this->IsPreviewWorld() == false)
    {
        UGameInstance* GameInstance = this->GetGameInstance();

        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

        if (DBDGameInstance != nullptr)
        {
            DBDGameInstance->RemovePlayer(this);
        }
    }

    Super::Destroyed();

    if (this->Role == ROLE_Authority)
    {
        AInteractable* Interactable = this->_interactable;

        if (Interactable != nullptr)
        {
            if (Interactable->IsValidLowLevel() == true && Interactable->bActorIsBeingDestroyed == false)
            {
                this->GetWorld()->DestroyActor(Interactable, false, true);
            }
        }
    }

    UStateMachine* StateMachine = this->_SM;

    if (StateMachine != nullptr)
    {
        if (StateMachine->IsValidLowLevel() == true)
        {
            StateMachine->Stop();
        }
    }
}
UAnimMontage* ADBDPlayer::GetMontage(FAnimationMontageDescriptor AnimMontageID) const
{
    if (AnimMontageID.MontageID.IsNone())
    {
        return nullptr;
    }

    UMontagePlayer* MontagePlayerComp = this->_montagePlayer;

    if (MontagePlayerComp && MontagePlayerComp->IsA(UMontagePlayer::StaticClass()))
    {
        this->GetAnimTags(AnimMontageID.Tags);

        return MontagePlayerComp->GetAnimationMontage(AnimMontageID);
    }

    return nullptr;
}
float ADBDPlayer::GetMontageLength(FAnimationMontageDescriptor AnimMontageID) const
{
    float Length = 0.0f;

    UAnimMontage* Montage = this->GetMontage(AnimMontageID);

    if (Montage != nullptr && IsValid(Montage))
    {
        Length = Montage->CalculateSequenceLength();
    }

    return Length;
}
FMontagePlaybackDefinition ADBDPlayer::GetMontagePlaybackDefinition(FAnimationMontageDescriptor AnimMontageID, float PlayRate, bool IsFollower)
{
    FMontagePlaybackDefinition Result;

    this->GetAnimTags(AnimMontageID.Tags);

    Result.Descriptor = AnimMontageID;

    Result.PlayRate = PlayRate;
    Result.Follower = IsFollower;

    return Result;
}
UAnimMontage* ADBDPlayer::PlayMontage(FAnimationMontageDescriptor animMontageID, float playRate, bool isFollower)
{
    UMontagePlayer* LocalMontagePlayer = this->_montagePlayer;

    if (IsValid(LocalMontagePlayer) == true)
    {
        FAnimationMontageDescriptor DescriptorToPlay = animMontageID;

        this->GetAnimTags(DescriptorToPlay.Tags);

        return LocalMontagePlayer->Play(DescriptorToPlay, playRate, isFollower);
    }

    return nullptr;
}
void ADBDPlayer::StopMontage()
{
    UMontagePlayer* LocalMontagePlayer = this->_montagePlayer;

    if (IsValid(LocalMontagePlayer) == true)
    {
        LocalMontagePlayer->Stop(-1.0f);
    }
}
bool ADBDPlayer::IsPlayingMontage(FAnimationMontageDescriptor animMontageID) const
{
    UAnimMontage* Montage = this->GetMontage(animMontageID);

    return this->IsPlayingMontage(Montage);
}
bool ADBDPlayer::IsPlayingMontage(UAnimMontage* montage) const
{
    if (montage == nullptr)
    {
        return false;
    }

    USkeletalMeshComponent* Mesh = this->Mesh;

    if (Mesh != nullptr)
    {
        if (Mesh->IsPendingKill() == false)
        {
            UAnimInstance* AnimInstance = Mesh->GetAnimInstance();

            if (AnimInstance != nullptr)
            {
                if (AnimInstance->IsPendingKill() == false)
                {
                    if (montage->IsPendingKill() == false)
                    {
                        return AnimInstance->Montage_IsPlaying(montage);
                    }
                }
            }
        }
    }

    return false;
}
bool ADBDPlayer::IsPlayingAnyMontage() const
{
    USkeletalMeshComponent* Mesh = this->Mesh;

    if (Mesh != nullptr)
    {
        if (Mesh->IsPendingKill() == false)
        {
            UAnimInstance* AnimInstance = Mesh->GetAnimInstance();

            if (AnimInstance != nullptr)
            {
                if (AnimInstance->IsPendingKill() == false)
                {
                    return AnimInstance->Montage_IsPlaying(nullptr);
                }
            }
        }
    }

    return false;
}
UMontagePlayer* ADBDPlayer::GetMontagePlayer() const
{
    return this->_montagePlayer;
}
UAnimInstance* ADBDPlayer::GetAnimInstance()
{
    USkeletalMeshComponent* MeshComponent = this->Mesh;

    if (MeshComponent != nullptr)
    {
        if (MeshComponent->IsValidLowLevel() == true)
        {
            return MeshComponent->GetAnimInstance();
        }
    }

    return nullptr;
}
void ADBDPlayer::PawnClientRestart()
{
    Super::PawnClientRestart();

    this->OnClientRestart();
}
void ADBDPlayer::PossessedBy(AController* InController)
{
    Super::PossessedBy(InController);

    this->AuthorityHandleOfferingsOnSpawn();
}
void ADBDPlayer::BeginPlay()
{
    Super::BeginPlay();

    UWorld* world = this->GetWorld();

    if (world != nullptr)
    {
        ADBDGameState* dbdGameState = Cast<ADBDGameState>(world->GetGameState());

        if (dbdGameState != nullptr)
        {
            dbdGameState->OnEscapeDoorActivated.AddDynamic(this, &ADBDPlayer::OnEscapeDoorActivated);
            dbdGameState->OnLevelReadyToPlay.AddDynamic(this, &ADBDPlayer::OnLevelReadyToPlay);
            dbdGameState->AuthorityOnAllPlayerLoaded.AddDynamic(this, &ADBDPlayer::OnAllPlayerLoaded);
        }
    }

    if (GEngine != nullptr)
    {
        UDBDGameUserSettings* gameUserSettings = Cast<UDBDGameUserSettings>(GEngine->GetGameUserSettings());

        if (gameUserSettings != nullptr)
        {
            this->_invertLookUpAxis = gameUserSettings->GetInvertY();
        }
    }
}
const FPlayerPersistentData* ADBDPlayer::Local_GetPlayerPersistentData() const
{
    if (this->IsLocallyControlled())
    {
        UGameInstance* GameInstance = this->GetGameInstance();

        if (GameInstance != nullptr)
        {
            UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

            if (DBDGameInstance != nullptr && DBDGameInstance->IsPendingKill() == false)
            {
                UDBDPersistentData* DataManager = DBDGameInstance->_persistentData;

                if (DataManager != nullptr)
                {
                    return &DataManager->_localPlayerPersistentData;
                }
            }
        }
    }

    return nullptr;
}
const FPlayerPersistentData* ADBDPlayer::GetPlayerPersistentData() const
{
    APlayerState* PlayerState = this->GetPlayerState();

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);
    if (!DBDPlayerState)
    {
        return nullptr;
    }

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (GameInstance)
    {
        UDBDPersistentData* PersistentDataManager = GameInstance->GetPersistentDataManager();

        if (PersistentDataManager)
        {
            return PersistentDataManager->GetPlayerPersistentData(DBDPlayerState->UniqueId);
        }
    }

    return nullptr;
}
void ADBDPlayer::UpdateCustomizationMesh(const TArray<FName>& customization)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (GameInstance == nullptr)
    {
        return;
    }

    UCustomizedSkeletalMesh* CustomizedSkeletalMesh = Cast<UCustomizedSkeletalMesh>(this->GetComponentByClass(UCustomizedSkeletalMesh::StaticClass()));

    if (CustomizedSkeletalMesh == nullptr)
    {
        return;
    }

    if (GameInstance->IsValidLowLevel() == false)
    {
        return;
    }

    if (CustomizedSkeletalMesh->IsValidLowLevel() == false)
    {
        return;
    }

    for (const FName& CustomizationItemID : customization)
    {
        UDBDDesignTunables* DesignTunables = GameInstance->DesignTunables;

        if (DesignTunables != nullptr)
        {
            FCustomizationItemData* ItemData = DesignTunables->GetCustomizationItemData(CustomizationItemID, true);

            if (ItemData != nullptr)
            {
                bool bIsAssetValid = false;

                if (ItemData->ItemMesh.IsValid())
                {
                    bIsAssetValid = true;
                }
                else
                {
                    if (ItemData->ItemMesh.ToStringReference().ResolveObject() != nullptr)
                    {
                        bIsAssetValid = true;
                    }
                }

                if (bIsAssetValid == true)
                {
                    CustomizedSkeletalMesh->SwitchMesh(ItemData->Category, CustomizationItemID, true);
                }
            }
        }
    }
}
void ADBDPlayer::UpdateCustomizationMesh()
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (DBDPlayerState == nullptr)
    {
        return;
    }

    if (DBDPlayerState->IsValidLowLevel() == false)
    {
        return;
    }

    if (DBDPlayerState->IsActorBeingDestroyed() == true)
    {
        return;
    }

    this->UpdateCustomizationMesh(DBDPlayerState->PlayerData.CustomizationMesh);
}
ACollectable* ADBDPlayer::SpawnCollectedItem(FName ItemID)
{
    UE_LOG(GameFlow, Verbose, TEXT("Spawn Item: %s"), *ItemID.ToString());

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (GameInstance != nullptr)
    {
        FItemData* ItemData = GameInstance->DBDDesignTunables->GetItemData(ItemID, true);

        if (ItemData != nullptr)
        {
            UClass* ItemClass = ItemData->ItemBlueprint.Get();
            if (ItemClass == nullptr)
            {
                ItemClass = Cast<UClass>(GameInstance->StreamableManager.SynchronousLoad(ItemData->ItemBlueprint.ToSoftObjectPath()));
            }

            if (ItemClass != nullptr && IsValid(ItemClass))
            {
                FActorSpawnParameters SpawnParams;
                SpawnParams.ObjectFlags |= RF_Transient;
                SpawnParams.Owner = this;

                FVector SpawnLocation;
                FRotator SpawnRotation;

                if (this->Mesh != nullptr)
                {
                    SpawnLocation = this->Mesh->GetSocketLocation(this->CollectableAttachPoint);
                    SpawnRotation = this->Mesh->GetSocketRotation(this->CollectableAttachPoint);
                }
                else
                {
                    SpawnLocation = FVector::ZeroVector;
                    SpawnRotation = FRotator::ZeroRotator;
                }

                return this->GetWorld()->SpawnActor<ACollectable>(ItemClass, SpawnLocation, SpawnRotation, SpawnParams);
            }
        }
    }

    return nullptr;
}
void ADBDPlayer::Local_SpawnCollectedItem(FName itemID)
{
    ACollectable* SpawnedItem = this->SpawnCollectedItem(itemID);

    if (SpawnedItem != nullptr)
    {
        SpawnedItem->Local_SetCollected(this);
    }

    bool bItemFound = false;
    for (int32 i = 0; i < this->Inventory.Num(); i++)
    {
        if (this->Inventory[i] == SpawnedItem)
        {
            bItemFound = true;
            break;
        }
    }

    if (!bItemFound)
    {
        this->Inventory.Add(SpawnedItem);
    }

    this->UpdateLoadoutFromInventory();
}
void ADBDPlayer::Authority_SpawnLoadoutPerks()
{
    if (this->Role == ROLE_Authority)
    {
        ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (dbdPlayerState != nullptr)
        {
            UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

            if (dbdGameInstance != nullptr)
            {
                FUniqueNetIdRepl uniqueNetId = dbdPlayerState->UniqueId;

                UDBDPersistentData* persistentDataManager = dbdGameInstance->_persistentData;

                if (persistentDataManager != nullptr)
                {
                    FPlayerPersistentData* playerPersistentData = persistentDataManager->GetPlayerPersistentData(uniqueNetId);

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
}
void ADBDPlayer::Authority_SpawnPerk(FName perkID, int perkLevel)
{
    if (this->Role == ROLE_Authority &&
        perkID != LoadoutSlotDefaultValue::LOCKED &&
        perkID != LoadoutSlotDefaultValue::EMPTY &&
        perkID != NAME_None)
    {
        UE_LOG(LogGameFlow, Log, TEXT("Spawn Perk: %s"), *perkID.ToString());

        UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (dbdGameInstance != nullptr)
        {
            UDBDDesignTunables* designTunables = dbdGameInstance->DesignTunables;

            if (designTunables != nullptr)
            {
                FPerkProperties* perkData = designTunables->GetPerkData(perkID, true);

                if (perkData != nullptr)
                {
                    UClass* perkClass = perkData->PerkBlueprint.LoadSynchronous();

                    if (perkClass != nullptr)
                    {
                        UPerk* newPerk = NewObject<UPerk>(this, perkClass, NAME_None, RF_Transient, nullptr, true, nullptr);

                        if (newPerk != nullptr)
                        {
                            newPerk->Multicast_InitializePerk(perkID, perkLevel);
                            newPerk->RegisterComponent();

                            this->AddPerk(newPerk);
                        }
                    }
                }
            }
        }
    }
}
void ADBDPlayer::Server_SpawnPerk_Implementation(FName perkID, int64 perkLevel)
{
  this->Authority_SpawnPerk(perkID, perkLevel);
}
void ADBDPlayer::Server_RemovePerks_Implementation()
{
    if (this->Role == ROLE_Authority)
    {
        this->_perks.Empty();
    }
}
void ADBDPlayer::Authority_RemoveStatusEffectByID(FName statusEffectId, bool bRemoveAllWithID)
{
    if (this->Role == ROLE_Authority)
    {
        for (int i = this->_statusEffects.Num() - 1; i >= 0; i--)
        {
            UStatusEffect* statusEffect = this->_statusEffects[i];

            if (statusEffect != nullptr)
            {
                if (statusEffect->ID == statusEffectId)
                {
                    this->_statusEffects.RemoveAt(i);

                    statusEffect->DestroyComponent(false);

                    if (bRemoveAllWithID == false)
                    {
                        return;
                    }
                }
            }
        }
    }
}
void ADBDPlayer::Server_RemoveStatusEffectByID_Implementation(FName StatusEffectId, bool bRemoveAllWithID)
{
    this->Authority_RemoveStatusEffectByID(StatusEffectId, bRemoveAllWithID);
}
void ADBDPlayer::Server_RemoveStatusEffects_Implementation()
{
    if (this->Role == ROLE_Authority)
    {
        this->_statusEffects.Empty();
    }
}
void ADBDPlayer::Server_SpawnStatusEffect_Implementation(FName statusEffectID)
{
    this->Authority_SpawnStatusEffect(statusEffectID, this, 0.0f, 0);
}
UStatusEffect* ADBDPlayer::Authority_ImposeStatusEffect(FName statusEffectID, ADBDPlayer* originatingPlayer, float customParam, UGameplayModifierContainer* originatingEffect)
{
    if (this->Role == 3)
    {
        return this->Authority_SpawnStatusEffect(statusEffectID, originatingPlayer, customParam, originatingEffect);
    }

    return nullptr;
}
UStatusEffect* ADBDPlayer::Authority_SpawnStatusEffect(FName statusEffectId, ADBDPlayer* originatingPlayer, float customParam, UGameplayModifierContainer* originatingEffect)
{
    if (this->Role == ROLE_Authority)
    {
        UE_LOG(LogGameFlow, Log, TEXT("Spawn Status Effect: %s"), *statusEffectId.ToString());

        UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (dbdGameInstance != nullptr)
        {
            UDBDDesignTunables* designTunables = dbdGameInstance->DesignTunables;

            if (designTunables != nullptr)
            {
                FStatusEffectProperties* statusEffectData = designTunables->GetStatusEffectData(statusEffectId);

                if (statusEffectData != nullptr)
                {
                    UClass* effectClass = statusEffectData->StatusEffectBlueprint.LoadSynchronous();

                    if (effectClass != nullptr)
                    {
                        UStatusEffect* newStatusEffect = NewObject<UStatusEffect>(this, effectClass, NAME_None, RF_Transient, nullptr, true, nullptr);

                        if (newStatusEffect != nullptr)
                        {
                            newStatusEffect->RegisterComponent();

                            newStatusEffect->Multicast_InitializeStatusEffect(statusEffectId, originatingPlayer, customParam, originatingEffect);

                            this->AddStatusEffect(newStatusEffect);

                            return newStatusEffect;
                        }
                    }
                }
            }
        }
    }

    return nullptr;
}
UStatusEffect* ADBDPlayer::Authority_ImposeDynamicStatusEffect(FName statusEffectID, ADBDPlayer* originatingPlayer, float customParam, UGameplayModifierContainer* originatingEffect)
{
    UStatusEffect* newStatusEffect = nullptr;

    if (this->Role == 3)
    {
        newStatusEffect = NewObject<UStatusEffect>(this);

        if (newStatusEffect != nullptr)
        {
            newStatusEffect->RegisterComponent();

            newStatusEffect->Multicast_InitializeStatusEffect(statusEffectID, originatingPlayer, customParam, originatingEffect);

            this->AddStatusEffect(newStatusEffect);
        }
    }

    return newStatusEffect;
}
void ADBDPlayer::DispatchOnPostAddonsCreation()
{
    TArray<UItemAddon*> LocalItemAddons;

    IPerkOwnerInterface* PerkOwnerInterface = static_cast<IPerkOwnerInterface*>(this);
    if (PerkOwnerInterface != nullptr)
    {
        LocalItemAddons = PerkOwnerInterface->GetItemAddons();
    }

    for (int32 i = 0; i < LocalItemAddons.Num(); i++)
    {
        UItemAddon* CurrentAddon = LocalItemAddons[i];

        ACollectable* CurrentItem = this->GetItem();

        if (CurrentAddon != nullptr)
        {
            CurrentAddon->OnPostItemAddonsCreation(this, CurrentItem);
        }
    }

    if (this->Inventory.Num() > 0)
    {
        ACollectable* FirstItem = this->Inventory[0];

        if (FirstItem != nullptr)
        {
            if (FirstItem->IsValidLowLevel() == true && FirstItem->bActorIsBeingDestroyed == false)
            {
                FirstItem->OnPostItemAddonsCreation(this);
            }
        }
    }
}
void ADBDPlayer::Authority_SpawnLoadoutItemAddons()
{
    if (this->Role == 3)
    {
        APlayerState* playerState = this->PlayerState;

        if (playerState != nullptr)
        {
            ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(playerState);

            if (dbdPlayerState != nullptr)
            {
                UGameInstance* gameInstance = this->GetGameInstance();

                if (gameInstance != nullptr)
                {
                    UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(gameInstance);

                    if (dbdGameInstance != nullptr)
                    {
                        FUniqueNetIdRepl uniqueNetId = dbdPlayerState->UniqueId;

                        UDBDPersistentData* persistentDataManager = dbdGameInstance->_persistentData;

                        if (persistentDataManager != nullptr)
                        {
                            FPlayerPersistentData* playerPersistentData = persistentDataManager->GetPlayerPersistentData(uniqueNetId);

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

                                if (addonNamesToSpawn.Num() > 0)
                                {
                                    for (int i = 0; i < addonNamesToSpawn.Num(); i++)
                                    {
                                        FName addonName = addonNamesToSpawn[i];

                                        this->Authority_SpawnItemAddon(addonName);

                                        if (dbdGameInstance->GetCurrentGametypeAffectsProgression() == true)
                                        {
                                            dbdPlayerState->Client_RemoveItemFromInventory(addonName, false);
                                        }
                                    }
                                }

                                this->DispatchOnPostAddonsCreation();
                            }
                        }
                    }
                }
            }
        }
    }
}
void ADBDPlayer::Authority_SpawnItemAddon(FName addonID)
{
    if (this->Role == ROLE_Authority &&
        addonID != LoadoutSlotDefaultValue::LOCKED &&
        addonID != LoadoutSlotDefaultValue::EMPTY &&
        addonID != NAME_None)
    {
        UE_LOG(LogGameFlow, Log, TEXT("Spawn Addon: %s"), *addonID.ToString());

        UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (dbdGameInstance != nullptr)
        {
            UDBDDesignTunables* designTunables = dbdGameInstance->DesignTunables;

            if (designTunables != nullptr)
            {
                FItemAddonProperties* itemAddonData = designTunables->GetItemAddonData(addonID);

                if (itemAddonData != nullptr)
                {
                    UClass* addonClass = itemAddonData->ItemAddonBlueprint.LoadSynchronous();

                    if (addonClass != nullptr)
                    {
                        UObject* outerObject = nullptr;

                        if (itemAddonData->Type == EInventoryItemType::PowerAddOn)
                        {
                            outerObject = this;
                        }
                        else
                        {
                            if (this->Inventory.Num() > 0)
                            {
                                outerObject = this->Inventory[0];
                            }
                        }

                        if (IsValid(outerObject) == true)
                        {
                            UItemAddon* newItemAddon = NewObject<UItemAddon>(outerObject, addonClass, NAME_None, RF_Transient, nullptr, true, nullptr);

                            if (newItemAddon != nullptr)
                            {
                                newItemAddon->ID = addonID;
                                newItemAddon->InventoryItemType = itemAddonData->Type;

                                this->Authority_AddItemAddonToPlayer(newItemAddon);

                                newItemAddon->RegisterComponent();
                                newItemAddon->Multicast_InitializeItemAddon();
                                newItemAddon->Authority_OnCollectablePickedUp(this);
                            }
                        }
                    }
                }
            }
        }
    }
}
void ADBDPlayer::Server_SpawnItem_Implementation(FName itemID)
{
    this->SpawnCollectedItem(itemID);
}
void ADBDPlayer::Server_SpawnItemAddon_Implementation(FName addonID)
{
    this->Authority_SpawnItemAddon(addonID);
}
void ADBDPlayer::SetupStamina(float rechargeRate, float rechargeDelay)
{
    this->_staminaRechargeRate = rechargeRate;

    this->_staminaRechargeDelayTimer.Reset(rechargeDelay);

    UDBDUtilTimer::Stop(this->_staminaRechargeDelayTimer);
}
float ADBDPlayer::GetStamina() const
{
    return this->_stamina;
}
void ADBDPlayer::ConsumeStamina(float stamina)
{
    this->_stamina = FMath::Max(this->_stamina - stamina, 0.0f);

    UDBDUtilTimer::Reset(this->_staminaRechargeDelayTimer);
}
void ADBDPlayer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    this->UpdatePlayerCamera();

    bool bCurrentlyLocallyObserved = this->IsLocallyObserved();
    if (bCurrentlyLocallyObserved != this->_wasLocallyObserved)
    {
        this->_wasLocallyObserved = bCurrentlyLocallyObserved;
        this->OnLocallyObservedChanged(bCurrentlyLocallyObserved);
    }

    if (this->CharacterMovement != nullptr && IsValid(this->CharacterMovement))
    {
        FVector CurrentVelocity = this->CharacterMovement->Velocity;

        float AlphaAvg = 0.0f;
        if (this->AverageSpeedBufferTime > 0.0f)
        {
            AlphaAvg = FMath::Min(DeltaSeconds / this->AverageSpeedBufferTime, 1.0f);
        }
        this->_averageVelocity = FMath::Lerp(this->_averageVelocity, CurrentVelocity, AlphaAvg);

        float AlphaAlmost = 0.0f;
        if (this->AlmostCurrentSpeedBufferTime > 0.0f)
        {
            AlphaAlmost = FMath::Min(DeltaSeconds / this->AlmostCurrentSpeedBufferTime, 1.0f);
        }
        this->_almostCurrentVelocity = FMath::Lerp(this->_almostCurrentVelocity, CurrentVelocity, AlphaAlmost);
    }

    if (this->_staminaRechargeDelayTimer.IsDone())
    {
        this->_stamina = FMath::Min(this->_stamina + (this->_staminaRechargeRate * DeltaSeconds), 1.0f);
    }

    this->_staminaRechargeDelayTimer.Update(DeltaSeconds);
    this->_trapImmunityTimer.Update(DeltaSeconds);
    this->_postChaseTimer.Update(DeltaSeconds);

    if (this->IsLocallyControlled())
    {
        if (this->_emulateGamepadForMouseYaw)
        {

            this->AddControllerYawInput(this->_emulatedYawInput * this->GamePadTurnRate * DeltaSeconds);
        }
        else
        {
            this->_emulatedYawInput = 0.0f;
        }

        if (!this->_fastInteractInputPersistence.IsDone())
        {
            if (this->TryInteractionType(EInputInteractionType::VE_FastInteract, this))
            {
                this->_fastInteractInputPersistence.Stop();
            }
            this->_fastInteractInputPersistence.Update(DeltaSeconds);
        }

        if (this->_playerData->bUseItemInputPressed)
        {
        }
    }

    if (this->_isMontageMode)
    {
        if (this->Mesh != nullptr)
        {
            UAnimInstance* AnimInstance = this->Mesh->GetAnimInstance();
            if (AnimInstance && !AnimInstance->Montage_IsPlaying(nullptr))
            {
                this->OnMontageEndedWrapper();
            }
        }
    }

    if (this->HasAuthority())
    {
        if (this->GetWorld()->HasBegunPlay())
        {
            if (this->GetWorld()->GetGameState()->MatchState == MatchState::InProgress)
            {
                if (!this->_loadingTimer.IsDone())
                {
                    this->_loadingTimer.Update(DeltaSeconds);
                }

                if (this->_loadingTimer.IsDone())
                {
                    this->Server_PlayerReady();
                }

                if (!this->_playerData->bLoadoutSpawned && this->Local_IsLoadoutItemLoaded())
                {
                    UE_LOG(GameFlow, Log, TEXT("SetLoadoutSpawned."));
                    this->_playerData->bLoadoutSpawned = true;
                    this->_playerData->Server_LoadoutSpawned();
                }
            }
        }
    }

    if (!this->_smLaunched && this->_SM != nullptr)
    {
        this->StartStateMachine(this->IsLocallyControlled());
    }

    if (this->RootComponent != nullptr)
    {
        FVector CurrentPos = this->RootComponent->GetComponentLocation();
        this->_previousPosition = CurrentPos;

        this->SaveLastValidLocation(DeltaSeconds);
    }

    float ClampedPitch = this->ClampPitch();

    this->UpdateStrafeCamera(DeltaSeconds);

    if (this->_crouchPressed && !this->bIsCrouched)
    {
        this->Crouch();
    }

    this->_recentlyBlindedTimer.Update(DeltaSeconds);

    if (this->HasAuthority())
    {
        this->Authority_UpdateBlinded(DeltaSeconds);

    }

    static IConsoleVariable* CVarTestSpawnLoadout = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.TestSpawnLoadout"));
    if (CVarTestSpawnLoadout->GetInt() != 0 && this->HasAuthority())
    {
        this->TestSpawnLoadout();
    }
}
void ADBDPlayer::AuthorityHandleLoadoutOnSpawn()
{
    UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (dbdGameInstance != nullptr && this->Role == ROLE_Authority)
    {
        APlayerState* playerState = this->PlayerState;

        if (playerState != nullptr)
        {
            FUniqueNetIdRepl uniqueNetId = playerState->UniqueId;

            UDBDPersistentData* persistentDataManager = dbdGameInstance->_persistentData;

            if (persistentDataManager != nullptr)
            {
                FPlayerPersistentData* playerPersistentData = persistentDataManager->GetPlayerPersistentData(uniqueNetId);

                if (playerPersistentData != nullptr)
                {
                    const FGamePresetData& gamePresetData = persistentDataManager._gamePersistentData.GamePresetData;

                    playerPersistentData->Local_UpdateCharacterDataFromGamePreset(gamePresetData);
                }
            }
        }
    }
}
void ADBDPlayer::DBD_ToggleDebugInteractionInZone()
{
    this->_debugInteractionInZone = (this->_debugInteractionInZone == false);
}
void ADBDPlayer::DBD_DebugStartInteraction()
{
    if (this->IsLocallyControlled() == true)
    {
        this->TryInteractionType(EInputInteractionType::VE_Interact, this);

        if (this->_playerData != nullptr)
        {
            this->_playerData->_interactionInputPressed = true;
        }

        this->Server_SendInteractionInput(true);
    }
}
void ADBDPlayer::UpdateRTPCValues()
{
    if (this->IsLocallyObserved())
    {
        FRotator ControlRotation = FRotator::ZeroRotator;

        if (this->IsLocallyControlled() || this->Role == ROLE_Authority)
        {
            ControlRotation = this->GetControlRotation();
        }
        else
        {
            if (this->_playerData != nullptr)
            {
                ControlRotation = this->_playerData._controlRotation;
            }
        }

        ControlRotation.Normalize();

        float ListenerAngleValue = (float)((int)((ControlRotation.Yaw * 2.0f) - 0.5f) >> 1);

        FAkAudioDevice* AudioDevice = FAkAudioDevice::Get();
        if (AudioDevice != nullptr)
        {
            AudioDevice->SetRTPCValue(TEXT("AudioRTPC_Listener_Angle_Absolute"), ListenerAngleValue, 0, nullptr);
        }

        this->UpdateExteriorProximity();
    }
}
void ADBDPlayer::UpdateExteriorProximity()
{
    UWorld* World = this->GetWorld();
    if (World == nullptr)
    {
        return;
    }

    FVector PlayerLocation = FVector::ZeroVector;
    FRotator PlayerRotation = FRotator::ZeroRotator;

    if (this->RootComponent != nullptr)
    {
        PlayerLocation = this->RootComponent->GetComponentLocation();
        PlayerRotation = this->RootComponent->GetComponentRotation();
    }

    FVector ClosestPoint = FVector(FLT_MAX, FLT_MAX, FLT_MAX);
    FVector SecondClosestPoint = FVector(FLT_MAX, FLT_MAX, FLT_MAX);

    UClass* BorderTileClass = ABorderTile::StaticClass();
    if (BorderTileClass != nullptr)
    {
        for (TActorIterator<AActor> It(World, BorderTileClass); It; ++It)
        {
            AActor* Tile = *It;
            FBox Bounds = Tile->GetComponentsBoundingBox(false);

            FVector PointOnBox;
            PointOnBox.X = FMath::Clamp(PlayerLocation.X, Bounds.Min.X, Bounds.Max.X);
            PointOnBox.Y = FMath::Clamp(PlayerLocation.Y, Bounds.Min.Y, Bounds.Max.Y);
            PointOnBox.Z = FMath::Clamp(PlayerLocation.Z, Bounds.Min.Z, Bounds.Max.Z);

            float DistToNewSq = FVector::DistSquared(PlayerLocation, PointOnBox);
            float DistToClosestSq = FVector::DistSquared(PlayerLocation, ClosestPoint);

            if (DistToNewSq <= DistToClosestSq)
            {
                SecondClosestPoint = ClosestPoint;
                ClosestPoint = PointOnBox;
            }
        }
    }

    UClass* EscapeTileClass = AEscapeTile::StaticClass();
    if (EscapeTileClass != nullptr)
    {
        for (TActorIterator<AActor> It(World, EscapeTileClass); It; ++It)
        {
            AActor* Tile = *It;
            FBox Bounds = Tile->GetComponentsBoundingBox(false);

            FVector PointOnBox;
            PointOnBox.X = FMath::Clamp(PlayerLocation.X, Bounds.Min.X, Bounds.Max.X);
            PointOnBox.Y = FMath::Clamp(PlayerLocation.Y, Bounds.Min.Y, Bounds.Max.Y);
            PointOnBox.Z = FMath::Clamp(PlayerLocation.Z, Bounds.Min.Z, Bounds.Max.Z);

            float DistToNewSq = FVector::DistSquared(PlayerLocation, PointOnBox);
            float DistToClosestSq = FVector::DistSquared(PlayerLocation, ClosestPoint);

            if (DistToNewSq <= DistToClosestSq)
            {
                SecondClosestPoint = ClosestPoint;
                ClosestPoint = PointOnBox;
            }
        }
    }

    FAkAudioDevice* AudioDevice = FAkAudioDevice::Get();
    if (AudioDevice != nullptr)
    {

        FRotator TargetRot1 = FRotationMatrix::MakeFromXZ(ClosestPoint, FVector::UpVector).Rotator();
        FRotator DeltaRot1 = (TargetRot1 - PlayerRotation).GetNormalized();
        float Angle1 = DeltaRot1.Yaw;

        float Distance1 = FVector::Dist(PlayerLocation, ClosestPoint);

        AudioDevice->SetRTPCValue(TEXT("AudioRTPC_LimitPoint_Angle_01"), Angle1, 0, this);
        AudioDevice->SetRTPCValue(TEXT("AudioRTPC_LimitPoint_Distance_01"), Distance1, 0, this);

        FRotator TargetRot2 = FRotationMatrix::MakeFromXZ(SecondClosestPoint, FVector::UpVector).Rotator();
        FRotator DeltaRot2 = (TargetRot2 - PlayerRotation).GetNormalized();
        float Angle2 = DeltaRot2.Yaw;

        float Distance2 = FVector::Dist(PlayerLocation, SecondClosestPoint);

        AudioDevice->SetRTPCValue(TEXT("AudioRTPC_LimitPoint_Angle_02"), Angle2, 0, this);
        AudioDevice->SetRTPCValue(TEXT("AudioRTPC_LimitPoint_Distance_02"), Distance2, 0, this);
    }
}
FRotator ADBDPlayer::GetRepControlRotation() const
{
    if (this->IsLocallyControlled() || this->HasAuthority())
    {
        return this->GetControlRotation();
    }

    if (this->_playerData)
    {
        return this->_playerData->GetControlRotation();
    }

    return FRotator::ZeroRotator;
}
FVector ADBDPlayer::GetCameraAnchorLocation() const
{
    USceneComponent* Anchor = this->CameraAnchor;

    if (Anchor != nullptr)
    {
        if (Anchor->IsValidLowLevel() == true)
        {
            return Anchor->GetComponentLocation();
        }
    }

    if (this->GetRootComponent() != nullptr)
    {
        return this->GetRootComponent()->GetComponentLocation();
    }

    return FVector::ZeroVector;
}
void ADBDPlayer::SetupPlayerInputComponent(UInputComponent* InputComponent)
{
    InputComponent->BindAxis("MoveForward", this, &ADBDPlayer::OnMoveForwardInput);

    InputComponent->BindAxis("MoveRight", this, &ADBDPlayer::OnMoveRightInput);

    InputComponent->BindAxis("MoveUp", this, &ADBDPlayer::OnMoveUpInput);

    InputComponent->BindAxis("Turn", this, &APawn::Turn);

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
void ADBDPlayer::AddMovementInput(FVector WorldDirection, float ScaleValue, bool bForce)
{
    if (this->OnMovementInput.IsBound() == true)
    {
        this->Server_OnMovementInput(this);
    }

    APawn::AddMovementInput(WorldDirection, ScaleValue, bForce);

    if (this->Controller != nullptr)
    {
        ADBDPlayerController* PlayerController = Cast<ADBDPlayerController>(this->Controller);

        if (PlayerController != nullptr)
        {
            PlayerController->_hasMoveInputThisFrame = true;
        }
    }
}
void ADBDPlayer::Server_OnMovementInput_Implementation(ADBDPlayer* Player)
{
    this->OnMovementInput.Broadcast(Player);
}
void ADBDPlayer::OnMoveForwardInput(float Val)
{
    float LocalVal = Val;

    if (this->AllowNavigationInput != false)
    {
        if (this->AllowNavigationBackwardInput == false)
        {
            LocalVal = FMath::Max(Val, 0.0f);
        }

        this->MoveForward(LocalVal);
    }

    if (FMath::Abs(LocalVal) > 0.0001f)
    {
        FVector MovementVector = FVector::ForwardVector * LocalVal;

        if (this->MovementInputEvent.IsValid())
        {
            this->MovementInputEvent->_eventBuffer.Add(MovementVector);
        }
    }
}
void ADBDPlayer::MoveForward(float Val)
{
    if (this->Controller != nullptr && Val != 0.0f)
    {
        FRotator RotationToUse;

        if (this->CharacterMovement->IsMovingOnGround() ||
            this->CharacterMovement->IsFalling())
        {
            RotationToUse = this->GetActorRotation();
        }
        else
        {
            RotationToUse = this->Controller->GetControlRotation();
        }

        FVector Direction = FRotationMatrix(RotationToUse).GetScaledAxis(EAxis::X);

        Direction *= this->_movementSpeedMultiplier;

        this->AddMovementInput(Direction, Val);
    }
}
void ADBDPlayer::OnMoveRightInput(float Val)
{
    if (this->AllowNavigationInput != false)
    {
        this->MoveRight(Val);
    }

    if (FMath::Abs(Val) > 0.0001f)
    {
        FVector MovementVector = FVector::RightVector * Val;

        if (this->MovementInputEvent.IsValid())
        {
            this->MovementInputEvent->_eventBuffer.Add(MovementVector);
        }
    }
}
void ADBDPlayer::MoveRight(float Val)
{
    if (Val != 0.0f)
    {
        USceneComponent* RootComp = this->RootComponent;

        if (RootComp != nullptr)
        {
            FRotator ActorRotation = RootComp->GetComponentRotation();

            FRotationMatrix Matrix(ActorRotation);

            FVector RightVector = Matrix.GetScaledAxis(EAxis::Y);

            RightVector *= this->_movementSpeedMultiplier;

            this->AddMovementInput(RightVector, Val);
        }
    }
}
void ADBDPlayer::OnMoveUpInput(float Val)
{
    if (Val != 0.0f)
    {
        this->AddMovementInput(FVector::UpVector, Val, false);
    }

    if (FMath::Abs(Val) > 0.0001f)
    {
        FVector MovementVector = FVector::UpVector * Val;

        if (this->MovementInputEvent.IsValid())
        {
            this->MovementInputEvent->_eventBuffer.Add(MovementVector);
        }
    }
}
void ADBDPlayer::TurnAtRate(float Val)
{
    UCurveFloat* Curve = this->GamepadYawCurve;

    if (Curve != nullptr && IsValid(Curve))
    {
        float Sign = 0.0f;
        if (Val > 0.0f)
        {
            Sign = 1.0f;
        }
        else if (Val < 0.0f)
        {
            Sign = -1.0f;
        }

        float EvaluatedRate = Curve->FloatCurve.Eval(FMath::Abs(Val));

        this->_yawRateInput = EvaluatedRate * Sign;
    }
    else
    {
        this->_yawRateInput = Val;
    }
}
void ADBDPlayer::LookUpAtRate(float Val)
{
    UCurveFloat* PitchCurve = this->GamepadPitchCurve;

    if (PitchCurve != nullptr && PitchCurve->IsPendingKill() == false)
    {
        float Sign = (Val >= 0.0f) ? 1.0f : -1.0f;
        if (FMath::IsNearlyZero(Val)) Sign = 0.0f;

        float AbsVal = FMath::Abs(Val);
        Val = PitchCurve->GetFloatValue(AbsVal) * Sign;
    }

    float InvertMult = this->_invertLookUpAxis ? 1.0f : -1.0f;

    float DeltaPitch = Val * this->GamePadLookUpRate * this->GetWorld()->GetDeltaSeconds() * InvertMult;

    if (!FMath::IsNearlyZero(DeltaPitch))
    {
        AController* Ctrl = this->Controller;
        if (Ctrl != nullptr && Ctrl->IsLocalController())
        {
            ADBDPlayerController* DBDCtrl = Cast<ADBDPlayerController>(Ctrl);

            if (DBDCtrl != nullptr)
            {
                if (!DBDCtrl->IsLookInputIgnored())
                {
                    float FinalPitch = DeltaPitch * DBDCtrl->_constantPitchScale;

                    DBDCtrl->RotationInput.Pitch += FinalPitch;
                }
            }
        }
    }
}
void ADBDPlayer::Turn(float Val)
{
    if (!this->_cameraResetting)
    {
        if (this->_emulateGamepadForMouseYaw)
        {
            float AbsVal = FMath::Abs(Val);

            float Threshold = this->_emulatedYawMinimumInput * this->GetWorld()->DeltaTimeSeconds;

            if (AbsVal > Threshold)
            {
                this->_emulatedYawInputReleaseTimer.Reset(this->_emulatedYawInputReleaseTime);

                float NewInput = (Val * this->MouseTurnSpeedMultiplier * this->_emulatedYawInputStrength) + this->_emulatedYawInput;

                float Sign = 0.0f;
                if (NewInput > 0.0f)
                {
                    Sign = 1.0f;
                }
                else if (NewInput < 0.0f)
                {
                    Sign = -1.0f;
                }

                this->_emulatedYawInput = FMath::Min(FMath::Abs(NewInput), 1.0f) * Sign;
            }
        }
        else
        {
            this->DBDAddControllerYawInput(Val * this->MouseTurnSpeedMultiplier, false);
        }
    }
}
void ADBDPlayer::LookUp(float Val)
{
    if (this->_cameraResetting)
    {
        return;
    }

    if (!this->_invertLookUpAxis)
    {
        Val = -Val;
    }

    float ScaledVal = Val * this->MouseLookUpSpeedMultiplier;

    this->DBDAddControllerPitchInput(ScaledVal, false);
}
void ADBDPlayer::StopAllMovement()
{

    this->CharacterMovement->StopMovementImmediately();

    this->CharacterMovement->ConsumeInputVector();

    this->CharacterMovement->Velocity = FVector::ZeroVector;
}
void ADBDPlayer::ItemUsePressed()
{
    this->DoItemUsePressed();
}
void ADBDPlayer::ItemUseReleased()
{
    this->DoItemUseReleased();
}
void ADBDPlayer::DoItemUseReleased()
{
    this->IsLocallyControlled();

    this->Server_SendItemUseInput(false);

    this->_playerData->_useItemInputPressed = false;
}
void ADBDPlayer::DoItemUsePressed()
{
    this->TryInteractionType(EInputInteractionType::VE_ItemUse, this);

    if (this->_playerData != nullptr)
    {
        this->_playerData->_useItemInputPressed = true;
    }

    this->Server_SendItemUseInput(true);
}
void ADBDPlayer::ItemDropPressed()
{
    this->TryInteractionType(EInputInteractionType::VE_ItemDrop, this);

    if (this->_playerData != nullptr)
    {
        this->_playerData->_interactionInputPressed = true;
    }

    this->Server_SendItemDropInput(true);
}
void ADBDPlayer::ItemDropReleased()
{
    this->Server_SendItemDropInput(false);

    if (this->_playerData != nullptr)
    {
        this->_playerData->_interactionInputPressed = false;
    }
}
ADBDPlayerCameraManager* ADBDPlayer::GetCameraManager()
{
    ADBDPlayerController* Controller = this->GetPlayerController();

    if (Controller != nullptr)
    {
        APlayerCameraManager* CameraManager = Controller->PlayerCameraManager;

        if (CameraManager != nullptr)
        {
            return Cast<ADBDPlayerCameraManager>(CameraManager);
        }
    }

    return nullptr;
}
ADBDPlayerController* ADBDPlayer::GetPlayerController() const
{

    return Cast<ADBDPlayerController>(this->GetController());
}
void ADBDPlayer::Server_CheatDispatchOnPostItemAddonsCreation_Implementation()
{
    this->DispatchOnPostAddonsCreation();
}
void ADBDPlayer::Server_SendItemUseInput_Implementation(bool Pressed)
{
    if (this->_playerData != nullptr)
    {
        this->_playerData->_useItemInputPressed = Pressed;
    }

    this->DoUseItem(Pressed);
}
void ADBDPlayer::Server_SendItemUse_Implementation(bool pressed)
{
    this->DoUseItem(pressed);
}
void ADBDPlayer::DoUseItem(bool use)
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* FirstItem = this->Inventory[0];

        if (FirstItem != nullptr)
        {
            if (FirstItem->IsEquipped() == true)
            {
                if (use == true && FirstItem->CanUse() == true)
                {
                    bool bIsAlreadyActive = FirstItem->HasUseInteraction;

                    if (bIsAlreadyActive == false)
                    {
                        FirstItem->OnUse();
                    }
                }
                else
                {
                    FirstItem->OnUseReleased();
                }
            }
        }
    }
}
ACollectable* ADBDPlayer::GetItem() const
{
    if (this->Inventory.Num() > 0)
    {
        return this->Inventory[0];
    }

    return nullptr;
}
FName ADBDPlayer::GetItemID() const
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* FirstItem = this->Inventory[0];

        if (IsValid(FirstItem))
        {
            return FirstItem->ItemID;
        }
    }

    return LoadoutSlotDefaultValue::EMPTY;
}
bool ADBDPlayer::IsUsingAimItem() const
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* CurrentItem = this->Inventory[0];

        if (CurrentItem != nullptr)
        {
            if (CurrentItem->IsPendingKill() == false && CurrentItem->IsActorBeingDestroyed() == false)
            {

                bool bIsAimableItem = CurrentItem->AimOnUse;

                bool bIsCurrentlyAiming = CurrentItem->IsInUse;

                if (bIsAimableItem && bIsCurrentlyAiming)
                {
                    return true;
                }
            }
        }
    }

    return false;
}
void ADBDPlayer::Server_SendItemDropInput_Implementation(bool Pressed)
{
    if (this->_playerData != nullptr)
    {
        this->_playerData->_interactionInputPressed = Pressed;
    }

    if (this->Inventory.Num() > 0)
    {
        ACollectable* Item = this->Inventory[0];

        if (Item != nullptr)
        {
            if (Item->IsEquipped() != false)
            {
                this->Multicast_ConfirmItemDrop(Pressed);

                if (this->Inventory.Num() > 0)
                {
                    Item = this->Inventory[0];
                    if (Item != nullptr)
                    {
                        if (Pressed == false)
                        {
                            Item->UseReleased();
                        }
                    }
                }
            }
        }
    }
}
void ADBDPlayer::Server_PlayerReady_Implementation()
{
  this->_playerData->_gameLevelLoaded = true;
}
void ADBDPlayer::UpdateLoadoutFromInventory()
{
    if (this->IsControlled() == false)
    {
        return;
    }

    if (this->_isReadyToPlay == false)
    {
        return;
    }

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (GameInstance == nullptr || GameInstance->IsValidLowLevel() == false)
    {
        return;
    }

    APlayerState* PlayerState = this->PlayerState;

    if (PlayerState == nullptr ||
        PlayerState->IsValidLowLevel() == false ||
        PlayerState->IsActorBeingDestroyed() == true)
    {
        return;
    }

    FUniqueNetIdRepl UniqueIdRepl = PlayerState->UniqueId;

    FPlayerPersistentData* PlayerData = GameInstance->_persistentData->GetPlayerPersistentData(UniqueIdRepl);

    if (PlayerData == nullptr)
    {
        return;
    }

    bool bItemUpdateSuccessful = false;

    if (this->Inventory.Num() > 0)
    {
        ACollectable* InventoryItem = this->Inventory[0];

        if (InventoryItem != nullptr &&
            InventoryItem->IsValidLowLevel() == true &&
            InventoryItem->IsActorBeingDestroyed() == false)
        {

            PlayerData->CurrentLoadout.Item = InventoryItem->ItemID;

            PlayerData->CurrentLoadout.ItemAddOns.Empty();

            TArray<UItemAddon*> ItemAddons = InventoryItem->GetItemAddons();

            for (int32 AddonIndex = 0; AddonIndex < 2; ++AddonIndex)
            {
                UItemAddon* CurrentAddon = nullptr;

                if (AddonIndex < ItemAddons.Num())
                {
                    CurrentAddon = ItemAddons[AddonIndex];
                }

                if (CurrentAddon == nullptr || CurrentAddon->IsValidLowLevel() == false)
                {

                    FString AnalyticsMessage = TEXT("Inventory_InvalidAddonRef");
                    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;

                    UBHVRAnalytics::RecordEvent(AnalyticsMessage, AnalyticsAttributes);

                    PlayerData->CurrentLoadout.ItemAddOns.Add(LoadoutSlotDefaultValue::EMPTY);
                }
                else
                {

                    PlayerData->CurrentLoadout.ItemAddOns.Add(CurrentAddon->ID);
                }
            }

            bItemUpdateSuccessful = true;
        }
    }

    if (bItemUpdateSuccessful == false)
    {

        FString LogMessage;

        if (this->Inventory.Num() > 0 && this->Inventory[0] == nullptr)
        {
             LogMessage = TEXT("[ADBDPlayer::UpdateLoadoutFromInventory] Inventory contains a null pointer");
        }
        else
        {
             LogMessage = TEXT("[ADBDPlayer::UpdateLoadoutFromInventory] Inventory contains a pointer to an invalid ACollectable object");
        }

        FString AnalyticsEventName = TEXT("Inventory_InvalidAddonRef");
        TArray<FAnalyticsEventAttribute> EmptyAttributes;

        UBHVRAnalytics::RecordEvent(AnalyticsEventName, EmptyAttributes);
        UDBDAnalytics::Log(AnalyticsEventName, LogMessage, TEXT("D:\\Jenkins\\workspace\\DBD_DocCube_Ship\\UnrealEngine\\DeadByDaylight\\Source\\DeadByDaylight\\Player\\DBDPlayer.cpp"), 1956);

        PlayerData->CurrentLoadout.ClearItem();
    }

    if (PlayerData == GameInstance->GetLocalPlayerPersistentData())
    {
        FCharacterSavedProfileData* SavedProfile = GameInstance->GetLocalCharacterSavedProfileData();

        if (SavedProfile != nullptr)
        {
            SavedProfile->CharacterLoadoutData = PlayerData->CurrentLoadout;
        }
    }
}
void ADBDPlayer::Server_SetCustomization_Implementation(const TArray<FName>& customizationParts)
{
    this->Multicast_SetCustomization(customizationParts);
}
void ADBDPlayer::Multicast_SetCustomization_Implementation(const TArray<FName>& customizationParts)
{
    if (this->PlayerState != nullptr)
    {
        ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (dbdPlayerState != nullptr)
        {
            if (!dbdPlayerState->IsPendingKill())
            {
                dbdPlayerState->PlayerData.CustomizationMesh = customizationParts;

                this->UpdateCustomizationMesh();
            }
        }
    }
}
FVector ADBDPlayer::GetMovementSpeed() const
{
    FVector Velocity = this->GetVelocity();

    Velocity.Z = 0.0f;

    return Velocity;
}
FName ADBDPlayer::GetCollectableAttachPoint() const
{
    return this->CollectableAttachPoint;
}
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

    if (DBDGameInstance == nullptr || DBDGameInstance->IsPendingKill() == true)
    {
        return false;
    }

    APlayerController* LocalController = DBDGameInstance->GetLocalPlayerController();

    if (LocalController == nullptr)
    {
        return false;
    }

    ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(LocalController);

    if (DBDController == nullptr || DBDController->IsPendingKill() || DBDController->IsActorBeingDestroyed())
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
bool ADBDPlayer::TryInteractionType(EInputInteractionType interactionInputType, ADBDPlayer* requester)
{
    UInteractionDefinition* CurrentInteraction = nullptr;

    if (this->IsInteracting)
    {
        if (this->_interactionHandler != nullptr)
        {
            CurrentInteraction = this->_interactionHandler->_currentInteraction;
        }
    }

    ADBDPlayer* InteractingPlayer = this->_interactingPlayer;
    if (InteractingPlayer != nullptr)
    {
        if (IsValid(InteractingPlayer) && InteractingPlayer->IsValidImpl())
        {
            return false;
        }
    }

    if (CurrentInteraction != nullptr && IsValid(CurrentInteraction))
    {
        UInteractionDefinition* NewInteraction = this->_interactionHandler->GetAvailableInteraction(interactionInputType);

        if (NewInteraction != nullptr && IsValid(NewInteraction))
        {
            if (NewInteraction->CanOverrideInteraction(CurrentInteraction))
            {
                return this->TryInteraction(NewInteraction, requester, true);
            }
        }

        return false;
    }

    return this->_interactionHandler->TryFirstAvailableInteractionOfType(interactionInputType, requester);
}
bool ADBDPlayer::TryInteraction(UInteractionDefinition* interaction, ADBDPlayer* requester, bool force)
{
    if (!IsValid(interaction))
    {
        return false;
    }

    ADBDPlayer* InteractingPlayer = this->_interactingPlayer;
    if (InteractingPlayer != nullptr)
    {
        if (IsValid(InteractingPlayer) && InteractingPlayer->IsValidImpl())
        {
            return false;
        }
    }

    if (!this->IsInteracting || force)
    {
        if (this->_interactionHandler != nullptr)
        {
            EInputInteractionType InputType = interaction->InteractionInputType;

            return this->_interactionHandler->TryInteraction(interaction, InputType, requester, force);
        }
    }

    return false;
}
void ADBDPlayer::InteractionInputPressed()
{
    this->TryInteractionType(EInputInteractionType::VE_Interact, this);

    if (this->_playerData != nullptr)
    {
        this->_playerData->_interactionInputPressed = true;
    }

    this->Server_SendInteractionInput(true);
}
void ADBDPlayer::InteractionInputReleased()
{
    if (this->_playerData != nullptr)
    {
        this->_playerData->_interactionInputPressed = false;
    }

    this->Server_SendInteractionInput(false);
}
void ADBDPlayer::FastInteractionInputPressed()
{
    bool bInteractionStarted = this->TryInteractionType(EInputInteractionType::VE_FastInteract, this);

    if (bInteractionStarted == true)
    {
        UDBDUtilTimer::Stop(this->_fastInteractInputPersistence);
    }
    else
    {
        if (this->IsInteracting == false)
        {
            static const FName FAST_INTERACT_INPUT_PERSISTENCE_TIME = FName("FastInteractInputPersistenceTime");
            float PersistenceTime = this->GetNonPlayerSpecificTunableValue(FAST_INTERACT_INPUT_PERSISTENCE_TIME);

            this->_fastInteractInputPersistence.Reset(PersistenceTime);
        }
    }

    if (this->_playerData != nullptr)
    {
        this->_playerData->_fastInteractionInputPressed = true;
    }

    this->Server_SendFastInteractionInput(true);
}
void ADBDPlayer::FastInteractionInputReleased()
{
    if (this->_playerData != nullptr)
    {
        this->_playerData->_fastInteractionInputPressed = false;
    }

    this->Server_SendFastInteractionInput(false);
}
void ADBDPlayer::CrouchInputPressed()
{
    this->_crouchPressed = true;

    this->DBDCrouch();

    if (this->IsUsingAimItem() == true)
    {
        this->Server_SendItemUse(false);
    }
}
void ADBDPlayer::CrouchInputReleased()
{
    this->_crouchPressed = false;

    this->DBDUnCrouch();
}
bool ADBDPlayer::IsDashing() const
{
    const IPerkManagerOwnerInterface* PerkOwnerInterface = static_cast<const IPerkManagerOwnerInterface*>(this);

    UPerkManager* PerkManager = PerkOwnerInterface->GetPerkManager();

    if (PerkManager != nullptr)
    {
        if (PerkManager->IsPendingKill() == false)
        {
            TArray<UGameplayModifierContainer*> CombinedEffects;

            PerkManager->GetAllEffects(CombinedEffects, EGameplayModifierSource::VE_All);

            for (int32_t i = 0; i < CombinedEffects.Num(); i++)
            {
                UGameplayModifierContainer* Effect = CombinedEffects[i];

                if (Effect != nullptr)
                {
                    if (Effect->IsPendingKill() == false)
                    {
                        if (Effect->HasFlag(EGameplayModifierFlag::VE_Dash) == true)
                        {
                            if (Effect->m_bIsApplicable != false)
                            {
                                return true;
                            }
                        }
                    }
                }
            }
        }
    }

    return false;
}
void ADBDPlayer::Server_SendFastInteractionInput_Implementation(bool pressed)
{
  this->_playerData->_fastInteractionInputPressed = pressed;
}
void ADBDPlayer::Server_SendInteractionInput_Implementation(bool pressed)
{
    if (pressed != false)
    {
        if (this->_interactionHandler != nullptr)
        {
            if (this->_interactionHandler->_requestedInteraction != nullptr)
            {
                this->_interactionHandler->InteractionPressDelegate.ExecuteIfBound();
            }
        }
    }

    if (this->_playerData != nullptr)
    {
        this->_playerData->_interactionInputPressed = pressed;
    }
}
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
bool ADBDPlayer::HasInInventory(TSubclassOf<ACollectable> item)
{
    ACollectable** FoundItemPtr = this->Inventory.FindByPredicate([item](ACollectable* InItem)
    {
        if (InItem != nullptr)
        {
            if (InItem->IsA(item) == true)
            {
                return true;
            }
        }
        return false;
    });

    if (FoundItemPtr != nullptr)
    {
        return true;
    }

    return false;
}
void ADBDPlayer::UseInventoryItem()
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* Item = this->Inventory[0];

        if (Item != nullptr)
        {
            if (Item->IsValidLowLevel() == true)
            {
                UPerkManager* PerkManager = this->GetPerkManager();

                TArray<UGameplayModifierContainer*> CombinedEffects;

                PerkManager->GetAllEffects(CombinedEffects, EGameplayModifierSource::VE_All);

                bool bDoNotLoseItem = false;

                for (int32 i = 0; i < CombinedEffects.Num(); i++)
                {
                    UGameplayModifierContainer* Effect = CombinedEffects[i];

                    if (Effect != nullptr)
                    {
                        if (Effect->HasFlag(EGameplayModifierFlag::VE_DoNotLoseItemOnUse) == true && Effect->m_bIsApplicable == true)
                        {
                            bDoNotLoseItem = true;
                            break;
                        }
                    }
                }

                if (bDoNotLoseItem == false)
                {
                    this->Inventory.RemoveAt(0);

                    Item->Use();
                }
                else
                {

                    TArray<UItemAddon*> ItemAddons = Item->GetItemAddons();

                    TArray<UItemAddon*> AddonsToRemove = ItemAddons.FilterByPredicate([&](UItemAddon* Addon) {
                        if (ItemAddon->HasFlag(EGameplayModifierFlag::VE_DoNotLoseItemOnUse) == true)
                        {
                            return true;
                        }
                        return false;
                    });

                    for (int32 i = 0; i < AddonsToRemove.Num(); i++)
                    {
                        UItemAddon* Addon = AddonsToRemove[i];
                        if (Addon != nullptr)
                        {
                            Item->Authority_RemoveItemAddon(Addon);
                        }
                    }
                }
            }
        }
    }
}
void ADBDPlayer::AddToInventory(ACollectable* item)
{
    if (item != nullptr)
    {
        if (IsValid(item) == true)
        {
            if (this->Role == 3)
            {
                this->Multicast_AddToInventory(item);
            }
        }
    }
}
void ADBDPlayer::Multicast_AddToInventory_Implementation(ACollectable* item)
{
    if (item != nullptr)
    {
        if (!item->IsPendingKill() && !item->IsActorBeingDestroyed())
        {
            this->Inventory.AddUnique(item);

            this->UpdateLoadoutFromInventory();
        }
    }
}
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
void ADBDPlayer::RemoveStatusEffect(UStatusEffect* StatusEffect)
{
    if (StatusEffect != nullptr)
    {
        if (IsValid(StatusEffect))
        {
            this->_statusEffects.RemoveSwap(StatusEffect);

            StatusEffect->DestroyComponent(false);
        }
    }
}
bool ADBDPlayer::HasStatusEffect(FName statusEffectID) const
{
    for (int32_t i = 0; i < this->_statusEffects.Num(); ++i)
    {
        UStatusEffect* StatusEffect = this->_statusEffects[i];

        if (StatusEffect != nullptr)
        {
            if (StatusEffect->ID == statusEffectID)
            {
                return true;
            }
        }
    }

    return false;
}
void ADBDPlayer::RemoveFromInventory(ACollectable* Item)
{
    if (Item != nullptr)
    {
        if (IsValid(Item) && Item->bActorIsBeingDestroyed == false)
        {
            if (this->Role == ROLE_Authority)
            {
                this->Multicast_RemoveFromInventory(Item);
            }
        }
    }
}
void ADBDPlayer::Multicast_RemoveFromInventory_Implementation(ACollectable* item)
{
    if (item != nullptr)
    {
        if (IsValid(item) == true && item->bActorIsBeingDestroyed == false)
        {
            if (item->IsInUse == true && this->Inventory.Num() > 0)
            {
                ACollectable* currentItem = this->Inventory[0];

                if (currentItem != nullptr)
                {
                    if (currentItem->IsEquipped() == true)
                    {
                        currentItem->UseReleased();
                    }
                }
            }

            this->Inventory.RemoveSingle(item);

            this->UpdateLoadoutFromInventory();
        }
    }
}
void ADBDPlayer::ClearAndDestroyInventory()
{
    if (this->Role == ROLE_Authority)
    {
        this->Multicast_ClearAndDestroyInventory();
    }
}
void ADBDPlayer::Multicast_ClearAndDestroyInventory_Implementation()
{
    for (int32 i = 0; i < this->Inventory.Num(); i++)
    {
        AActor* Item = this->Inventory[i];

        if (Item != nullptr)
        {
            Item->Destroy(false, true);
        }
    }

    this->Inventory.Empty();

    this->UpdateLoadoutFromInventory();
}
void ADBDPlayer::Collect(ACollectable* item)
{
    if (!IsValid(item))
    {
        return;
    }

    if (this->Role == ROLE_Authority)
    {
        if (this->Inventory.Num() > 0)
        {
            bool bShouldDrop = true;

            if (item->ItemID == BEARTRAP_ID)
            {
                if (this->ArePlayersHandsFullOfBearTraps() == false)
                {
                    bShouldDrop = false;
                }
            }

            if (bShouldDrop)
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
void ADBDPlayer::Drop(ACollectable* item, const FVector& location, const FRotator& rotation, bool onDeath, bool adjustToGround)
{
    if (item != nullptr)
    {
        if (item->IsValidLowLevel() == true && item->bActorIsBeingDestroyed == false)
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
void ADBDPlayer::StartDrop(ACollectable* item)
{
    if (item != nullptr)
    {
        if (this->HasAuthority())
        {
            item->Authority_StartDrop();
        }
    }
}
void ADBDPlayer::TryDropCurrentItemOnDeath(const FVector& Location, const FRotator& Rotation)
{
    if (this->HasAuthority())
    {
        if (this->Inventory.Num() > 0)
        {
            ACollectable* CurrentItem = this->Inventory[0];

            if (IsValid(CurrentItem))
            {
                this->Drop(CurrentItem, Location, Rotation, true, true);
            }
        }
    }
    else
    {
        if (this->Inventory.Num() > 0)
        {
            ACollectable* CurrentItem = this->Inventory[0];

            if (IsValid(CurrentItem))
            {
                this->Server_Drop(CurrentItem, Location, Rotation, true);
            }
        }
    }
}
void ADBDPlayer::Server_Drop_Implementation(ACollectable* Item, const FVector& Location, const FRotator& Rotation, bool OnDeath)
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* ItemToDrop = this->Inventory[0];

        if (ItemToDrop != nullptr)
        {
            if (IsValid(ItemToDrop) && ItemToDrop->bActorIsBeingDestroyed == false)
            {
                this->Drop(ItemToDrop, Location, Rotation, OnDeath, true);
            }
        }
    }
}
void ADBDPlayer::Server_SendSecondaryActionPressed_Implementation()
{
    if (this->_interactionHandler != nullptr)
    {
        if (this->_interactionHandler->_requestedInteraction != nullptr)
        {
            this->_interactionHandler->SecondaryActionInteractionPressDelegate.ExecuteIfBound();
        }
    }
}
void ADBDPlayer::ClientCheatGhost()
{
    if (this->CharacterMovement != nullptr)
    {
        bool bShouldGhost = (this->CharacterMovement->bCheatFlying == 0);

        this->Server_Ghost(bShouldGhost);
    }
}
void ADBDPlayer::Server_Ghost_Implementation(bool ghost)
{
    this->Multicast_Ghost_Implementation(ghost);

    this->Multicast_Ghost(ghost);
}
void ADBDPlayer::Multicast_Ghost_Implementation(bool bGhost)
{
    this->SetActorEnableCollision(!bGhost);

    if (this->CharacterMovement != nullptr)
    {
        this->CharacterMovement->bCheatFlying = bGhost;

        EMovementMode NewMode = bGhost ? MOVE_Flying : MOVE_Walking;

        this->CharacterMovement->SetMovementMode(NewMode, 0);
    }
}
bool ADBDPlayer::TryFireScoreEvent(EDBDScoreTypes scoreType, float percentToAward, bool redirectToGameEventSystem)
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (this->HasAuthority())
    {
        if (DBDPlayerState != nullptr && IsValid(DBDPlayerState))
        {
            DBDPlayerState->FireScoreEvent(scoreType, percentToAward, redirectToGameEventSystem);
            return true;
        }
    }

    return false;
}
bool ADBDPlayer::Authority_TryForceEndOngoingScoreEvent(EDBDScoreTypes scoreType)
{
    if (this->Role == ROLE_Authority)
    {
        ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (dbdPlayerState != nullptr)
        {
            if (IsValid(dbdPlayerState) == true)
            {
                dbdPlayerState->Authority_ForceEndOngoingScoreEvent(scoreType);

                return true;
            }
        }
    }

    return false;
}
bool ADBDPlayer::Authority_TryForceCancelOngoingScoreEvent(EDBDScoreTypes scoreType)
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (dbdPlayerState != nullptr)
        {
            if (IsValid(dbdPlayerState) == true)
            {
                dbdPlayerState->_ongoingScoreEvents.RemoveAll([scoreType](const FOngoingScoreData& scoreData)
                {
                    return scoreData.ScoreType == scoreType;
                });

                return true;
            }
        }
    }

    return false;
}
UPlayerInteractionHandler* ADBDPlayer::GetPlayerInteractionHandler() const
{
    return this->_interactionHandler;
}
UPerkManager* ADBDPlayer::GetPerkManager() const
{
    return this->_perkManager;
}
bool ADBDPlayer::HasAnimMontageEnded() const
{

    if (this->MontageEndEvent->_events.Num() > 0)
    {
        return true;
    }

    return false;
}
bool ADBDPlayer::HasInteractionCancelledEvent() const
{
    if (this->InteractionCancelledEvent->Num() > 0)
    {
        return true;
    }

    return false;
}
EAttackType ADBDPlayer::GetAttackMontageEvent() const
{
    ConsumableEvent<EAttackType>* EventObject = this->AttackMontageEvent.Get();

    if (EventObject != nullptr)
    {
        if (EventObject->_eventBuffer.Num() > 0)
        {
            EAttackType Result = EventObject->_eventBuffer[0];

            EventObject->_eventBuffer.Empty();

            return Result;
        }
    }

    return EAttackType::VE_None;
}
EInteractionAnimation ADBDPlayer::GetCurrentInteractionAnimation() const
{
    return this->_interactionAnimation;
}
UInteractionDefinition* ADBDPlayer::GetCurrentInteraction() const
{
    UPlayerInteractionHandler* Handler = this->_interactionHandler;

    if (Handler != nullptr)
    {
        if (Handler->IsValidLowLevel() == true)
        {
            return Handler->_currentInteraction;
        }
    }

    return nullptr;
}
void ADBDPlayer::SetCurrentInteractionAnimation(EInteractionAnimation Anim)
{
    this->_interactionAnimation = Anim;
}
void ADBDPlayer::OnCurrentMontageComplete(UAnimMontage* MontageAsset, bool interrupted)
{
    this->OnMontageEndDelegate.ExecuteIfBound(MontageAsset, interrupted);

    if (this->MontageEndEvent.IsValid() == true)
    {
        PollableEvent<bool>* endEvent = this->MontageEndEvent.Get();

        if (endEvent != nullptr)
        {
            endEvent->Send(true);
        }
    }
}
void ADBDPlayer::OnCurrentMontageBlendingOut(UAnimMontage* MontageAsset, bool interrupted)
{
    this->OnMontageBlendingOutDelegate.ExecuteIfBound(MontageAsset, interrupted);
}
void ADBDPlayer::DebugPrint(const FString& InString)
{

    UE_LOG(LogInteraction, VeryVerbose, TEXT("___ %s ____ "), *InString);
}
bool ADBDPlayer::IsStrafing() const
{
    UCharacterMovementComponent* MovementComponent = this->CharacterMovement;

    if (MovementComponent != nullptr)
    {
        UDBDCharacterMovementComponent* DBDMovement = Cast<UDBDCharacterMovementComponent>(MovementComponent);

        if (DBDMovement != nullptr)
        {
            bool bAllowNavigation = DBDMovement->_allowNavigation;

            if (bAllowNavigation)
            {
                if (this->IsUsingStrafeItem())
                {
                    return true;
                }
            }
        }
    }

    return false;
}
bool ADBDPlayer::IsUsingStrafeItem() const
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* CurrentItem = this->Inventory[0];

        if (CurrentItem != nullptr)
        {
            if (CurrentItem->IsPendingKill() == false && CurrentItem->IsActorBeingDestroyed() == false)
            {

                bool bCanStrafe = CurrentItem->StrafeOnUse;

                bool bIsUsing = CurrentItem->IsInUse;

                if (bCanStrafe && bIsUsing)
                {
                    return true;
                }
            }
        }
    }

    return false;
}
void ADBDPlayer::UpdateStrafeCamera(float DeltaSeconds)
{
    USpringArmComponent* CameraBoom = this->CameraBoom;

    if (CameraBoom == nullptr)
    {
        return;
    }

    if (CameraBoom->IsValidLowLevel() == false)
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
bool ADBDPlayer::CheckTransitionInteraction()
{
    UPlayerInteractionHandler* InteractionHandler = this->_interactionHandler;

    if (InteractionHandler->_hasInteractionRequest)
    {
        UInteractionDefinition* RequestedInteraction = InteractionHandler->_requestedInteraction;

        if (IsValid(RequestedInteraction))
        {
            return RequestedInteraction->IsInteractionPossible(this, InteractionHandler->_requestedInteractionType, true);
        }
    }

    return false;
}
bool ADBDPlayer::CheckTransitionInterrupting() const
{
    UPlayerInteractionHandler* InteractionHandler = this->_interactionHandler;

    if (InteractionHandler->_hasInterruptionRequest)
    {
        UInterruptionDefinition* RequestedInterruption = InteractionHandler->_requestedInterruptionDefinition;

        if (IsValid(RequestedInterruption))
        {
            return true;
        }
    }

    return false;
}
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
bool ADBDPlayer::CheckTransitionBlink() const
{
    PollableEvent<bool>* EventPtr = this->BlinkEvent.Get();

    if (EventPtr->_events.Num() <= 0)
    {
        return false;
    }

    return EventPtr->_events[0];
}
void ADBDPlayer::SetPawnAuthoritativeMovement(bool enabled)
{
    UE_LOG(AuthoritativeMovement, Verbose, TEXT("%s AuthoritativeMovement set to %s"),
        *this->GetName(),
        enabled ? TEXT("True") : TEXT("False"));

    this->SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag::INTERACTION, enabled);
}
void ADBDPlayer::SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag FlagIndex, bool Enabled)
{
    int32 FlagMask = 1 << (int32)FlagIndex;

    if (Enabled)
    {
        this->_authoritativeMovementFlags._flags |= FlagMask;
    }
    else
    {
        this->_authoritativeMovementFlags._flags &= ~FlagMask;
    }

    if (UE_LOG_ACTIVE(AuthoritativeMovement, Verbose))
    {
        for (int32 i = 0; i < 5; i++)
        {
            bool bIsSet = (this->_authoritativeMovementFlags._flags & (1 << i)) != 0;

            UE_LOG(AuthoritativeMovement, Verbose, TEXT("[%s] %s set to %s"),
                *this->GetName(),
                *EnumToString((EAuthoritativeMovementFlag)i),
                bIsSet ? TEXT("True") : TEXT("False"));
        }
    }

    bool bAnyFlagSet = (this->_authoritativeMovementFlags._flags != 0);

    if (this->_authoritativeMovementComponent != nullptr)
    {
        this->_authoritativeMovementComponent->SetEnabled(bAnyFlagSet);
    }

    ECollisionResponse NewResponse = this->GetPawnCollisionChannel();

    if (this->CapsuleComponent != nullptr)
    {
        this->CapsuleComponent->SetCollisionResponseToChannel(ECC_Pawn, NewResponse);

        this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel3, NewResponse);
    }
}
void ADBDPlayer::OnInteractionZoneOverlap(UInteractionDefinition* interactionDef, bool overlapping)
{
    if (this->IsLocallyControlled() == true)
    {
        UPlayerInteractionHandler* interactionHandler = this->_interactionHandler;

        if (interactionHandler != nullptr)
        {
            if (overlapping == true)
            {
                interactionHandler->AddInteraction(interactionDef);
            }
            else
            {
                interactionHandler->RemoveInteraction(interactionDef);
            }
        }
    }

    this->OnInteractionZoneOverlapDelegate.ExecuteIfBound(interactionDef, overlapping);
}
void ADBDPlayer::SetGuidingPlayer(ADBDPlayer* GuidingPlayer)
{
    this->_guidingPlayer = GuidingPlayer;

    if (UE_LOG_ACTIVE(Interaction, Verbose))
    {
        FString GuidingPlayerName = TEXT("Null");

        if (GuidingPlayer != nullptr && IsValid(GuidingPlayer) && !GuidingPlayer->bActorIsBeingDestroyed)
        {
            if (GuidingPlayer->IsValidImpl())
            {
                GuidingPlayerName = GuidingPlayer->GetName();
            }
        }

        UE_LOG(Interaction, Verbose, TEXT("[%s] SetGuidingPlayer [%s]"), *this->GetName(), *GuidingPlayerName);
    }
}
ADBDPlayer* ADBDPlayer::GetGuidingPlayer() const
{
    return this->_guidingPlayer;
}
float ADBDPlayer::GetPercentMovementSpeed() const
{
    float MaxSpeed = this->GetMaximumMovementSpeed();

    if (this->_inParadise)
    {
        return 1.0f;
    }

    if (MaxSpeed > 0.0f)
    {
        FVector Velocity = this->GetVelocity();

        float CurrentSpeed2D = Velocity.Size2D();

        return CurrentSpeed2D / MaxSpeed;
    }

    return 0.0f;
}
bool ADBDPlayer::GetIsBeyondCrouchWalkSpeed() const
{
    return this->GetPercentMovementSpeed() > 0.2f;
}
bool ADBDPlayer::ShouldFall() const
{
    FCollisionShape CollisionShape = this->CapsuleComponent->GetCollisionShape();

    FVector Start = this->GetActorLocation();

    FVector End = Start - (this->GetActorUpVector() * this->MinFallHeight);

    FCollisionQueryParams Params;
    Params.AddIgnoredActor(this);
    Params.bFindInitialOverlaps = true;

    FHitResult OutHit;

    bool bHit = this->GetWorld()->SweepSingleByChannel(
        OutHit,
        Start,
        End,
        this->GetActorQuat(),
        ECollisionChannel::ECC_GameTraceChannel18,
        CollisionShape,
        Params,
        FCollisionResponseParams::DefaultResponseParam
    );

    return !bHit;
}
FRotator ADBDPlayer::GetPlayerDirection() const
{
    USceneComponent* RootComp = this->GetRootComponent();

    return this->GetActorRotation();
}
void ADBDPlayer::SetPlayerDirection(FRotator rotation)
{
    this->SetActorRotation(rotation, ETeleportType::None);

    if (this->bUseControllerRotationYaw)
    {
        ADBDPlayerController* PlayerController = this->GetPlayerController();

        if (PlayerController != nullptr && IsValid(PlayerController) && !PlayerController->bActorIsBeingDestroyed)
        {
            FRotator ControlRotation = PlayerController->GetControlRotation();

            ControlRotation.Yaw = rotation.Yaw;

            PlayerController->SetControlRotation(ControlRotation);
        }
    }
}
void ADBDPlayer::UpdatePlayerCamera()
{
    if (this->IsLocallyControlled() == false)
    {
        this->_cachedPlayerCamera.Reset();
        return;
    }

    ADBDPlayerController* PlayerController = this->GetPlayerController();

    int32 SizeX = 0;
    int32 SizeY = 0;

    if (PlayerController != nullptr)
    {
        PlayerController->GetViewportSize(SizeX, SizeY);
    }

    if (SizeY != 0)
    {
        float CurrentAspectRatio = (float)SizeX / (float)SizeY;

        if (CurrentAspectRatio != this->_screenAspectRatio)
        {
            this->Server_UpdateScreenAspectRatio(CurrentAspectRatio);
        }
    }

    TArray<UCameraComponent*, TInlineAllocator<24>> CameraComponents;
    this->GetComponents(CameraComponents);

    UCameraComponent* TargetCamera = nullptr;

    for (UCameraComponent* Component : CameraComponents)
    {
        if (Component->bIsActive == true)
        {
            TargetCamera = Component;
            break;
        }
    }

    if (TargetCamera != nullptr)
    {
        this->_cachedPlayerCamera = TargetCamera;
    }
    else
    {
        this->_cachedPlayerCamera.Reset();
    }
}
UObject* ADBDPlayer::GetPlayerCamera() const
{
    return this->_cachedPlayerCamera.Get();
}
void ADBDPlayer::Server_UpdateScreenAspectRatio_Implementation(const float value)
{
    this->_screenAspectRatio = value;
}
float ADBDPlayer::GetCameraAspectRatio() const
{
    return this->_screenAspectRatio;
}
void ADBDPlayer::SetMontageMode(bool montageMode)
{
    this->_isMontageMode = montageMode;
}
bool ADBDPlayer::CanAuthoritativePush()
{
    return (this->_authoritativeMovementFlags._flags & 0x0F) != 0;
}
bool ADBDPlayer::CanBeAuthoritativePushed()
{
    return (this->_authoritativeMovementFlags._flags == 0)
        && (this->GetPawnCollisionChannel() == ECR_Block)
        && (this->IsInteracting == false)
        && (this->IsSnapping() == false)
        && (this->_isInterrupting == false);
}
void ADBDPlayer::ClampPitch()
{
    if (this->IsLocallyControlled())
    {
        AController* CurrentController = this->Controller;

        if (CurrentController != nullptr)
        {
            FRotator Rotation = CurrentController->GetControlRotation();

            Rotation.Pitch = FMath::ClampAngle(Rotation.Pitch, this->PitchLimitLower, this->PitchLimitUpper);

            CurrentController->SetControlRotation(Rotation);
        }
    }
}
FAnimData* ADBDPlayer::GetAnimData()
{
    return &this->_animData;
}
void ADBDPlayer::Server_TeleportTo_Implementation(const FVector& DestLocation, const FRotator& DestRotation, bool bIsATest, bool bNoCheck)
{
    this->TeleportTo(DestLocation, DestRotation, bIsATest, bNoCheck);
}
void ADBDPlayer::SetCapsuleSize(float NewRadius, float NewHalfHeight, bool bUpdateOverlaps)
{
    float ClampedHalfHeight = FMath::Max(NewHalfHeight, NewRadius);

    float CurrentHalfHeight = this->CapsuleComponent->GetUnscaledCapsuleHalfHeight();

    ADBDPlayer* DefaultObject = this->GetClass()->GetDefaultObject<ADBDPlayer>();
    float DefaultCapsuleHalfHeight = DefaultObject->CapsuleComponent->GetUnscaledCapsuleHalfHeight();
    float HeightDelta = DefaultCapsuleHalfHeight - ClampedHalfHeight;

    this->RecalculateBaseEyeHeight();

    if (this->Mesh != nullptr)
    {
        float DefaultMeshZ = DefaultObject->Mesh->RelativeLocation.Z;
        this->Mesh->RelativeLocation.Z = HeightDelta + DefaultMeshZ;

        this->BaseTranslationOffset.Z = this->Mesh->RelativeLocation.Z;
    }

    this->CapsuleComponent->SetCapsuleSize(NewRadius, ClampedHalfHeight, bUpdateOverlaps);

    if (this->RootComponent != nullptr)
    {
        FVector NewLocation = this->GetActorLocation();
        NewLocation.Z -= (CurrentHalfHeight - ClampedHalfHeight);

        this->SetActorLocation(NewLocation, false, nullptr, ETeleportType::None);
    }
}
void ADBDPlayer::ResetCapsuleSize()
{
    if (this->_updateCapsuleSize != false)
    {
        ADBDPlayer* DefaultObject = this->GetClass()->GetDefaultObject<ADBDPlayer>();

        if (DefaultObject != nullptr)
        {
            UCapsuleComponent* DefaultCapsule = DefaultObject->CapsuleComponent;

            if (DefaultCapsule != nullptr)
            {
                float DefaultHalfHeight = DefaultCapsule->GetUnscaledCapsuleHalfHeight();
                float DefaultRadius = DefaultCapsule->GetUnscaledCapsuleRadius();

                this->SetCapsuleSize(DefaultRadius, DefaultHalfHeight, true);
            }
        }
    }
}
FVector ADBDPlayer::GetVelocity() const
{
    return Super::GetVelocity();
}
FVector ADBDPlayer::GetFeetPosition() const
{
    FVector ActorLocation = FVector::ZeroVector;
    if (this->GetRootComponent() != nullptr)
    {
        ActorLocation = this->GetRootComponent()->GetComponentLocation();
    }

    UCapsuleComponent* Capsule = this->CapsuleComponent;

    if (Capsule != nullptr)
    {
        FVector Scale3D = Capsule->GetComponentScale();

        float AbsScaleX = FMath::Abs(Scale3D.X);
        float AbsScaleY = FMath::Abs(Scale3D.Y);
        float AbsScaleZ = FMath::Abs(Scale3D.Z);

        float MinScale = FMath::Min(AbsScaleX, FMath::Min(AbsScaleY, AbsScaleZ));

        float ScaledHalfHeight = Capsule->CapsuleHalfHeight * MinScale;

        return ActorLocation - (FVector::UpVector * ScaledHalfHeight);
    }

    return ActorLocation;
}
FVector ADBDPlayer::GetFeetPositionAtTargetLocation(const FVector& location) const
{
    UCapsuleComponent* Capsule = this->CapsuleComponent;

    if (Capsule != nullptr)
    {
        FVector Scale3D = Capsule->GetComponentScale();

        float AbsScaleX = FMath::Abs(Scale3D.X);
        float AbsScaleY = FMath::Abs(Scale3D.Y);
        float AbsScaleZ = FMath::Abs(Scale3D.Z);

        float MinScale = FMath::Min(AbsScaleX, FMath::Min(AbsScaleY, AbsScaleZ));

        float ScaledHalfHeight = Capsule->CapsuleHalfHeight * MinScale;

        return location - (FVector::UpVector * ScaledHalfHeight);
    }

    return location;
}
FVector ADBDPlayer::GetMeshFeetPosition() const
{
    FVector Result = this->GetMesh()->GetComponentLocation();

    FVector CapsuleFeetPos = this->GetFeetPosition();

    Result.Z = CapsuleFeetPos.Z;

    return Result;
}
void ADBDPlayer::ToggleInvertLookUpAxis()
{
    this->_invertLookUpAxis = !this->_invertLookUpAxis;
}
void ADBDPlayer::SetInvertLookUpAxis(bool invert)
{
    this->_invertLookUpAxis = invert;
}
UInterruptionDefinition* ADBDPlayer::FindPossibleInterruption(const ADBDPlayer* interruptor) const
{
    if (this->_interactionHandler != nullptr)
    {
        UInteractionDefinition* CurrentInteraction = this->_interactionHandler->_currentInteraction;

        if (CurrentInteraction != nullptr && CurrentInteraction->IsValidLowLevel() == true)
        {
            UInteractor* Interactor = CurrentInteraction->GetInteractor();

            if (Interactor != nullptr && Interactor->IsValidLowLevel() == true)
            {
                return CurrentInteraction->FindPossibleInterruption(interruptor, this);
            }
        }
    }

    return nullptr;
}
bool ADBDPlayer::RequestInterruption(ADBDPlayer* OtherParty)
{
    return this->_interactionHandler->TryInterruption(OtherParty);
}
void ADBDPlayer::SetInParadise(bool inParadise)
{
    this->_inParadise = inParadise;
}
void ADBDPlayer::IsIncapacitated()
{
    return this->_inParadise;
}
void ADBDPlayer::Server_SetEnableCapsuleDynamicResize_Implementation(bool enabled)
{
    if (enabled == false)
    {
        this->ResetCapsuleSize();
    }

    this->_updateCapsuleSize = enabled;

    this->Multicast_SetEnableCapsuleDynamicResize(enabled);
}
void ADBDPlayer::Server_SetSlasherAutoAttackOnCamperInteractFrameDelay_Implementation(int frames)
{
    this->_framesForSlasherAutoAttackOnCamperInteract = frames;
}
void ADBDPlayer::Multicast_SetEnableCapsuleDynamicResize_Implementation(bool enabled)
{
    if (enabled == true)
    {
        this->_updateCapsuleSize = true;
    }
    else
    {
        this->ResetCapsuleSize();

        this->_updateCapsuleSize = false;
    }
}
void ADBDPlayer::AttachInteractor(UInteractor* interactor)
{
    this->_interactionHandler->_attachedInteractor = interactor;
}
void ADBDPlayer::DetachInteractor()
{
    if (this->_interactionHandler != nullptr)
    {
        this->_interactionHandler->_attachedInteractor = nullptr;
    }
}
bool ADBDPlayer::IsValidImpl() const
{
    UPlayerInteractionHandler* InteractionHandler = this->_interactionHandler;
    if (InteractionHandler == nullptr || InteractionHandler->IsPendingKill())
    {
        return false;
    }

    UDBDPlayerData* PlayerData = this->_playerData;
    if (PlayerData == nullptr || PlayerData->IsPendingKill())
    {
        return false;
    }

    UPawnMovementComponent* MovementComponent = this->GetMovementComponent();
    if (MovementComponent == nullptr || MovementComponent->IsPendingKill())
    {
        return false;
    }

    USkeletalMeshComponent* Mesh = this->Mesh;
    if (Mesh == nullptr || Mesh->IsPendingKill())
    {
        return false;
    }

    UAnimInstance* AnimInstance = Mesh->GetAnimInstance();
    if (AnimInstance == nullptr || AnimInstance->IsPendingKill())
    {
        return false;
    }

    return true;
}
bool ADBDPlayer::CanCrouch()
{
    if (this->CanCrouchGameSpecific() == false)
    {
        return false;
    }

    if (Super::CanCrouch() == false)
    {
        return false;
    }

    return true;
}
bool ADBDPlayer::CanCrouchGameSpecific()
{
    if (this->IsInteracting != false)
    {
        UPlayerInteractionHandler* InteractionHandler = this->_interactionHandler;
        if (IsValid(InteractionHandler) == false)
        {
            return false;
        }

        UInteractionDefinition* CurrentInteraction = InteractionHandler->_currentInteraction;
        if (IsValid(CurrentInteraction) == false)
        {
            return false;
        }

        if (CurrentInteraction->CanCrouch == false)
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
void ADBDPlayer::DBDCrouch()
{
    if (!this->bIsCrouched)
    {
        if (this->CanCrouchGameSpecific())
        {
            if (Super::CanCrouch())
            {
                this->Crouch(false);
            }
        }
    }
}
void ADBDPlayer::DBDUnCrouch()
{
    if (this->bIsCrouched)
    {
        this->UnCrouch(false);
    }
}
bool ADBDPlayer::IsCrouching() const
{
    if (this->bIsCrouched != false)
    {
        return true;
    }

    return false;
}
bool ADBDPlayer::IsUnintentionallyIncapacitated() const
{
    return this->IsIncapacitated();
}
void ADBDPlayer::SwitchToGamepadControlsFromAxis(float Val)
{
    if (Val > 0.0f && !this->_isUsingGamepad)
    {
        this->_isUsingGamepad = true;

        this->_onSwitchedInputControlsEvent.Broadcast(true);
    }
}
void ADBDPlayer::SwitchToGamepadControls()
{
    if (!this->_isUsingGamepad)
    {
        this->_isUsingGamepad = true;

        this->_onSwitchedInputControlsEvent.Broadcast(true);
    }
}
void ADBDPlayer::SwitchToKeyboardControls()
{
    if (this->_isUsingGamepad)
    {
        this->_isUsingGamepad = false;

        this->_onSwitchedInputControlsEvent.Broadcast(false);
    }
}
void ADBDPlayer::SetGroundFriction(float groundFriction)
{
    if (this->CharacterMovement != nullptr)
    {
        this->CharacterMovement->GroundFriction = groundFriction;
    }
}
void ADBDPlayer::ResetGroundFriction()
{
    if (this->CharacterMovement != nullptr)
    {
        this->CharacterMovement->GroundFriction = this->_originalGroundFriction;
    }
}
bool ADBDPlayer::GetEnableServerPositionUpdates() const
{
    return this->bReplicateMovement;
}
void ADBDPlayer::SetEnableServerPositionUpdates(bool Enable)
{
    if (this->CharacterMovement != nullptr)
    {
        if (this->IsReplicatingMovement() != Enable)
        {
            this->CharacterMovement->ClearSavedMoves();

            this->ResetMeshRelativePosition();
        }

        if (this->Role == ROLE_Authority)
        {
            this->SetReplicateMovement(Enable);

            if (this->IsLocallyControlled() == false)
            {
                if (this->Mesh != nullptr && IsValid(this->Mesh))
                {
                    this->Mesh->bAutonomousTickPose = Enable;
                }
            }
        }
        else
        {
            this->SetReplicateMovement(Enable);

            if (this->IsLocallyControlled() == false)
            {
                this->Role = Enable ? ROLE_SimulatedProxy : ROLE_AutonomousProxy;

                this->CharacterMovement->bIgnoreClientMovementErrorChecksAndCorrection = !Enable;
            }
        }
    }
}
void ADBDPlayer::SetIgnoreActorCollision(AActor* ActorToIgnore, bool Ignore)
{
    if (ActorToIgnore != nullptr && IsValid(ActorToIgnore) && !ActorToIgnore->bActorIsBeingDestroyed)
    {
        if (Ignore)
        {
            this->MoveIgnoreActorAdd(ActorToIgnore);

            UE_LOG(AuthoritativeMovement, Log, TEXT(">>> MoveIgnoreActorAdd %s."), *ActorToIgnore->GetName());
        }
        else
        {
            this->MoveIgnoreActorRemove(ActorToIgnore);

            UE_LOG(AuthoritativeMovement, Log, TEXT("<<< MoveIgnoreActorRemove %s."), *ActorToIgnore->GetName());
        }
    }
}
bool ADBDPlayer::IsInteractionInputPressed(EInputInteractionType interactionType) const
{
    switch (interactionType)
    {
        case EInputInteractionType::VE_Interact:
        case EInputInteractionType::VE_ItemInteract:
        case EInputInteractionType::VE_ItemDrop:
        {
            if (this->_playerData != nullptr)
            {
                return this->_playerData->_interactionInputPressed;
            }
            break;
        }

        case EInputInteractionType::VE_AttackInteract:
        {
            if (this->_playerData != nullptr)
            {
                return this->_playerData->_attackInputPressed;
            }
            break;
        }

        case EInputInteractionType::VE_ItemUse:
        {
            if (this->_playerData != nullptr)
            {
                return this->_playerData->_useItemInputPressed;
            }
            break;
        }

        case EInputInteractionType::VE_InteractMash:
        {
            if (this->_interactInputMasher != nullptr)
            {
                return this->_interactInputMasher->IsMashing();
            }
            break;
        }

        case EInputInteractionType::VE_LeftRightMash:
        {
            if (this->_wiggleAxisFlickMasher != nullptr)
            {
                return this->_wiggleAxisFlickMasher->IsMashing();
            }
            break;
        }

        case EInputInteractionType::VE_FastInteract:
        {
            if (this->_playerData != nullptr)
            {
                return this->_playerData->_fastInteractionInputPressed;
            }
            break;
        }

        case EInputInteractionType::VE_Action:
        {
            if (this->_playerData != nullptr)
            {
                return this->_playerData->_actionInputPressed;
            }
            break;
        }

        default:
        {
            return false;
        }
    }

    return false;
}
void ADBDPlayer::TriggerAnimNotify(EAnimNotifyType animNotifyType)
{

    if (animNotifyType == EAnimNotifyType::VE_Pickup)
    {
        if (this->OnAnimNotify_Pickup.IsBound())
        {
            this->OnAnimNotify_Pickup.Broadcast(this);
        }
    }
    else if (animNotifyType == EAnimNotifyType::VE_Release)
    {
        if (this->OnAnimNotify_Release.IsBound())
        {
            this->OnAnimNotify_Release.Broadcast(this);
        }
    }
}
bool ADBDPlayer::HasItem() const
{
    if (this->Inventory.Num() > 0)
    {
        return true;
    }

    return false;
}
int32 ADBDPlayer::GetItemCount() const
{
    return this->Inventory.Num();
}
int32 ADBDPlayer::GetItemCountByID(FName itemID) const
{
    int32 Count = 0;

    for (ACollectable* Item : this->Inventory)
    {
        if (IsValid(Item))
        {
            if (Item->ItemID == itemID)
            {
                Count++;
            }
        }
    }

    return Count;
}
bool ADBDPlayer::CanCollectExtraItem(ACollectable* item) const
{
    if (item->ItemID == BEARTRAP_ID)
    {
        if (this->ArePlayersHandsFullOfBearTraps() == false)
        {
            return true;
        }
    }

    return false;
}
bool ADBDPlayer::HasEquippedItem() const
{
    if (this->Inventory.Num() > 0)
    {
        ACollectable* FirstItem = this->Inventory[0];

        if (FirstItem != nullptr)
        {
            if (FirstItem->IsEquipped() == true)
            {
                return true;
            }
        }
    }

    return false;
}
void ADBDPlayer::EquipItem()
{
    if (this->Role == ROLE_Authority)
    {
        if (this->Inventory.Num() > 0)
        {
            ACollectable* FirstItem = this->Inventory[0];

            if (FirstItem != nullptr)
            {
                FirstItem->Equip();
            }
        }
    }
}
void ADBDPlayer::StoreItem()
{
    if (this->HasAuthority())
    {
        if (this->Inventory.Num() > 0)
        {
            ACollectable* ItemToStore = this->Inventory[0];

            if (ItemToStore != nullptr)
            {
                ItemToStore->Store();
            }
        }
    }
}
void ADBDPlayer::SetAllowNavigation(bool Enable)
{
    if (this->CharacterMovement != nullptr)
    {
        UDBDCharacterMovementComponent* DBDMovement = Cast<UDBDCharacterMovementComponent>(this->CharacterMovement);

        if (DBDMovement != nullptr)
        {
            DBDMovement->bAllowNavigation = Enable;
        }
    }
}
bool ADBDPlayer::IsAllowedNavigation() const
{
    UCharacterMovementComponent* MovementComponent = this->CharacterMovement;

    if (MovementComponent != nullptr)
    {
        UDBDCharacterMovementComponent* DBDMovement = Cast<UDBDCharacterMovementComponent>(MovementComponent);

        if (DBDMovement != nullptr)
        {
            return DBDMovement->_allowNavigation;
        }
    }

    return false;
}
float ADBDPlayer::GetMaxSpeed() const
{
    UCharacterMovementComponent* MovementComponent = this->GetCharacterMovement();

    if (!MovementComponent)
    {
        return 0.0f;
    }

    UDBDCharacterMovementComponent* DBDMovement = Cast<UDBDCharacterMovementComponent>(MovementComponent);

    if (DBDMovement)
    {
        return DBDMovement->GetMaxSpeed();
    }

    return 0.0f;
}
bool ADBDPlayer::HasMoveInput() const
{
    AController* Controller = this->Controller;

    if (Controller != nullptr)
    {
        if (Controller->IsPendingKill() == false && Controller->bActorIsBeingDestroyed == false)
        {
            ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(Controller);

            if (DBDController != nullptr)
            {
                return DBDController->_hasMoveInputThisFrame;
            }
        }
    }

    return false;
}
FString ADBDPlayer::GetCharacterAudioSurfaceName() const
{
    return this->GetLeftFootAudioSurfaceName();
}
void ADBDPlayer::SetCharacterAudioSurfaceName(FString Name)
{
    this->CharacterAudioSurfaceName = Name;
}
FString ADBDPlayer::GetLeftFootAudioSurfaceName() const
{
    return this->_leftFootSurface;
}
void ADBDPlayer::SetLeftFootAudioSurfaceName(FString name)
{
    this->_leftFootSurface = name;
}
FString ADBDPlayer::GetRightFootAudioSurfaceName() const
{
    return this->_rightFootSurface;
}
void ADBDPlayer::SetRightFootAudioSurfaceName(FString name)
{
    this->_rightFootSurface = name;
}
void ADBDPlayer::OnPickupStart(ADBDPlayer* Target)
{
    if (Target != nullptr)
    {
        if (IsValid(Target) && Target->bActorIsBeingDestroyed == false)
        {
            if (Target->IsValidImpl() != false)
            {
                Target->OnPickedupStart(this);
            }
        }
    }
}
void ADBDPlayer::OnPickupEnd(ADBDPlayer* Target)
{
    if (Target != nullptr)
    {
        if (IsValid(Target))
        {
            if (Target->bActorIsBeingDestroyed == false)
            {
                if (Target->IsValidImpl() != false)
                {
                    Target->OnPickedupEnd(this);
                }
            }
        }
    }
}
void ADBDPlayer::Server_FailInterruption_Implementation(ADBDPlayer *interruptee)
{
    this->AuthorityFailInterruption(interruptee);
}
bool ADBDPlayer::IsInMeathookZone() const
{
    UZoneDetectorComponent* ZoneDetector = this->_meatHookZoneDetector;

    if (ZoneDetector != nullptr)
    {
        if (ZoneDetector->IsPendingKill() == false)
        {
            if (ZoneDetector->_zones.Num() > 0)
            {
                return true;
            }
        }
    }

    return false;
}
void ADBDPlayer::Client_SendCancelInteraction_Implementation()
{
    UE_LOG(LogInteraction, Log, TEXT("Client_SendCancelInteraction_Implementation"));

    PollableEvent<bool>* cancelledEvent = this->InteractionCancelledEvent.Get();

    if (cancelledEvent != nullptr)
    {
        cancelledEvent->Send(true);
    }
}
AInteractable* ADBDPlayer::GetInteractable() const
{
    return this->_interactable;
}
FVector ADBDPlayer::GetBoneRelativeLocation(FName targetBone, FName relativeBone) const
{
    USkeletalMeshComponent* MeshComponent = this->GetMesh();

    if (MeshComponent != nullptr)
    {
        if (MeshComponent->IsValidLowLevel() == true)
        {
            FVector TargetLocation = MeshComponent->GetBoneLocation(targetBone, EBoneSpaces::WorldSpace);

            FVector RelativeBaseLocation = MeshComponent->GetBoneLocation(relativeBone, EBoneSpaces::WorldSpace);

            return TargetLocation - RelativeBaseLocation;
        }
    }

    return FVector::ZeroVector;
}
FVector ADBDPlayer::GetBoneLocation(FName name, EBoneSpaces::Type space) const
{
    USkeletalMeshComponent* MeshComponent = this->GetMesh();

    if (MeshComponent != nullptr)
    {
        if (MeshComponent->IsValidLowLevel() == true)
        {
            return MeshComponent->GetBoneLocation(name, space);
        }
    }

    return FVector::ZeroVector;
}
void ADBDPlayer::SetWorldCollisionResponse(ECollisionResponse response)
{
    this->CapsuleComponentSetCollisionResponseToChannel(ECC_WorldStatic, response);
    this->CapsuleComponentSetCollisionResponseToChannel(ECC_WorldDynamic, response);
}
void ADBDPlayer::DisplayDebug(UCanvas* Canvas, const FDebugDisplayInfo& DebugDisplay, float& YL, float& YPos)
{
    ACharacter::DisplayDebug(Canvas, DebugDisplay, YL, YPos);

    UWorld* World = this->GetWorld();

    if (World != nullptr)
    {
        for (TActorIterator<AActor> It(World); It; ++It)
        {
            AActor* CurrentActor = *It;

            ADBDPlayer* OtherPlayer = Cast<ADBDPlayer>(CurrentActor);

            if (OtherPlayer != nullptr && OtherPlayer != this)
            {
                TArray<USkeletalMeshComponent*, TInlineAllocator<24>> Components;

                OtherPlayer->GetComponents(Components, false);

                for (int32 Index = 0; Index < Components.Num(); Index++)
                {
                    USkeletalMeshComponent* MeshComponent = Components[Index];

                    if (MeshComponent != nullptr)
                    {
                        MeshComponent->DebugDrawBones(Canvas, true);
                    }
                }
            }
        }
    }
}
bool ADBDPlayer::HasActiveSkillCheck() const
{
    UPlayerInteractionHandler* InteractionHandler = this->_interactionHandler;

    if (InteractionHandler != nullptr)
    {
        if (InteractionHandler->IsPendingKill() == false)
        {
            USkillCheck* SkillCheck = InteractionHandler->_skillCheck;

            if (SkillCheck != nullptr)
            {
                if (SkillCheck->IsPendingKill() == false)
                {
                    if (SkillCheck->_activated != false)
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}
void ADBDPlayer::DeactivateSkillChecks()
{
    UPlayerInteractionHandler* InteractionHandler = this->_interactionHandler;

    if (InteractionHandler != nullptr)
    {
        if (InteractionHandler->IsValidLowLevel() == true)
        {
            USkillCheck* SkillCheck = InteractionHandler->_skillCheck;

            if (SkillCheck != nullptr)
            {
                if (SkillCheck->IsValidLowLevel() == true)
                {
                    if (SkillCheck->_activated == true)
                    {
                        SkillCheck->DeactivateSkillCheck(0.25f);
                    }
                }
            }
        }
    }
}
void ADBDPlayer::AddDetectionZone(EDetectionZone detectionZoneID, UPrimitiveComponent* zone)
{
    this->_detectionZoneMap.Emplace(detectionZoneID, zone);
}
UPrimitiveComponent* ADBDPlayer::GetDetectionZone(EDetectionZone detectionZoneID) const
{

    return this->_detectionZoneMap.FindRef(detectionZoneID);
}
void ADBDPlayer::SetAllDetectionZonesEnabled(bool Enabled)
{
    for (int32 i = 0; i < 13; i++)
    {
        UPrimitiveComponent* DetectionZone = this->GetDetectionZone((EDetectionZone)i);

        if (DetectionZone != nullptr && IsValid(DetectionZone))
        {
            if (DetectionZone->bGenerateOverlapEvents != Enabled)
            {
                DetectionZone->SetGenerateOverlapEvents(Enabled);
            }
        }
    }
}
void ADBDPlayer::SetDetectionZoneEnabled(EDetectionZone DetectionZoneID, bool Enabled)
{
    UPrimitiveComponent* Zone = this->GetDetectionZone(DetectionZoneID);

    if (Zone != nullptr && IsValid(Zone))
    {
        if (Zone->bGenerateOverlapEvents != Enabled)
        {
            Zone->SetGenerateOverlapEvents(Enabled);
        }
    }
}
bool ADBDPlayer::HasLineOfSightToTarget(ADBDPlayer* target) const
{
    if (target == nullptr)
    {
        return false;
    }

    if (target->IsPendingKill() == true)
    {
        return false;
    }

    if (target->IsActorBeingDestroyed() == true)
    {
        return false;
    }

    FVector StartLocation = this->Mesh->GetBoneLocation(FName("joint_Cam_01"), EBoneSpaces::WorldSpace);

    FVector EndLocation = target->Mesh->GetBoneLocation(FName("joint_TorsoC_01"), EBoneSpaces::WorldSpace);

    FCollisionObjectQueryParams ObjectQueryParams;
    ObjectQueryParams.ObjectTypesToQuery = 0x10000003;

    FCollisionQueryParams QueryParams;
    QueryParams.bFindInitialOverlaps = true;
    QueryParams.IgnoreMask = 0x100;

    UWorld* World = this->GetWorld();

    TArray<FHitResult> OutHits;

    bool bHit = World->LineTraceMultiByObjectType(OutHits, StartLocation, EndLocation, ObjectQueryParams, QueryParams);

    bool bHasLineOfSight = true;

    if (bHit == true)
    {
        for (const FHitResult& Hit : OutHits)
        {
            UPrimitiveComponent* HitComponent = Hit.Component.Get();

            if (this->FilterAttackBlockers(target, HitComponent) == true)
            {
                bHasLineOfSight = false;

            }
        }
    }

    return bHasLineOfSight;
}
ADBDPlayer* ADBDPlayer::FindClosestSlashablePlayerInDetectionZone(EDetectionZone detectionZoneID)
{
    UPrimitiveComponent* DetectionComponent = this->GetDetectionZone(detectionZoneID);

    return this->FindClosestSlashablePlayerInShape(DetectionComponent);
}
ADBDPlayer* ADBDPlayer::FindClosestSlashablePlayerInShape(UPrimitiveComponent* shape) const
{
    ADBDPlayer* ClosestPlayer = nullptr;

    if (shape != nullptr)
    {
        if (shape->IsValidLowLevel() == true)
        {
            float MinDistanceSquared = FLT_MAX;

            TArray<AActor*> OverlappingActors;
            TArray<UPrimitiveComponent*> OverlappingComponents;

            shape->GetOverlappingComponents(OverlappingComponents);

            for (int32 i = 0; i < OverlappingComponents.Num(); i++)
            {
                UPrimitiveComponent* OverlappedComponent = OverlappingComponents[i];

                if (OverlappedComponent->ComponentHasTag(UDBDTags::SLASHABLE) == true)
                {
                    AActor* OwnerActor = OverlappedComponent->GetOwner();

                    ADBDPlayer* TargetPlayer = Cast<ADBDPlayer>(OwnerActor);

                    if (TargetPlayer != nullptr)
                    {
                        if (TargetPlayer->IsValidLowLevel() == true &&
                            TargetPlayer->bActorIsBeingDestroyed == false &&
                            TargetPlayer->IsValidImpl() &&
                            TargetPlayer != this &&
                            this->CanSlash(TargetPlayer) == true &&
                            this->HasLineOfSightToTarget(TargetPlayer) == true)
                        {
                            float DistanceSquared = 0.0f;

                            FVector MyLocation = FVector::ZeroVector;
                            if (this->GetRootComponent() != nullptr)
                            {
                                MyLocation = this->GetRootComponent()->GetComponentLocation();
                            }

                            FVector TargetLocation = FVector::ZeroVector;
                            if (TargetPlayer->GetRootComponent() != nullptr)
                            {
                                TargetLocation = TargetPlayer->GetRootComponent()->GetComponentLocation();
                            }

                            DistanceSquared = FVector::DistSquared(MyLocation, TargetLocation);

                            bool bIsCloser = false;

                            bool bCurrentClosestIsHooked = false;
                            if (ClosestPlayer != nullptr)
                            {
                                ACamperPlayer* CamperClosest = Cast<ACamperPlayer>(ClosestPlayer);
                                if (CamperClosest != nullptr && CamperClosest->IsHooked() == true)
                                {
                                    bCurrentClosestIsHooked = true;
                                }
                            }

                            if (ClosestPlayer == nullptr || bCurrentClosestIsHooked || DistanceSquared < MinDistanceSquared)
                            {
                                ClosestPlayer = TargetPlayer;
                                MinDistanceSquared = DistanceSquared;
                            }
                        }
                    }
                }
            }
        }
    }

    return ClosestPlayer;
}
bool ADBDPlayer::FilterAttackBlockers(const ADBDPlayer* target, UPrimitiveComponent* blocker) const
{
    if (blocker != nullptr)
    {
        if (blocker->IsValidLowLevel() == true)
        {
            if (blocker->GetCollisionResponseToChannel(ECC_Pawn) == ECR_Block)
            {
                return this->IsBlockerValid(target, blocker);
            }
        }
    }

    return false;
}
bool ADBDPlayer::IsBlockerValid(const ADBDPlayer* target, UPrimitiveComponent* blocker) const
{
    bool bIsValid = true;

    if (target == nullptr)
    {
        return true;
    }

    if (target->IsPendingKill() == false && target->IsActorBeingDestroyed() == false)
    {
        if (target->IsValidImpl() == true)
        {
            UPlayerInteractionHandler* InteractionHandler = target->_interactionHandler;

            if (InteractionHandler != nullptr && InteractionHandler->IsPendingKill() == false)
            {
                UInteractionDefinition* CurrentInteraction = InteractionHandler->_currentInteraction;

                if (CurrentInteraction != nullptr && CurrentInteraction->IsPendingKill() == false)
                {
                    if (CurrentInteraction->OwnerBlocksAttack == false)
                    {
                        AActor* BlockerOwner = blocker->GetOwner();

                        if (BlockerOwner != nullptr &&
                            BlockerOwner->IsPendingKill() == false &&
                            BlockerOwner->IsActorBeingDestroyed() == false)
                        {
                            for (UActorComponent* Component : BlockerOwner->OwnedComponents)
                            {
                                if (Component == CurrentInteraction)
                                {
                                    bIsValid = false;
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    return bIsValid;
}
bool ADBDPlayer::CanInteract()
{
    if (this->IsInteracting)
    {
        return false;
    }

    ADBDPlayer* InteractingPlayer = this->_interactingPlayer;

    if (IsValid(InteractingPlayer))
    {
        if (InteractingPlayer->IsValidImpl())
        {
            return false;
        }
    }

    return true;
}
bool ADBDPlayer::HasGameEnded() const
{
    UWorld* World = this->GetWorld();

    if (World == nullptr)
    {
        return false;
    }

    if (World->IsPendingKill() != false)
    {
        return false;
    }

    AGameState* GameState = World->GameState;

    if (GameState == nullptr)
    {
        return false;
    }

    ADBDGameState* DBDGameState = Cast<ADBDGameState>(GameState);

    if (DBDGameState == nullptr)
    {
        return false;
    }

    if (DBDGameState->IsPendingKill() != false)
    {
        return false;
    }

    if (DBDGameState->bActorIsBeingDestroyed != false)
    {
        return false;
    }

    return DBDGameState->IsGameEnded;
}
bool ADBDPlayer::CanAttack()
{
    if (this->CanAttack_BP() == false)
    {
        return false;
    }

    if (this->CanAttack_Internal() == false)
    {
        return false;
    }
    return true;
}
void ADBDPlayer::Authority_OnSlashed(ADBDPlayer* attacker)
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        if (this->IsInteracting == true)
        {
            if (this->_interactionHandler != nullptr)
            {
                UInteractionDefinition* currentInteraction = this->_interactionHandler->_currentInteraction;

                if (IsValid(currentInteraction) == true)
                {
                    if (currentInteraction->CancelOnHit == true)
                    {
                        this->Client_SendCancelInteraction();
                    }
                }
            }
        }

        ADBDPlayer* guidingPlayer = this->_guidingPlayer;

        if (IsValid(guidingPlayer) == true)
        {
            if (guidingPlayer->IsValidImpl() == true)
            {
                UPlayerInteractionHandler* guideInteractionHandler = guidingPlayer->_interactionHandler;

                if (IsValid(guideInteractionHandler) == true)
                {
                    UInteractionDefinition* guideCurrentInteraction = guideInteractionHandler->_currentInteraction;

                    if (IsValid(guideCurrentInteraction) == true)
                    {
                        UInteractionDefinition* activeInteraction = guidingPlayer->GetCurrentInteraction();

                        if (activeInteraction != nullptr)
                        {
                            if (activeInteraction->CancelOnHit == true)
                            {
                                guidingPlayer->Client_SendCancelInteraction();
                            }
                        }
                    }
                }
            }
        }
    }
}
void ADBDPlayer::AppendPerksTo(TArray<UPerk*>& OutPerks) const
{

    for (int i = 0; i < this->_perks.Num(); i++)
    {
        UPerk* currentPerk = this->_perks[i];

        if (IsValid(currentPerk) == true)
        {
            OutPerks.Add(currentPerk);
        }
    }
}
void ADBDPlayer::AppendOfferingsTo(TArray<FOffering>& OutOfferings) const
{
    for (int i = 0; i < this->_offerings.Num(); i++)
    {
        OutOfferings.Add(this->_offerings[i]);
    }
}
void ADBDPlayer::AppendStatusEffectsTo(TArray<UStatusEffect*>& OutStatusEffects) const
{
    for (int i = 0; i < this->_statusEffects.Num(); i++)
    {
        UStatusEffect* currentEffect = this->_statusEffects[i];

        if (IsValid(currentEffect) == true)
        {
            OutStatusEffects.Add(currentEffect);
        }
    }
}
TArray<UItemModifier*> ADBDPlayer::GetItemModifiers() const
{
    TArray<UItemModifier*> Result;

    if (this->Inventory.Num() > 0)
    {
        ACollectable* Item = this->Inventory[0];

        if (IsValid(Item))
        {
            Result = Item->GetItemModifiers();
        }
    }

    return Result;
}
void ADBDPlayer::AuthorityTriggerSprint()
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        this->Multicast_TriggerSprint();
    }
}
void ADBDPlayer::AuthorityTriggerSprintWithParams(float duration, float cooldown, UCurveFloat* curve, FName effector)
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        this->Multicast_TriggerSprintWithParams(duration, curve, effector);
    }
}
void ADBDPlayer::Multicast_TriggerSprintWithParams_Implementation(float duration, UCurveFloat* curve, FName effector)
{
    UDBDCharacterMovementComponent* dbdMoveComp = Cast<UDBDCharacterMovementComponent>(this->GetMovementComponent());

    UDBDGameInstance* dbdGameInstance = nullptr;
    if (this->GetWorld() != nullptr)
    {
        dbdGameInstance = Cast<UDBDGameInstance>(this->GetWorld()->GetGameInstance());
    }

    if (dbdMoveComp != nullptr && IsValid(dbdMoveComp) == true &&
        dbdGameInstance != nullptr && IsValid(dbdGameInstance) == true)
    {
        UPerkManager* perkManager = this->GetPerkManager();

        if (perkManager != nullptr)
        {
            float modifier = perkManager->GetPerkModifier(EGameplayModifierType::VE_ModifySprintDuration, EGameplayModifierSource::VE_All);

            float finalDuration = (modifier + 1.0f) * duration;

            dbdMoveComp->_sprintSpeedBoostDurationTimer.Reset(finalDuration);

            dbdMoveComp->OnSprintMaxSpeedCurve = curve;

            dbdMoveComp->SprintEffector = effector;
        }
    }
}
void ADBDPlayer::Multicast_TriggerSprint_Implementation()
{
    UDBDCharacterMovementComponent* dbdMoveComp = Cast<UDBDCharacterMovementComponent>(this->GetMovementComponent());

    UDBDGameInstance* dbdGameInstance = nullptr;
    if (this->GetWorld() != nullptr)
    {
        dbdGameInstance = Cast<UDBDGameInstance>(this->GetWorld()->GetGameInstance());
    }

    if (dbdMoveComp != nullptr && IsValid(dbdMoveComp) == true &&
        dbdGameInstance != nullptr && IsValid(dbdGameInstance) == true)
    {
        UPerkManager* perkManager = this->GetPerkManager();

        if (perkManager != nullptr)
        {
            float modifier = perkManager->GetPerkModifier(EGameplayModifierType::VE_ModifySprintDuration, EGameplayModifierSource::VE_All);

            UDBDDesignTunables* tunables = dbdGameInstance->GetDesignTunables();

            float baseDuration = tunables->GetTunableValue(TunableValues::CAMPER_SPRINT_DURATION, true);

            float finalDuration = (modifier + 1.0f) * baseDuration;

            dbdMoveComp->_sprintSpeedBoostDurationTimer.Reset(finalDuration);

            dbdMoveComp->SprintEffector = FName(NAME_None);
        }
    }
}
bool ADBDPlayer::HasClearPathToTarget(FVector targetPosition) const
{
    FVector StartPosition = FVector::ZeroVector;

    if (this->RootComponent != nullptr)
    {
        StartPosition = this->RootComponent->GetComponentLocation();
    }

    UDBDUtilities::FCapsuleParams CapsuleParams;

    CapsuleParams.StepHeight = this->ClearPathTestStepHeight;
    CapsuleParams.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    CapsuleParams.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;

    CapsuleParams.Player = this;

    FHitResult OutHitResult;

    UWorld* World = this->GetWorld();

    return UDBDUtilities::HasClearPathToTarget(World, CapsuleParams, StartPosition, targetPosition, OutHitResult);
}
bool ADBDPlayer::HasClearPathToTargetWithIgnore(FVector targetPosition, const TArray<AActor*>& ignoreActors) const
{
    TSet<AActor*> IgnoredActorsSet;

    for (AActor* Actor : ignoreActors)
    {
        IgnoredActorsSet.Add(Actor);
    }

    FVector StartPosition = FVector::ZeroVector;
    if (this->RootComponent != nullptr)
    {
        StartPosition = this->RootComponent->GetComponentLocation();
    }

    UDBDUtilities::FCapsuleParams CapsuleParams;

    CapsuleParams.StepHeight = this->ClearPathTestStepHeight;
    CapsuleParams.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    CapsuleParams.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;

    CapsuleParams.IgnoreActors.Append(IgnoredActorsSet);

    CapsuleParams.Player = this;

    FHitResult OutHitResult;

    UWorld* World = this->GetWorld();

    return UDBDUtilities::HasClearPathToTarget(World, CapsuleParams, StartPosition, targetPosition, OutHitResult);
}
bool ADBDPlayer::HasClearPathToTarget(FVector targetPosition, const TSet<AActor*>* ignoreActors) const
{
    FVector StartPosition = FVector::ZeroVector;

    USceneComponent* RootComp = this->RootComponent;

    if (RootComp != nullptr)
    {
        StartPosition = RootComp->GetComponentLocation();
    }

    FHitResult OutHitResult;

    return this->HasClearPathToTarget(StartPosition, targetPosition, ignoreActors, OutHitResult);
}
bool ADBDPlayer::HasClearPathToTarget(FVector targetPosition, const TSet<AActor*>* ignoreActors, FHitResult* outHitResult) const
{
    FVector StartPosition = FVector::ZeroVector;

    USceneComponent* RootComp = this->RootComponent;

    if (RootComp != nullptr)
    {
        StartPosition = RootComp->GetComponentLocation();
    }

    return this->HasClearPathToTarget(StartPosition, targetPosition, ignoreActors, *outHitResult);
}
bool ADBDPlayer::HasClearPathToTarget(FVector StartPosition, FVector EndPosition, const TSet<AActor*>* IgnoreActors, FHitResult* OutHitResult) const
{
    UDBDUtilities::FCapsuleParams CapsuleParams;

    CapsuleParams.StepHeight = this->ClearPathTestStepHeight;
    CapsuleParams.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    CapsuleParams.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;

    if (IgnoreActors != nullptr)
    {
        CapsuleParams.IgnoreActors.Append(*IgnoreActors);
    }

    CapsuleParams.Player = this;

    UWorld* World = this->GetWorld();

    return UDBDUtilities::HasClearPathToTarget(World, CapsuleParams, StartPosition, EndPosition, *OutHitResult);
}
bool ADBDPlayer::HasClearPathToTarget(FVector StartPosition, FVector EndPosition, const TSet<AActor*>* IgnoreActors, FHitResult* OutHitResult, const TArray<FDBDResponseChannel>* AdditionalCollisionResponses) const
{
    UDBDUtilities::FCapsuleParams CapsuleParams;

    CapsuleParams.StepHeight = this->ClearPathTestStepHeight;
    CapsuleParams.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    CapsuleParams.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;

    if (IgnoreActors != nullptr)
    {
        CapsuleParams.IgnoreActors.Append(*IgnoreActors);
    }

    if (AdditionalCollisionResponses != nullptr)
    {
        if (AdditionalCollisionResponses->Num() > 0)
        {
            CapsuleParams.AdditionalCollisionResponses.Append(*AdditionalCollisionResponses);
        }
    }

    CapsuleParams.Player = this;

    UWorld* World = this->GetWorld();

    return UDBDUtilities::HasClearPathToTarget(World, CapsuleParams, StartPosition, EndPosition, *OutHitResult);
}
bool ADBDPlayer::IsLocationClear(FVector targetPosition) const
{
    FHitResult HitResult(ForceInit);
    HitResult.Time = 1.0f;

    UDBDUtilities::FCapsuleParams CapsuleParams;

    CapsuleParams.RadiusMultiplier = this->LocationClearTestRadiusMultiplier;
    CapsuleParams.HeightMultiplier = this->LocationClearTestHeightMultiplier;

    CapsuleParams.Player = this;

    UWorld* World = this->GetWorld();

    bool bIsClear = UDBDUtilities::IsLocationClear(World, CapsuleParams, targetPosition, HitResult);

    return bIsClear;
}
bool ADBDPlayer::IsLocationClear(FVector targetPosition, const TSet<AActor*>* ignoreActors, const TArray<FDBDResponseChannel>& additionalCollisionResponses) const
{
    FHitResult HitResult(ForceInit);
    HitResult.Time = 1.0f;

    return this->IsLocationClear(targetPosition, ignoreActors, additionalCollisionResponses, HitResult);
}
bool ADBDPlayer::IsLocationClear(FVector targetPosition, const TSet<AActor*>* ignoreActors, const TArray<FDBDResponseChannel>& additionalCollisionResponses, FHitResult& outHitResult) const
{
    UDBDUtilities::FCapsuleParams CapsuleParams;

    CapsuleParams.RadiusMultiplier = this->LocationClearTestRadiusMultiplier;
    CapsuleParams.HeightMultiplier = this->LocationClearTestHeightMultiplier;

    CapsuleParams.Player = this;

    if (ignoreActors != nullptr)
    {
        CapsuleParams.IgnoreActors.Append(*ignoreActors);
    }

    if (additionalCollisionResponses.Num() > 0)
    {
        CapsuleParams.AdditionalCollisionResponses.Append(additionalCollisionResponses);
    }

    UWorld* World = this->GetWorld();

    return UDBDUtilities::IsLocationClear(World, CapsuleParams, targetPosition, outHitResult);
}
FVector ADBDPlayer::FindFurthestClearLocationBetweenPoints(FVector startPosition, FVector targetPosition) const
{
    FHitResult OutHitResult;

    UDBDUtilities::FCapsuleParams Params;

    Params.StepHeight = this->ClearPathTestStepHeight;
    Params.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    Params.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;
    Params.Player = this;

    UWorld* World = this->GetWorld();

    return UDBDUtilities::FindFurthestClearLocationBetweenPoints(World, Params, startPosition, targetPosition, OutHitResult);
}
FVector ADBDPlayer::FindFurthestClearLocationBetweenPoints(FVector startPosition, FVector targetPosition, const TSet<AActor*>* ignoreActors, const TArray<FDBDResponseChannel>* additionalCollisionResponses) const
{
    FHitResult OutHitResult;

    return this->FindFurthestClearLocationBetweenPoints(startPosition, targetPosition, ignoreActors, additionalCollisionResponses, OutHitResult);
}
FVector ADBDPlayer::FindFurthestClearLocationBetweenPoints(FVector startPosition, FVector targetPosition, const TSet<AActor*>* ignoreActors, const TArray<FDBDResponseChannel>* additionalCollisionResponses, FHitResult& outHitResult) const
{
    outHitResult = FHitResult();

    UDBDUtilities::FCapsuleParams Params;

    Params.StepHeight = this->ClearPathTestStepHeight;
    Params.HeightMultiplier = this->ClearPathTestHeightMultiplier;
    Params.RadiusMultiplier = this->ClearPathTestRadiusMultiplier;
    Params.Player = this;

    if (ignoreActors != nullptr)
    {
        Params.IgnoreActors.Append(*ignoreActors);
    }

    if (additionalCollisionResponses != nullptr && additionalCollisionResponses->Num() > 0)
    {
        Params.AdditionalCollisionResponses.Append(*additionalCollisionResponses);
    }

    UWorld* World = this->GetWorld();

    return UDBDUtilities::FindFurthestClearLocationBetweenPoints(World, Params, startPosition, targetPosition, outHitResult);
}
float ADBDPlayer::GetClearPathTestCapsuleRadius() const
{
    UCapsuleComponent* Capsule = this->CapsuleComponent;

    if (Capsule != nullptr && Capsule->IsValidLowLevel() == true)
    {
        FVector Scale3D = Capsule->GetComponentScale();

        float AbsScaleX = FMath::Abs(Scale3D.X);
        float AbsScaleY = FMath::Abs(Scale3D.Y);
        float AbsScaleZ = FMath::Abs(Scale3D.Z);

        float MinScale = FMath::Min(AbsScaleX, FMath::Min(AbsScaleY, AbsScaleZ));

        float ScaledRadius = MinScale * Capsule->CapsuleRadius;

        return ScaledRadius * this->ClearPathTestRadiusMultiplier;
    }

    return 0.0f;
}
bool ADBDPlayer::IsUsingGamepad() const
{
    return this->_isUsingGamepad;
}
float ADBDPlayer::GetSprintDurationTimerPercentage() const
{
    UPawnMovementComponent* MoveComp = this->GetMovementComponent();

    UDBDCharacterMovementComponent* DBDMoveComp = Cast<UDBDCharacterMovementComponent>(MoveComp);

    if (DBDMoveComp)
    {
        return DBDMoveComp->SprintDurationTimer.GetPercentTimeLeft();
    }

    return 0.0f;
}
bool ADBDPlayer::IsSprinting() const
{
    UPawnMovementComponent* MovementComponent = this->GetMovementComponent();

    if (MovementComponent != nullptr)
    {
        UDBDCharacterMovementComponent* DBDMovement = Cast<UDBDCharacterMovementComponent>(MovementComponent);

        if (DBDMovement != nullptr && DBDMovement->IsPendingKill() == false)
        {

            return !DBDMovement->_sprintSpeedBoostDurationTimer.IsDone();
        }
    }

    return false;
}
bool ADBDPlayer::CanSprint() const
{
    UDBDCharacterMovementComponent* DBDMovementComponent = Cast<UDBDCharacterMovementComponent>(this->GetMovementComponent());

    if (IsValid(DBDMovementComponent) == false)
    {
        return false;
    }

    if (DBDMovementComponent->CanSprint() == false)
    {
        return false;
    }

    if (this->IsExhausted() != false)
    {
        return false;
    }

    return true;
}
bool ADBDPlayer::IsExhausted() const
{
    const IPerkManagerOwnerInterface* PerkOwnerInterface = static_cast<const IPerkManagerOwnerInterface*>(this);

    UPerkManager* PerkManager = PerkOwnerInterface->GetPerkManager();

    if (PerkManager != nullptr)
    {
        if (PerkManager->IsPendingKill() == false)
        {
            TArray<UGameplayModifierContainer*> CombinedEffects;

            PerkManager->GetAllEffects(CombinedEffects, EGameplayModifierSource::VE_All);

            for (int32_t i = 0; i < CombinedEffects.Num(); i++)
            {
                UGameplayModifierContainer* Effect = CombinedEffects[i];

                if (Effect != nullptr && Effect->IsPendingKill() == false)
                {
                    if (Effect->HasFlag(EGameplayModifierFlag::VE_IsExhausted) == true)
                    {
                        if (Effect->m_bIsApplicable != false)
                        {
                            return true;
                        }
                    }
                }
            }
        }
    }

    return false;
}
FName ADBDPlayer::GetSprintEffector() const
{
    UPawnMovementComponent* MoveComp = this->GetMovementComponent();

    UDBDCharacterMovementComponent* DBDMoveComp = Cast<UDBDCharacterMovementComponent>(MoveComp);

    if (DBDMoveComp)
    {
        return DBDMoveComp->SprintEffector;
    }

    return NAME_None;
}

void ADBDPlayer::SetFeetOnGround(bool feetOnGround)
{
    this->_feetAreOnGround = feetOnGround;
}
bool ADBDPlayer::GetFeetOnGround() const
{
    return this->_feetAreOnGround;
}
float ADBDPlayer::GetNonPlayerSpecificTunableValue(FName Key) const
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (GameInstance)
    {
        UDBDDesignTunables* Tunables = GameInstance->GetDesignTunables();

        if (IsValid(Tunables))
        {
            return Tunables->GetTunableValue(Key, false);
        }
    }

    return 0.0f;
}
float ADBDPlayer::GetTunableValue(FName Key, float DefaultValue, bool WarnIfRowMissing) const
{
    float OutValue = 0.0f;

    UDataTable* CharacterTable = this->TunableDB.Get();
    if (UDBDDesignTunables::GetTunableValue(CharacterTable, Key, OutValue))
    {
        return OutValue;
    }

    UDataTable* GlobalTable = this->GlobalTunableDB.Get();
    if (UDBDDesignTunables::GetTunableValue(GlobalTable, Key, OutValue))
    {
        return OutValue;
    }

    return this->GetMasterTunableValue(Key, DefaultValue, WarnIfRowMissing);
}
float ADBDPlayer::GetMasterTunableValue(FName key, float defaultValue, bool warnIfRowMissing) const
{
    UGameInstance* GameInstance = this->GetGameInstance();
    if (!GameInstance)
    {
        return defaultValue;
    }

    if (!GameInstance->IsA(UDBDGameInstance::StaticClass()))
    {
        return defaultValue;
    }

    auto* DesignTunables = Cast<UDBDGameInstance>(GameInstance)->GetDesignTunables();

    FString LookupKeyString;

    if (this->CharacterName.Len() > 0)
    {
        LookupKeyString = this->CharacterName + TEXT("_") + key.ToString();
    }
    else
    {
        LookupKeyString = key.ToString();
    }

    FName FinalKey(*LookupKeyString);

    return DesignTunables->GetTunableValue(FinalKey, defaultValue, warnIfRowMissing);
}
bool ADBDPlayer::CanInteractWith(const UInteractionDefinition* interaction)
{
    return !this->GetCharacterMovement()->IsFalling();
}
void ADBDPlayer::NotifyEquipedItemUpdated()
{
    this->OnEquippedItemUpdated.ExecuteIfBound();
}
ADBDPlayerState* ADBDPlayer::GetDBDPlayerState() const
{
    return Cast<ADBDPlayerState>(this->GetPlayerState());
}
void ADBDPlayer::OnLevelReadyToPlay()
{
    if (this->Role == ROLE_Authority)
    {
        this->Authority_SpawnLoadoutPerks();

        this->Authority_SpawnLoadoutItemAddons();
    }

    if (this->PlayerState != nullptr)
    {
        ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (dbdPlayerState != nullptr)
        {
            if (IsValid(dbdPlayerState) == true && dbdPlayerState->bActorIsBeingDestroyed == false)
            {
                dbdPlayerState->OnPlayerPawnBecomingActive();
            }
        }
    }

    this->_isReadyToPlay = true;
}
void ADBDPlayer::OnAllPlayerLoaded()
{
    if (this->Role == ROLE_Authority)
    {
        const FPlayerPersistentData* persistentData = this->GetPlayerPersistentData();

        if (persistentData != nullptr)
        {
            if (persistentData->SavedData.SharedData.SelectedCharacterCustomization.Num() != 0)
            {
                this->Multicast_SetCustomization(persistentData->SavedData.SharedData.SelectedCharacterCustomization);
            }
        }
    }
}
void ADBDPlayer::DBD_TogglePrintServerPositionUpdateEnabled()
{
    this->_printServerPositionUpdateEnabled = (this->_printServerPositionUpdateEnabled == false);
}
bool ADBDPlayer::GetIsInteracting() const
{
    return this->IsInteracting;
}
bool ADBDPlayer::IsSnapping() const
{
    UCharacterSnappingComponent* SnappingComponent = this->_characterSnappingComponent;

    if (SnappingComponent != nullptr)
    {
        if (SnappingComponent->IsPendingKill() == false)
        {
            return SnappingComponent->IsSnapping();
        }
    }

    return false;
}
bool ADBDPlayer::IsSnappingPosition() const
{
    UCharacterSnappingComponent* SnappingComponent = this->_characterSnappingComponent;

    if (SnappingComponent != nullptr)
    {
        if (SnappingComponent->IsPendingKill() == false)
        {
            return SnappingComponent->_snapPosition;
        }
    }

    return false;
}
bool ADBDPlayer::IsSnappingRotation() const
{
    UCharacterSnappingComponent* SnappingComponent = this->_characterSnappingComponent;

    if (SnappingComponent != nullptr)
    {
        if (SnappingComponent->IsPendingKill() == false)
        {
            return SnappingComponent->_snapRotation;
        }
    }

    return false;
}
void ADBDPlayer::SetIsInteracting(bool value)
{
    this->IsInteracting = value;
}
void ADBDPlayer::SetIsSwappingInteraction(bool value)
{
    this->_isSwappingInteraction = value;
}
void ADBDPlayer::OnFinishedPlaying()
{
    UPlayerInteractionHandler* interactionHandler = this->_interactionHandler;

    if (interactionHandler != nullptr && IsValid(interactionHandler) == true)
    {
        interactionHandler->_scanForInteractions = false;

        UInputComponent* inputComp = this->InputComponent;

        if (inputComp != nullptr && IsValid(inputComp) == true)
        {
            inputComp->ClearActionBindings();
        }
    }
}
bool ADBDPlayer::GetIsInterrupting() const
{
    return this->_isInterrupting;
}
void ADBDPlayer::SetIsInterrupting(bool isInterrupting)
{
    this->_isInterrupting = isInterrupting;
}
bool ADBDPlayer::ArePlayersHandsFullOfBearTraps() const
{
    UPerkManager* perkManager = this->GetPerkManager();

    float extraTrapModifier = perkManager->GetPerkModifier(EGameplayModifierType::VE_ModifyMaximumBearTrapCapacity, EGameplayModifierSource::VE_All);

    int32 extraTrapCapacity = FMath::RoundToInt(extraTrapModifier);

    int32 maxBearTrapCapacity = extraTrapCapacity + 1;

    return this->GetItemCountByID(BEARTRAP_ID) >= maxBearTrapCapacity;
}
USceneComponent* ADBDPlayer::GetItemDropOffTransform() const
{
    return this->_itemDropOffPosition;
}
bool ADBDPlayer::HasClearPathToItemDropOffPosition() const
{
    USceneComponent* DropOffComponent = this->_itemDropOffPosition;

    FVector DropOffLocation = DropOffComponent->GetComponentLocation();

    return this->HasClearPathToTarget(DropOffLocation);
}
void ADBDPlayer::DBD_ToggleForceAuthoritativeMovement()
{
    bool bShouldEnable = (this->_authoritativeMovementFlags._flags & (1 << 2)) == 0;

    this->Server_SetForceAuthoritativeMovement(bShouldEnable);
}
void ADBDPlayer::Server_SetForceAuthoritativeMovement_Implementation(bool value)
{
    this->Multicast_SetForceAuthoritativeMovement(value);
}
void ADBDPlayer::Multicast_SetForceAuthoritativeMovement_Implementation(bool value)
{
    this->SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag::CHEAT, value);
}
void ADBDPlayer::UpdateCharacterCollisions()
{
    ECollisionResponse NewResponse = this->GetPawnCollisionChannel();

    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_Pawn, NewResponse);

    this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel3, NewResponse);
}
void ADBDPlayer::Server_SetEthereal_Implementation(bool enabled)
{
    this->Multicast_SetEthereal(enabled);
}
void ADBDPlayer::Multicast_SetEthereal_Implementation(bool enabled)
{
    this->SetEthereal(enabled);
}
void ADBDPlayer::SetEthereal(bool Enabled)
{
    ECollisionResponse NewResponse = Enabled ? ECR_Ignore : ECR_Block;

    if (this->CapsuleComponent != nullptr)
    {

        this->CapsuleComponent->SetCollisionResponseToChannel(ECC_Pawn, NewResponse);

        this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel3, NewResponse);

        this->CapsuleComponent->SetCollisionResponseToChannel(ECC_WorldStatic, NewResponse);

        this->CapsuleComponent->SetCollisionResponseToChannel(ECC_WorldDynamic, NewResponse);

        this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel1, NewResponse);

        this->CapsuleComponent->SetCollisionResponseToChannel(ECC_GameTraceChannel15, NewResponse);
    }
}
void ADBDPlayer::Server_SetWindowFreeCam_Implementation(bool enabled)
{
    this->Multicast_SetWindowFreeCam(enabled);
}
void ADBDPlayer::Multicast_SetWindowFreeCam_Implementation(bool enabled)
{
    this->_windowFreeCam = enabled;
}
void ADBDPlayer::Server_SetReverseTraverseEnabled_Implementation(bool enabled)
{
    this->Multicast_SetReverseTraverseEnabled(enabled);
}
void ADBDPlayer::Multicast_SetReverseTraverseEnabled_Implementation(bool enabled)
{
    this->_reverseTraverse = enabled;
}
void ADBDPlayer::Server_SetRunVaultEnabled_Implementation(bool enabled)
{
    this->Multicast_SetRunVaultEnabled(enabled);
}
void ADBDPlayer::Multicast_SetRunVaultEnabled_Implementation(bool enabled)
{
    this->_runVault = enabled;
}
void ADBDPlayer::Server_SetAuthoritativeMovement_Implementation(bool enabled)
{
    this->Multicast_SetAuthoritativeMovement(enabled);
}
void ADBDPlayer::Multicast_SetAuthoritativeMovement_Implementation(bool enabled)
{
    this->SetPawnAuthoritativeMovement(enabled);
}
bool ADBDPlayer::LineTraceSingleForFootIK(const FVector& Start, const FVector& End, bool bTraceComplex, FHitResult& OutHit)
{
    FCollisionQueryParams QueryParams;
    QueryParams.bTraceComplex = bTraceComplex;

    QueryParams.AddIgnoredActor(this);

    UCapsuleComponent* Capsule = this->CapsuleComponent;

    if (Capsule != nullptr)
    {
        QueryParams.AddIgnoredActors(Capsule->MoveIgnoreActors);
    }

    ECollisionChannel TraceChannel = ECC_WorldStatic;
    FCollisionResponseContainer ResponseContainer;

    ResponseContainer.SetAllChannels(ECR_Block);

    if (Capsule != nullptr)
    {
        TraceChannel = Capsule->GetCollisionObjectType();

        ResponseContainer = Capsule->GetCollisionResponseToChannels();
    }

    FCollisionResponseParams ResponseParams(ResponseContainer);

    UWorld* World = this->GetWorld();
    if (World != nullptr)
    {
        return World->LineTraceSingleByChannel(OutHit, Start, End, TraceChannel, QueryParams, ResponseParams);
    }

    return false;
}
void ADBDPlayer::SetEmulateGamepadForMouseYaw(bool Emulate)
{
    if (this->IsLocallyControlled() != false)
    {
        if (this->_emulateGamepadForMouseYaw != Emulate)
        {
            this->_emulateGamepadForMouseYaw = Emulate;

            this->_emulatedYawInput = 0.0f;
        }
    }
}
void ADBDPlayer::SetYawScale(float yawScale, float adjustTime)
{
    if (this->IsLocallyControlled())
    {
        ADBDPlayerController* PlayerController = this->GetPlayerController();

        if (PlayerController != nullptr)
        {
            PlayerController->SetYawScale(yawScale, adjustTime);
        }
    }
}
void ADBDPlayer::ResetYawScale(float AdjustTime)
{
    if (this->IsLocallyControlled() != false)
    {
        ADBDPlayerController* PlayerController = this->GetPlayerController();

        PlayerController->_yawInputScalingTimer.Reset(AdjustTime);

        PlayerController->_previousConstantYawScale = PlayerController->_constantYawScale;
        PlayerController->_previousAbsoluteYawScale = PlayerController->_absoluteYawScale;

        PlayerController->_resettingYawScaling = true;

        if (AdjustTime <= 0.0f)
        {
            PlayerController->UpdateAxisScaling(0.0f, true);
        }
    }
}
void ADBDPlayer::SetPitchScale(float pitchScale, float adjustTime)
{
    if (this->IsLocallyControlled())
    {
        ADBDPlayerController* PlayerController = this->GetPlayerController();

        if (PlayerController != nullptr)
        {
            PlayerController->SetPitchScale(pitchScale, adjustTime);
        }
    }
}
void ADBDPlayer::ResetPitchScale(float AdjustTime)
{
    if (this->IsLocallyControlled() != false)
    {
        ADBDPlayerController* PlayerController = this->GetPlayerController();

        PlayerController->_pitchInputScalingTimer.Reset(AdjustTime);

        PlayerController->_previousConstantPitchScale = PlayerController->_constantPitchScale;
        PlayerController->_previousAbsolutePitchScale = PlayerController->_absolutePitchScale;

        PlayerController->_resettingPitchScaling = true;

        if (AdjustTime <= 0.0f)
        {
            PlayerController->UpdateAxisScaling(0.0f, true);
        }
    }
}
bool ADBDPlayer::IsAuthoritativeMoveable() const
{
    if (this->_forcedAuthoritativeUnmoveable != false)
    {
        return false;
    }

    if (this->_authoritativeMovementFlags._flags != 0)
    {
        return false;
    }

    return true;
}
void ADBDPlayer::Client_TryInteractionType_Implementation(EInputInteractionType interactionType, ADBDPlayer* requester)
{
    this->TryInteractionType(interactionType, requester);
}
void ADBDPlayer::Local_RequestBlink(const FTransform& Destination)
{
    if (this->IsLocallyControlled())
    {
        if (this->BlinkEvent != nullptr)
        {
            this->BlinkEvent->Add(true);
        }

        FRotator TargetRotation = Destination.GetRotation().Rotator();

        FVector TargetLocation = Destination.GetTranslation();

        this->Broadcast_BlinkDestination(TargetLocation, TargetRotation);

        this->_blinkDestinationPosition = TargetLocation;
        this->_blinkDestinationRotation = TargetRotation;
    }
}
void ADBDPlayer::Broadcast_BlinkDestination_Implementation(FVector position, FRotator rotation)
{
    if (this->Role == ROLE_Authority)
    {
        this->Broadcast_Multicast_BlinkDestination(position, rotation);
    }
}
void ADBDPlayer::Broadcast_Multicast_BlinkDestination_Implementation(FVector position, FRotator rotation)
{
    if (this->IsLocallyControlled() == false)
    {
        this->_blinkDestinationPosition = position;
        this->_blinkDestinationRotation = rotation;
    }
}
void ADBDPlayer::SetReverseMontage(bool reverse)
{
    UAnimMontage* CurrentMontage = this->GetCurrentMontage();

    if (CurrentMontage != nullptr && IsValid(CurrentMontage))
    {
        float CurrentRate = CurrentMontage->RateScale;

        bool bShouldFlip = false;

        if (reverse)
        {
            if (CurrentRate >= 0.0f)
            {
                bShouldFlip = true;
            }
        }
        else
        {
            if (CurrentRate <= 0.0f)
            {
                bShouldFlip = true;
            }
        }

        if (bShouldFlip)
        {
            CurrentMontage->RateScale = -CurrentRate;
        }
    }
}
FInteractionPlayerProperties* ADBDPlayer::GetInteractionPlayerProperties() const
{
    if (this->_interactionHandler != nullptr)
    {
        return &this->_interactionHandler->_currentInteractionPlayerProperties;
    }

    return nullptr;
}
void ADBDPlayer::Server_SetDebugFailAllInteractions_Implementation(bool enabled)
{
    this->_debugFailAllInteractions = enabled;
}
bool ADBDPlayer::IsInTerrorRadius() const
{
    UWorld* World = this->GetWorld();
    if (World == nullptr)
    {
        return false;
    }

    AGameState* GameState = World->GameState;
    if (GameState == nullptr)
    {
        return false;
    }

    ADBDGameState* DBDGameState = Cast<ADBDGameState>(GameState);

    if (DBDGameState == nullptr || DBDGameState->IsPendingKill() || DBDGameState->IsActorBeingDestroyed())
    {
        return false;
    }

    ASlasherPlayer* Killer = DBDGameState->Slasher;

    if (Killer == nullptr)
    {
        return false;
    }

    if (Killer->IsPendingKill() || Killer->IsActorBeingDestroyed())
    {
        return false;
    }

    if (Killer->IsValidImpl() == false)
    {
        return false;
    }

    float TerrorRadius = Killer->_terrorRadius;

    float DistanceToKiller = this->GetDistanceTo(Killer);

    return TerrorRadius > DistanceToKiller;
}
bool ADBDPlayer::K2_SetActorLocationByBottomCapsule(FVector NewLocation, bool bSweep, FHitResult& SweepHitResult)
{
    FHitResult* HitResultPtr = bSweep ? &SweepHitResult : nullptr;

    return this->SetActorLocationByCapsuleBottom(NewLocation, bSweep, HitResultPtr);
}
bool ADBDPlayer::SetActorLocationByCapsuleBottom(const FVector& NewLocation, bool bSweep, FHitResult* OutSweepHitResult)
{
    UCapsuleComponent* Capsule = this->CapsuleComponent;

    FVector Scale3D = Capsule->GetComponentTransform().GetScale3D();

    float MinAbsScale = FMath::Min3(FMath::Abs(Scale3D.X), FMath::Abs(Scale3D.Y), FMath::Abs(Scale3D.Z));

    float ScaledOffset = Capsule->GetUnscaledCapsuleHalfHeight() * MinAbsScale;

    FVector NewActorLocation = NewLocation + (FVector::UpVector * ScaledOffset);

    return this->SetActorLocation(NewActorLocation, bSweep, OutSweepHitResult, ETeleportType::None);
}
FVector ADBDPlayer::GetActorLocationFromFeetLocation(const FVector& FeetLocation) const
{
    UCapsuleComponent* Capsule = this->CapsuleComponent;

    FVector Scale3D = Capsule->GetComponentScale();

    float AbsScaleX = FMath::Abs(Scale3D.X);
    float AbsScaleY = FMath::Abs(Scale3D.Y);
    float AbsScaleZ = FMath::Abs(Scale3D.Z);

    float MinScale = FMath::Min(AbsScaleX, FMath::Min(AbsScaleY, AbsScaleZ));

    float ScaledHalfHeight = MinScale * Capsule->CapsuleHalfHeight;

    FVector Result = FeetLocation + (FVector::UpVector * ScaledHalfHeight);

    return Result;
}
UDBDGameInstance* ADBDPlayer::GetDBDGameInstance() const
{
    return Cast<UDBDGameInstance>(this->GetGameInstance());
}
void ADBDPlayer::BuildInteractionKeys()
{
    for (int32 interactionTypeIndex = 0; interactionTypeIndex < 31; ++interactionTypeIndex)
    {
        FName finalKeyName;
        EInputInteractionType interactionType = static_cast<EInputInteractionType>(interactionTypeIndex);

        UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (IsValid(gameInstance) == true)
        {
            ADBDPlayerController* playerController = this->GetPlayerController();

            if (IsValid(playerController) == true)
            {
                ADBDPlayerState* playerState = Cast<ADBDPlayerState>(this->PlayerState);

                if (IsValid(playerState) == true)
                {
                    UDBDKeyDisplayInfo* keyDisplayInfo = gameInstance->KeyDisplayInfo;

                    if (keyDisplayInfo != nullptr)
                    {
                        FName mappedActionName = keyDisplayInfo->GetActionForInteractionType(
                            playerState->GameRole,
                            interactionType,
                            this->_isUsingGamepad,
                            false
                        );

                        FKey inputKey = keyDisplayInfo->GetFirstKeyForAction(
                            playerController->PlayerInput,
                            mappedActionName,
                            this->_isUsingGamepad
                        );

                        if (inputKey.GetFName().IsNone() == false)
                        {
                            finalKeyName = inputKey.GetFName();
                        }
                    }
                }
            }
        }

        if (finalKeyName.IsNone() == true)
        {
            FString enumString = Enum::ToString(interactionType);

            if (enumString.IsEmpty() == false)
            {
                finalKeyName = FName(*enumString);
            }
            else
            {
                finalKeyName = FName(TEXT(""));
            }
        }

        this->InteractionKeys[interactionTypeIndex] = finalKeyName;
    }
}
float ADBDPlayer::GetBlinkTime() const
{
    float Result = 0.01f;

    UWorld* World = this->GetWorld();
    if (World != nullptr)
    {
        UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(World->GetGameInstance());

        if (GameInstance != nullptr)
        {
            UDBDDesignTunables* Tunables = GameInstance->DesignTunables;

            if (Tunables != nullptr)
            {
                float BaseTime = Tunables->GetTunableValue(TunableValues::SLASHER_BLINK_REAPPEARANCE_TIME);

                float PerkModifier = 0.0f;
                UPerkManager* PerkMgr = this->GetPerkManager();
                if (PerkMgr != nullptr)
                {
                    PerkModifier = PerkMgr->GetPerkModifier(EGameplayModifierType::VE_ModifyNurseReappearanceTimeMultiplicative, EGameplayModifierSource::VE_All);
                }

                float ModifiedTime = BaseTime * (1.0f + PerkModifier);

                float BaseRange = Tunables->GetTunableValue(TunableValues::SLASHER_BLINK_BASE_RANGE);

                float InverseRange = 1.0f / BaseRange;

                float DistanceScaler = InverseRange * this->CurrentBlinkDistance;

                float CalculatedTime = ModifiedTime * DistanceScaler;

                float MinTime = Tunables->GetTunableValue(TunableValues::SLASHER_BLINK_REAPPEARANCE_TIME_MINIMUM);

                if (CalculatedTime >= MinTime)
                {
                    Result = CalculatedTime;
                }
                else
                {
                    Result = MinTime;
                }
            }
        }
    }

    return Result;
}
void ADBDPlayer::DBDLog(FString logText)
{
    UE_LOG(LogInteraction, Log, TEXT("%s"), *logText);
}
UActorComponent* ADBDPlayer::GetFirstComponentByClass(TSubclassOf<UActorComponent> ComponentClass) const
{
    return this->GetComponentByClass(ComponentClass);
}
bool ADBDPlayer::HasDamageImmunity() const
{
    const IPerkManagerOwnerInterface* PerkOwnerInterface = static_cast<const IPerkManagerOwnerInterface*>(this);

    UPerkManager* PerkManager = PerkOwnerInterface->GetPerkManager();

    if (PerkManager != nullptr)
    {
        TArray<UGameplayModifierContainer*> CombinedEffects;

        PerkManager->GetAllEffects(CombinedEffects, EGameplayModifierSource::VE_All);

        for (int32_t i = 0; i < CombinedEffects.Num(); i++)
        {
            UGameplayModifierContainer* Effect = CombinedEffects[i];

            if (Effect != nullptr)
            {
                if (Effect->IsPendingKill() == false)
                {
                    if (Effect->HasFlag(EGameplayModifierFlag::VE_ImmuneToDamageAndTraps) == true)
                    {
                        if (Effect->m_bIsApplicable != false)
                        {
                            return true;
                        }
                    }
                }
            }
        }
    }

    return false;
}
void ADBDPlayer::TriggerTrapImmunity(float duration)
{
    if (duration > UDBDUtilTimer::GetTimeLeft(this->_trapImmunityTimer))
    {
        this->_trapImmunityTimer.Reset(duration);
    }
}
float ADBDPlayer::GetRemainingTrapImmunityDuration() const
{
    return UDBDUtilTimer::GetTimeLeft(this->_trapImmunityTimer);
}
bool ADBDPlayer::HasTrapImmunity() const
{
    if (this->_trapImmunityTimer.IsDone() == false)
    {
        return true;
    }

    if (this->HasDamageImmunity() != false)
    {
        return true;
    }

    return false;
}
void ADBDPlayer::MoveIgnoreActorAdd(AActor* ActorToIgnore)
{

    if (!this->IgnoreActors.Contains(ActorToIgnore))
    {
        this->IgnoreActors.AddUnique(ActorToIgnore);

        Super::MoveIgnoreActorAdd(ActorToIgnore);
    }

}
void ADBDPlayer::MoveIgnoreActorRemove(AActor* ActorToIgnore)
{
    if (this->IgnoreActors.Contains(ActorToIgnore))
    {
        this->IgnoreActors.Remove(ActorToIgnore);

        bool bAuthStillIgnoring = false;

        if (this->_authoritativeMovementComponent != nullptr)
        {
            bAuthStillIgnoring = this->_authoritativeMovementComponent->IsIgnoringActor(ActorToIgnore);
        }

        if (!bAuthStillIgnoring)
        {
            Super::MoveIgnoreActorRemove(ActorToIgnore);
        }
    }
}
void ADBDPlayer::AuthoritativeMovementIgnoreActorAdd(AActor* ActorToIgnore)
{
  this->MoveIgnoreActorAdd(ActorToIgnore);
}
void ADBDPlayer::AuthoritativeMovementIgnoreActorRemove(AActor* ActorToIgnore)
{
    if (this->IgnoreActors.Contains(ActorToIgnore) == false)
    {
        this->MoveIgnoreActorRemove(ActorToIgnore);
    }
}
void ADBDPlayer::ResetMeshRelativePosition()
{
    if (this->Mesh != nullptr)
    {
        FVector TargetLocation = this->BaseTranslationOffset;

        FQuat TargetRotation = this->Mesh->RelativeRotation.Quaternion();

        this->Mesh->SetRelativeLocationAndRotation(TargetLocation, TargetRotation, false, nullptr, ETeleportType::None);
    }
}
void ADBDPlayer::ResetMeshRelativeRotation()
{
    ADBDPlayer* DefaultObject = this->GetClass()->GetDefaultObject<ADBDPlayer>();

    if (DefaultObject != nullptr)
    {
        USkeletalMeshComponent* DefaultMesh = DefaultObject->Mesh;

        if (this->Mesh != nullptr && DefaultMesh != nullptr)
        {
            FRotator DefaultRotation = DefaultMesh->RelativeRotation;

            this->Mesh->SetRelativeRotation(DefaultRotation, false, nullptr, ETeleportType::None);
        }
    }
}
void ADBDPlayer::Server_SetDebugSnapPoint_Implementation(bool enabled)
{
    this->Multicast_SetDebugSnapPoint(enabled);
}
void ADBDPlayer::Server_SetDebugCarry_Implementation(bool enabled)
{
    this->Multicast_SetDebugCarry(enabled);
}
EPlayerRole ADBDPlayer::GetPlayerRole() const
{
    ADBDPlayerState* State = Cast<ADBDPlayerState>(this->GetPlayerState());

    if (State)
    {
        return State->GameRole;
    }

    return EPlayerRole::VE_None;
}
UCharacterSnappingComponent* ADBDPlayer::GetCharacterSnappingComponent()
{
    return this->_characterSnappingComponent;
}
void ADBDPlayer::SnapCharacter(bool snapPosition, FVector position, float stopSnapDistance, bool snapRotation, FRotator rotation, float time, bool useZCoord, bool sweepOnFinalSnap)
{
    UCharacterSnappingComponent* SnappingComponent = this->_characterSnappingComponent;

    if (SnappingComponent != nullptr && IsValid(SnappingComponent))
    {
        SnappingComponent->SnapCharacter(
            snapPosition,
            position,
            stopSnapDistance,
            snapRotation,
            rotation,
            time,
            useZCoord,
            sweepOnFinalSnap
        );
    }
}
void ADBDPlayer::StopSnap(bool snap)
{
    UCharacterSnappingComponent* SnappingComponent = this->_characterSnappingComponent;

    if (SnappingComponent != nullptr && IsValid(SnappingComponent))
    {
        SnappingComponent->Stop(snap);
    }
}
void ADBDPlayer::ServerResetMeshRelativeOffSet_Implementation()
{
    this->Multicast_ServerResetMeshRelativeOffSet();
}
void ADBDPlayer::Multicast_ServerResetMeshRelativeOffSet_Implementation()
{
    this->ResetMeshRelativePosition();
}
bool ADBDPlayer::IsAnyEditorWorld() const
{
    UWorld* World = this->GetWorld();

    if (World != nullptr)
    {
        if (World->IsPendingKill() == false)
        {

            if (World->WorldType == EWorldType::PIE ||
                World->WorldType == EWorldType::Editor ||
                World->WorldType == EWorldType::Preview)
            {
                return true;
            }
        }
    }

    return false;
}
bool ADBDPlayer::IsPreviewWorld() const
{
    UWorld* World = this->GetWorld();

    if (World != nullptr)
    {
        if (World->IsPendingKill() == false)
        {

            if (World->WorldType == EWorldType::Editor ||
                World->WorldType == EWorldType::Preview)
            {
                return true;
            }
        }
    }

    return false;
}
ECollisionChannel ADBDPlayer::GetPawnCollisionChannel() const
{

    static IConsoleVariable* CVarEnablePawnCollision = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.EnablePawnCollision"));
    if (this->_authoritativeMovementFlags.PackedFlags != 0 || CVarEnablePawnCollision->GetInt() == 0)
    {
        return ECC_WorldDynamic;
    }

    return ECC_Pawn;
}
void ADBDPlayer::Multicast_SetInteractingPlayer_Implementation(ADBDPlayer* interactingPlayer)
{
    this->_interactingPlayer = interactingPlayer;
}
void ADBDPlayer::SetFirstPersonModelEnabled(bool Enabled, bool Force)
{
    if (this->_isInFirstPerson != Enabled || Force)
    {
        this->_isInFirstPerson = Enabled;

        this->OnFirstPersonModeChanged.Broadcast(Enabled);

        if (this->_isHeadHidden != Enabled)
        {
            this->_isHeadHidden = Enabled;

            this->OnHeadHidden(Enabled);
        }

        UCustomizedSkeletalMesh* CustomizedMesh = this->GetCustomizedSkeletalMesh();

        if (CustomizedMesh != nullptr)
        {
            for (const FEffectCameraTypeSettings& Setting : this->EffectCameraTypeSettings)
            {
                bool bIsVisible = false;

                if (Enabled)
                {
                    bIsVisible = Setting.bVisibleInFirstPerson;
                }
                else
                {
                    bIsVisible = Setting.bVisibleInThirdPerson;
                }

                CustomizedMesh->SetVfxsVisibility(Setting.Category, bIsVisible);
            }
        }
    }
}
bool ADBDPlayer::IsRootMotionAllowed() const
{
    static IConsoleVariable* CVarEnableRootMotionDuringSnap = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.EnableRootMotionDuringSnap"));
    if (CVarEnableRootMotionDuringSnap->GetInt() == 0)
    {
        UCharacterSnappingComponent* SnappingComponent = this->_characterSnappingComponent;

        if (SnappingComponent != nullptr && SnappingComponent->IsPendingKill() == false)
        {
            if (SnappingComponent->IsSnapping() == true)
            {
                return false;
            }
        }
    }

    return Super::IsRootMotionAllowed();
}
void ADBDPlayer::HideHead(bool hidden)
{
    if (this->_isHeadHidden != hidden)
    {
        this->_isHeadHidden = hidden;

        this->OnHeadHidden(hidden);
    }
}
bool ADBDPlayer::IsHeadHidden() const
{
    return this->_isHeadHidden;
}
void ADBDPlayer::FellOutOfWorld(const UDamageType& dmgType)
{
    if (this->_inParadise == true)
    {
        return;
    }

    UE_LOG(LogActor, Warning, TEXT("ADBDPlayer: Actor falling out of world."));

    TArray<FAnalyticsEventAttribute> Attributes;
    UBHVRAnalytics::RecordEvent(TEXT("FellOutOfWorld"), Attributes);

    FVector TargetLocation;

    FVector CurrentLocation = FVector::ZeroVector;
    if (this->GetRootComponent() != nullptr)
    {
        CurrentLocation = this->GetRootComponent()->GetComponentLocation();
    }

    float DistanceToSafePos = FVector::Dist(CurrentLocation, this->_lastSafePosition);

    if (this->_secondsSinceLastFell < 2.0f || DistanceToSafePos > 1000.0f)
    {

        FVector NearbyGround;
        if (this->GetNearbyGroundLocation(NearbyGround) == true)
        {
            TargetLocation = NearbyGround;
            TargetLocation.Z += 300.0f;
        }
        else
        {
            TargetLocation = this->_spawnPosition;
        }
    }
    else
    {
        TargetLocation = this->_lastSafePosition;
    }

    this->_secondsSinceLastFell = 0.0f;

    this->TeleportTo(TargetLocation, FRotator::ZeroRotator, false, false);
}
bool ADBDPlayer::GetNearbyGroundLocation(FVector& GroundLocation)
{
    UWorld* World = this->GetWorld();
    if (!World)
    {
        return false;
    }

    FCollisionQueryParams QueryParams;
    QueryParams.bTraceComplex = false;
    QueryParams.bFindInitialOverlaps = true;
    QueryParams.IgnoreMask = 0x100;

    FCollisionResponseContainer ResponseParams;
    ResponseParams.SetAllChannels(ECR_Block);

    FHitResult OutHit;
    OutHit.Time = 1.0f;

    for (int32 i = 0; i < 10; i++)
    {
        float Radius = (float)(i + 1) * 100.0f;

        float RandomX = (FMath::Rand() / (float)RAND_MAX) * Radius;
        float RandomY = (FMath::Rand() / (float)RAND_MAX) * Radius;

        FVector ActorLoc = this->GetRootComponent()->GetComponentLocation();
        float TargetX = ActorLoc.X + RandomX;
        float TargetY = ActorLoc.Y + RandomY;

        FVector TraceStart(TargetX, TargetY, -300.0f);
        FVector TraceEnd(TargetX, TargetY, 300.0f);

        if (World->LineTraceSingleByChannel(OutHit, TraceStart, TraceEnd, (ECollisionChannel)31, QueryParams, ResponseParams))
        {
            GroundLocation = OutHit.Location;
            return true;
        }
    }

    return false;
}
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
void ADBDPlayer::Authority_UpdateBlinded(float deltaTime)
{
    if (this->Role == ROLE_Authority)
    {
        if (this->_blindnessRemainingTime > 0.0f)
        {
            this->_blindnessRemainingTime = FMath::Max(this->_blindnessRemainingTime - deltaTime, 0.0f);

            if (this->BlindingChargeableComponent != nullptr)
            {
                this->BlindingChargeableComponent->AddCharge(0.0f, nullptr);
            }

            bool isStillBlinded = (this->_blindnessRemainingTime > 0.0f);

            if (IsValid(this->_playerData) == true)
            {
                this->_playerData->Blinded = isStillBlinded;
            }

            if (isStillBlinded == false)
            {
                this->_maxBlindnessDuration = 0.0f;
            }
        }
    }
}
void ADBDPlayer::Authority_Blinded(EBlindType blindType, float coolDown, AActor* effector)
{
    if (this->Role == ROLE_Authority)
    {
        this->_blindnessRemainingTime = coolDown;

        this->_recentlyBlindedTimer.Reset(this->_recentlyBlindedCooldown);

        if (this->BlindingChargeableComponent != nullptr)
        {
            this->BlindingChargeableComponent->SetComplete(effector);
        }
    }
}
bool ADBDPlayer::Authority_AddBlindCharge(float charge, float blindnessDuration, AActor* effector)
{
    if (this->Role == ROLE_Authority)
    {
        if (IsValid(this->BlindingChargeableComponent) == true)
        {
            bool isCurrentlyBlinded = (this->_blindnessRemainingTime > 0.0f);

            float actualCharge = MAX_flt;

            if (charge < MAX_flt)
            {
                actualCharge = this->GetBlindnessSusceptability() * charge;
            }

            this->BlindingChargeableComponent->AddCharge(actualCharge, effector);

            UPerkManager* perkManager = this->GetPerkManager();

            float modifier = perkManager->GetPerkModifier(EGameplayModifierType::VE_ModifyBlindnessDuration, EGameplayModifierSource::VE_All);

            float calculatedDuration = (modifier + 1.0f) * blindnessDuration;

            this->_maxBlindnessDuration = FMath::Max(calculatedDuration, this->_maxBlindnessDuration);

            if (isCurrentlyBlinded == false)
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
void ADBDPlayer::Authority_StartBlindCharge(AActor* effector, UFlashLightComponent* flashlight)
{
    if (this->Role == ROLE_Authority)
    {
        if (IsValid(effector) == true)
        {
            if (IsValid(flashlight) == true)
            {
                this->_blindingEffectors.Add(effector, flashlight);
            }
        }
    }
}
void ADBDPlayer::Authority_StopBlindCharge(AActor* effector)
{
    if (this->Role == ROLE_Authority)
    {
        if (IsValid(effector) == true)
        {
            this->_blindingEffectors.Remove(effector);
        }
    }
}
float ADBDPlayer::GetPercentBlinded() const
{
    return this->BlindingChargeableComponent->GetPercentComplete();
}
bool ADBDPlayer::IsBlinded() const
{
    if (this->_blindnessRemainingTime > 0.0f)
    {
        return true;
    }

    return false;
}
bool ADBDPlayer::WasRecentlyBlinded()
{
  return this->_blindnessRemainingTime > 0.0 || !this->_recentlyBlindedTimer->IsDone();
}
float ADBDPlayer::GetBlindnessSusceptability() const
{
    UPerkManager* PerkMgr = this->GetPerkManager();

    if (PerkMgr != nullptr)
    {
        if (PerkMgr->IsValidLowLevel() == true)
        {

            float Modifier = PerkMgr->GetPerkModifier(EGameplayModifierType::VE_ModifyBlindnessSusceptability, EGameplayModifierSource::VE_All);

            return Modifier + 1.0f;
        }
    }

    return 1.0f;
}
void ADBDPlayer::Broadcast_LockOnTarget(ADBDPlayer* target)
{
    if (this->IsLocallyControlled() == true)
    {
        this->_lockOnTarget = target;

        this->OnLockOnTarget(target);

        this->Broadcast_LockOnTarget_Server(target);
    }
}
void ADBDPlayer::Broadcast_LockOnTarget_Server_Implementation(ADBDPlayer *target)
{
    this->Broadcast_LockOnTarget_Multicast(target);
}
void ADBDPlayer::Broadcast_LockOnTarget_Multicast_Implementation(ADBDPlayer* target)
{
    if (this->IsLocallyControlled() == false)
    {
        this->_lockOnTarget = target;

        this->OnLockOnTarget(target);
    }
}
void ADBDPlayer::Multicast_LockOnTarget_Implementation(ADBDPlayer* target)
{
    this->_lockOnTarget = target;

    this->OnLockOnTarget(target);
}
AActor* ADBDPlayer::GetLockOnTarget() const
{
    return this->_lockOnTarget.Get();
}
void ADBDPlayer::Broadcast_DamageTarget(ADBDPlayer* target, EAttackType attackType)
{
    if (this->IsLocallyControlled() == true)
    {
        this->Receive_DamageTarget(target, attackType);

        this->Broadcast_DamageTarget_Server(target, attackType);
    }
}
void ADBDPlayer::Broadcast_DamageTarget_Server_Implementation(ADBDPlayer *target, EAttackType attackType)
{
    this->Broadcast_DamageTarget_Multicast(target, attackType);
}
void ADBDPlayer::Broadcast_DamageTarget_Multicast_Implementation(ADBDPlayer* target, EAttackType attackType)
{
    if (this->IsLocallyControlled() == false)
    {
        this->Receive_DamageTarget(target, attackType);
    }
}
void ADBDPlayer::Receive_DamageTarget(ADBDPlayer* Target, EAttackType AttackType)
{
    this->_damageTarget = Target;

    UCustomizedSkeletalMesh* CustomizedSkeletalMesh = Cast<UCustomizedSkeletalMesh>(this->GetComponentByClass(UCustomizedSkeletalMesh::StaticClass()));

    if (CustomizedSkeletalMesh != nullptr)
    {
        CustomizedSkeletalMesh->OnAttackEnd();
    }

    this->OnAttackEvent.ExecuteIfBound(Target, AttackType);
}
void ADBDPlayer::Multicast_DamageTarget_Implementation(ADBDPlayer* target, EAttackType attackType)
{
    this->Receive_DamageTarget(target, attackType);
}
AActor* ADBDPlayer::GetDamageTarget() const
{
    return this->_damageTarget.Get();
}
void ADBDPlayer::Broadcast_AttackSubstate(EAttackSubstate attackSubstate)
{
    if (this->IsLocallyControlled() == true)
    {
        this->_nextAttackSubstate = attackSubstate;

        this->Broadcast_AttackSubstate_Server(attackSubstate);
    }
}
void ADBDPlayer::Broadcast_AttackSubstate_Server_Implementation(EAttackSubstate attackSubstate)
{
    this->Broadcast_AttackSubstate_Multicast(attackSubstate);
}
void ADBDPlayer::Broadcast_AttackSubstate_Multicast_Implementation(EAttackSubstate attackSubstate)
{
    if (this->IsLocallyControlled() == false)
    {
        this->_nextAttackSubstate = attackSubstate;
    }
}
void ADBDPlayer::Multicast_AttackSubstate_Implementation(EAttackSubstate attackSubstate)
{
    this->_nextAttackSubstate = attackSubstate;
}
void ADBDPlayer::Broadcast_PlayMontage(FAnimationMontageDescriptor animMontageID, float playRate)
{
    if (this->IsLocallyControlled() == true)
    {
        this->PlayMontage(animMontageID, playRate, false);

        this->Broadcast_PlayMontage_Server(animMontageID, playRate);
    }
}
void ADBDPlayer::Broadcast_PlayMontage_Server_Implementation(FAnimationMontageDescriptor animMontageID, float playRate)
{
    this->Broadcast_PlayMontage_Multicast(animMontageID, playRate);
}
void ADBDPlayer::Broadcast_PlayMontage_Multicast_Implementation(FAnimationMontageDescriptor animMontageID, float playRate)
{
    if (this->IsLocallyControlled() == false)
    {
        this->PlayMontage(animMontageID, playRate, false);
    }
}
bool ADBDPlayer::Broadcast_PlayMontage_Multicast_Validate(FAnimationMontageDescriptor animMontageID, float playRate)
{
    return true;
}
void ADBDPlayer::Multicast_PlayMontage_Implementation(FAnimationMontageDescriptor animMontageID, float playRate)
{

    this->PlayMontage(animMontageID, playRate, false);
}
void ADBDPlayer::Multicast_AttackBegin_Implementation(EAttackType attackType)
{
    UCustomizedSkeletalMesh* CustomizedMesh = this->GetComponentByClass<UCustomizedSkeletalMesh>();

    if (CustomizedMesh != nullptr)
    {
        if (!CustomizedMesh->IsPendingKill())
        {
            CustomizedMesh->OnAttackBegin();
        }
    }
}
FVector ADBDPlayer::GetManualMoveInput() const
{
    FVector result = FVector::ZeroVector;

    PollableEvent<FVector>* movementInputObject = this->MovementInputEvent.Get();

    if (movementInputObject != nullptr)
    {

        int32 eventCount = movementInputObject->_events.Num();

        if (eventCount > 0)
        {
            for (int32 i = 0; i < eventCount; i = i + 1)
            {
                FVector currentInput = movementInputObject->_events[i];
                result += currentInput;
            }
        }
    }

    return result;
}
bool ADBDPlayer::Local_IsLoadoutItemLoaded() const
{
    if (this->IsLocallyControlled())
    {
        if (this->IsAnyEditorWorld())
        {
            if (GameFlow->Verbosity >= ELogVerbosity::Log)
            {
                UE_LOG(GameFlow, Log, TEXT("Loadout Item Is Loaded because we are in editor (we do not wait for real)."));
            }
            return true;
        }

        const FPlayerPersistentData* PersistentData = this->Local_GetPlayerPersistentData();

        if (PersistentData != nullptr)
        {
            FName LoadoutItemID = PersistentData->CurrentLoadout.Item;

            if (LoadoutItemID == LoadoutSlotDefaultValue::LOCKED ||
                LoadoutItemID == LoadoutSlotDefaultValue::EMPTY ||
                LoadoutItemID == NAME_None)
            {
                if (GameFlow->Verbosity >= ELogVerbosity::Log)
                {
                    UE_LOG(GameFlow, Log, TEXT("Loadout Item Is Loaded because there is no loadout item."));
                }
                return true;
            }

            if (this->Inventory.Num() > 0 && this->Inventory[0] != nullptr)
            {
                if (GameFlow->Verbosity >= ELogVerbosity::Log)
                {
                    UE_LOG(GameFlow, Log, TEXT("Loadout Item Is Loaded because the item has been created."));
                }
                return true;
            }
        }
        else
        {
            if (GameFlow->Verbosity >= ELogVerbosity::Log)
            {
                UE_LOG(GameFlow, Log, TEXT("Loadout Item has not yet been loaded because the persistent data is null."));
            }
        }
    }

    return false;
}
bool ADBDPlayer::IsBeingInterrupted() const
{
    return this->_isBeingInterrupted;
}
void ADBDPlayer::SetIsBeingInterrupted(bool value)
{
    if (this->_isBeingInterrupted != value)
    {
        this->_isBeingInterrupted = value;

        if (value != false)
        {
            this->OnInterruptedStart();
        }
    }
}
FString ADBDPlayer::GetNameDebugString() const
{
    FString Result = this->GetName();

    APlayerState* State = this->GetPlayerState();

    if (IsValid(State))
    {
        Result += TEXT(" - ");

        Result += State->GetPlayerName();
    }

    return Result;
}
FString ADBDPlayer::GetMachineTypeString() const
{
    FString Result = (this->Role == ROLE_Authority) ? TEXT("SERVER") : TEXT("CLIENT");

    Result += TEXT(" ");

    if (this->IsLocallyControlled())
    {
        Result += TEXT("MASTER");
    }
    else
    {
        Result += TEXT("SLAVE");
    }

    return Result;
}
void ADBDPlayer::DBDAddControllerPitchInput(float Val, bool constant)
{
    if (Val == 0.0f)
    {
        return;
    }

    if (this->Controller == nullptr)
    {
        return;
    }

    if (this->Controller->bIsPlayerController == false)
    {
        return;
    }

    if (this->Controller->IsLocalController())
    {
        ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(this->Controller);

        if (DBDController)
        {
            DBDController->DBDAddPitchInput(Val, constant);
        }
    }
}
void ADBDPlayer::DBDAddControllerYawInput(float Val, bool constant)
{
    if (Val == 0.0f)
    {
        return;
    }

    if (this->Controller == nullptr)
    {
        return;
    }

    if (this->Controller->bIsPlayerController == false)
    {
        return;
    }

    if (this->Controller->IsLocalController())
    {
        ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(this->Controller);

        if (DBDController)
        {
            DBDController->DBDAddYawInput(Val, constant);
        }
    }
}
void ADBDPlayer::Server_SetMaxWalkSpeed_Implementation(float maxWalkSpeed)
{
    this->Multicast_SetMaxWalkSpeed(maxWalkSpeed);
}
void ADBDPlayer::Multicast_SetMaxWalkSpeed_Implementation(float maxWalkSpeed)
{
    if (this->CharacterMovement != nullptr)
    {
        this->CharacterMovement->MaxWalkSpeed = maxWalkSpeed;
    }
}
void ADBDPlayer::StartStateMachine(bool isDriver)
{
    this->_SM->SetDrivingStateMachine(isDriver);

    this->_SM->Start();

    if (this->CharacterMovement != nullptr)
    {
        this->CharacterMovement->PrimaryComponentTick.AddPrerequisite(this->_SM, this->_SM->PrimaryComponentTick);
    }

    this->_smLaunched = true;
}
void ADBDPlayer::Server_OnInsaneSkillCheck_Implementation(ADBDPlayer *interruptee)
{
    this->Multicast_OnInsaneSkillCheck(interruptee);
}
void ADBDPlayer::Multicast_OnInsaneSkillCheck_Implementation()
{
    this->OnInsaneSkillCheck();
}
