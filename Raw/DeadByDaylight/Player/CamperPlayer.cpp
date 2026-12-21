ACamperPlayer::ACamperPlayer(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UCamperMovementComponent>(ACharacter::CharacterMovementComponentName))
{

    this->InputMashCount = 1.0f;
    this->InputMashDecayTime = 1.0f;
    this->CameraResetToleranceYaw = 2.0f;
    this->CameraResetTolerancePitch = 2.0f;
    this->CameraRecenterOffsetYaw = 90.0f;
    this->CameraRecenterOffsetPitch = 30.0f;
    this->Gender = EGender::VE_Male;
    this->TimeforDeathWhileCrawling = 60.0f;
    this->TimeforDeathWhileHooked = 60.0f;
    this->SecondsUntilFootprintTrigger = 0.1f;
    this->DisconnectScoringDone = false;

    this->_secondsUntilNextFootprint = 0.0f;
    this->_dropStaggerTimer = FDBDTimer(0.0f);
    this->_dropStaggerReductionCooldownTimer = FDBDTimer(0.0f);
    this->_wasStrafingLastFrame = false;

    this->_defaultCameraAttachment.Parent = nullptr;
    this->_defaultCameraAttachment.SocketName = NAME_None;
    this->_currentCameraAttachment.Parent = nullptr;
    this->_currentCameraAttachment.SocketName = NAME_None;

    this->_drainTimer = FDBDTimer(120.0f);
    this->_dyingTimer = FDBDTimer(120.0f);
    this->_injuredBleedoutTimer = FDBDTimer(30.0f);
    this->_dyingStartTime = 0.0f;
    this->_isInInjuredBleedout = false;
    this->_numHealthyHeals = 0;
    this->_lastEscaped = false;
    this->_onHookDrainToNextStage = true;
    this->_runInputPressed = false;
    this->_hookedCount = 0;
    this->_hasFiredStrugglePhaseEvent = false;

    this->GlobalTunableDB.Reset(TEXT("/Game/Data/SurvivorTunableDB.SurvivorTunableDB"));
    this->bCanBeDamaged = true;
    this->Camera = nullptr;

    this->_SM = CreateDefaultSubobject<UCamperStateMachine>(TEXT("SlasherStateMachine"));
    this->_playerData = CreateDefaultSubobject<UDBDCamperData>(TEXT("PlayerData"));
    this->_hpSlot01 = CreateDefaultSubobject<UChargeableComponent>(TEXT("HPSlot01"));
    this->_hpSlot02 = CreateDefaultSubobject<UChargeableComponent>(TEXT("HPSlot02"));

    this->SlashableZone = CreateDefaultSubobject<UCapsuleComponent>(TEXT("Slashable"));
    this->SlashableZone->SetupAttachment(this->GetRootComponent());

    this->HookSlashableZone = CreateDefaultSubobject<UCapsuleComponent>(TEXT("HookSlashable"));
    this->HookSlashableZone->SetupAttachment(this->GetRootComponent());
    this->HookSlashableZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
    this->HookSlashableZone->bGenerateOverlapEvents = false;

    this->_hpSlot01->OnInteractionCompletionStateChanged.AddUObject(this, &ACamperPlayer::OnHealthBarCharged);
    this->_hpSlot02->OnInteractionCompletionStateChanged.AddUObject(this, &ACamperPlayer::OnHealthBarCharged);

    this->_carryEscapeProgress = CreateDefaultSubobject<UChargeableComponent>(TEXT("CarryEscape"));
    this->_wiggleAxisFlickMasher = CreateDefaultSubobject<UAxisFlickMasher>(TEXT("WiggleAxisFlickMasher"));
    this->_interactInputMasher = CreateDefaultSubobject<UInputMasher>(TEXT("InteractInputMasher"));

    this->_pixelCounter = CreateDefaultSubobject<UBoxOcclusionQueryComponent>(TEXT("PixelCounter"));
    this->_pixelCounter->SetBoxExtent(FVector(35.0f, 35.0f, 70.0f), false);

    this->StalkedComponent = CreateDefaultSubobject<UStalkedComponent>(TEXT("StalkedComponent"));
    this->_stillnessTracker = CreateDefaultSubobject<UCamperStillnessTrackerComponent>(TEXT("StillnessTracker"));

    this->ProximityZone = CreateDefaultSubobject<USphereComponent>(TEXT("ProximityZone"));
    this->ProximityZone->SetupAttachment(this->GetRootComponent());

    this->_camperSensor = CreateDefaultSubobject<UDBDPawnSensingComponent>(TEXT("CamperSensor"));
    this->_camperSensor->OnSeePawn.AddDynamic(this, &ACamperPlayer::OnPawnSensed);

    this->StruggleMashDelay = 0.4f;
    this->WiggleMashDelay = 0.4f;
}

void ACamperPlayer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty, FDefaultAllocator>& OutLifetimeProps) const
{

    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ACamperPlayer, _drainTimer);
    DOREPLIFETIME(ACamperPlayer, _dyingTimer);
    DOREPLIFETIME(ACamperPlayer, _injuredBleedoutTimer);
    DOREPLIFETIME(ACamperPlayer, _isInInjuredBleedout);
    DOREPLIFETIME(ACamperPlayer, _numHealthyHeals);
    DOREPLIFETIME(ACamperPlayer, _isBeingChased);
}

void ACamperPlayer::PostInitializeComponents()
{

    Super::PostInitializeComponents();

    FAttachmentTransformRules AttachmentRules = FAttachmentTransformRules::KeepRelativeTransform;

    bool bIsPixelCounterNull = (this->_pixelCounter == nullptr);
    if (bIsPixelCounterNull == false)
    {
        this->_pixelCounter->AttachToComponent(this->RootComponent, AttachmentRules, NAME_None);
    }

    bool bIsCameraAnchorValid = IsValid(this->CameraAnchor);
    if (bIsCameraAnchorValid == false)
    {

        this->_cameraAnchorOriginalRelativeCameraLocation = FVector::ZeroVector;
        this->_defaultCameraAttachment.Parent = this->Mesh;
        this->_defaultCameraAttachment.SocketName = NAME_None;
    }
    else
    {

        FTransform RelativeTransform = this->CameraAnchor->GetRelativeTransform();
        this->_cameraAnchorOriginalRelativeCameraLocation = RelativeTransform.GetTranslation();
        this->_defaultCameraAttachment.Parent = this->CameraAnchor->GetAttachParent();
        this->_defaultCameraAttachment.SocketName = this->CameraAnchor->GetAttachSocketName();
    }

    this->_currentCameraAttachment = this->_defaultCameraAttachment;

    bool bIsProximityZoneValid = IsValid(this->ProximityZone);
    if (bIsProximityZoneValid == true)
    {

        this->ProximityZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);

        this->ProximityZone->OnComponentBeginOverlap.AddDynamic(this, &ACamperPlayer::OnProximityEntered);
    }

    bool bIsCapsuleComponentNull = (this->CapsuleComponent == nullptr);
    if (bIsCapsuleComponentNull == false)
    {

        this->_standingCapsuleHalfHeight = this->CapsuleComponent->CapsuleHalfHeight;
    }

    bool bIsHookSlashableZoneNull = (this->HookSlashableZone == nullptr);
    if (bIsHookSlashableZoneNull == false)
    {
        this->HookSlashableZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);

        this->HookSlashableZone->bGenerateOverlapEvents = false;

        bool bDoNotifies = true;
        this->HookSlashableZone->UpdateOverlaps(nullptr, bDoNotifies, nullptr);
    }

    UDBDCamperData* CamperData = Cast<UDBDCamperData>(this->_playerData);
    bool bIsCamperDataNull = (CamperData == nullptr);

    if (bIsCamperDataNull == false)
    {

        CamperData->DamageStateChangedEvent.BindUObject(this, &ACamperPlayer::DamageStateChanged);
    }
}

void ACamperPlayer::InitializeTunableValues()
{

    Super::InitializeTunableValues();

    UGameInstance* GameInstance = this->GetGameInstance();
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    bool bIsGameInstanceNull = (DBDGameInstance == nullptr);
    if (bIsGameInstanceNull == true)
    {

        UWorld* World = this->GetWorld();
        bool bIsWorldNull = (World == nullptr);
        if (bIsWorldNull == false)
        {
            bool bIsPIE = (World->WorldType == EWorldType::PIE);
            if (bIsPIE == false)
            {
                this->GetWorld();
            }
        }
        return;
    }

    bool bIsPendingKill = (IsValid(DBDGameInstance) == false);
    if (bIsPendingKill == true)
    {
        return;
    }

    UDBDDesignTunables* DesignTunables = DBDGameInstance->DesignTunables;
    bool bIsTunablesNull = (DesignTunables == nullptr);
    if (bIsTunablesNull == true)
    {
        return;
    }

    this->_chaseNoiseDistance = DesignTunables->GetTunableValue(TunableValues::CHASE_MAXIMUM_DISTANCE, false);
    this->_timeToHidden = DesignTunables->GetTunableValue(TunableValues::CHASE_CAMPER_HIDE_COOLDOWN, false);
    this->_postChaseTime = DesignTunables->GetTunableValue(TunableValues::POST_CHASE_CAMPER_COOLDOWN, false);

    UCamperMovementComponent* CamperMovement = Cast<UCamperMovementComponent>(this->CharacterMovement);
    bool bIsMovementNull = (CamperMovement == nullptr);

    if (bIsMovementNull == false)
    {
        bool bIsMovementValid = (IsValid(CamperMovement) == true);
        if (bIsMovementValid == true)
        {
            CamperMovement->MaxWalkSpeed = DesignTunables->GetTunableValue(TunableValues::CAMPER_MAX_WALK_SPEED, false);
            CamperMovement->MaxWalkSpeedInjured = DesignTunables->GetTunableValue(TunableValues::CAMPER_MAX_WALK_SPEED_INJURED, false);
            CamperMovement->MaxRunSpeed = DesignTunables->GetTunableValue(TunableValues::CAMPER_MAX_RUN_SPEED, false);
            CamperMovement->MaxRunSpeedFatigued = DesignTunables->GetTunableValue(TunableValues::CAMPER_MAX_RUN_SPEED_FATIGUED, false);
            CamperMovement->MaxRunSpeedInjured = DesignTunables->GetTunableValue(TunableValues::CAMPER_MAX_RUN_SPEED_INJURED, false);
            CamperMovement->DashAcceleration = DesignTunables->GetTunableValue(TunableValues::CAMPER_DASH_ACCELERATION, false);
        }
    }

    UCamperStillnessTrackerComponent* StillnessTracker = this->_stillnessTracker;
    bool bIsStillnessTrackerNull = (StillnessTracker == nullptr);

    if (bIsStillnessTrackerNull == false)
    {
        bool bIsStillnessTrackerValid = (IsValid(StillnessTracker) == true);
        if (bIsStillnessTrackerValid == true)
        {
            StillnessTracker->StillnessThreshold = DesignTunables->GetTunableValue(TunableValues::CAMPER_STILLNESS_THRESHOLD, false);
            StillnessTracker->SpeedThreshold = DesignTunables->GetTunableValue(TunableValues::CAMPER_STILLNESS_SPEED_THRESHOLD, false);
            StillnessTracker->DistanceThreshold = DesignTunables->GetTunableValue(TunableValues::CAMPER_STILLNESS_DISTANCE_THRESHOLD, false);
            StillnessTracker->DistanceDecay = DesignTunables->GetTunableValue(TunableValues::CAMPER_STILLNESS_DISTANCE_DECAY, false);
            StillnessTracker->ChickenShitModifier = DesignTunables->GetTunableValue(TunableValues::CAMPER_EXPOSER_CHICKEN_SHIT_MODIFIER, false);
            StillnessTracker->LoudNoiseTime = DesignTunables->GetTunableValue(TunableValues::CAMPER_EXPOSER_LOUD_NOISE_TIME, false);

            StillnessTracker->ExposerSpawnTimes.Empty();
            StillnessTracker->ExposerDespawnTimes.Empty();

            int32 ExposerIndex = 1;
            bool bKeepParsing = true;

            while (bKeepParsing == true)
            {
                FString SpawnStr = FString::Printf(TEXT("CAMPER_EXPOSER_SPAWN_TIME_%d"), ExposerIndex);
                FName SpawnName = FName(*SpawnStr);

                FString DespawnStr = FString::Printf(TEXT("CAMPER_EXPOSER_DESPAWN_TIME_%d"), ExposerIndex);
                FName DespawnName = FName(*DespawnStr);

                float ExposerSpawnValue = 0.0f;
                float ExposerDespawnValue = 0.0f;

                bool bHasSpawn = DesignTunables->GetTunableValue(ExposerSpawnValue, SpawnName, false);
                bool bHasDespawn = DesignTunables->GetTunableValue(ExposerDespawnValue, DespawnName, false);

                bool bMissingSpawn = (bHasSpawn == false);
                if (bMissingSpawn == true)
                {
                    bKeepParsing = false;
                }
                else
                {
                    bool bMissingDespawn = (bHasDespawn == false);
                    if (bMissingDespawn == true)
                    {
                        bKeepParsing = false;
                    }
                }

                if (bKeepParsing == true)
                {
                    StillnessTracker->ExposerSpawnTimes.Add(ExposerSpawnValue);
                    StillnessTracker->ExposerDespawnTimes.Add(ExposerDespawnValue);
                    ExposerIndex = ExposerIndex + 1;
                }
            }

            StillnessTracker->ExposerSpawnTimes.Sort();
            StillnessTracker->ExposerDespawnTimes.Sort();
        }
    }

    this->PartiallyHiddenStillnessThreshold = DesignTunables->GetTunableValue(TunableValues::CHASE_CAMPER_PARTIALLY_HIDDEN_STILLNESS, false);

    USphereComponent* ProximityZone = this->ProximityZone;
    bool bIsProximityZoneNull = (ProximityZone == nullptr);
    if (bIsProximityZoneNull == false)
    {
        bool bIsProximityZoneValid = (IsValid(ProximityZone) == true);
        if (bIsProximityZoneValid == true)
        {
            float CamperNearRange = DesignTunables->GetTunableValue(TunableValues::CAMPER_NEAR_RANGE, false);
            ProximityZone->SetSphereRadius(CamperNearRange, true);
        }
    }

    UDBDPawnSensingComponent* CamperSensor = this->_camperSensor;
    bool bIsCamperSensorNull = (CamperSensor == nullptr);

    if (bIsCamperSensorNull == false)
    {
        bool bIsCamperSensorValid = (IsValid(CamperSensor) == true);
        if (bIsCamperSensorValid == true)
        {
            float CamperNearRange = DesignTunables->GetTunableValue(TunableValues::CAMPER_NEAR_RANGE, false);
            CamperSensor->SightRadius = CamperNearRange;
            CamperSensor->PartiallyHiddenSensingDistance = CamperNearRange * 0.5f;

            FMinimalViewInfo ViewInfo;
            ViewInfo.Location = FVector::ZeroVector;
            ViewInfo.bConstrainAspectRatio = true;
            ViewInfo.OrthoFarClipPlane = 2097152.0f;
            ViewInfo.AspectRatio = 1.3333334f;
            ViewInfo.Rotation = FRotator::ZeroRotator;
            ViewInfo.OrthoNearClipPlane = 0.0f;
            ViewInfo.ProjectionMode = ECameraProjectionMode::Perspective;
            ViewInfo.PostProcessBlendWeight = 0.0f;

            this->CalcCamera(0.0f, ViewInfo);

            CamperSensor->SetPeripheralVisionAngle(ViewInfo.FOV * 0.5f);
        }
    }

    UChargeableComponent* CarryEscapeProgress = this->_carryEscapeProgress;
    bool bIsCarryEscapeNull = (CarryEscapeProgress == nullptr);

    if (bIsCarryEscapeNull == false)
    {
        bool bIsCarryEscapeValid = (IsValid(CarryEscapeProgress) == true);
        if (bIsCarryEscapeValid == true)
        {
            CarryEscapeProgress->DechargeRate = DesignTunables->GetTunableValue(TunableValues::CAMPER_WIGGLE_FREE_DECHARGE_RATE, false);
        }
    }

    float SacrificeTime = DesignTunables->GetTunableValue(TunableValues::CAMPER_SACRIFICE_TIME, false);
    this->_drainTimer.Reset(SacrificeTime);

    float DyingTime = DesignTunables->GetTunableValue(TunableValues::CAMPER_DYING_TIME, false);
    this->_dyingTimer.Reset(DyingTime);

    this->_injuredBleedoutTimer.SetReplicateTimeLeft(true);

    float RechargeTime = DesignTunables->GetTunableValue(TunableValues::CAMPER_RUN_STAMINA_RECHARGE_TIME, false);
    float RechargeRate = 1.0f / RechargeTime;
    float RechargeDelay = DesignTunables->GetTunableValue(TunableValues::CAMPER_RUN_STAMINA_RECHARGE_DELAY, false);

    this->SetupStamina(RechargeRate, RechargeDelay);

    this->_runStaminaTotalTime = DesignTunables->GetTunableValue(TunableValues::CAMPER_RUN_STAMINA_TOTAL_TIME, false);
}

void ACamperPlayer::PostNetReceiveLocationAndRotation()
{

    if (this->_attachedToGuidingPlayer == false)
    {

        ACharacter::PostNetReceiveLocationAndRotation();
    }
}

void ACamperPlayer::PostNetReceiveVelocity(const FVector& NewVelocity)
{

    if (this->_attachedToGuidingPlayer == false)
    {

        APawn::PostNetReceiveVelocity(NewVelocity);
    }
}

void ACamperPlayer::Tick(float DeltaSeconds)
{

    UDBDCamperData* CamperData = Cast<UDBDCamperData>(this->_playerData);
    bool bIsCamperDataNull = (CamperData == nullptr);
    if (bIsCamperDataNull == false)
    {

        bool bIsBeingCarried = (CamperData->CurrentGuidedAction == 8);
        if (bIsBeingCarried == true)
        {
            this->MoveToOwnerCarryJoint();
        }
    }

    Super::Tick(DeltaSeconds);
    this->UpdateSlasherProximityEvents(DeltaSeconds);

    bool bIsInBasement = this->IsInBasement();
    if (bIsInBasement == true)
    {
        bool bIsInNeed = this->IsInNeed();
        if (bIsInNeed == false)
        {

            UDBDCamperData* CurrentCamperData = Cast<UDBDCamperData>(this->_playerData);
            bool bIsCurrentDataNull = (CurrentCamperData == nullptr);

            bool bCanReceiveScore = true;
            if (bIsCurrentDataNull == false)
            {
                bool bIsCurrentlyCarried = (CurrentCamperData->CurrentGuidedAction == 8);
                if (bIsCurrentlyCarried == true)
                {
                    bCanReceiveScore = false;
                }
            }

            if (bCanReceiveScore == true)
            {

                this->TryFireScoreEvent(EDBDScoreTypes::DBDCamperScore_BasementChillingPerSecond, DeltaSeconds, true);
            }
        }
    }

    this->TickSoundEvents(DeltaSeconds);
    this->UpdateSurvivorAnalytics(DeltaSeconds);

    float MashedInputDecay = DeltaSeconds / this->InputMashDecayTime;
    float NewMashCounter = this->_currentInputMashCounter - MashedInputDecay;

    bool bIsCounterPositive = (NewMashCounter >= 0.0f);
    if (bIsCounterPositive == true)
    {
        this->_currentInputMashCounter = FMath::Min(NewMashCounter, 1.0f);
    }
    else
    {
        this->_currentInputMashCounter = 0.0f;
    }

    this->OnTickGameTimers(DeltaSeconds);
    this->UpdateHealthBars();

    bool bIsLocallyControlled = this->IsLocallyControlled();
    if (bIsLocallyControlled == true)
    {
        UDBDPlayerData* PlayerData = this->_playerData;
        bool bIsPlayerDataNull = (PlayerData == nullptr);
        if (bIsPlayerDataNull == false)
        {
            bool bIsPlayerDataValid = (IsValid(PlayerData) == true);
            if (bIsPlayerDataValid == true)
            {

                bool bHasInteractionInput = (PlayerData->_interactionInputMashed == true) || (PlayerData->_autoInteractionMash == true);
                if (bHasInteractionInput == true)
                {
                    this->TryInteractionType(EInputInteractionType::VE_Interact, this);
                }

                bool bHasLeftRightInput = (PlayerData->_leftRightInputMashed == true) || (PlayerData->_autoLeftRightMash == true);
                if (bHasLeftRightInput == true)
                {
                    this->TryInteractionType(EInputInteractionType::VE_FastInteract, this);
                }
            }
        }
    }

    FVector CurrentVelocity = this->GetVelocity();
    bool bIsStationaryX = (CurrentVelocity.X == FVector::ZeroVector.X);
    bool bIsStationaryY = (CurrentVelocity.Y == FVector::ZeroVector.Y);
    bool bIsStationaryZ = (CurrentVelocity.Z == FVector::ZeroVector.Z);

    bool bIsCompletelyStationary = (bIsStationaryX == true) && (bIsStationaryY == true) && (bIsStationaryZ == true);

    if (bIsCompletelyStationary == true)
    {
        bool bWasAlreadyIdle = (this->_idleStart.GetTicks() != 0);
        if (bWasAlreadyIdle == false)
        {
            FDateTime CurrentTime = FDateTime::UtcNow();
            this->_idleStart = CurrentTime;
            this->_lastUpdate = CurrentTime;
        }
    }
    else
    {
        bool bWasIdle = (this->_idleStart.GetTicks() != 0);
        if (bWasIdle == true)
        {
            this->_idleStart = FDateTime(0);

            FAkAudioDevice* AkAudioDevice = FAkAudioDevice::Get();
            bool bIsAudioDeviceNull = (AkAudioDevice == nullptr);
            if (bIsAudioDeviceNull == false)
            {
                AkAudioDevice->SetRTPCValue(TEXT("AudioRTPC_Survivor_Time_Stop_Moving"), 0.0f, 0, nullptr);
            }
        }
    }
}

void ACamperPlayer::UpdateCameraReset(float DeltaTime)
{

    USkeletalMeshComponent* CamperMesh = this->Mesh;
    bool bIsMeshNull = (CamperMesh == nullptr);

    if (bIsMeshNull == false)
    {

        FQuat CurrentRotationQuat = CamperMesh->GetComponentTransform().GetRotation();

        FRotator CharacterRotation = CurrentRotationQuat.Rotator();

        CharacterRotation.Yaw = CharacterRotation.Yaw + this->CameraRecenterOffsetYaw;
        CharacterRotation.Pitch = CharacterRotation.Pitch - this->CameraRecenterOffsetPitch;

        FRotator CameraRotation = this->GetControlRotation();

        FRotator DeltaRotation = CharacterRotation - CameraRotation;
        DeltaRotation.Normalize();

        this->_cameraResetting = false;

        float AbsoluteYawDelta = FMath::Abs(DeltaRotation.Yaw);
        bool bYawNeedsReset = (AbsoluteYawDelta > this->CameraResetToleranceYaw);

        if (bYawNeedsReset == true)
        {

            float YawInput = DeltaRotation.Yaw * DeltaTime * this->CameraResetSpeed;
            this->AddControllerYawInput(YawInput);
            this->_cameraResetting = true;
        }

        float AbsolutePitchDelta = FMath::Abs(DeltaRotation.Pitch);
        bool bPitchNeedsReset = (AbsolutePitchDelta > this->CameraResetTolerancePitch);

        if (bPitchNeedsReset == true)
        {

            float PitchInput = -(DeltaRotation.Pitch * DeltaTime * this->CameraResetSpeed);
            this->AddControllerPitchInput(PitchInput);
            this->_cameraResetting = true;
        }
    }
}

void ACamperPlayer::ResetCamera()
{
    this->_cameraResetting = 1;
}

void ACamperPlayer::SetupPlayerInputComponent(UInputComponent* InputComponent)
{

    Super::SetupPlayerInputComponent(InputComponent);

    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Interact_Camper")), IE_Pressed, this, &Super::InteractionInputPressed);
    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Interact_Camper")), IE_Released, this, &Super::InteractionInputReleased);

    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("FastInteract_Camper")), IE_Pressed, this, &Super::FastInteractionInputPressed);
    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("FastInteract_Camper")), IE_Released, this, &Super::FastInteractionInputReleased);

    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Run_Camper")), IE_Pressed, this, &ACamperPlayer::RunInputPressed);
    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Run_Camper")), IE_Released, this, &ACamperPlayer::RunInputReleased);

    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("SecondaryAction_Camper")), IE_Pressed, this, &Super::SecondaryActionInputPressed);

    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("ItemUse_Camper")), IE_Pressed, this, &Super::ItemUsePressed);
    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("ItemUse_Camper")), IE_Released, this, &Super::ItemUseReleased);

    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("ItemDrop_Camper")), IE_Pressed, this, &Super::ItemDropPressed);
    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("ItemDrop_Camper")), IE_Released, this, &Super::ItemDropReleased);

    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Gesture01")), IE_Pressed, this, &ACamperPlayer::Gesture01Pressed);
    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Gesture02")), IE_Pressed, this, &ACamperPlayer::Gesture02Pressed);
    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Gesture03")), IE_Pressed, this, &ACamperPlayer::Gesture03Pressed);
    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Gesture04")), IE_Pressed, this, &ACamperPlayer::Gesture04Pressed);

    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Action_Camper")), IE_Pressed, this, &ACamperPlayer::ActionInputPressed);
    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Action_Camper")), IE_Released, this, &ACamperPlayer::ActionInputReleased);

    InputComponent->BindAction<ADBDPlayer>(FName(TEXT("Mash_Camper")), IE_Pressed, this, &ACamperPlayer::StruggleInputPressed);

    UInputMasher* InteractInputMasher = this->_interactInputMasher;
    InteractInputMasher->_actionName = FName(TEXT("Mash_Camper"));
    InteractInputMasher->_delay = this->StruggleMashDelay;
    InteractInputMasher->_inputComponent = InputComponent;
    InteractInputMasher->BindInput();
    InteractInputMasher->_onMashingChanged.BindUObject(this, &ACamperPlayer::MashInputChanged);

    UAxisFlickMasher* WiggleAxisFlickMasher = this->_wiggleAxisFlickMasher;

    UClass* AxisFlickClass = UAxisFlick::StaticClass();
    UAxisFlick* LeftFlick = Cast<UAxisFlick>(StaticConstructObject_Internal(AxisFlickClass, WiggleAxisFlickMasher, NAME_None, RF_NoFlags, EInternalObjectFlags::None, nullptr, false, nullptr));

    FRange<float> LeftFlickedRange;
    LeftFlickedRange._min = -3.4028235e38f;
    LeftFlickedRange._max = -0.2f;

    FRange<float> LeftReleasedRange;
    LeftReleasedRange._min = -0.050000001f;
    LeftReleasedRange._max = 3.4028235e38f;

    LeftFlick->Initialize(FName(TEXT("MoveRight")), LeftFlickedRange, LeftReleasedRange);

    UAxisFlick* RightFlick = Cast<UAxisFlick>(StaticConstructObject_Internal(AxisFlickClass, WiggleAxisFlickMasher, NAME_None, RF_NoFlags, EInternalObjectFlags::None, nullptr, false, nullptr));

    FRange<float> RightFlickedRange;
    RightFlickedRange._min = 0.2f;
    RightFlickedRange._max = 3.4028235e38f;

    FRange<float> RightReleasedRange;
    RightReleasedRange._min = -3.4028235e38f;
    RightReleasedRange._max = 0.050000001f;

    RightFlick->Initialize(FName(TEXT("MoveRight")), RightFlickedRange, RightReleasedRange);

    WiggleAxisFlickMasher->_inputComponent = InputComponent;
    WiggleAxisFlickMasher->_axisFlick1 = LeftFlick;
    WiggleAxisFlickMasher->_axisFlick2 = RightFlick;
    WiggleAxisFlickMasher->BindInput();
    WiggleAxisFlickMasher->_delay = this->WiggleMashDelay;
    WiggleAxisFlickMasher->_onMashingChanged.BindUObject(this, &ACamperPlayer::LeftRightMashedInputChanged);
}

void ACamperPlayer::Destroyed()
{
    Super::Destroyed();

    UDBDCamperData* CamperData = Cast<UDBDCamperData>(this->_playerData);
    bool bIsCamperDataNull = (CamperData == nullptr);
    if (bIsCamperDataNull == false)
    {
        CamperData->DamageStateChangedEvent.Unbind();
    }

    bool bIsLocallyControlled = this->IsLocallyControlled();
    if (bIsLocallyControlled == true)
    {
        UInputMasher* InteractInputMasher = this->_interactInputMasher;
        bool bIsInteractMasherNull = (InteractInputMasher == nullptr);
        if (bIsInteractMasherNull == false)
        {
            bool bIsInteractMasherValid = (IsValid(InteractInputMasher) == true);
            if (bIsInteractMasherValid == true)
            {
                InteractInputMasher->Unbind();
            }
        }

        UAxisFlickMasher* WiggleAxisFlickMasher = this->_wiggleAxisFlickMasher;
        bool bIsWiggleMasherNull = (WiggleAxisFlickMasher == nullptr);
        if (bIsWiggleMasherNull == false)
        {
            bool bIsWiggleMasherValid = (IsValid(WiggleAxisFlickMasher) == true);
            if (bIsWiggleMasherValid == true)
            {
                WiggleAxisFlickMasher->Unbind();
            }
        }
    }
}

void ACamperPlayer::PossessedBy(AController* NewController)
{

    Super::PossessedBy(NewController);

    this->_runInputPressed = false;

    APlayerController* PlayerController = Cast<APlayerController>(NewController);
    bool bIsPlayerControllerNull = (PlayerController == nullptr);

    if (bIsPlayerControllerNull == false)
    {

        this->_storedPlayerController = PlayerController;
    }
    else
    {

        this->_storedPlayerController = nullptr;
    }
}

void ACamperPlayer::AuthorityHandleLoadoutOnSpawn()
{

    Super::AuthorityHandleLoadoutOnSpawn();

    UGameInstance* BaseGameInstance = this->GetGameInstance();
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(BaseGameInstance);

    bool bIsGameInstanceNull = (DBDGameInstance == nullptr);
    if (bIsGameInstanceNull == true)
    {
        return;
    }

    bool bIsGameInstanceValid = IsValid(DBDGameInstance);
    if (bIsGameInstanceValid == false)
    {
        return;
    }

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);
    if (bIsAuthority == false)
    {
        return;
    }

    FName ItemToSpawnName = NAME_None;

    APlayerState* LocalPlayerState = this->PlayerState;
    FUniqueNetIdRepl PlayerNetId = LocalPlayerState->UniqueId;

    FPlayerPersistentData* PlayerData = UDBDCamperData::GetPlayerPersistentData(DBDGameInstance->_persistentData, PlayerNetId);

    bool bIsPlayerDataNull = (PlayerData == nullptr);
    if (bIsPlayerDataNull == false)
    {
        ItemToSpawnName = PlayerData->CurrentLoadout.Item;
    }

    static IConsoleVariable* CVarForcedSurvivorStartItem = IConsoleManager::Get().FindConsoleVariable(TEXT("DBD.ForcedSurvivorStartItem"));
    FString ForcedItemString = CVarForcedSurvivorStartItem->GetString();
    int32 StringLength = ForcedItemString.Len();

    bool bHasForcedItem = (StringLength > 1);
    if (bHasForcedItem == true)
    {
        ItemToSpawnName = FName(*ForcedItemString);
    }

    ACollectable* SpawnedItem = this->SpawnCollectedItem(ItemToSpawnName);
    bool bIsItemNull = (SpawnedItem == nullptr);
    if (bIsItemNull == false)
    {
        SpawnedItem->FromPlayerSpawn = true;
    }

    bool bIsItemNotForced = (StringLength <= 1);
    if (bIsItemNotForced == true)
    {
        bool bAffectsProgression = DBDGameInstance->GetCurrentGametypeAffectsProgression();
        if (bAffectsProgression == true)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
            bool bIsDBDPlayerStateNull = (DBDPlayerState == nullptr);
            if (bIsDBDPlayerStateNull == false)
            {

                DBDPlayerState->Client_RemoveItemFromInventory(ItemToSpawnName, false);

                UPlayerDataStorageFacade* StorageFacade = DBDGameInstance->_playerDataFacade;
                bool bIsFacadeNull = (StorageFacade == nullptr);
                if (bIsFacadeNull == false)
                {
                    StorageFacade->SaveFullProfile(false);
                }
            }
        }
    }
}

UCamperStillnessTrackerComponent* ACamperPlayer::GetStillnessComponent()
{
    return this->_stillnessTracker;
}

bool ACamperPlayer::IsRunning() const
{

    bool bIsAttemptingToRun = (this->_runInputPressed == true) || (this->IsDashing() == true);

    bool bIsAllowedToRun = (this->_itemPreventRunning == false);

    if (bIsAttemptingToRun == true)
    {
        if (bIsAllowedToRun == true)
        {
            return true;
        }
    }

    return false;
}

void ACamperPlayer::UpdateStance()
{

    bool bIsCrawling = this->IsCrawling();

    if (bIsCrawling == true)
    {

        this->GetAnimData()->Stance = ECharacterStance::VE_Crawl;
    }
    else
    {

        bool bIsBeyondCrouchWalkSpeed = this->GetIsBeyondCrouchWalkSpeed();

        ECharacterStance ResolvedStance = (ECharacterStance)(bIsBeyondCrouchWalkSpeed == false);

        this->GetAnimData()->Stance = ResolvedStance;
    }
}

TArray<UItemAddon*> ACamperPlayer::GetItemAddons() const
{

    ACollectable* Item = this->GetItem();

    bool bIsItemNull = (Item == nullptr);
    if (bIsItemNull == true)
    {
        return TArray<UItemAddon*>();
    }

    bool bIsItemValid = IsValid(Item);
    if (bIsItemValid == false)
    {
        return TArray<UItemAddon*>();
    }

    bool bIsItemBeingDestroyed = Item->IsActorBeingDestroyed();
    if (bIsItemBeingDestroyed == true)
    {
        return TArray<UItemAddon*>();
    }

    TArray<UItemAddon*> ItemAddons = Item->GetItemAddons();

    return ItemAddons;
}

void ACamperPlayer::Authority_AddItemAddonToPlayer(UItemAddon* itemAddon)
{

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);
    if (bIsAuthority == true)
    {

        ACollectable* Item = this->GetItem();

        bool bIsItemNull = (Item == nullptr);
        if (bIsItemNull == false)
        {

            bool bIsItemValid = IsValid(Item);
            if (bIsItemValid == true)
            {

                bool bIsItemBeingDestroyed = Item->IsActorBeingDestroyed();
                if (bIsItemBeingDestroyed == false)
                {

                    Item->Authority_AddItemAddon(itemAddon);
                }
            }
        }
    }
}

void ACamperPlayer::UpdateSlasherProximityEvents(float DeltaSeconds)
{
    UGameInstance* BaseGameInstance = this->GetGameInstance();
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(BaseGameInstance);

    bool bIsGameInstanceNull = (GameInstance == nullptr);
    if (bIsGameInstanceNull == true)
    {
        GameInstance = nullptr;
    }

    UWorld* World = this->GetWorld();
    bool bIsWorldNull = (World == nullptr);
    if (bIsWorldNull == true)
    {
        return;
    }

    ADBDGameState* GameState = Cast<ADBDGameState>(World->GetGameState());
    bool bIsGameStateNull = (GameState == nullptr);
    if (bIsGameStateNull == true)
    {
        return;
    }

    bool bIsGameStateValid = IsValid(GameState);
    if (bIsGameStateValid == false)
    {
        return;
    }

    bool bIsGameInstanceValid = IsValid(GameInstance);
    if (bIsGameInstanceValid == false)
    {
        return;
    }

    UDBDDesignTunables* Tunables = GameInstance->DesignTunables;

    float ClosestSlasherDistance = 3.4028235e38f;
    float ClosestAudioProximity = 3.4028235e38f;

    TArray<ASlasherPlayer*> HeartbeatEmitters = GameState->_heartbeatEmitters;

    for (int32 i = 0; i < HeartbeatEmitters.Num(); i = i + 1)
    {
        ASlasherPlayer* Slasher = HeartbeatEmitters[i];
        bool bIsSlasherValid = IsValid(Slasher);
        if (bIsSlasherValid == true)
        {
            USceneComponent* SlasherRoot = Slasher->GetRootComponent();
            USceneComponent* CamperRoot = this->GetRootComponent();

            bool bRootsValid = (SlasherRoot != nullptr) && (CamperRoot != nullptr);
            if (bRootsValid == true)
            {
                float Distance = FVector::Dist(SlasherRoot->GetComponentLocation(), CamperRoot->GetComponentLocation());

                bool bIsCloser = (Distance < ClosestSlasherDistance);
                if (bIsCloser == true)
                {
                    ClosestSlasherDistance = Distance;
                }

                float TerrorRadius = GameState->GetHeartbeatEmitterTerrorRadius(Slasher);
                float HeartbeatTunable = Tunables->GetTunableValue(FName(TEXT("AUDIO_HEARTBEAT_RADIUS")), false);

                float NormalizedDistance = (HeartbeatTunable * Distance) / FMath::Max(TerrorRadius, 0.0001f);

                bool bIsCloserAudio = (NormalizedDistance < ClosestAudioProximity);
                if (bIsCloserAudio == true)
                {
                    ClosestAudioProximity = NormalizedDistance;
                }
            }
        }
    }

    AActor* TerrorRadiusEmitter = GameState->Slasher;
    bool bIsEmitterValid = IsValid(TerrorRadiusEmitter);
    if (bIsEmitterValid == true)
    {
        USceneComponent* EmitterRoot = TerrorRadiusEmitter->GetRootComponent();
        USceneComponent* CamperRoot = this->GetRootComponent();

        bool bRootsValid = (EmitterRoot != nullptr) && (CamperRoot != nullptr);
        if (bRootsValid == true)
        {
            float Distance = FVector::Dist(EmitterRoot->GetComponentLocation(), CamperRoot->GetComponentLocation());
            float HeartbeatTunable = Tunables->GetTunableValue(FName(TEXT("AUDIO_HEARTBEAT_RADIUS")), false);

            float EmitterRadius = TerrorRadiusEmitter->GetTerrorRadius();

            float NormalizedDistance = (HeartbeatTunable * Distance) / FMath::Max(EmitterRadius, 0.0001f);

            bool bIsCloserAudio = (NormalizedDistance < ClosestAudioProximity);
            if (bIsCloserAudio == true)
            {
                ClosestAudioProximity = NormalizedDistance;
            }
        }
    }

    bool bIsLocallyObserved = this->IsLocallyObserved();
    if (bIsLocallyObserved == true)
    {
        UPerkManager* PerkManager = this->GetPerkManager();
        bool bIsPerkManagerValid = IsValid(PerkManager);
        if (bIsPerkManagerValid == true)
        {

            EGameplayModifierType FakeKillerMod = EGameplayModifierType::VE_OverrideTerrorRadiusPerception;
            bool bHasFakeKillerDistance = PerkManager->HasPerkModifierOfType(FakeKillerMod);

            if (bHasFakeKillerDistance == true)
            {
                float MinFakeDistance = PerkManager->GetPerkModifierMinValue(FakeKillerMod, 1.0f);
                float HeartbeatTunable = Tunables->GetTunableValue(TunableValues::AUDIO_HEARTBEAT_RADIUS, false);

                float TargetFakeDistance = MinFakeDistance * HeartbeatTunable;
                this->_fakeKillerDistance = FMath::FInterpTo(this->_fakeKillerDistance, TargetFakeDistance, DeltaSeconds, 1.0f);

                bool bIsEngineValid = (GEngine != nullptr);
                if (bIsEngineValid == true)
                {

                    FString DebugMsg = FString::Printf(TEXT("Fake Killer Distance: %.2f"), this->_fakeKillerDistance);
                    GEngine->AddOnScreenDebugMessage(999, 5.0f, FColor::White, DebugMsg, true, FVector2D::UnitVector);
                }

                ClosestAudioProximity = this->_fakeKillerDistance;
                ClosestSlasherDistance = this->_fakeKillerDistance;
            }
            else
            {
                this->_fakeKillerDistance = ClosestAudioProximity;
            }

            FAkAudioDevice* AudioDevice = FAkAudioDevice::Get();
            bool bIsAudioDeviceValid = (AudioDevice != nullptr);
            if (bIsAudioDeviceValid == true)
            {

                AudioDevice->SetRTPCValue(TEXT("AudioRTPC_Proximity_Survivor_Killer"), ClosestAudioProximity, 0, nullptr);

                float ChaseNoiseDistance = this->_chaseNoiseDistance;

                bool bIsWithinChaseDistance = (ClosestSlasherDistance <= ChaseNoiseDistance);
                bool bIsChasedAndWithinDistance = (this->_isBeingChased == true) && (ClosestSlasherDistance <= ChaseNoiseDistance);

                bool bHasFakeStain = PerkManager->HasPerkFlag(EGameplayModifierFlag::VE_ShowFakeKillerStain, EGameplayModifierSource::VE_All);

                int32 bIsChaseActive = 0;

                bool bShouldTriggerChaseAudio = (bIsWithinChaseDistance == true) || (bIsChasedAndWithinDistance == true) || (bHasFakeStain == true);
                if (bShouldTriggerChaseAudio == true)
                {
                    bIsChaseActive = 1;
                }

                AudioDevice->SetRTPCValue(TEXT("AudioRTPC_Chase_Survivor"), (float)bIsChaseActive, 0, nullptr);
            }
        }
    }
}

void ACamperPlayer::ProcessHit(const FHitResult *in_hit, int in_hitNumber, bool causedKO)
{
    if (in_hitNumber == false)
    {
        this->OnDamageHit(in_hit, causedKO);
    }
}

bool ACamperPlayer::HasHitEvents()
{
    return this->_hitEvents.ArrayNum > 0;
}

void ACamperPlayer::OnTickGameTimers(float deltaTime)
{
    this->UpdateDropStagger(deltaTime);

    APlayerState* CurrentPlayerState = this->PlayerState;
    bool bIsPlayerStateNull = (CurrentPlayerState == nullptr);
    if (bIsPlayerStateNull == false)
    {
        bool bIsPlayerStateValid = IsValid(CurrentPlayerState);
        bool bIsPlayerStateBeingDestroyed = CurrentPlayerState->IsActorBeingDestroyed();

        bool bCanProcessTimers = (bIsPlayerStateValid == true) && (bIsPlayerStateBeingDestroyed == false);
        if (bCanProcessTimers == true)
        {
            UDBDCamperData* CamperData = Cast<UDBDCamperData>(this->_playerData);
            bool bIsCamperDataNull = (CamperData == nullptr);

            bool bShouldUpdateHideTimer = false;

            if (bIsCamperDataNull == false)
            {

                bool bIsActive = (CamperData->CurrentGuidedAction == ECamperGuidedAction::VE_Active);
                bool bIsDead = (CamperData->CurrentGuidedAction == ECamperGuidedAction::VE_Dead);
                bool bIsEscaped = (CamperData->ImmobilizeState == ECamperImmobilizeState::VE_Escaped);

                bool bIsPlayableState = (bIsActive == true) || (bIsDead == true);
                bool bIsNotEscaped = (bIsEscaped == false);

                if (bIsPlayableState == true)
                {
                    if (bIsNotEscaped == true)
                    {
                        bShouldUpdateHideTimer = true;
                    }
                }
            }
            else
            {

                bShouldUpdateHideTimer = true;
            }

            if (bShouldUpdateHideTimer == true)
            {
                bool bIsCrawling = this->IsCrawling();
                if (bIsCrawling == true)
                {
                    this->UpdateDyingTimer(deltaTime);
                }

                bool bIsEscapedInjured = (this->GetImmobilizedState() == ECamperImmobilizeState::VE_EscapedInjured);
                bool bShouldTickHide = (this->_isBeingChased == true) && (bIsEscapedInjured == true);

                if (bShouldTickHide == true)
                {
                    this->_hideTimer.Update(deltaTime);
                }
            }

            bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);
            if (bIsAuthority == true)
            {

                bool bIsInBleedout = (this->_isInInjuredBleedout == true);
                if (bIsInBleedout == true)
                {
                    UChargeableComponent* HPSlot = this->GetCurrentHPSlot();
                    bool bIsHPSlotNull = (HPSlot == nullptr);

                    if (bIsHPSlotNull == false)
                    {
                        bool bIsHPSlotValid = IsValid(HPSlot);
                        bool bIsCharging = HPSlot->_isCharging;

                        bool bShouldUpdateBleedout = (bIsHPSlotValid == true) && (bIsCharging == false);
                        if (bShouldUpdateBleedout == true)
                        {
                            this->_injuredBleedoutTimer.Update(deltaTime);
                        }
                    }

                    bool bIsBleedoutDone = this->_injuredBleedoutTimer.IsDone();
                    if (bIsBleedoutDone == true)
                    {
                        this->Authority_ApplyKO();

                        AInteractable* Interactable = Super::GetInteractable();
                        bool bIsInteractableNull = (Interactable == nullptr);

                        if (bIsInteractableNull == false)
                        {
                            bool bIsInteractableValid = IsValid(Interactable);
                            bool bIsInteractableBeingDestroyed = Interactable->IsActorBeingDestroyed();

                            bool bCanCancelInteraction = (bIsInteractableValid == true) && (bIsInteractableBeingDestroyed == false);
                            if (bCanCancelInteraction == true)
                            {
                                Interactable->AuthorityRequestCancelOngoingInteractions(false);
                            }
                        }

                        this->Authority_OnSlashed(nullptr);
                    }
                    else
                    {
                        bool bIsInjured = this->IsInjured();
                        bool bIsHealed = (bIsInjured == false);

                        if (bIsHealed == true)
                        {
                            this->_isInInjuredBleedout = false;
                            this->ResetHealthBars();
                        }
                    }
                }

                bool bIsDyingTimerDone = this->_dyingTimer.IsDone();
                bool bIsSacrificed = (this->_sacrificed == true);

                bool bHasExpired = (bIsDyingTimerDone == true) || (bIsSacrificed == true);

                if (bHasExpired == true)
                {
                    bool bIsDead = this->IsDead();
                    bool bIsAlive = (bIsDead == false);

                    bool bIsActive = (this->GetGuidedAction() == ECamperGuidedAction::VE_Active);

                    bool bShouldProcessDeath = (bIsAlive == true) && (bIsActive == true);
                    if (bShouldProcessDeath == true)
                    {
                        this->Kill(this->_sacrificed);

                        UGameInstance* BaseGameInstance = this->GetGameInstance();
                        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(BaseGameInstance);

                        bool bIsDBDGameInstanceValid = IsValid(DBDGameInstance);

                        UWorld* World = this->GetWorld();
                        bool bIsWorldNull = (World == nullptr);
                        if (bIsWorldNull == false)
                        {
                            ADBDGameState* GameState = World->GetGameState<ADBDGameState>();
                            bool bIsGameStateValid = IsValid(GameState);
                            bool bIsGameStateBeingDestroyed = false;

                            if (bIsGameStateValid == true)
                            {
                                bIsGameStateBeingDestroyed = GameState->IsActorBeingDestroyed();
                            }

                            bool bCanScoreDeath = (bIsDBDGameInstanceValid == true) && (bIsGameStateValid == true) && (bIsGameStateBeingDestroyed == false);
                            if (bCanScoreDeath == true)
                            {
                                ASlasherPlayer* Slasher = GameState->Slasher;
                                bool bIsSlasherValid = IsValid(Slasher);
                                bool bIsSlasherBeingDestroyed = false;

                                if (bIsSlasherValid == true)
                                {
                                    bIsSlasherBeingDestroyed = Slasher->IsActorBeingDestroyed();
                                }

                                bool bCanScoreSlasher = (bIsSlasherValid == true) && (bIsSlasherBeingDestroyed == false);
                                if (bCanScoreSlasher == true)
                                {
                                    bool bIsSlasherActive = Slasher->IsValidImpl();

                                    APlayerState* SlasherPlayerState = Slasher->PlayerState;
                                    ADBDPlayerState* DBDSlasherPlayerState = Cast<ADBDPlayerState>(SlasherPlayerState);

                                    bool bIsDBDSlasherStateValid = IsValid(DBDSlasherPlayerState);
                                    bool bIsDBDSlasherStateBeingDestroyed = false;

                                    if (bIsDBDSlasherStateValid == true)
                                    {
                                         bIsDBDSlasherStateBeingDestroyed = DBDSlasherPlayerState->IsActorBeingDestroyed();
                                    }

                                    bool bScoreReady = (bIsSlasherActive == true) && (bIsDBDSlasherStateValid == true) && (bIsDBDSlasherStateBeingDestroyed == false);
                                    if (bScoreReady == true)
                                    {
                                        bool bWasSacrificed = (this->_sacrificed == true);
                                        if (bWasSacrificed == true)
                                        {
                                            this->TryFireScoreEvent(EDBDScoreTypes::DBDCamperScore_DieSacrificed, 1.0f, true);

                                            UGameEventTracker* EventTracker = DBDGameInstance->_gameEventTracker;
                                            EventTracker->FireGameEvent(EDBDScoreTypes::DBDSlasherScore_SacrificeSuccess, 1.0f, Slasher, this);
                                        }
                                        else
                                        {
                                            bool bDiedFromBleedout = this->_dyingTimer.IsDone();
                                            if (bDiedFromBleedout == true)
                                            {
                                                float PercentElapsed = this->_dyingTimer.GetPercentTimeElapsed();
                                                float BleedOutAmount = PercentElapsed - this->_dyingStartTime;

                                                DBDSlasherPlayerState->FireScoreEvent(EDBDScoreTypes::DBDSlasherScore_BleedOutPercent, BleedOutAmount, true);

                                                UGameEventTracker* EventTracker = DBDGameInstance->_gameEventTracker;
                                                EventTracker->FireGameEvent(EDBDScoreTypes::DBDSlasherScore_BleedOut, 1.0f, Slasher, this);

                                                this->TryFireScoreEvent(EDBDScoreTypes::DBDCamperScore_DieBleedOut, 1.0f, true);
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }
                }

                bool bWasSlashedDone = this->_slashedAuthoritativeMovementTimer.IsDone();
                this->_slashedAuthoritativeMovementTimer.Update(deltaTime);
                bool bIsSlashedDoneNow = this->_slashedAuthoritativeMovementTimer.IsDone();

                bool bSlashedTimerJustFinished = (bWasSlashedDone == false) && (bIsSlashedDoneNow == true);
                if (bSlashedTimerJustFinished == true)
                {
                    this->Multicast_SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag::SLASHED, false);
                }

                bool bWasDroppedDone = this->_droppedAuthoritativeMovementTimer.IsDone();
                this->_droppedAuthoritativeMovementTimer.Update(deltaTime);
                bool bIsDroppedDoneNow = this->_droppedAuthoritativeMovementTimer.IsDone();

                bool bDroppedTimerJustFinished = (bWasDroppedDone == false) && (bIsDroppedDoneNow == true);
                if (bDroppedTimerJustFinished == true)
                {
                    this->Multicast_SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag::DROPPED, false);
                }

                bool bIsRunning = this->IsRunning();
                if (bIsRunning == true)
                {
                    float ConsumedStamina = deltaTime / this->_runStaminaTotalTime;
                    this->ConsumeStamina(ConsumedStamina);
                }
            }
        }
    }
}

void ACamperPlayer::TriggerAfflictionHUDFeedback()
{
    this->TriggerAfflictionHUDIntro = 1;
}

bool ACamperPlayer::IsHealingTimerExpired()
{
    return this->_healingTimer->IsDone();
}

float ACamperPlayer::GetPercentHealingTimer()
{
    return this->_healingTimer->GetPercentTimeLeft();
}

void ACamperPlayer::StartHealingTimer(float time)
{
    this->_healingTimer->Reset(time);
}

void ACamperPlayer::StopHealingTimer()
{
    this->_healingTimer->Stop();
}

void ACamperPlayer::UpdateHealingTimer(float deltaTime)
{
    this->_healingTimer->Update(deltaTime);
}

void ACamperPlayer::AuthoritySetHealth(ECamperDamageState health)
{

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);
    if (bIsAuthority == true)
    {

        UDBDCamperData* CamperData = Cast<UDBDCamperData>(this->_playerData);
        bool bIsCamperDataNull = (CamperData == nullptr);

        if (bIsCamperDataNull == false)
        {

            this->SetDamageState(health, true);

            UWorld* World = this->GetWorld();
            bool bIsWorldNull = (World == nullptr);

            if (bIsWorldNull == false)
            {

                AGameModeBase* AuthGameMode = World->GetAuthGameMode();
                ADBDGameMode* DBDGameMode = Cast<ADBDGameMode>(AuthGameMode);

                bool bIsDBDGameModeNull = (DBDGameMode == nullptr);
                if (bIsDBDGameModeNull == false)
                {

                    DBDGameMode->GuidedActionModified();
                }
            }
        }
    }
}

void ACamperPlayer::Authority_ApplyKO()
{

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);
    if (bIsAuthority == true)
    {
        UDBDCamperData* CamperData = Cast<UDBDCamperData>(this->_playerData);

        bool bIsCamperDataNull = (CamperData == nullptr);
        if (bIsCamperDataNull == false)
        {
            CamperData->SetDamageState(ECamperDamageState::VE_KO);
        }

        this->DamageStateChanged(true);

        UDBDCamperData* CurrentCamperData = Cast<UDBDCamperData>(this->_playerData);
        bool bIsCurrentCamperDataNull = (CurrentCamperData == nullptr);

        if (bIsCurrentCamperDataNull == false)
        {
            UDBDCamperData* FinalCamperData = Cast<UDBDCamperData>(this->_playerData);
            bool bIsFinalCamperDataNull = (FinalCamperData == nullptr);

            if (bIsFinalCamperDataNull == false)
            {

                bool bIsDamageStateEscaped = (FinalCamperData->GetDamageState() == ECamperDamageState::VE_KO);
                if (bIsDamageStateEscaped == true)
                {
                    this->Multicast_OnKO();
                }
            }
        }

        float PercentTimeElapsed = this->_dyingTimer.GetPercentTimeElapsed();

        bool bIsStillAuthority = (this->Role == ENetRole::ROLE_Authority);
        this->_dyingStartTime = PercentTimeElapsed;

        bool bIsInBleedout = (this->_isInInjuredBleedout == true);

        bool bShouldResetBleedout = (bIsStillAuthority == true) && (bIsInBleedout == true);
        if (bShouldResetBleedout == true)
        {
            this->_isInInjuredBleedout = false;
            this->ResetHealthBars();
        }
    }
}

void ACamperPlayer::Authority_EndInjuredBleedout()
{

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);

    bool bIsInBleedout = (this->_isInInjuredBleedout == true);

    bool bShouldEndBleedout = (bIsAuthority == true) && (bIsInBleedout == true);
    if (bShouldEndBleedout == true)
    {

        this->_isInInjuredBleedout = false;

        this->ResetHealthBars();
    }
}

void ACamperPlayer::Authority_StartInjuredBleedout()
{

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);

    bool bIsNotInBleedout = (this->_isInInjuredBleedout == false);
    bool bIsInjured = this->IsInjured();

    bool bShouldStartBleedout = (bIsAuthority == true) && (bIsNotInBleedout == true) && (bIsInjured == true);
    if (bShouldStartBleedout == true)
    {
        UPerkManager* PerkManager = this->GetPerkManager();

        EGameplayModifierType BleedoutModifierType = EGameplayModifierType::VE_SetInjuredBleedoutTime;

        float MaxBleedoutTime = 0.0f;
        bool bIsPerkManagerNull = (PerkManager == nullptr);
        if (bIsPerkManagerNull == false)
        {
            MaxBleedoutTime = PerkManager->GetPerkModifierMaxValue(BleedoutModifierType);
        }

        this->_injuredBleedoutTimer.Reset(MaxBleedoutTime);
        this->_isInInjuredBleedout = true;

        this->ResetHealthBars();

        UDBDGameInstance* DBDGameInstance = this->GetDBDGameInstance();
        bool bIsGameInstanceNull = (DBDGameInstance == nullptr);

        if (bIsGameInstanceNull == false)
        {
            UGameEventTracker* EventTracker = DBDGameInstance->GameEventTracker;
            bool bIsEventTrackerNull = (EventTracker == nullptr);

            if (bIsEventTrackerNull == false)
            {

                EventTracker->FireGameEvent(EDBDScoreTypes::DBDCamperScore_StartInjuredBleedout, 0.0f, this, this);
            }
        }
    }
}

void ACamperPlayer::OnFinishedPlaying()
{

    Super::OnFinishedPlaying();

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);

    bool bIsInBleedout = (this->_isInInjuredBleedout == true);

    bool bShouldEndBleedout = (bIsAuthority == true) && (bIsInBleedout == true);
    if (bShouldEndBleedout == true)
    {

        this->_isInInjuredBleedout = false;

        this->ResetHealthBars();
    }
}

void ACamperPlayer::Authority_PostApplyDamage(bool didDamage, bool causedKO)
{

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);
    if (bIsAuthority == true)
    {
        if (didDamage == true)
        {

            UWorld* World = this->GetWorld();
            bool bIsWorldNull = (World == nullptr);

            if (bIsWorldNull == false)
            {

                AGameModeBase* AuthGameMode = World->GetAuthGameMode();
                ADBDGameMode* DBDGameMode = Cast<ADBDGameMode>(AuthGameMode);

                bool bIsDBDGameModeNull = (DBDGameMode == nullptr);
                if (bIsDBDGameModeNull == false)
                {

                    DBDGameMode->GuidedActionModified();
                }
            }
        }

        AInteractable* Interactable = this->GetInteractable();
        bool bIsInteractableNull = (Interactable == nullptr);

        if (bIsInteractableNull == false)
        {
            bool bIsInteractableValid = IsValid(Interactable);
            bool bIsInteractableBeingDestroyed = Interactable->IsActorBeingDestroyed();

            bool bCanCancelInteraction = (bIsInteractableValid == true) && (bIsInteractableBeingDestroyed == false);
            if (bCanCancelInteraction == true)
            {
                Interactable->AuthorityRequestCancelOngoingInteractions(true);
            }
        }

        this->Authority_HandleOnHitScoringEvents();

        this->OnAttackedDelegate.Broadcast();
    }
}

void ACamperPlayer::Authority_ApplyDamageToState(bool& didDamage, bool& causedKO, ECamperDamageState targetState)
{

    didDamage = false;
    causedKO = false;

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);
    if (bIsAuthority == true)
    {
        UDBDCamperData* CamperData = Cast<UDBDCamperData>(this->_playerData);
        bool bIsCamperDataNull = (CamperData == nullptr);

        if (bIsCamperDataNull == false)
        {

            bool bShouldTakeDamage = (CamperData->ShouldTakeDamage == true);
            if (bShouldTakeDamage == true)
            {
                bool bIsInBleedout = (this->_isInInjuredBleedout == true);

                bool bIsStillAuthority = (this->Role == ENetRole::ROLE_Authority);
                bool bShouldEndBleedout = (bIsInBleedout == true) && (bIsStillAuthority == true);

                if (bShouldEndBleedout == true)
                {
                    this->_isInInjuredBleedout = false;
                    this->ResetHealthBars();
                }

                if (targetState == ECamperDamageState::VE_Injured)
                {

                    this->SetDamageState(ECamperDamageState::VE_Injured, true);
                    this->ResetHealthBars();
                    didDamage = true;
                }
                else if (targetState == ECamperDamageState::VE_KO)
                {
                    bool bCanBeImmediatelyKO = this->CanBeImmediatelyKO();
                    if (bCanBeImmediatelyKO == true)
                    {
                        didDamage = true;
                        this->Authority_ApplyKO();
                    }
                    else
                    {

                        this->SetDamageState(ECamperDamageState::VE_Injured, true);
                        this->ResetHealthBars();
                        this->Authority_StartInjuredBleedout();
                    }
                }

                bool bIsNowKO = this->IsKO();
                if (bIsNowKO == true)
                {
                    causedKO = true;
                }
            }
        }

        this->Authority_PostApplyDamage(didDamage, causedKO);
    }
}

void ACamperPlayer::DBDApplyDamage(bool& didDamage, bool& causedKO)
{

    bool bIsAuthority = (this->Role == ENetRole::ROLE_Authority);
    if (bIsAuthority == true)
    {
        UDBDCamperData* CamperData = Cast<UDBDCamperData>(this->_playerData);
        bool bIsCamperDataNull = (CamperData == nullptr);

        if (bIsCamperDataNull == false)
        {

            ECamperDamageState CurrentDamageState = CamperData->GetDamageState();

            ECamperDamageState TargetDamageState;

            if (CurrentDamageState == ECamperDamageState::VE_Healthy)
            {

                TargetDamageState = ECamperDamageState::VE_Injured;
            }
            else
            {

                bool bIsInjuredOrKO = (CurrentDamageState == ECamperDamageState::VE_Injured) || (CurrentDamageState == ECamperDamageState::VE_KO);
                if (bIsInjuredOrKO == false)
                {

                    return;
                }

                TargetDamageState = ECamperDamageState::VE_KO;
            }

            this->Authority_ApplyDamageToState(didDamage, causedKO, TargetDamageState);
        }
    }
}

void ACamperPlayer::Authority_HandleOnHitScoringEvents()
{

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
    bool bIsPlayerStateNull = (DBDPlayerState == nullptr);

    if (bIsPlayerStateNull == false)
    {
        UWorld* World = this->GetWorld();
        bool bIsWorldNull = (World == nullptr);

        if (bIsWorldNull == false)
        {

            float Timeout = FDBDRecentGameplayEvents::GetEventTimeoutTunable(World, TunableValues::SAVE_FROM_HOOK_HIT_AFTER_HOOK_SAVE_TIMEOUT);

            bool bHasBeenSavedFromHook = DBDPlayerState->HasHappened(EDBDScoreTypes::DBDCamperScore_SaveFromHook, Timeout);
            bool bHasBeenSavedFromHookPostExit = false;

            if (bHasBeenSavedFromHook == false)
            {
                bHasBeenSavedFromHookPostExit = DBDPlayerState->HasHappened(EDBDScoreTypes::DBDCamperScore_SaveFromHook_PostExit, Timeout);
            }

            bool bTriggerHitAfterSave = (bHasBeenSavedFromHook == true) || (bHasBeenSavedFromHookPostExit == true);
            if (bTriggerHitAfterSave == true)
            {
                UDBDGameInstance* GameInstance = ALevelParadise::GetDBDGameInstance(this);
                bool bIsGameInstanceValid = (GameInstance != nullptr);
                if (bIsGameInstanceValid == true)
                {
                    GameInstance->GameEventTracker->FireGameEvent(EDBDScoreTypes::DBDCamperScore_HitAfterHookSave, 1.0f, this, this);
                }
            }

            TArray<AActor*> IgnoredCampers;
            IgnoredCampers.Add(this);

            TArray<ACamperPlayer*> NearbyCampers;
            FVector CurrentLocation = FVector::ZeroVector;

            bool bIsRootValid = (this->RootComponent != nullptr);
            if (bIsRootValid == true)
            {
                CurrentLocation = this->RootComponent->GetComponentLocation();
            }

            UDBDUtilities::GetNearbyCampers(World, CurrentLocation, 200.0f, NearbyCampers, IgnoredCampers);

            bool bFriendInNeedNearby = false;
            bool bUnhookedFriendInNeedNearby = false;

            for (int32 i = 0; i < NearbyCampers.Num(); i = i + 1)
            {
                ACamperPlayer* Friend = NearbyCampers[i];
                bool bIsFriendValid = (Friend != nullptr);

                if (bIsFriendValid == true)
                {
                    bool bIsFriendInNeed = Friend->IsInNeed();
                    if (bIsFriendInNeed == true)
                    {
                        bFriendInNeedNearby = true;

                        float UnhookTimeout = FDBDRecentGameplayEvents::GetEventTimeoutTunable(World, TunableValues::WAS_UNHOOKED_TIMEOUT);
                        ADBDPlayerState* FriendState = Friend->GetDBDPlayerState();
                        bool bIsFriendStateValid = (FriendState != nullptr);

                        if (bIsFriendStateValid == true)
                        {
                            bool bFriendWasRecentlyUnhooked = FriendState->HasHappened(EDBDScoreTypes::DBDCamperScore_WasUnhooked, UnhookTimeout);
                            if (bFriendWasRecentlyUnhooked == true)
                            {
                                bUnhookedFriendInNeedNearby = true;
                            }
                        }
                    }
                }
            }

            float HitNearFriendTimeout = FDBDRecentGameplayEvents::GetEventTimeoutTunable(World, TunableValues::HIT_NEAR_FRIEND_IN_NEED_TIMEOUT);
            bool bAlreadyAwardedNearFriend = DBDPlayerState->HasHappened(EDBDScoreTypes::DBDCamperScore_HitNearFriendInNeed, HitNearFriendTimeout);

            if (bAlreadyAwardedNearFriend == false)
            {
                if (bFriendInNeedNearby == true)
                {
                    UDBDGameInstance* GameInstance = ALevelParadise::GetDBDGameInstance(this);
                    bool bIsGameInstanceValid = (GameInstance != nullptr);
                    if (bIsGameInstanceValid == true)
                    {
                        GameInstance->GameEventTracker->FireGameEvent(EDBDScoreTypes::DBDCamperScore_HitNearFriendInNeed, 1.0f, this, this);
                    }
                }
            }

            float HitNearUnhookedTimeout = FDBDRecentGameplayEvents::GetEventTimeoutTunable(World, TunableValues::HIT_NEAR_UNHOOKED_FRIEND_IN_NEED_TIMEOUT);
            bool bAlreadyAwardedNearUnhooked = DBDPlayerState->HasHappened(EDBDScoreTypes::DBDCamperScore_HitNearUnhookedFriendInNeed, HitNearUnhookedTimeout);

            if (bAlreadyAwardedNearUnhooked == false)
            {
                if (bUnhookedFriendInNeedNearby == true)
                {
                    UDBDGameInstance* GameInstance = ALevelParadise::GetDBDGameInstance(this);
                    bool bIsGameInstanceValid = (GameInstance != nullptr);
                    if (bIsGameInstanceValid == true)
                    {
                        GameInstance->GameEventTracker->FireGameEvent(EDBDScoreTypes::DBDCamperScore_HitNearUnhookedFriendInNeed, 1.0f, this, this);
                    }
                }
            }
        }
    }
}

void ACamperPlayer::ApplyHeal()
{

    if (this->Role != ROLE_Authority)
    {
        return;
    }

    UDBDCamperData* camperData = SafeCast<UDBDCamperData>(this->_playerData);
    if (camperData == nullptr)
    {
        return;
    }

    if (this->_isInInjuredBleedout != false)
    {

        if (this->Role == ROLE_Authority)
        {
            if (this->_isInInjuredBleedout != false)
            {
                this->_isInInjuredBleedout = false;
                this->ResetHealthBars();
            }
        }
    }
    else
    {

        ECamperDamageState damageState = camperData->GetDamageState();

        if (damageState == ECamperDamageState::VE_Injured)
        {
            if (this->CanBecomeHealthy() != false)
            {
                this->_numHealthyHeals++;

                this->SetDamageState(ECamperDamageState::VE_Healthy, true);
            }
        }

        else if (damageState == ECamperDamageState::VE_KO)
        {

            this->SetDamageState(ECamperDamageState::VE_Injured, true);
        }
    }

    UWorld* world = this->GetWorld();
    if (world != nullptr)
    {

        ADBDGameState* gameState = Cast<ADBDGameState>(world->GameState);
        if (gameState != nullptr)
        {

            ADBDPlayer* slasher = gameState->Slasher;
            if (slasher != nullptr)
            {

                if (slasher->IsValidImpl() != false)
                {
                    ADBDPlayerState* slasherPlayerState = Cast<ADBDPlayerState>(slasher->PlayerState);
                    if (slasherPlayerState != nullptr)
                    {

                        float percentTimeElapsed = this->_dyingTimer.GetPercentTimeElapsed();
                        float percentToAward = percentTimeElapsed - this->_dyingStartTime;

                        slasherPlayerState->FireScoreEvent(EDBDScoreTypes::DBDSlasherScore_BleedOutPercent, percentToAward, true);
                    }
                }
            }
        }

        ADBDGameMode* authorityGameMode = Cast<ADBDGameMode>(world->AuthorityGameMode);
        if (authorityGameMode != nullptr)
        {
            authorityGameMode->GuidedActionModified();
        }
    }

    this->Multicast_OnHealed();
}

void ACamperPlayer::ApplyFullHeal()
{

    if (this->Role == ROLE_Authority)
    {

        UDBDCamperData* camperData = SafeCast<UDBDCamperData>(this->_playerData);

        if (camperData == nullptr)
        {

        }
        else
        {

            if (this->CanBecomeHealthy() == false)
            {

                this->ApplyHeal();
            }
            else
            {

                if (this->_isInInjuredBleedout == true)
                {
                    this->_isInInjuredBleedout = false;
                    this->ResetHealthBars();
                }

                UDBDCamperData* secondCamperDataCheck = SafeCast<UDBDCamperData>(this->_playerData);
                bool shouldSetDamageState = false;

                if (secondCamperDataCheck == nullptr)
                {
                    shouldSetDamageState = true;
                }
                else if (secondCamperDataCheck->GetDamageState() == ECamperDamageState::VE_Dead)
                {

                    shouldSetDamageState = false;
                }
                else
                {

                    shouldSetDamageState = true;
                }

                if (shouldSetDamageState == true)
                {

                    this->SetDamageState(ECamperDamageState::VE_Healthy, true);
                }

                UWorld* world = this->GetWorld();
                if (world == nullptr)
                {

                }
                else
                {

                    ADBDGameMode* authorityGameMode = Cast<ADBDGameMode>(world->AuthorityGameMode);
                    if (authorityGameMode == nullptr)
                    {

                    }
                    else
                    {
                        authorityGameMode->GuidedActionModified();
                    }
                }

                this->Multicast_OnHealed();
            }
        }
    }
}

void ACamperPlayer::Multicast_OnHealed_Implementation()
{

    this->OnHealedDelegate.Broadcast();
}

void ACamperPlayer::DBD_CheatEscaped()
{
    this->Server_CheatEscaped();
}

void ACamperPlayer::Server_CheatEscaped_Implementation()
{
    this->Escape(0);
}

void ACamperPlayer::SetOverlappingEscape(AActor* escape)
{
    this->_overlappingEscape = escape;
}

void ACamperPlayer::Escape(AActor* escape)
{

    UDBDAnalytics::RecordGameProgress(TEXT("CamperEscaped"));

    this->_escape = escape;

    UWorld* world = this->GetWorld();
    if (world == nullptr)
    {

    }
    else
    {

        ADBDGameState* gameState = Cast<ADBDGameState>(world->GameState);
        if (gameState == nullptr)
        {

        }
        else
        {

            if (gameState->GetNumberOfOtherActiveSurvivors(this) == 0)
            {
                this->_lastEscaped = true;
            }
        }
    }

    this->Server_SetImmobilized(ECamperImmobilizeState::VE_None);

    this->OnFinishedPlaying();

    ADBDPlayerState* playerState = Cast<ADBDPlayerState>(this->PlayerState);
    if (playerState == nullptr)
    {

    }
    else
    {

        if (playerState->PlayerData._playerGameState != EGameState::VE_Escaped)
        {

            playerState->SetPlayerGameState(EGameState::VE_Escaped);

            if (this->Role == ROLE_Authority)
            {

                this->SetDamageState(ECamperDamageState::VE_Healthy, true);
            }
        }
    }
}

void ACamperPlayer::DBD_LeaveParadise()
{

    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (gameInstance != nullptr)
    {

        gameInstance->LeaveGameRequested = true;
    }
}

void ACamperPlayer::DBD_ForceRun(bool forced)
{

    if (forced == true)
    {
        this->RunInputPressed();
    }
    else
    {

        UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

        if (camperData != nullptr)
        {

            if (this->IsLocallyControlled() != false)
            {

                this->_runInputPressed = false;

                this->Broadcast_SendRunInput_Server(false);
            }
        }
    }
}

void ACamperPlayer::DBD_AutoLeftRightMash(bool enabled)
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        camperData->_autoLeftRightMash = enabled;
    }
}

void ACamperPlayer::DBD_AutoInteractionMash(bool enabled)
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        camperData->_autoInteractionMash = enabled;
    }
}

void ACamperPlayer::SetGuidedAction(ECamperGuidedAction action)
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (this->Role == ROLE_Authority)
        {

            this->Multicast_SetGuidedAction(action);
        }
    }
}

void ACamperPlayer::SetGuidedActionLocal(ECamperGuidedAction action)
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        camperData->CurrentGuidedAction = action;

        UE_LOG(LogInteraction, Verbose, TEXT("[%s] SetGuidedAction [%s]"), *this->GetName(), *Enum::ToString(action));
    }
}

void ACamperPlayer::Multicast_SetGuidedAction_Implementation(ECamperGuidedAction action)
{

    this->SetGuidedActionLocal(action);

    UWorld* world = this->GetWorld();

    if (world != nullptr)
    {

        ADBDGameMode* authorityGameMode = Cast<ADBDGameMode>(world->AuthorityGameMode);

        if (authorityGameMode != nullptr)
        {

            authorityGameMode->GuidedActionModified();
        }
    }
}

ECamperGuidedAction ACamperPlayer::GetGuidedAction()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        return camperData->CurrentGuidedAction;
    }
    else
    {

        return ECamperGuidedAction::VE_None;
    }
}

bool ACamperPlayer::HasGuidedAction()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->CurrentGuidedAction != VE_None)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    return false;
}

bool ACamperPlayer::IsGuidedBySlasher() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        ECamperGuidedAction currentAction = camperData->CurrentGuidedAction;

        if (currentAction == VE_PrepBeingKilled || currentAction == VE_BeingKilled || currentAction == VE_BeingPickedUp ||
            currentAction == VE_BeingPutDown || currentAction == VE_BeingCarried || currentAction == VE_BeingPutOnHook ||
            currentAction == VE_BeingPulledFromCloset)
        {
            return true;
        }
        else
        {
            return false;
        }
    }

    return false;
}

void ACamperPlayer::SetBeingCarried(bool isBeingCarried, ADBDPlayer* carrier)
{

    if (isBeingCarried == true)
    {

        this->SetGuidingPlayer(carrier);
    }
    else
    {

        this->SetGuidingPlayer(nullptr);
    }
}

bool ACamperPlayer::IsMovementGuided()
{
    return this->_attachedToGuidingPlayer;
}

UDBDCamperData* ACamperPlayer::GetCamperData()
{

    return Cast<UDBDCamperData>(this->_playerData);
}

void ACamperPlayer::BeingCarriedMovement()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_BeingCarried)
        {

            this->MoveToOwnerCarryJoint();
        }
    }
}

void ACamperPlayer::MoveToOwnerCarryJoint()
{

    ADBDPlayer* guidingPlayer = this->GetGuidingPlayer();

    if (guidingPlayer != nullptr)
    {

        if (guidingPlayer->IsValidImpl() != false)
        {

            if (CVarAllowGuidance.GetValueOnGameThread() != 0)
            {

                USkeletalMeshComponent* guidingMesh = guidingPlayer->Mesh;
                if (guidingMesh != nullptr)
                {

                    USceneComponent* guidingRoot = guidingPlayer->RootComponent;
                    FRotator capsuleRotation = FRotator::ZeroRotator;

                    if (guidingRoot != nullptr)
                    {
                        capsuleRotation = guidingRoot->GetComponentRotation();
                    }

                    capsuleRotation.Yaw += -180.0f;

                    FVector feetPosition = guidingPlayer->GetFeetPosition();

                    this->SetActorLocationByCapsuleBottom(feetPosition, false, nullptr);

                    this->SetActorRotation(capsuleRotation, ETeleportType::None);

                    FName carrySocketName = guidingPlayer->CarryJointName;
                    FTransform socketTransform = guidingMesh->GetSocketTransform(carrySocketName, ERelativeTransformSpace::RTS_World);

                    FRotator targetRotation = socketTransform.GetRotation().Rotator();
                    FVector targetLocation = socketTransform.GetLocation();

                    if (this->Mesh != nullptr)
                    {
                        this->Mesh->SetWorldRotation(targetRotation, false, nullptr, ETeleportType::None);
                        this->Mesh->SetWorldLocation(targetLocation, false, nullptr, ETeleportType::None);
                    }
                }
            }
        }
    }
}

float ACamperPlayer::GetWiggleFreeChargePercent()
{
    return this->_carryEscapeProgress->GetPercentComplete();
}

void ACamperPlayer::Authority_AddWiggleFreeChargePercentNoModifiers(float chargePercent)
{

    if (this->_carryEscapeProgress == nullptr)
    {

    }
    else
    {

        this->_carryEscapeProgress->AddChargePercent(chargePercent, false);
    }
}

void ACamperPlayer::Authority_AddWiggleFreeCharge(float charge)
{

    float multiplicativeModifierValue = 1.0f;

    ADBDPlayer* guidingPlayer = this->GetGuidingPlayer();

    if (guidingPlayer != nullptr)
    {

        ASlasherPlayer* slasher = Cast<ASlasherPlayer>(guidingPlayer);

        if (slasher != nullptr)
        {

            if (slasher->IsValidImpl() != false)
            {

                UPerkManager* perkManager = slasher->GetPerkManager();

                if (perkManager != nullptr)
                {

                    multiplicativeModifierValue = perkManager->GetMultiplicativeModifierValue(EGameplayModifierType::VE_ModifyWiggleFreeTimer);
                }
            }
        }
    }

    if (this->_carryEscapeProgress != nullptr)
    {

        float finalCharge = charge * multiplicativeModifierValue;

        this->_carryEscapeProgress->AddCharge(finalCharge, nullptr);
    }
}

void ACamperPlayer::Authority_ResetWiggleFreeCharge()
{
    this->_carryEscapeProgress->Reset();
}

void ACamperPlayer::AttachToGuidingPlayer()
{
    this->_attachedToGuidingPlayer = 1;
}

void ACamperPlayer::DetachFromGuidingPlayer()
{
    this->_attachedToGuidingPlayer = 0;
}

void ACamperPlayer::Server_Kill_Implementation(bool sacrificed)
{
    this->Kill(sacrificed);
}

void ACamperPlayer::Kill(bool sacrificed)
{

    UDBDAnalytics::RecordGameProgress(TEXT("CamperDied"));

    this->OnFinishedPlaying();

    if (this->Role == ROLE_Authority)
    {

        ADBDPlayerState* playerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (playerState != nullptr)
        {

            UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

            if (camperData != nullptr)
            {

                this->SetDamageState(ECamperDamageState::VE_Dead, true);

                if (sacrificed == true)
                {

                    playerState->SetPlayerGameState(EGameState::VE_Sacrificed);
                }
                else
                {

                    playerState->SetPlayerGameState(EGameState::VE_Dead);
                }
            }
        }
    }
}

void ACamperPlayer::OnPickedupStart(ADBDPlayer* picker)
{

    this->SetGuidingPlayer(picker);

    if (picker != nullptr)
    {

        if (picker->IsValidImpl() != false)
        {

            picker->TryFireScoreEvent(EDBDScoreTypes::DBDSlasherScore_PickupCamper, 1.0f, true);

            UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

            if (camperData != nullptr)
            {

                if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Trapped)
                {

                    picker->TryFireScoreEvent(EDBDScoreTypes::DBDSlasherScore_TrapPickup, 1.0f, true);/
                }
            }

            UAnimationMontageSlave* montageSlave = Cast<UAnimationMontageSlave>(this->GetComponentByClass(UAnimationMontageSlave::StaticClass()));
            if (montageSlave != nullptr)
            {
                UMontagePlayer* pickerMontagePlayer = picker->GetMontagePlayer();
                montageSlave->SetLeader(pickerMontagePlayer);
            }

            picker->SetIgnoreActorCollision(this, true);
        }
    }

    UDBDSpringArmComponent* springArm = this->GetSpringArmComponent();
    if (springArm != nullptr)
    {
        springArm->IgnoreActor(picker, true);
    }

    this->SetWorldCollisionResponse(ECollisionResponse::ECR_Overlap);

    if (this->CharacterMovement != nullptr)
    {

        this->CharacterMovement->SetMovementMode(EMovementMode::MOVE_Flying);
        this->CharacterMovement->StopMovementImmediately();

        this->CharacterMovement->ConsumeInputVector();
    }

    this->OnPickedUpDelegate.Broadcast();

    this->SetGuidedActionLocal(ECamperGuidedAction::VE_BeingPickedUp);
}

void ACamperPlayer::OnPickedupEnd(ADBDPlayer* picker)
{

    this->_attachedToGuidingPlayer = true;

    if (this->IsLocallyControlled() != false)
    {

        UPerkManager* perkManager = this->GetPerkManager();

        if (perkManager->HasPerkFlag(EGameplayModifierFlag::VE_SkillCheckOnPickup, EGameplayModifierSource::VE_All) != false)
        {

            UPlayerInteractionHandler* interactionHandler = this->GetPlayerInteractionHandler();

            interactionHandler->StartCustomSkillCheck(ESkillCheckCustomType::VE_OnPickedUp, 1.0f);
        }
    }

    this->SetGuidedActionLocal(ECamperGuidedAction::VE_BeingCarried);
}

void ACamperPlayer::OnUnhooked()
{

    this->_attachedToGuidingPlayer = false;

    this->SetWorldCollisionResponse(ECollisionResponse::ECR_Block);

    this->SetEnableServerPositionUpdates(true);

    ADBDPlayer* guidingPlayer = this->GetGuidingPlayer();

    if (guidingPlayer != nullptr)
    {

        if (guidingPlayer->IsValidImpl() != false)
        {

            guidingPlayer->SetIgnoreActorCollision(this, false);
        }
    }

    this->SetGuidingPlayer(nullptr);

    this->SetGuidedActionLocal(ECamperGuidedAction::VE_None);

    this->UpdateCharacterCollisions();

    UDBDSpringArmComponent* springArm = this->GetSpringArmComponent();
    if (springArm != nullptr)
    {
        springArm->ClearIgnoreActors();
    }

    if (this->CharacterMovement != nullptr)
    {

        this->CharacterMovement->SetMovementMode(EMovementMode::MOVE_Walking);
        this->CharacterMovement->StopMovementImmediately();
        this->CharacterMovement->ConsumeInputVector();
    }

    if (this->Role == ROLE_Authority)
    {

        UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

        if (camperData != nullptr)
        {

            this->Multicast_SetGuidedAction(ECamperGuidedAction::VE_None);
        }
    }

    FRotator newRotation = FRotator::ZeroRotator;

    if (this->RootComponent != nullptr)
    {

        newRotation = this->RootComponent->GetComponentRotation();
        newRotation.Pitch = 0.0f;
        newRotation.Roll = 0.0f;
    }

    this->SetActorRotation(newRotation, ETeleportType::None);
}

void ACamperPlayer::OnMadeLoudNoise()
{

    if (this->IsInTerrorRadius() == false)
    {

        this->TryFireScoreEvent(DBDCamperScore_NoiseDistraction, 1.0f, true);
    }
}

void ACamperPlayer::OnDroppedStart()
{

    if (this->HasActiveSkillCheck() != false)
    {

        if (this->_interactionHandler != nullptr)
        {
            if (this->_interactionHandler->_skillCheck != nullptr)
            {

                this->_interactionHandler->_skillCheck->DeactivateSkillCheck(0.25f);
            }
        }
    }

    this->_attachedToGuidingPlayer = false;

    this->SetWorldCollisionResponse(ECollisionResponse::ECR_Block);

    this->ResetMeshRelativePosition();
    this->ResetMeshRelativeRotation();

    this->SetGuidedActionLocal(ECamperGuidedAction::VE_BeingPutDown);
}

void ACamperPlayer::OnDroppedEnd(bool clearLeader)
{

    ADBDPlayer* guidingPlayer = this->GetGuidingPlayer();

    if (guidingPlayer != nullptr)
    {

        if (guidingPlayer->IsValidImpl() != false)
        {

            if (guidingPlayer->IsLocallyControlled() != false)
            {
                UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
                if (gameInstance != nullptr)
                {

                    gameInstance->KillerAnalyticsController.IncrementDropCount();
                }
            }

            guidingPlayer->SetIgnoreActorCollision(this, false);
        }
    }

    this->SetGuidingPlayer(nullptr);

    this->UpdateCharacterCollisions();

    UDBDSpringArmComponent* springArm = this->GetSpringArmComponent();
    if (springArm != nullptr)
    {
        springArm->ClearIgnoreActors();
    }

    if (this->CharacterMovement != nullptr)
    {

        this->CharacterMovement->SetMovementMode(EMovementMode::MOVE_Walking);
        this->CharacterMovement->StopMovementImmediately();
        this->CharacterMovement->ConsumeInputVector();
    }

    if (clearLeader == true)
    {
        UAnimationMontageSlave* montageSlave = Cast<UAnimationMontageSlave>(this->GetComponentByClass(UAnimationMontageSlave::StaticClass()));
        if (montageSlave != nullptr)
        {

            montageSlave->SetLeader(nullptr);
        }
    }

    FRotator newRotation = FRotator::ZeroRotator;

    if (this->RootComponent != nullptr)
    {

        newRotation = this->RootComponent->GetComponentRotation();
        newRotation.Pitch = 0.0f;
        newRotation.Roll = 0.0f;
    }

    this->SetActorRotation(newRotation, ETeleportType::None);

    float trapImmunityDuration = UDBDUtilities::GetTunableValue(this, TunableValues::CAMPER_DROPPED_TRAP_IMMUNITY_DURATION);
    this->TriggerTrapImmunity(trapImmunityDuration);

    this->SetGuidedActionLocal(ECamperGuidedAction::VE_None);
}

void ACamperPlayer::OnDeath()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Dead)
        {

            if (this->IsLocallyControlled() == true)
            {

                this->ItemUseReleased();
            }

            if (this->IsObsessionTarget() == true)
            {

                FAkAudioDevice* audioDevice = FAkAudioDevice::Get();

                if (audioDevice != nullptr)
                {

                    audioDevice->PostEvent(TEXT("AudioEvent_Obsession_Killed"), nullptr, 0, nullptr, nullptr, false);
                }
            }

            UAnimationMontageSlave* montageSlave = Cast<UAnimationMontageSlave>(this->FindComponentByClass(UAnimationMontageSlave::StaticClass()));

            if (montageSlave != nullptr)
            {

                montageSlave->SetLeader(nullptr);
            }

            ADBDPlayer* guidingPlayer = this->GetGuidingPlayer();

            if (guidingPlayer != nullptr)
            {

                if (guidingPlayer->IsValidImpl() != false)
                {

                    ASlasherPlayer* slasher = Cast<ASlasherPlayer>(guidingPlayer);

                    if (slasher != nullptr)
                    {

                        if (slasher->IsValidImpl() != false)
                        {

                            slasher->SetGuidedCamper(nullptr);
                        }
                    }
                }
            }

            this->SetGuidingPlayer(nullptr);
        }
    }
}

void ACamperPlayer::DamageStateChanged(bool fireScoreEvent)
{

    this->TriggerBloodTrail();

    bool inNeed = this->IsInNeed();

    if (this->ProximityZone != nullptr)
    {
        if (inNeed == false)
        {

            this->ProximityZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);

            this->_potentialSaviors.Empty();
        }
        else
        {

            this->ProximityZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        }
    }

    this->UpdateCharacterCollisions();

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);
    ECamperDamageState damageState = ECamperDamageState::VE_Healthy;

    if (camperData != nullptr)
    {
        damageState = camperData->GetDamageState();

        if (damageState == ECamperDamageState::VE_Dead)
        {
            this->OnDeath();
        }
    }

    this->DamageStateChangedEvent(damageState);

    if (fireScoreEvent == true)
    {

        this->TryFireScoreEvent(EDBDScoreTypes::DBDCamperScore_DamageStateChanged, 1.0f, true);
    }

    if (this->Role == ROLE_Authority)
    {
        bool shouldResetEscapeProgress = false;

        if (camperData == nullptr)
        {
            shouldResetEscapeProgress = true;
        }
        else if (damageState == ECamperDamageState::VE_Healthy)
        {
            shouldResetEscapeProgress = true;
        }
        else if (damageState == ECamperDamageState::VE_Injured)
        {
            shouldResetEscapeProgress = true;
        }

        if (shouldResetEscapeProgress == true)
        {
            if (this->_carryEscapeProgress != nullptr)
            {
                this->_carryEscapeProgress->Reset();
            }
        }
    }

    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (gameInstance != nullptr)
    {

        gameInstance->SurvivorAnalyticsController.UpdateDamageState(damageState);
    }
}

ECollisionResponse ACamperPlayer::GetPawnCollisionChannel() const
{

    if (this->IsCrawling() == true)
    {

        return ECollisionResponse::ECR_Overlap;
    }

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Dead)
        {
            return ECollisionResponse::ECR_Overlap;
        }

        if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_BeingPickedUp)
        {
            return ECollisionResponse::ECR_Overlap;
        }
    }

    if (this->IsBeingCarried() == true)
    {
        return ECollisionResponse::ECR_Overlap;
    }

    if (this->IsBeingPutDown() == true)
    {
        return ECollisionResponse::ECR_Overlap;
    }

    return Super::GetPawnCollisionChannel();
}

bool ACamperPlayer::ComputeHookEscapeResult()
{

    if (this->_hookEscapeAutoSucess == true)
    {
        return true;
    }

    bool escapeResult = UDBDDiceRoller::GetRollResultByDiceRollType(this, VE_EscapeHook);

    if (escapeResult == true)
    {
        return true;
    }
    else
    {
        return false;
    }
}

bool ACamperPlayer::ComputeBeartrapEscapeResult()
{

    if (this->_hookEscapeAutoSucess == true)
    {
        return true;
    }

    bool escapeResult = UDBDDiceRoller::GetRollResultByDiceRollType(this, VE_EscapeTrap);

    if (escapeResult == true)
    {
        return true;
    }
    else
    {
        return false;
    }
}

void ACamperPlayer::Server_SetHookEscapeAutoSuccess_Implementation(bool enabled)
{
    this->Multicast_SetHookEscapeAutoSuccess(enabled);
}

void ACamperPlayer::Server_SetOnHookDrainToNextStage_Implementation(bool enabled)
{
    this->Multicast_SetOnHookDrainToNextStage(enabled);
}

void ACamperPlayer::Multicast_SetOnHookDrainToNextStage_Implementation(bool enabled)
{
    this->_onHookDrainToNextStage = enabled;
}

void ACamperPlayer::Multicast_SetHookEscapeAutoSuccess_Implementation(bool enabled)
{
    this->_hookEscapeAutoSucess = enabled;
}

bool ACamperPlayer::IsIncapacitated() const
{

    if (Super::IsIncapacitated() == true)
    {
        return true;
    }

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_None)
        {

            if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_Hiding)
            {
                return true;
            }
        }
    }

    if (this->IsDead() == true)
    {
        return true;
    }

    if (this->IsCrawling() == true)
    {
        return true;
    }

    if (this->IsBeingCarried() == true)
    {
        return true;
    }

    if (this->IsBeingPickedUp() == true)
    {
        return true;
    }

    if (this->IsBeingPutDown() == true)
    {
        return true;
    }

    return false;
}

bool ACamperPlayer::IsUnintentionallyIncapacitated() const
{

    if (Super::IsUnintentionallyIncapacitated() == true)
    {
        return true;
    }

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_None)
        {

            if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_Hiding)
            {
                return true;
            }
        }
    }

    if (this->IsDead() == true)
    {
        return true;
    }

    if (this->IsCrawling() == true)
    {
        return true;
    }

    if (this->IsBeingCarried() == true)
    {
        return true;
    }

    if (this->IsBeingPickedUp() == true)
    {
        return true;
    }

    if (this->IsBeingPutDown() == true)
    {
        return true;
    }

    return false;
}

bool ACamperPlayer::IsImmobilized() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_None)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsUnintentionallyImmobilized() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_None)
        {

            if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_Hiding)
            {
                return true;
            }
        }
    }

    return false;
}

bool ACamperPlayer::IsHooked() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsSacrificed()
{
    return this->_sacrificed;
}

void ACamperPlayer::SetIsSacrificed(bool sacrificed)
{
    this->_sacrificed = sacrificed;
}

bool ACamperPlayer::IsTrapped() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Trapped)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsInNeed() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    bool needsHelp = false;

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
        {
            needsHelp = true;
        }

        else if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Trapped)
        {
            needsHelp = true;
        }
    }

    if (needsHelp == false)
    {
        if (this->IsCrawling() == true)
        {
            needsHelp = true;
        }
        else if (this->IsInjured() == true)
        {
            needsHelp = true;
        }

        else if (this->_isInInjuredBleedout == true)
        {
            needsHelp = true;
        }
    }

    if (needsHelp == true)
    {
        if (camperData != nullptr)
        {

            if (camperData->GetDamageState() == ECamperDamageState::VE_Dead)
            {
                return false;
            }
        }

        if (this->_drainTimer.IsDone() == false)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsObsessionTarget() const
{

    UWorld* world = this->GetWorld();

    if (world != nullptr)
    {
        ADBDGameState* gameState = Cast<ADBDGameState>(world->GetGameState());

        if (gameState != nullptr)
        {

            ACamperPlayer* currentObsession = gameState->_obsessionTarget;

            if (currentObsession != nullptr)
            {

                if (currentObsession->IsValidImpl() != false)
                {

                    if (currentObsession == this)
                    {
                        return true;
                    }
                }
            }
        }
    }

    return false;
}

bool ACamperPlayer::IsInBasement() const
{
    TArray<AActor*> overlappingActors;

    this->GetOverlappingActors(overlappingActors, nullptr);

    AActor* basementActor = UDBDUtilities::GetFirstActorWithTag(DBDActorTags::BASEMENT, overlappingActors);

    if (basementActor != nullptr)
    {

        if (IsValid(basementActor) == true)
        {
            return true;
        }
    }

    return false;
}

ECamperDamageState ACamperPlayer::GetDamageState() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        return camperData->GetDamageState();
    }

    return ECamperDamageState::VE_Healthy;
}

bool ACamperPlayer::CanBecomeHealthy() const
{

    UWorld* world = this->GetWorld();
    if (world != nullptr)
    {
        ADBDGameState* gameState = Cast<ADBDGameState>(world->GetGameState());

        if (gameState != nullptr)
        {

            if (gameState->_usingWeakenedMechanic == true)
            {

                UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
                if (gameInstance != nullptr)
                {

                    UDBDDesignTunables* designTunables = gameInstance->DesignTunables;

                    if (designTunables != nullptr)
                    {

                        float maxHealsFloat = designTunables->GetTunableValue(TunableValues::CAMPER_MAX_HEALTHY_HEALS, false);
                        int32_t maxHeals = static_cast<int32_t>(maxHealsFloat);

                        if (this->_numHealthyHeals >= maxHeals)
                        {
                            return false;
                        }
                    }
                }
            }
        }
    }

    UPerkManager* perkManager = this->GetPerkManager();

    if (perkManager == nullptr)
    {
        return true;
    }

    if (perkManager->HasPerkFlag(EGameplayModifierFlag::VE_CannotHealToHealthy, EGameplayModifierSource::VE_All) == true)
    {
        return false;
    }

    return true;
}

bool ACamperPlayer::CanBeHealedFromInjured() const
{

    if (this->CanBecomeHealthy() == false)
    {
        return false;
    }

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Injured)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::CanBeHealed() const
{

    UWorld* world = this->GetWorld();
    bool limitHealthyHeals = false;

    if (world != nullptr)
    {
        ADBDGameState* gameState = Cast<ADBDGameState>(world->GetGameState());

        if (gameState != nullptr)
        {

            if (gameState->_usingWeakenedMechanic == true)
            {
                limitHealthyHeals = true;
            }
        }
    }

    if (this->IsRunning() == true)
    {
        return false;
    }

    if (limitHealthyHeals == false)
    {

        if (this->CanBeHealedFromInjured() == true)
        {
            return true;
        }

        if (this->IsKO() == true)
        {
            return true;
        }
    }
    else
    {

        if (this->CanBeHealedFromInjured() == true)
        {
            return true;
        }

        if (this->IsKO() == true)
        {
            return true;
        }

        if (this->_isInInjuredBleedout == true)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::CanHealSelf() const
{

    UWorld* world = this->GetWorld();
    bool limitHealthyHeals = false;

    if (world != nullptr)
    {
        ADBDGameState* gameState = Cast<ADBDGameState>(world->GetGameState());

        if (gameState != nullptr)
        {

            if (gameState->_usingWeakenedMechanic == true)
            {
                limitHealthyHeals = true;
            }
        }
    }

    if (limitHealthyHeals == false)
    {

        if (this->CanBecomeHealthy() == false)
        {
            return false;
        }

        UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

        if (camperData != nullptr)
        {

            if (camperData->GetDamageState() == ECamperDamageState::VE_Injured)
            {

                if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_None)
                {
                    return true;
                }
            }
        }
    }
    else
    {

        if (this->CanBeHealedFromInjured() == true)
        {

            if (this->HasGuidedAction() == false)
            {
                return true;
            }
        }
    }

    return false;
}

bool ACamperPlayer::CanStruggle() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
        {
            return true;
        }

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Trapped)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::CanCrouchGameSpecific()
{

    if (this->IsCrawling() == true)
    {
        return false;
    }

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_None)
        {
            return false;
        }
    }

    if (Super::IsIncapacitated() == true)
    {
        return false;
    }

    if (Super::CanCrouchGameSpecific() == false)
    {
        return false;
    }

    return true;
}

bool ACamperPlayer::IsHealthy() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Healthy)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsInjured() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Injured)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsKO() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_KO)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsInInjuredBleedout()
{
    return this->_isInInjuredBleedout;
}

bool ACamperPlayer::CanBeImmediatelyKO() const
{

    UPerkManager* perkManager = this->GetPerkManager();

    if (perkManager != nullptr)
    {

        if (perkManager->HasPerkModifierOfType(EGameplayModifierType::VE_SetInjuredBleedoutTime) == false)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::CanBeShocked() const
{

    if (this->CanBeSlashed() == false)
    {
        return false;
    }

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
        {
            return false;
        }

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hiding)
        {
            return false;
        }
    }

    if (Super::IsIncapacitated() == true)
    {
        return false;
    }

    if (this->IsEscaped() == true)
    {
        return false;
    }

    return true;
}

bool ACamperPlayer::IsDead() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Dead)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsCrawling() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_KO)
        {

            if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_Hooked)
            {
                return true;
            }
        }
    }

    return false;
}

bool ACamperPlayer::IsBeingKilled() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_BeingKilled)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsBeingPickedUp() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {
        if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_BeingPickedUp)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsBeingCarried() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {
        if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_BeingCarried)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsBeingHealed() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {
        if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_BeingHealed)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsBeingPutDown() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {
        if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_BeingPutDown)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsBeingPutOnHook() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {
        if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_BeingPutOnHook)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::CanRushQuietly() const
{

    UPerkManager* perkManager = this->GetPerkManager();

    if (perkManager != nullptr)
    {

        if (perkManager->HasPerkModifierOfType(EGameplayModifierType::VE_ModifyQuickActionLoudNoiseRange) == true)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsInsideCloset() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {
        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hiding)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsTotallyInsane() const
{

    UPerkManager* perkManager = this->GetPerkManager();

    if (perkManager != nullptr)
    {

        if (perkManager->HasPerkFlag(EGameplayModifierFlag::VE_TotallyInsane, EGameplayModifierSource::VE_All) == true)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::CanGainInsanity() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Dead)
        {
            return false;
        }
    }

    ADBDPlayerState* playerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (playerState != nullptr)
    {

        if (playerState->IsEscaped() == true)
        {
            return false;
        }
    }

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
        {
            return false;
        }
    }

    if (this->IsInsideCloset() == true)
    {
        return false;
    }

    if (this->IsBeingCarried() == true)
    {
        return false;
    }

    if (Super::IsIncapacitated() == true)
    {
        return false;
    }

    return true;
}

bool ACamperPlayer::IsPartiallyHidden() const
{

    if (this->_stillnessTracker != nullptr)
    {

        if (this->_stillnessTracker->GetSpeedStillness() < this->PartiallyHiddenStillnessThreshold)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsTotallyHidden() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hiding)
        {
            return true;
        }
    }

    if (this->IsPartiallyHidden() == true)
    {

        if (this->IsCrouching() == true)
        {
            return true;
        }
    }

    return false;
}

bool ACamperPlayer::IsEscaped() const
{

    ADBDPlayerState* playerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (playerState != nullptr)
    {

        return playerState->IsEscaped();
    }

    return false;
}

AActor* ACamperPlayer::GetEscapeObject()
{
    return this->_escape;
}

bool ACamperPlayer::CanBeKilled() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData == nullptr)
    {
        return false;
    }

    if (camperData->GetDamageState() != ECamperDamageState::VE_KO)
    {
        return false;
    }

    if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
    {
        return false;
    }

    if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Trapped)
    {
        return false;
    }

    if (this->IsBeingInteractedWith() == true)
    {
        return false;
    }

    return true;
}

bool ACamperPlayer::CanBePickedUp() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData == nullptr)
    {
        return false;
    }

    bool isKO = (camperData->GetDamageState() == ECamperDamageState::VE_KO);

    bool isTrapped = (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Trapped);

    if (isKO == false && isTrapped == false)
    {
        return false;
    }

    if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
    {
        return false;
    }

    if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hiding)
    {
        return false;
    }

    if (camperData->CurrentGuidedAction != ECamperGuidedAction::VE_None)
    {
        return false;
    }

    if (this->IsEscaped() == true)
    {
        return false;
    }

    return true;
}

bool ACamperPlayer::IsBeingInteractedWith() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->CurrentGuidedAction != ECamperGuidedAction::VE_None)
        {
            return true;
        }
    }

    return false;
}

void ACamperPlayer::MoveForward(float Val)
{

    if (this->Controller != nullptr && Val != 0.0f)
    {

        if (IsValid(this->Controller) == true)
        {

            FRotator rotation = this->Controller->GetControlRotation();

            FRotator yawRotation = FRotator(0.0f, rotation.Yaw, 0.0f);

            FRotationMatrix rotationMatrix = FRotationMatrix(yawRotation);
            FVector forwardVector = rotationMatrix.GetUnitAxis(EAxis::X);

            FVector directionalInput = forwardVector * this->_movementSpeedMultiplier;

            this->AddMovementInput(directionalInput, Val, false);
        }
    }
}

void ACamperPlayer::MoveRight(float Val)
{

    if (this->Controller != nullptr && Val != 0.0f)
    {

        if (IsValid(this->Controller) == true)
        {

            FRotator rotation = this->Controller->GetControlRotation();

            FRotator yawRotation = FRotator(0.0f, rotation.Yaw, 0.0f);

            FRotationMatrix rotationMatrix = FRotationMatrix(yawRotation);
            FVector rightVector = rotationMatrix.GetUnitAxis(EAxis::Y);

            FVector directionalInput = rightVector * this->_movementSpeedMultiplier;

            this->AddMovementInput(directionalInput, Val, false);
        }
    }
}

void ACamperPlayer::RunInputPressed()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (IsValid(camperData) == true)
    {

        ACollectable* currentItem = this->GetItem();

        if (IsValid(currentItem) == true)
        {

            if (currentItem->IsInUse == true && currentItem->StopRunningOnUse == true)
            {
                this->ItemUseReleased();
            }
        }

        this->_secondsUntilNextFootprint = 0.0f;

        if (this->IsLocallyControlled() == true)
        {

            this->_runInputPressed = true;

            this->Broadcast_SendRunInput_Server(true);
        }
    }
}

void ACamperPlayer::StruggleInputPressed()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (IsValid(camperData) == true)
    {

        this->TryInteractionType(EInputInteractionType::VE_Struggle, this);
    }
}

void ACamperPlayer::RunInputReleased()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (this->IsLocallyControlled() == true)
        {

            this->_runInputPressed = false;

            this->Broadcast_SendRunInput_Server(false);
        }
    }
}

void ACamperPlayer::ActionInputPressed()
{

    this->TryInteractionType(EInputInteractionType::VE_Action, this);

    if (this->_playerData != nullptr)
    {

        this->_playerData->_actionInputPressed = true;
    }
}

void ACamperPlayer::ActionInputReleased()
{
    this->_playerData->_actionInputPressed = 0;
}

void ACamperPlayer::Gesture01Pressed()
{
    this->TryInteractionType(EInputInteractionType::VE_Gesture01, this);
}

void ACamperPlayer::Gesture02Pressed()
{
    this->TryInteractionType(EInputInteractionType::VE_Gesture02, this);
}

void ACamperPlayer::Gesture03Pressed()
{
    this->TryInteractionType(EInputInteractionType::VE_Gesture03, this);
}

void ACamperPlayer::Gesture04Pressed()
{
    this->TryInteractionType(EInputInteractionType::VE_Gesture04, this);
}

void ACamperPlayer::DoItemUsePressed()
{

    ACollectable* currentItem = this->GetItem();

    if (IsValid(currentItem) == true)
    {

        if (currentItem->StopRunningOnUse == true)
        {

            if (this->IsLocallyControlled() == true)
            {

                this->_itemPreventRunning = true;

                this->Broadcast_SendItemPreventRun_Server(true);
            }
        }

        if (this->IsCrouching() == true)
        {

            if (currentItem->StrafeOnUse == true)
            {

                this->CrouchInputReleased();
            }
        }
    }

    Super::DoItemUsePressed();
}

void ACamperPlayer::DoItemUseReleased()
{

    if (this->IsLocallyControlled() == true)
    {

        this->_itemPreventRunning = false;

        this->Broadcast_SendItemPreventRun_Server(false);
    }

    Super::DoItemUseReleased();
}

float ACamperPlayer::GetMaximumMovementSpeed() const
{

    UCamperMovementComponent* camperMovement = Cast<UCamperMovementComponent>(this->CharacterMovement);

    if (camperMovement != nullptr)
    {

        return camperMovement->MaxRunSpeed;
    }

    return 0.0f;
}

void ACamperPlayer::OnInteractionZoneOverlap(UInteractionDefinition* interactionDef, bool overlapping)
{

    if (interactionDef != nullptr)
    {

        AActor* interactionOwner = interactionDef->GetOwner();

        if (IsValid(interactionOwner) == true)
        {

            if (interactionOwner->GetOwner() == this)
            {
                return;
            }
        }
    }

    Super::OnInteractionZoneOverlap(interactionDef, overlapping);
}

void ACamperPlayer::SetImmobilized(ECamperImmobilizeState state)
{
    this->Server_SetImmobilized(state);
}

ECamperImmobilizeState ACamperPlayer::GetImmobilizedState() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (IsValid(camperData) == true)
    {

        return camperData->ImmobilizeState;
    }

    return ECamperImmobilizeState::VE_None;
}

void ACamperPlayer::Server_SetImmobilized_Implementation(ECamperImmobilizeState state)
{

    if (IsValid(this->Controller) == true)
    {
        ADBDPlayerState* playerState = Cast<ADBDPlayerState>(this->Controller->PlayerState);
        if (IsValid(playerState) == true)
        {

            Cast<UDBDCamperData>(this->_playerData);
        }
    }

    this->Multicast_SetImmobilized(state);

    this->UpdateCharacterCollisions();
}

void ACamperPlayer::Multicast_SetImmobilized_Implementation(ECamperImmobilizeState state)
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        camperData->ImmobilizeState = state;
    }

    if (state == ECamperImmobilizeState::VE_Hiding)
    {

        this->_hideTimer.Reset(this->_timeToHidden);
    }

    if (this->IsInNeed() == true)
    {

        if (this->ProximityZone != nullptr)
        {
            this->ProximityZone->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
        }
    }
    else
    {

        if (this->ProximityZone != nullptr)
        {
            this->ProximityZone->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        }

        this->_potentialSaviors.Empty();
    }
}

void ACamperPlayer::SetDamageState(ECamperDamageState e, bool fireScoreEvent)
{

    if (this->Role == ROLE_Authority)
    {

        UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

        if (camperData != nullptr)
        {

            camperData->SetDamageState(e);
        }

        this->DamageStateChanged(fireScoreEvent);

        if (camperData != nullptr)
        {

            if (camperData->GetDamageState() == ECamperDamageState::VE_KO)
            {

                this->Multicast_OnKO();
            }
        }
    }
}

void ACamperPlayer::Multicast_OnKO_Implementation(ACamperPlayer *this)
{
    if (this->IsLocallyControlled())
    {
        this->ItemUseReleased();
    }
}

void ACamperPlayer::Broadcast_SendRunInput_Server_Implementation(bool pressed)
{
    this->Broadcast_SendRunInput_Multicast(pressed);
}

void ACamperPlayer::Broadcast_SendRunInput_Multicast_Implementation(bool pressed)
{
    if (this->IsLocallyControlled(this) == false)
    {
        this->_runInputPressed = pressed;
    }
}

void ACamperPlayer::Broadcast_SendItemPreventRun_Server_Implementation(bool prevent)
{
    this->Broadcast_SendItemPreventRun_Multicast(prevent);
}

void ACamperPlayer::Broadcast_SendItemPreventRun_Multicast_Implementation(bool prevent)
{
    if (this->IsLocallyControlled(this) == false)
    {
        this->_itemPreventRunning = prevent;
    }
}

void ACamperPlayer::Server_IncreaseHealth_Implementation()
{
    this->ApplyHeal();
}

void ACamperPlayer::Server_RemoveHealth_Implementation()
{

    if (this->Role == ROLE_Authority)
    {

        UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

        if (camperData != nullptr)
        {

            ECamperDamageState currentState = camperData->GetDamageState();
            ECamperDamageState targetState;

            if (currentState == ECamperDamageState::VE_Healthy)
            {
                targetState = ECamperDamageState::VE_Injured;
            }
            else if (currentState == ECamperDamageState::VE_Injured || currentState == ECamperDamageState::VE_KO)
            {

                targetState = ECamperDamageState::VE_KO;
            }
            else
            {

                return;
            }

            bool didDamage = false;
            bool causedKO = false;

            this->Authority_ApplyDamageToState(didDamage, causedKO, targetState);
        }
    }
}

void ACamperPlayer::Server_SetItemEnergyLevel_Implementation(float level)
{

    ACollectable* currentItem = this->GetItem();

    if (IsValid(currentItem) == true)
    {

        IEnergyPoweredInterface* energyInterface = ActorExt::GetComponentByInterface<IEnergyPoweredInterface>(currentItem);

        if (energyInterface != nullptr)
        {

            if (energyInterface->GetMaxEnergyLevel() < level)
            {

                energyInterface->SetMaxEnergyLevel(level);
            }

            energyInterface->SetEnergyLevel(level);
        }
    }
}

void ACamperPlayer::Server_SetItemNormalizedEnergyLevel_Implementation(float normalizedLevel)
{

    ACollectable* currentItem = this->GetItem();

    if (IsValid(currentItem) == true)
    {

        IEnergyPoweredInterface* energyInterface = ActorExt::GetComponentByInterface<IEnergyPoweredInterface>(currentItem);

        if (energyInterface != nullptr)
        {

            float clampedLevel = FMath::Clamp(normalizedLevel, 0.0f, 1.0f);

            energyInterface->SetNormalizedEnergyLevel(clampedLevel);
        }
    }
}

void ACamperPlayer::Server_MakeInvulnerable_Implementation()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        camperData->ShouldTakeDamage = false;
    }
}

void ACamperPlayer::SetCameraAttachment(USceneComponent* parent, FName socketName)
{

    FCameraAttachment attachment;

    attachment.Parent = parent;
    attachment.SocketName = socketName;

    this->SetCameraAttachment(attachment);
}

void ACamperPlayer::SetCameraAttachment(const FCameraAttachment& attachment)
{

    FCameraAttachment oldAttachment = this->_currentCameraAttachment;

    this->_currentCameraAttachment = attachment;

    if (IsValid(this->CameraAnchor) == true)
    {

        if (IsValid(oldAttachment.Parent) == true)
        {
            this->CameraAnchor->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform);
        }

        if (IsValid(this->_currentCameraAttachment.Parent) == true)
        {

            this->CameraAnchor->AttachToComponent(
                this->_currentCameraAttachment.Parent,
                FAttachmentTransformRules::KeepRelativeTransform,
                this->_currentCameraAttachment.SocketName
            );

            FVector originalLocation = this->_cameraAnchorOriginalRelativeCameraLocation;

            FQuat currentRotation = this->CameraAnchor->GetRelativeRotation().Quaternion();

            this->CameraAnchor->SetRelativeLocationAndRotation(
                originalLocation,
                currentRotation,
                false,
                nullptr,
                ETeleportType::None
            );
        }
    }
}

void ACamperPlayer::DetachCamera()
{

    FCameraAttachment emptyAttachment = FCameraAttachment();

    this->SetCameraAttachment(emptyAttachment);
}

void ACamperPlayer::ResetCameraAttachment()
{

    FCameraAttachment defaultAttachment = this->_defaultCameraAttachment;

    this->SetCameraAttachment(defaultAttachment);
}

bool ACamperPlayer::IsCameraDetached() const
{

    if (IsValid(this->_currentCameraAttachment.Parent) == false)
    {

        return true;
    }

    return false;
}

bool ACamperPlayer::IsCameraAttached() const
{

    if (IsValid(this->_currentCameraAttachment.Parent) == true)
    {

        return true;
    }

    return false;
}

void ACamperPlayer::TriggerChaseStart()
{
    this->_isBeingChased = 1;
    this->_hideTimer->Reset(this->_timeToHidden);
}

void ACamperPlayer::TriggerChaseEnd()
{

    this->_isBeingChased = false;

    this->_postChaseTimer.Reset(this->_postChaseTime);

    this->OnChaseEnded.Broadcast(this);
}

bool ACamperPlayer::CanBeChased() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Dead)
        {
            return false;
        }
    }

    if (this->IsCrawling() == true)
    {
        return false;
    }

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
        {
            return false;
        }
    }

    if (this->IsTrapped() == true)
    {
        return false;
    }

    if (this->IsGuidedBySlasher() == true)
    {
        return false;
    }

    return true;
}

bool ACamperPlayer::IsSuccessfullyHidden()
{
    return this->_isBeingChased && this->_hideTimerIsDone();
}

void ACamperPlayer::ResetHideTimer()
{
    this->_hideTimer->Reset(this->_timeToHidden);
}

float ACamperPlayer::GetPercentDyingTimer()
{
    return this->_dyingTimer->GetPercentTimeLeft();
}

bool ACamperPlayer::IsDyingTimerExpired()
{
    return this->_dyingTimer->IsDone();
}

float ACamperPlayer::GetPercentInjuredBleedoutTimer()
{
    return this->_injuredBleedoutTimer->GetPercentTimeLeft();
}

bool ACamperPlayer::IsInjuredBleedoutTimerExpired()
{
    return this->_injuredBleedoutTimer->IsDone();
}

float ACamperPlayer::GetPercentDrainTimer()
{
    return this->_drainTimer->GetPercentTimeLeft();
}

bool ACamperPlayer::IsDrainTimerExpired()
{
    return this->_drainTimer->IsDone();
}

void ACamperPlayer::TickSoundEvents(float DeltaSeconds)
{

    if (this->GetPercentMovementSpeed() > 0.9f)
    {

        this->_secondsUntilNextFootprint -= DeltaSeconds;

        if (this->_secondsUntilNextFootprint < 0.0f)
        {

            this->_secondsUntilNextFootprint = this->SecondsUntilFootprintTrigger;

            FVector location = FVector::ZeroVector;
            if (IsValid(this->RootComponent) == true)
            {

                location = this->RootComponent->GetComponentLocation();
            }

            UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

            if (gameInstance != nullptr)
            {

                gameInstance->FireSoundEvent(
                    this,
                    location,
                    false,
                    25600.0f,
                    nullptr,
                    false
                );
            }
        }

        ADBDPlayerState* playerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (IsValid(playerState) == true)
        {
            if (this->IsInTerrorRadius() == true && this->_isBeingChased == false)
            {

                playerState->FireScoreEvent(
                    EDBDScoreTypes::DBDCamperScore_SprintingNearSlasherPerSecond,
                    DeltaSeconds,
                    true
                );
            }
        }
    }
}

void ACamperPlayer::OnHealthBarCharged(bool complete)
{
    if (complete)
    {
        this->ApplyHeal();
    }
}

void ACamperPlayer::UpdateHealthBars()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        ECamperDamageState currentState = camperData->GetDamageState();

        if (this->_previousDamageState != currentState)
        {

            UChargeableComponent* currentHPSlot = this->GetCurrentHPSlot();

            if (IsValid(currentHPSlot) == true)
            {

                currentHPSlot->Reset();
            }

            if (camperData != nullptr)
            {
                this->_previousDamageState = camperData->GetDamageState();
            }
            else
            {

                this->_previousDamageState = ECamperDamageState::VE_Healthy;
            }
        }
    }
}

void ACamperPlayer::ResetHealthBars()
{

    UChargeableComponent* hpSlot01 = this->_hpSlot01;

    if (IsValid(hpSlot01) == true)
    {

        hpSlot01->Reset();
    }

    UChargeableComponent* hpSlot02 = this->_hpSlot02;

    if (IsValid(hpSlot02) == true)
    {

        hpSlot02->Reset();
    }
}

float ACamperPlayer::GetCurrentTotalHealthBarPercent() const
{

    float dyingTierPercent = this->_hpSlot02->GetPercentComplete();

    float injuredTierPercent = this->_hpSlot01->GetPercentComplete();

    return dyingTierPercent + injuredTierPercent;
}

UChargeableComponent* ACamperPlayer::GetCurrentHPSlot()
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        ECamperDamageState damageState = camperData->GetDamageState();

        if (damageState == ECamperDamageState::VE_Injured)
        {
            return this->_hpSlot02;
        }

        if (damageState == ECamperDamageState::VE_KO)
        {
            return this->_hpSlot01;
        }
    }

    return nullptr;
}

FRotator ACamperPlayer::GetToAimPointRotation() const
{

    FTransform rootTransform = FTransform::Identity;
    if (IsValid(this->RootComponent) == true)
    {
        rootTransform = this->RootComponent->GetComponentTransform();
    }

    FVector localAimPoint = this->GetAimPoint();
    FVector worldAimPoint = rootTransform.TransformPosition(localAimPoint);

    USkeletalMeshComponent* mesh = this->GetPawnMesh();

    FTransform shoulderTransform = mesh->GetSocketTransform(ACamperPlayer::RIGHT_SHOULDER, RTS_World);
    FVector shoulderLocation = shoulderTransform.GetLocation();

    FVector directionToTarget = worldAimPoint - shoulderLocation;

    FRotator currentRotation = FRotator::ZeroRotator;
    if (IsValid(this->RootComponent) == true)
    {
        currentRotation = this->RootComponent->GetComponentRotation();
    }

    FRotator targetRotation = directionToTarget.ToOrientationRotator();
    FRotator relativeAimRotation = targetRotation - currentRotation;

    return relativeAimRotation;
}

FVector ACamperPlayer::GetAimPoint() const
{

    ACollectable* item = this->GetItem();
    IAimableInterface* aimableComponent = ActorExt::GetComponentByInterface<IAimableInterface>(item);

    if (aimableComponent == nullptr || aimableComponent->GetAimingStrategy() == nullptr)
    {
        return this->_lastValidAimingPointLocalSpace;
    }

    FVector cameraLocation = this->GetCameraAnchorLocation();
    FRotator cameraRotation = this->GetRepControlRotation();

    if (IsValid(this->Camera) == true)
    {
        cameraLocation.Z = this->Camera->GetComponentTransform().GetLocation().Z;
        cameraRotation = this->Camera->GetComponentRotation();
    }

    FVector aimingTip;
    FVector aimingDirection;
    aimableComponent->GetAimingTip(aimingTip, aimingDirection);

    FAimingInfo aimingInfo;
    aimingInfo.Origin = cameraLocation;
    aimingInfo.Orientation = cameraRotation;
    aimingInfo.MaxDistance = aimableComponent->GetMaxAimingDistance();

    FOcclusionInfo occlusionInfo;
    occlusionInfo.Excluded.Add(const_cast<AActor*>(this));

    FVector worldAimPoint;
    aimableComponent->ComputeAimPoint(worldAimPoint, aimingInfo, occlusionInfo);

    float distanceSq = FVector::DistSquared(worldAimPoint, aimingTip);

    if (distanceSq >= 0.0f)
    {
        FTransform rootTransform = FTransform::Identity;
        if (IsValid(this->RootComponent) == true)
        {
            rootTransform = this->RootComponent->GetComponentTransform();
        }

        FVector localAimPoint = rootTransform.InverseTransformPosition(worldAimPoint);

        const_cast<ACamperPlayer*>(this)->_lastValidAimingPointLocalSpace = localAimPoint;
    }

    return this->_lastValidAimingPointLocalSpace;
}

void ACamperPlayer::Server_SendInteractMashedInput_Implementation(bool pressed)
{
    this->_playerData->_interactionInputMashed = pressed;
}

void ACamperPlayer::Server_SendLeftRightMashedInput_Implementation(bool pressed)
{
    this->_playerData->_leftRightInputMashed = pressed;
}

void ACamperPlayer::MashInputChanged(bool isMashing)
{

    if (isMashing == true)
    {
        this->TryInteractionType(EInputInteractionType::VE_InteractMash, this);
    }

    UDBDPlayerData* playerData = this->_playerData;

    if (playerData != nullptr)
    {

        bool currentEffectiveMash = playerData->_interactionInputMashed || playerData->_autoInteractionMash;

        if (currentEffectiveMash != isMashing)
        {

            playerData->_interactionInputMashed = isMashing;

            this->Server_SendInteractMashedInput(isMashing);
        }
    }
}

void ACamperPlayer::LeftRightMashedInputChanged(bool isMashing)
{

    if (isMashing == true)
    {
        this->TryInteractionType(EInputInteractionType::VE_LeftRightMash, this);
    }

    UDBDPlayerData* playerData = this->_playerData;

    if (playerData != nullptr)
    {

        bool currentEffectiveMash = playerData->_leftRightInputMashed || playerData->_autoLeftRightMash;

        if (currentEffectiveMash != isMashing)
        {

            playerData->_leftRightInputMashed = isMashing;

            this->Server_SendLeftRightMashedInput(isMashing);
        }
    }
}

void ACamperPlayer::UpdateDyingTimer(float deltaTime)
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData == nullptr || camperData->ImmobilizeState != ECamperImmobilizeState::VE_Hiding)
    {

        this->_dyingTimer.Update(deltaTime);
    }
}

void ACamperPlayer::Authority_OnFailedStruggling(UInteractionDefinition* interaction)
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        this->Multicast_OnFailedStruggling(interaction);
    }
}

void ACamperPlayer::Multicast_OnFailedStruggling_Implementation(const FGuid& interaction)
{

    this->FailedStrugglingDelegate.ExecuteIfBound(interaction);
}

void ACamperPlayer::UpdateDrainTimer(float deltaTime)
{
    this->_drainTimer->Update(deltaTime);
}

void ACamperPlayer::Authority_SetDrainTimerPercentElapsed(float percentTime)
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        this->_drainTimer->SetPercentTimeElapsed(percentTime);
    }
}

void ACamperPlayer::Authority_SetDrainTimerPercentLeft(float percentTime)
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        this->_drainTimer->SetPercentTimeLeft(percentTime);
    }
}

bool ACamperPlayer::CheckTransitionGuidedAction() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        ECamperGuidedAction guidedAction = camperData->CurrentGuidedAction;

        if (guidedAction == ECamperGuidedAction::VE_None || guidedAction == ECamperGuidedAction::VE_PrepBeingKilled ||
            guidedAction == ECamperGuidedAction::VE_BeingPickedUp || guidedAction == ECamperGuidedAction::VE_BeingCarried)
        {
            return false;
        }

        return true;
    }

    return false;
}

bool ACamperPlayer::CanInteractWithItems() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Dead)
        {
            return false;
        }

        if (camperData->ImmobilizeState != ECamperImmobilizeState::VE_None)
        {
            return false;
        }
    }

    if (this->IsInteracting || this->IsCrawling() || this->IsBeingCarried() || this->IsBeingPickedUp() || this->IsBeingPutDown())
    {
        return false;
    }

    return true;
}

bool ACamperPlayer::CanInteractWith(const UInteractionDefinition* interaction)
{

    if (Super::CanInteractWith(interaction) == false)
    {
        return false;
    }

    ADBDPlayerState* playerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (playerState != nullptr)
    {

        if (playerState->IsEscaped() == true)
        {
            return false;
        }
    }

    return true;
}

bool ACamperPlayer::CanBeSlashed() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->CurrentGuidedAction == ECamperGuidedAction::VE_BeingCarried)
        {
            return false;
        }

        if (camperData->GetDamageState() == ECamperDamageState::VE_Dead)
        {
            return false;
        }
    }

    if (this->_sacrificed == true)
    {
        return false;
    }

    if (this->IsCrawling() == true && this->IsHooked() == false)
    {
        return false;
    }

    if (this->HasDamageImmunity() == true)
    {
        return false;
    }

    return true;
}

UAnimationMontageSlave* ACamperPlayer::GetMontageFollower() const
{

    return this->FindComponentByClass<UAnimationMontageSlave>();
}

float ACamperPlayer::CheckHeightDelta(ADBDPlayer* otherPlayer)
{

    FVector myFeet = this->GetFeetPosition();

    FVector otherFeet = otherPlayer->GetFeetPosition();

    float deltaZ = FMath::Abs(myFeet.Z - otherFeet.Z);

    if (deltaZ < 150.0f)
    {

        return 1.0f;
    }

    return 0.0f;
}

void ACamperPlayer::OnProximityEntered(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{

    ACamperPlayer* otherCamper = Cast<ACamperPlayer>(OtherActor);

    if (IsValid(otherCamper) == true && otherCamper->IsValidImpl() && otherCamper != this)
    {

        if (this->_potentialSaviors.Contains(otherCamper) == false)
        {

            if (this->CheckHeightDelta(otherCamper) != 0.0f)
            {

                if (otherCamper->IsInNeed() == false && otherCamper->IsBeingCarried() == false)
                {

                    this->_potentialSaviors.Add(otherCamper);
                }
            }
        }

        if (this->Role == ROLE_Authority && this->IsInNeed() == true)
        {
            ADBDPlayerState* allyPlayerState = Cast<ADBDPlayerState>(otherCamper->PlayerState);

            if (IsValid(allyPlayerState) == true)
            {
                ADBDGameState* gameState = Cast<ADBDGameState>(this->GetWorld()->GetGameState());

                EDBDScoreTypes scoreTypeToAward = EDBDScoreTypes::DBDCamperScore_NearFriendInNeed;

                if (IsValid(gameState) == true)
                {

                    if (gameState->IsEscapeDoorActivated() == true)
                    {

                        scoreTypeToAward = EDBDScoreTypes::DBDCamperScore_NearFriendInNeed_GeneratorsComplete;
                    }
                }

                allyPlayerState->FireScoreEvent(
                    scoreTypeToAward,
                    1.0f,
                    true
                );

                if (IsValid(gameState) == true)
                {
                    if (gameState->IsEscapeDoorOpen() == true)
                    {

                        allyPlayerState->FireScoreEvent(
                            EDBDScoreTypes::DBDCamperScore_NearFriendInNeed_PostExit,
                            1.0f,
                            true
                        );
                    }
                }
            }
        }
    }
}

void ACamperPlayer::OnPawnSensed(APawn* pawn)
{
    if (pawn == nullptr)
    {
        return;
    }

    ACamperPlayer* sensedCamper = Cast<ACamperPlayer>(pawn);

    if (sensedCamper != nullptr && sensedCamper != this)
    {

        if (this->_foundCampers.Contains(sensedCamper) == false)
        {

            if (this->CheckHeightDelta(sensedCamper) != 0.0f)
            {

                this->_foundCampers.Add(sensedCamper);

                sensedCamper->OnSensed.Broadcast(this);

                if (sensedCamper->IsDead() == false && sensedCamper->IsIncapacitated() == false &&
                    this->IsDead() == false && this->IsIncapacitated() == false)
                {

                    this->TryFireScoreEvent(
                        EDBDScoreTypes::DBDCamperScore_FoundCamper,
                        1.0f,
                        true
                    );
                }
            }
        }

        return;
    }

    ASlasherPlayer* sensedSlasher = Cast<ASlasherPlayer>(pawn);

    if (sensedSlasher != nullptr)
    {

        if (IsValid(sensedSlasher) == true)
        {

            sensedSlasher->OnSensed.Broadcast(this);
        }
    }
}

float ACamperPlayer::GetStillness()
{
    return this->_stillnessTracker->GetStillness();
}

void ACamperPlayer::IncreaseHPSlotSize(float percent)
{
    this->_hpSlot01->IncreaseMaxCharge(percent);
    this->_hpSlot02->IncreaseMaxCharge(percent);
}

void ACamperPlayer::UpdateRTPCValues()
{

    Super::UpdateRTPCValues();

    if (this->_idleStart.GetTicks() != 0)
    {

        FTimespan oneSecond = FTimespan(0, 0, 0, 1, 0, 0);

        if (FDateTime::UtcNow().GetTicks() >= (this->_lastUpdate.GetTicks() + oneSecond.GetTicks()))
        {

            this->_lastUpdate = FDateTime::UtcNow();

            double idleDurationSeconds = static_cast<double>(FDateTime::UtcNow().GetTicks() - this->_idleStart.GetTicks()) * 0.0000001;

            FAkAudioDevice* audioDevice = FAkAudioDevice::Get();

            if (audioDevice != nullptr)
            {

                AKRESULT result = audioDevice->SetRTPCValue(TEXT("AudioRTPC_Survivor_Time_Stop_Moving"), static_cast<float>(idleDurationSeconds), 0, nullptr);

                if (result != AKRESULT::AK_Success)
                {
                    UE_LOG(LogDBDGeneral, Warning, TEXT("ACamperPlayer::UpdateRTPCValues: SetRTPCValue on \"AudioRTPC_Survivor_Time_Stop_Moving\" failed with error code %d"), result);
                }
            }
        }
    }

    UPerkManager* perkManager = this->GetPerkManager();

    if (IsValid(perkManager) == true)
    {

        float perkVolumeModifier = perkManager->GetPerkModifier(EGameplayModifierType::VE_ModifyNormalVoiceLevel, EGameplayModifierSource::VE_All);

        FAkAudioDevice* audioDevice = FAkAudioDevice::Get();
        if (audioDevice != nullptr)
        {
            audioDevice->SetRTPCValue(TEXT("AudioRTPC_Perk_Volume_Normal_State"), perkVolumeModifier, 0, nullptr);
        }
    }
}

bool ACamperPlayer::CanEscapeCarry()
{
    return this->_carryEscapeProgress->GetComplete();
}

void ACamperPlayer::Authority_OnSlashed(ADBDPlayer* attacker)
{

    if (this->Role == ENetRole::ROLE_Authority)
    {
        UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

        if (camperData != nullptr)
        {

            if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Trapped)
            {
                if (IsValid(attacker) == true)
                {

                    this->Client_OnSlashedOutOfTrap(attacker);
                }
            }
        }

        bool enableMovementAuth = false;

        if (camperData != nullptr && camperData->GetDamageState() == ECamperDamageState::VE_Injured)
        {

            float pushTime = this->GetTunableValue(TunableValues::CAMPER_SLASHER_PUSH_TIME, 5.0f, false);

            this->_slashedAuthoritativeMovementTimer.Reset(pushTime);
            enableMovementAuth = true;
        }
        else
        {

            UDBDUtilTimer::Stop(this->_slashedAuthoritativeMovementTimer);
            enableMovementAuth = false;
        }

        this->Multicast_SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag::SLASHED, enableMovementAuth);
    }

    ADBDPlayer::Authority_OnSlashed(attacker);
}

void ACamperPlayer::Authority_ActivateAuthoritativeMovementOnDropped()
{

    if (this->Role == ENetRole::ROLE_Authority)
    {

        float dropPushTime = this->GetTunableValue(TunableValues::CAMPER_SLASHER_PUSH_TIME_ON_DROP, 3.0f, false);

        this->_droppedAuthoritativeMovementTimer.Reset(dropPushTime);

        this->Multicast_SetAuthoritativeMovementFlag(EAuthoritativeMovementFlag::DROPPED, true);
    }
}

void ACamperPlayer::Client_OnSlashedOutOfTrap_Implementation(ADBDPlayer* requester)
{

    this->TryInteractionType(EInputInteractionType::VE_ExternalRequestSlashedOutOfTrap, requester);
}

void ACamperPlayer::Multicast_SetAuthoritativeMovementFlag_Implementation(EAuthoritativeMovementFlag flag, bool value)
{
    this->SetAuthoritativeMovementFlag(flag, value);
}


bool ACamperPlayer::Multicast_SetAuthoritativeMovementFlag_Validate(EAuthoritativeMovementFlag flag, bool value)
{
    return true;
}


bool ACamperPlayer::IsAuthoritativeMoveable() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
        {
            return false;
        }

        if (camperData->GetDamageState() == ECamperDamageState::VE_Dead)
        {
            return false;
        }
    }

    if (this->IsCrawling() == true)
    {
        return false;
    }

    if (this->IsTrapped() == true)
    {
        return false;
    }

    if (Super::IsAuthoritativeMoveable() == false)
    {
        return false;
    }

    return true;
}

void ACamperPlayer::Landed(const FHitResult& Hit)
{

    Super::Landed(Hit);

    if (IsValid(this->DropStaggerDuration) == true)
    {

        float fallDistance = this->_fallFromHeight - this->GetFeetPosition().Z;

        float staggerDuration = this->DropStaggerDuration->GetFloatValue(fallDistance);

        if (staggerDuration > 0.0001)
        {

            UPerkManager* perkManager = this->GetPerkManager();

            float staggerModifier = 1.0f;
            if (IsValid(perkManager) == true)
            {
                staggerModifier = perkManager->GetMultiplicativeModifierValue(EGameplayModifierType::VE_ModifyDropStaggerDuration);
            }

            if (this->_dropStaggerReductionCooldownTimer.IsDone() == true && staggerModifier != 1.0f)
            {

                staggerDuration = staggerDuration * staggerModifier;

                float cooldownTime = this->GetNonPlayerSpecificTunableValue(TunableValues::CAMPER_DROP_STAGGER_COOLDOWN);
                this->_dropStaggerReductionCooldownTimer.Reset(cooldownTime);
            }

            if (staggerDuration <= 0.0001)
            {

                UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetWorld()->GetGameInstance());
                if (IsValid(gameInstance) == true)
                {
                    gameInstance->GameEventTracker->FireGameEvent(
                        EDBDScoreTypes::DBDPlayerScore_BalancedLanding,
                        1.0f,
                        this,
                        nullptr
                    );
                }
            }
            else
            {

                this->_dropStaggerTimer.Reset(staggerDuration);
            }
        }
    }

    this->_fallFromHeight = 0.0f;
}

void ACamperPlayer::UpdateDropStagger(float DeltaSeconds)
{

    if (this->_dropStaggerTimer.IsDone() == false)
    {

        this->_dropStaggerTimer.Update(DeltaSeconds);

        if (this->_dropStaggerTimer.IsDone() == true)
        {

            UDBDGameInstance* gameInstance = UDBDUtilities::GetDBDGameInstance(this);

            if (IsValid(gameInstance) == true && IsValid(gameInstance->GameEventTracker) == true)
            {

                gameInstance->GameEventTracker->FireGameEvent(
                    EDBDScoreTypes::DBDPlayerScore_BalancedLanding,
                    1.0f,
                    this,
                    nullptr
                );
            }
        }
    }

    if (this->_dropStaggerReductionCooldownTimer.IsDone() == false)
    {

        this->_dropStaggerReductionCooldownTimer.Update(DeltaSeconds);
    }
}

float ACamperPlayer::GetPercentDropStaggerCooldownTimer() const
{
    return this->_dropStaggerReductionCooldownTimer->GetPercentTimeLeft();
}

float ACamperPlayer::GetDropStaggerTimeLeft() const
{
    return UDBDUtilTimer::GetTimeLeft(this->_dropStaggerTimer);
}

float ACamperPlayer::GetDropStaggerPercentTimeElapsed() const
{
    return this->_dropStaggerTimer->GetPercentTimeElapsed();
}

void ACamperPlayer::SetFallFromHeight()
{

    FVector currentFeetPosition = this->GetFeetPosition();

    this->_fallFromHeight = currentFeetPosition.Z;
}

UDBDClipRegionComponent* ACamperPlayer::GetEntityRenderRegionAtIndex(int32 InIndex) const
{

    if (this->_clipRegionsToUseDuringHookingAndSacrifice.IsValidIndex(InIndex) == true)
    {

        return this->_clipRegionsToUseDuringHookingAndSacrifice[InIndex].Get();
    }

    return nullptr;
}

TArray<UDBDClipRegionComponent*> ACamperPlayer::GetAllEntityRenderRegions() const
{

    TArray<UDBDClipRegionComponent*> result;

    for (const TWeakObjectPtr<UDBDClipRegionComponent>& clipRegionWeakPtr : this->_clipRegionsToUseDuringHookingAndSacrifice)
    {

        if (clipRegionWeakPtr.IsValid() == true)
        {

            result.Add(clipRegionWeakPtr.Get());
        }
    }

    return result;
}

int32 ACamperPlayer::GetNumberOfEntityRenderRegions() const
{
    return this->_clipRegionsToUseDuringHookingAndSacrifice.Num();
}

void ACamperPlayer::Crouch(bool bClientSimulation)
{
    Super::Crouch(bClientSimulation);
    this->_hideTimer->Reset(this->_timeToHidden);
}

void ACamperPlayer::UnCrouch(bool bClientSimulation)
{
    Super::UnCrouch(bClientSimulation);
}

void ACamperPlayer::OnEndCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{

    this->SlashableZone->SetCapsuleSize(
        this->SlashableZone->GetUnscaledCapsuleRadius(),
        this->_standingCapsuleHalfHeight,
        false
    );

    this->SlashableZone->SetRelativeLocationAndRotation(
        FVector::ZeroVector,
        this->SlashableZone->GetRelativeRotation().Quaternion(),
        false,
        nullptr,
        ETeleportType::None
    );

    this->CameraAnchor->SetRelativeLocationAndRotation(
        FVector::ZeroVector,
        this->CameraAnchor->GetRelativeRotation().Quaternion(),
        false,
        nullptr,
        ETeleportType::None
    );
}

void ACamperPlayer::OnStartCrouch(float HalfHeightAdjust, float ScaledHalfHeightAdjust)
{

    this->SlashableZone->SetCapsuleSize(
        this->SlashableZone->GetUnscaledCapsuleRadius(),
        this->CrouchCapsuleHalfHeight,
        false
    );

    float zOffset = this->CrouchCapsuleHalfHeight - this->_standingCapsuleHalfHeight;
    FVector relativeOffset = FVector(0.0f, 0.0f, zOffset);

    this->SlashableZone->SetRelativeLocationAndRotation(
        relativeOffset,
        this->SlashableZone->GetRelativeRotation().Quaternion(),
        false,
        nullptr,
        ETeleportType::None
    );

    this->CameraAnchor->SetRelativeLocationAndRotation(
        relativeOffset,
        this->CameraAnchor->GetRelativeRotation().Quaternion(),
        false,
        nullptr,
        ETeleportType::None
    );
}

float ACamperPlayer::GetObsessionTargetWeight() const
{

    UPerkManager* perkManager = this->GetPerkManager();

    if (IsValid(perkManager) == true)
    {

        return perkManager->GetPerkModifier(EGameplayModifierType::VE_ModifyObsessionTargetWeight, EGameplayModifierSource::VE_All);
    }

    return 0.0f;
}

void ACamperPlayer::TriggerWiggleSkillCheck()
{

    UPlayerInteractionHandler* interactionHandler = this->GetPlayerInteractionHandler();

    if (interactionHandler != nullptr)
    {

        interactionHandler->StartCustomSkillCheck(ESkillCheckCustomType::VE_DecisiveStrikeWhileWiggling, 1.0f);
    }
}

bool ACamperPlayer::CanBeAuthoritativePushed() const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->ImmobilizeState == ECamperImmobilizeState::VE_Hooked)
        {
            return false;
        }

        if (camperData->CurrentGuidedAction != ECamperGuidedAction::VE_None)
        {
            return false;
        }
    }

    if (Super::CanBeAuthoritativePushed() == false)
    {
        return false;
    }

    return true;
}

void ACamperPlayer::IncrementHookedCount()
{

    if (this->_onHookDrainToNextStage == true)
    {

        this->_hookedCount++;

        UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (IsValid(gameInstance) == true)
        {

            gameInstance->_analyticsManager.GameplayKillerAnalytics.IncrementHook();
        }
    }
}

int32 ACamperPlayer::GetHookedCount() const
{
    return this->_hookedCount;
}

void ACamperPlayer::GetAnimTags(TArray<FName>& outTags) const
{

    UDBDCamperData* camperData = Cast<UDBDCamperData>(this->_playerData);

    if (camperData != nullptr)
    {

        if (camperData->GetDamageState() == ECamperDamageState::VE_Injured)
        {
            outTags.AddUnique(AnimMapping::ANIMTAG_INJURED);
        }
    }

    if (this->IsCrouching() == true)
    {
        outTags.AddUnique(AnimMapping::ANIMTAG_CROUCHED);
    }

    if (this->Gender == EGender::VE_Male)
    {
        outTags.AddUnique(AnimMapping::ANIMTAG_MALE);
    }
    else if (this->Gender == EGender::VE_Female)
    {
        outTags.AddUnique(AnimMapping::ANIMTAG_FEMALE);
    }
}

float ACamperPlayer::GetLuck() const
{

    UPerkManager* perkManager = this->GetPerkManager();
    float perkLuckBonus = 0.0f;

    if (IsValid(perkManager) == true)
    {

        perkLuckBonus = perkManager->GetPerkModifier(EGameplayModifierType::VE_ModifyLuck, EGameplayModifierSource::VE_All);
    }

    float totalLuck = perkLuckBonus;

    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(gameInstance) == true)
    {
        int32 playerId = -1;
        ADBDPlayerState* playerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (IsValid(playerState) == true)
        {
            playerId = playerState->PlayerId;
        }

        float offeringLuckBonus = gameInstance->GetOfferingsModification(EOfferingEffectType::Luck, playerId);
        totalLuck = totalLuck + offeringLuckBonus;
    }

    return totalLuck;
}

float ACamperPlayer::GetBaseFOV() const
{
    return this->GetNonPlayerSpecificTunableValue(TunableValues::CAMPER_BASE_FOV);
}

void ACamperPlayer::UpdateStrafe()
{

    bool isStrafing = this->IsStrafing();

    if (isStrafing != this->_wasStrafingLastFrame)
    {
        this->_wasStrafingLastFrame = isStrafing;

        if (IsValid(this->CameraBoom) == true)
        {

            this->_startStrafeOffset = this->CameraBoom->SocketOffset;

            this->_strafeOffsetUpdateAlpha = this->kStrafeOffsetUpdateDuration;

            if (isStrafing == false)
            {

                this->_targetStrafeOffset = FVector::ZeroVector;
            }
            else
            {

                this->_targetStrafeOffset = this->StrafingOffset;
            }
        }
    }

    bool isSnapping = this->IsSnapping();
    bool isSnappingRotation = this->IsSnappingRotation();

    bool useControllerYaw = false;
    if (isStrafing == true && (isSnapping == false || isSnappingRotation == false))
    {
        useControllerYaw = true;
    }
    this->bUseControllerRotationYaw = useControllerYaw;

    bool orientToMovement = false;
    if (isSnappingRotation == false)
    {
        if (isStrafing == false || isSnapping == true)
        {
            orientToMovement = true;
        }
    }

    if (IsValid(this->GetCharacterMovement()) == true)
    {
        this->GetCharacterMovement()->bOrientRotationToMovement = orientToMovement;
    }
}

void ACamperPlayer::UpdateSurvivorAnalytics(float deltaSeconds)
{

    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(gameInstance) == true)
    {

        if (this->IsLocallyControlled() == true)
        {

            if (this->IsInteracting == false)
            {

                if (this->IsUnintentionallyIncapacitated() == false || this->IsCrawling() == true)
                {

                    FVector velocity = this->GetVelocity();

                    float speedUEUnits = velocity.Size();

                    float speedMetersPerSecond = speedUEUnits * 0.01f;

                    gameInstance->_analyticsManager.GameplaySurvivorAnalytics.RecordSpeed(speedMetersPerSecond, deltaSeconds);
                }
            }
        }
    }
}

void ACamperPlayer::SetEnableHookSlashableZone(bool bEnable)
{
    this->HookSlashableZone->SetCollisionEnabled(bEnable ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
    this->HookSlashableZone->bGenerateOverlapEvents = bEnable;
    this->HookSlashableZone->UpdateOverlaps(nullptr, true, nullptr);
}


void ACamperPlayer::Multicast_SetEnableHookSlashableZone_Implementation(bool bEnable)
{
    this->SetEnableHookSlashableZone(bEnable);
}


UDBDSpringArmComponent* ACamperPlayer::GetSpringArmComponent_Implementation()
{
    return this->CameraBoom;
}
