ADBDPlayerController::ADBDPlayerController(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    this->_didSetLocalPawn = false;

    this->_resettingYawScaling = true;
    this->_resettingPitchScaling = true;

    this->PlayerCameraManagerClass = ADBDPlayerCameraManager::StaticClass();
}

void ADBDPlayerController::InitPlayerState()
{
    Super::InitPlayerState();
}

void ADBDPlayerController::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREPLIFETIME(ADBDPlayerController, _theFence);
}

void ADBDPlayerController::OnGameRoundStarted()
{
    UDBDGameInstance* OwningGameInstance = Cast<UDBDGameInstance>(GetWorld()->OwningGameInstance);
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

    if (OwningGameInstance == nullptr || DBDPlayerState == nullptr)
    {
        return;
    }

    if (IsValid(OwningGameInstance) == false || IsValid(DBDPlayerState) == false)
    {
        return;
    }

    DBDPlayerState->FlushScoreEvents();
    DBDPlayerState->FullUpdateUserGameStatsCache();

    if (this->IsLocalController() == true)
    {
        FUniqueNetIdRepl PlayerNetId = DBDPlayerState->UniqueId;
        FPlayerPersistentData* PersistentData = OwningGameInstance->_persistentData->GetPlayerPersistentData(PlayerNetId);

        if (PersistentData != nullptr)
        {
            if (OwningGameInstance->GetCurrentGametypeAffectsProgression() == true)
            {
                float DisconnectPenalty = OwningGameInstance->DesignTunables->GetTunableValue(TunableValues::DISCONNECT_LEAVE_PENALTY, false);

                int32 PenaltyMinutes = static_cast<int32>((DisconnectPenalty * 2.0f) - 0.5f) / 2;
                PenaltyTime.Assign(0, 0, FTimespan::FromMinutes(PenaltyMinutes), 0, 0, 0);

                PersistentData->SavedData.LocalData.DisconnectPenaltyTime += PenaltyTime;

                PersistentData->SavedData.LocalData.LastConnectedLoadout = PersistentData->CurrentLoadout;
                PersistentData->SavedData.LocalData.LastConnectedCharacterIndex = PersistentData->GetCurrentCharacterID();

                PersistentData->SavedData.LocalData.SetOngoingGameTime(FDateTime::UtcNow());

                OwningGameInstance->_playerDataFacade->SaveFullProfile(false);
            }
        }

        UAchievementHandlerComponent* AchievementHandler = Cast<UAchievementHandlerComponent>(DBDPlayerState->GetComponentByClass(UAchievementHandlerComponent::StaticClass()));
        if (IsValid(AchievementHandler) == true)
        {
            AchievementHandler->Reset();
        }

        DBDPlayerState->LogCurrentLoadout();
    }
}

void ADBDPlayerController::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    UWorld* World = this->GetWorld();

    if (World == nullptr)
    {
        return;
    }

    UDBDGameInstance* OwningGameInstance = Cast<UDBDGameInstance>(World->OwningGameInstance);

    if (IsValid(OwningGameInstance) == false)
    {
        return;
    }

    if ((World->WorldType == EWorldType::PIE || World->WorldType == EWorldType::Game) && this->Role == ROLE_Authority)
    {
        FActorSpawnParameters SpawnParameters;
        SpawnParameters.Owner = this;

        this->_theFence = World->SpawnActor<ANetworkFenceActor>(ANetworkFenceActor::StaticClass(), nullptr, nullptr, SpawnParameters);
    }

    this->OnRep_Fence();
}

bool ADBDPlayerController::Server_SetSpectatorMode_Validate(bool)
{
    return true;
}

void ADBDPlayerController::TickActor(float DeltaTime, ELevelTick TickType, FActorTickFunction& ThisTickFunction)
{
    this->_hasMoveInputThisFrame = false;

    Super::TickActor(DeltaTime, TickType, ThisTickFunction);
}

void ADBDPlayerController::UpdateAxisScaling(float DeltaTime, bool force)
{
    ADBDPlayer* ControlledPlayer = this->GetControlledPlayer();

    if (IsValid(ControlledPlayer) == false)
    {
        return;
    }

    if (force == true ||
        this->_yawInputScalingTimer.IsDone() == false ||
        this->GetOriginalYawScale(true) != this->_originalConstantYawScale ||
        this->GetOriginalYawScale(false) != this->_originalAbsoluteYawScale)
    {
        this->_yawInputScalingTimer.Update(DeltaTime);

        this->_originalConstantYawScale = this->GetOriginalYawScale(true);
        this->_originalAbsoluteYawScale = this->GetOriginalYawScale(false);

        float PercentTimeElapsed = this->_yawInputScalingTimer.GetPercentTimeElapsed();

        if (this->_resettingYawScaling == false)
        {
            this->_constantYawScale = this->_previousConstantYawScale + ((this->_targetYawInputScaling - this->_previousConstantYawScale) * PercentTimeElapsed);
            this->_absoluteYawScale = this->_previousAbsoluteYawScale + ((this->_targetYawInputScaling - this->_previousAbsoluteYawScale) * PercentTimeElapsed);
        }
        else
        {
            this->_constantYawScale = this->_previousConstantYawScale + ((this->_originalConstantYawScale - this->_previousConstantYawScale) * PercentTimeElapsed);
            this->_absoluteYawScale = this->_previousAbsoluteYawScale + ((this->_originalAbsoluteYawScale - this->_previousAbsoluteYawScale) * PercentTimeElapsed);
        }
    }

    if (force == true ||
        this->_pitchInputScalingTimer.IsDone() == false ||
        this->GetOriginalPitchScale(true) != this->_originalConstantPitchScale ||
        this->GetOriginalPitchScale(false) != this->_originalAbsolutePitchScale)
    {
        this->_pitchInputScalingTimer.Update(DeltaTime);

        this->_originalConstantPitchScale = this->GetOriginalPitchScale(true);
        this->_originalAbsolutePitchScale = this->GetOriginalPitchScale(false);

        float PercentTimeElapsed = this->_pitchInputScalingTimer.GetPercentTimeElapsed();

        if (this->_resettingPitchScaling == false)
        {
            this->_constantPitchScale = this->_previousConstantPitchScale + ((this->_targetPitchInputScaling - this->_previousConstantPitchScale) * PercentTimeElapsed);
            this->_absolutePitchScale = this->_previousAbsolutePitchScale + ((this->_targetPitchInputScaling - this->_previousAbsolutePitchScale) * PercentTimeElapsed);
        }
        else
        {
            this->_constantPitchScale = this->_previousConstantPitchScale + ((this->_originalConstantPitchScale - this->_previousConstantPitchScale) * PercentTimeElapsed);
            this->_absolutePitchScale = this->_previousAbsolutePitchScale + ((this->_originalAbsolutePitchScale - this->_previousAbsolutePitchScale) * PercentTimeElapsed);
        }
    }
}

void ADBDPlayerController::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    this->UpdateAxisScaling(DeltaTime, false);

    if (this->_didSetLocalPawn == false)
    {
        APawn* CurrentPawn = this->Pawn;
        if (IsValid(CurrentPawn) == true)
        {
            if (CurrentPawn->IsLocallyControlled() == true)
            {
                UDBDGameInstance* OwningGameInstance = Cast<UDBDGameInstance>(this->GetWorld()->OwningGameInstance);
                if (IsValid(OwningGameInstance) == true)
                {
                    this->_didSetLocalPawn = true;
                }
            }
        }
    }

    if (this->Role == ROLE_Authority && this->_spectating == true)
    {
        ADBDPlayerState* SpectatedPlayer = this->GetSpectatedPlayerState();
        if (IsValid(SpectatedPlayer) == true)
        {
            AGameMode* AuthorityGameMode = this->GetWorld()->AuthorityGameMode;
            if (IsValid(AuthorityGameMode) == true)
            {
                if (AuthorityGameMode->CanSpectate(this, SpectatedPlayer) == false)
                {
                    this->ServerViewNextPlayer();
                }
            }
        }
    }

    static IConsoleVariable* CVarShowPings = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.ShowPings"));
    if (CVarShowPings != nullptr && CVarShowPings->GetInt() != 0)
    {
        UDBDUtilities::CallIfGameStateValid(this, [this](ADBDGameState* GameState)
        {
            if (GameState == nullptr)
            {
                return;
            }

            for (int32 i = 0; i < GameState->PlayerArray.Num(); ++i)
            {
                APlayerState* CurrentPlayerState = GameState->PlayerArray[i];

                if (CurrentPlayerState != nullptr)
                {
                    FString PlayerName = CurrentPlayerState->GetFName().ToString();

                    float PingValue = CurrentPlayerState->ExactPing;

                    FString DebugMessage = FString::Printf(TEXT("%s : Ping: %f"), *PlayerName, PingValue);

                    if (GEngine != nullptr)
                    {
                        uint64 Key = static_cast<uint64>(CurrentPlayerState->PlayerId);

                        GEngine->AddOnScreenDebugMessage(
                            Key,
                            -1.0f,
                            FColor::White,
                            DebugMessage,
                            true,
                            FVector2D::UnitVector
                        );
                    }
                }
            }
        });
    }
}

void ADBDPlayerController::GetAudioListenerPosition(FVector& OutLocation, FVector& OutFrontDir, FVector& OutRightDir)
{
    if (this->Character != nullptr &&
        this->PlayerCameraManager != nullptr &&
        this->PlayerCameraManager->CameraCache.TimeStamp > 0.0f)
    {
        static IConsoleVariable* CVarAudioListenerOnActor = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.AudioListenerOnActor"));
        bool bShouldUseActorListener = false;

        if (CVarAudioListenerOnActor != nullptr)
        {
            if (GIsGameThreadIdInitialized == false ||
                FPlatformTLS::GetCurrentThreadId() == GGameThreadId ||
                FPlatformTLS::GetCurrentThreadId() == GSlateLoadingThreadId)
            {
                bShouldUseActorListener = CVarAudioListenerOnActor->GetInt() != 0;
            }
            else
            {
                bShouldUseActorListener = false;
            }
        }

        if (bShouldUseActorListener)
        {
            FRotator CameraRotation = this->PlayerCameraManager->GetCameraRotation();
            FVector ActorLocation = FVector::ZeroVector;

            USceneComponent* RootComp = this->Character->GetRootComponent();
            if (RootComp != nullptr)
            {
                ActorLocation = RootComp->GetComponentTransform().GetTranslation();
            }

            OutLocation = ActorLocation;

            FRotationMatrix ViewRotationMatrix(CameraRotation);

            OutFrontDir = ViewRotationMatrix.GetUnitAxis(EAxis::X);
            OutRightDir = ViewRotationMatrix.GetUnitAxis(EAxis::Y);

            return;
        }
    }

    Super::GetAudioListenerPosition(OutLocation, OutFrontDir, OutRightDir);
}

void ADBDPlayerController::Server_SetReadyToTravel_Implementation()
{
    AGameModeBase* CurrentGameMode = this->GetWorld()->GetAuthGameMode();

    if (CurrentGameMode != nullptr)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (DBDPlayerState != nullptr)
        {
            if (IsValid(DBDPlayerState) == true)
            {
                DBDPlayerState->IsReadyToTravel = true;
            }
        }

        ADBDGameMode* DBDGameMode = Cast<ADBDGameMode>(CurrentGameMode);

        if (DBDGameMode != nullptr)
        {
            DBDGameMode->StartTravel();
        }
    }
}

void ADBDPlayerController::Server_LeaveGame_Implementation()
{
    if (this->Role == ROLE_Authority)
    {
        AGameModeBase* AuthGameMode = this->GetWorld()->GetAuthGameMode();
        if (AuthGameMode != nullptr)
        {
            ADBDGameState* GameState = Cast<ADBDGameState>(AuthGameMode->GameState);
            if (IsValid(GameState) == true)
            {
                if (this->GetNetMode() == NM_ListenServer && this->IsLocalController() == true)
                {
                    GameState->Multicast_SetServerLeftGame(true);
                }
            }
        }

        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
        if (IsValid(DBDPlayerState) == true)
        {
            if (DBDPlayerState->_inParadise == false)
            {
                ACamperPlayer* CamperCharacter = Cast<ACamperPlayer>(this->GetCharacter());
                if (IsValid(CamperCharacter) == true && CamperCharacter->IsActorBeingDestroyed() == false)
                {
                    if (CamperCharacter->IsValidImpl() == true)
                    {
                        CamperCharacter->Kill(false);
                        this->AuthorityOnCamperDisconnect();
                    }
                }

                DBDPlayerState->SetPlayerGameState(EGameState::VE_ManuallyLeftMatch);
                DBDPlayerState->FlushScoreEvents();
                DBDPlayerState->Multicast_SetAsLeftMatch();

                UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
                if (IsValid(GameInstance) == true)
                {
                    UGameEventTracker* EventTracker = GameInstance->GameEventTracker;
                    if (EventTracker != nullptr)
                    {
                       EventTracker->FireGameEvent(EDBDScoreTypes::DBDSlasherScore_CamperDisconnectedDuringMatch, 1.0f, nullptr, CamperCharacter);
                    }
                }
            }
        }
    }
}

void ADBDPlayerController::Server_EndGame_Implementation(bool serverHasLeftTheGame)
{
    if (this->Role == ROLE_Authority)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
        if (DBDPlayerState != nullptr)
        {
            if (IsValid(DBDPlayerState) == true)
            {
                DBDPlayerState->FlushScoreEvents();
            }
        }

        ADBDGameMode* AuthGameMode = Cast<ADBDGameMode>(this->GetWorld()->GetAuthGameMode());
        if (AuthGameMode != nullptr)
        {
            if (IsValid(AuthGameMode) == true)
            {
                ADBDGameState* DBDGameState = Cast<ADBDGameState>(AuthGameMode->GameState);
                if (IsValid(DBDGameState) == true)
                {
                    DBDGameState->Multicast_SetServerLeftGame(serverHasLeftTheGame);

                    DBDGameState->Authority_SetSurvivorLeft(0);

                    DBDGameState->IsGameEnded = true;
                }

                AuthGameMode->HandleMatchEnded(serverHasLeftTheGame);
            }
        }
    }
}

void ADBDPlayerController::Server_CompleteEscapeRequirements_Implementation()
{
    AGameModeBase* AuthGameMode = this->GetWorld()->GetAuthGameMode();

    if (AuthGameMode != nullptr)
    {
        ADBDGameMode* DBDGameMode = Cast<ADBDGameMode>(AuthGameMode);

        if (DBDGameMode != nullptr)
        {
            DBDGameMode->CompleteEscapeRequirements();
        }
    }
}

void ADBDPlayerController::Client_SetSpectatorMode_Implementation(bool on)
{
    if (this->IsLocalController() == true)
    {
        this->_spectating = on;

        APlayerState* CurrentPlayerState = this->PlayerState;

        if (CurrentPlayerState != nullptr)
        {
            if (on == true)
            {
                CurrentPlayerState->bIsSpectator = true;

                this->ChangeState(NAME_Spectating);
            }
            else
            {
                CurrentPlayerState->bIsSpectator = false;

                this->ChangeState(NAME_Playing);
            }
        }

        this->Server_SetSpectatorMode(on);
    }
}

void ADBDPlayerController::OnRep_Fence()
{
    if (IsValid(this->_theFence) == true)
    {
        UWorld* World = this->GetWorld();

        if (World != nullptr)
        {
            UDBDGameInstance* OwningGameInstance = Cast<UDBDGameInstance>(World->OwningGameInstance);

            if (IsValid(OwningGameInstance) == true)
            {
                if (this->bIsPlayerController == true && this->IsLocalController() == true)
                {
                    OwningGameInstance->InitializeFence(this->_theFence);
                }
            }
        }
    }
}

void ADBDPlayerController::Server_SetSpectatorMode_Implementation(bool on)
{
    this->_spectating = on;

    APlayerState* CurrentPlayerState = this->PlayerState;

    if (on == true)
    {
        CurrentPlayerState->bIsSpectator = true;

        this->ChangeState(NAME_Spectating);

        UWorld* World = this->GetWorld();
        if (World != nullptr)
        {
            AGameStateBase* GameState = World->GetGameState();
            if (GameState != nullptr)
            {
                AGameModeBase* AuthGameMode = World->GetAuthGameMode();

                if (AuthGameMode != nullptr)
                {
                    for (int32 i = 0; i < GameState->PlayerArray.Num(); ++i)
                    {
                        APlayerState* TargetPlayerState = GameState->PlayerArray[i];

                        if (TargetPlayerState != nullptr)
                        {
                            if (AuthGameMode->CanSpectate(this, TargetPlayerState) == true)
                            {
                                FViewTargetTransitionParams TransitionParams;
                                TransitionParams.BlendTime = 0.0f;
                                TransitionParams.BlendExp = 2.0f;
                                TransitionParams.BlendFunction = VTBlend_Cubic;
                                TransitionParams.bLockOutgoing = false;

                                this->SetViewTarget(TargetPlayerState, TransitionParams);

                                break;
                            }
                        }
                    }
                }
            }
        }
    }
    else
    {
        CurrentPlayerState->bIsSpectator = false;

        this->ChangeState(NAME_Playing);
    }
}

bool ADBDPlayerController::IsSpectating() const
{
    return this->_spectating;
}

ADBDPlayerState* ADBDPlayerController::GetSpectatedPlayerState() const
{
    if (this->_spectating == false)
    {
        return nullptr;
    }

    AActor* ViewTarget = this->GetViewTarget();

    if (IsValid(ViewTarget) == false || ViewTarget->IsActorBeingDestroyed() == true)
    {
        return nullptr;
    }

    ADBDPlayerState* SpectatedState = Cast<ADBDPlayerState>(ViewTarget);

    if (IsValid(SpectatedState) == true)
    {
        return SpectatedState;
    }

    AController* TargetController = Cast<AController>(ViewTarget);
    APawn* TargetPawn = Cast<APawn>(ViewTarget);

    if (TargetController != nullptr || TargetPawn != nullptr)
    {
        APlayerState* ActorPlayerState = TargetController ? TargetController->PlayerState : TargetPawn->PlayerState;

        if (IsValid(ActorPlayerState) == true && ActorPlayerState->IsActorBeingDestroyed() == false)
        {
            if (ActorPlayerState->IsA<ADBDPlayerState>() == true)
            {
                return Cast<ADBDPlayerState>(ActorPlayerState);
            }
        }
    }

    return nullptr;
}

ADBDPlayer* ADBDPlayerController::GetControlledPlayer() const
{
    if (this->_spectating == true)
    {
        return nullptr;
    }

    AActor* ViewTarget = this->GetViewTarget();

    if (IsValid(ViewTarget) == false || ViewTarget->IsActorBeingDestroyed() == true)
    {
        return nullptr;
    }

    ADBDPlayer* ControlledPlayer = Cast<ADBDPlayer>(ViewTarget);

    if (ControlledPlayer != nullptr)
    {
        return ControlledPlayer;
    }

    ACameraActor* CameraTarget = Cast<ACameraActor>(ViewTarget);

    if (CameraTarget != nullptr)
    {
        AActor* CameraOwner = CameraTarget->GetOwner();

        return Cast<ADBDPlayer>(CameraOwner);
    }

    return nullptr;
}

ADBDPlayer* ADBDPlayerController::GetSpectatedPlayer() const
{
    if (this->_spectating == false)
    {
        return nullptr;
    }

    AActor* ViewTarget = this->GetViewTarget();

    if (IsValid(ViewTarget) == false || ViewTarget->IsActorBeingDestroyed() == true)
    {
        return nullptr;
    }

    ADBDPlayer* SpectatedPlayer = Cast<ADBDPlayer>(ViewTarget);

    if (SpectatedPlayer != nullptr)
    {
        return SpectatedPlayer;
    }

    ACameraActor* CameraTarget = Cast<ACameraActor>(ViewTarget);

    if (CameraTarget != nullptr)
    {
        AActor* CameraOwner = CameraTarget->GetOwner();

        return Cast<ADBDPlayer>(CameraOwner);
    }

    return nullptr;
}

void ADBDPlayerController::SetViewTarget(AActor* NewViewTarget, FViewTargetTransitionParams TransitionParams)
{
    Super::SetViewTarget(NewViewTarget, TransitionParams);

    this->SetupViewTargetObservation(NewViewTarget);

    if (this->IsLocalController() == true)
    {
        FAkAudioDevice* AudioDevice = FAkAudioDevice::Get();

        if (AudioDevice != nullptr)
        {
            AudioDevice->SetRTPCValue(TEXT("AudioRTPC_Proximity_Survivor_Killer"), 3200.0f, 0, nullptr);
            AudioDevice->SetRTPCValue(TEXT("AudioRTPC_Chase_Survivor"), 0.0f, 0, nullptr);
            AudioDevice->SetRTPCValue(TEXT("AudioRTPC_Chase_Killer"), 0.0f, 0, nullptr);
        }

        if (this->OnLocallyObservedChanged.IsBound() == true)
        {
            this->OnLocallyObservedChanged.Broadcast();
        }
    }
}

void ADBDPlayerController::SetupViewTargetObservation(AActor* NewViewTarget)
{
    if (this->bIsPlayerController == true && this->IsLocalController() == true)
    {
        if (NewViewTarget->IsA(ADBDPlayerState::StaticClass()) == false)
        {
            return;
        }

        UWorld* World = this->GetWorld();
        if (World != nullptr)
        {
            ADBDGameState* GameState = Cast<ADBDGameState>(World->GameState);

            if (IsValid(GameState) == true && GameState->IsActorBeingDestroyed() == false)
            {
                if (IsValid(NewViewTarget) == true && NewViewTarget->IsActorBeingDestroyed() == false)
                {
                    for (FConstPawnIterator It = World->GetPawnIterator(); It; ++It)
                    {
                        APawn* CurrentPawn = It->Get();

                        if (CurrentPawn != nullptr)
                        {
                            ASlasherPlayer* Slasher = Cast<ASlasherPlayer>(CurrentPawn);

                            if (IsValid(Slasher) == true && Slasher->IsActorBeingDestroyed() == false && Slasher->IsValidImpl())
                            {
                                APlayerState* SlasherPlayerState = Slasher->PlayerState;

                                if (IsValid(SlasherPlayerState) == true && SlasherPlayerState->IsActorBeingDestroyed() == false)
                                {
                                    bool bIsViewTargetKillerHead = (SlasherPlayerState == NewViewTarget);

                                    if (Slasher->_isHeadHidden != bIsViewTargetKillerHead)
                                    {
                                        Slasher->_isHeadHidden = bIsViewTargetKillerHead;
                                        Slasher->OnHeadHidden(bIsViewTargetKillerHead);
                                    }

                                    float TrackingValue = bIsViewTargetKillerHead ? 1.0f : 0.0f;
                                    GameState->_killerIntroCompleted = TrackingValue;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
}

void ADBDPlayerController::SmoothTargetViewRotation(APawn* TargetPawn, float DeltaSeconds)
{
    if (this->_spectating == true)
    {
        if (TargetPawn->IsA(ADBDPlayer::StaticClass()) == true)
        {
            ADBDPlayer* DBDPlayerTarget = Cast<ADBDPlayer>(TargetPawn);

            FRotator TargetRotation;

            if (DBDPlayerTarget->IsLocallyControlled() == true || DBDPlayerTarget->Role == ROLE_Authority)
            {
                TargetRotation = DBDPlayerTarget->GetControlRotation();
            }
            else
            {
                TargetRotation = DBDPlayerTarget->_playerData->_controlRotation;
            }

            TargetRotation.Normalize();

            this->BlendedTargetViewRotation = FMath::RInterpTo(this->BlendedTargetViewRotation, TargetRotation, DeltaSeconds, GSpectateSmoothSpeed);

            UE_LOG(GUI, Verbose, TEXT("Starting smooth from [%f, %f, %f] to [%f, %f, %f]"),
                   this->BlendedTargetViewRotation.Pitch, this->BlendedTargetViewRotation.Yaw, this->BlendedTargetViewRotation.Roll,
                   TargetRotation.Pitch, TargetRotation.Yaw, TargetRotation.Roll);

            return;
        }
    }

    Super::SmoothTargetViewRotation(TargetPawn, DeltaSeconds);
}

void ADBDPlayerController::Destroyed()
{
    Super::Destroyed();

    if (this->Role == ROLE_Authority)
    {
        if (IsValid(this->_theFence) == true)
        {
            this->_theFence->Destroy(false, true);

            this->_theFence = nullptr;
        }
    }
}

void ADBDPlayerController::BeginDestroy()
{
    Super::BeginDestroy();

    if (this->Role == ROLE_Authority)
    {
        if (IsValid(this->_theFence) == true)
        {
            this->_theFence->Destroy(false, true);

            this->_theFence = nullptr;
        }
    }
}

void ADBDPlayerController::AuthorityEvaluateGameEndInternalState()
{
    if (this->Role == ROLE_Authority)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
        {
            if (DBDPlayerState->GameRole == EPlayerRole::VE_Camper)
            {
                this->EvaluateGameEndCamperInternalState(DBDPlayerState);
            }
        }
    }
}

void ADBDPlayerController::EvaluateGameEndCamperInternalState(ADBDPlayerState* playerState)
{
    ACamperPlayer* CamperPawn = Cast<ACamperPlayer>(this->GetPawn());

    if (IsValid(CamperPawn) == true && CamperPawn->IsActorBeingDestroyed() == false && CamperPawn->IsValidImpl() == true)
    {
        ADBDGameState* GameState = Cast<ADBDGameState>(this->GetWorld()->GameState);

        if (IsValid(GameState) == true && GameState->IsActorBeingDestroyed() == false)
        {
            ASlasherPlayer* Slasher = GameState->Slasher;

            if (IsValid(Slasher) == true && Slasher->IsActorBeingDestroyed() == false && Slasher->IsValidImpl() == true)
            {
                if (playerState->PlayerData._playerGameState != EGameState::VE_Escaped &&
                    playerState->PlayerData._playerGameState != EGameState::VE_EscapedInjured &&
                    playerState->PlayerData._playerGameState != EGameState::VE_Disconnected &&
                    playerState->PlayerData._playerGameState != EGameState::VE_ManuallyLeftMatch)
                {
                    EGameState NewState = EGameState::VE_None;

                    if (CamperPawn->IsSacrificed() == true)
                    {
                        NewState = EGameState::VE_Sacrificed;
                    }
                    else if (CamperPawn->IsDead() == true)
                    {
                        NewState = EGameState::VE_Dead;
                    }

                    playerState->SetPlayerGameState(NewState);
                }

                playerState->bIsInactive = true;

                playerState->AuthoritySetInParadise(true);
            }
        }
    }
}

void ADBDPlayerController::AuthorityEvaluateGameEndScoreEvents()
{
    if (this->Role == ROLE_Authority)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
        {
            if (DBDPlayerState->GameRole == EPlayerRole::VE_Slasher)
            {
                this->EvaluateGameEndSlasherScoreEvents(DBDPlayerState);
            }

            DBDPlayerState->FireScoreEvent(EDBDScoreTypes::DBDPlayerScore_EndGame, 1.0f, true);
        }
    }
}

void ADBDPlayerController::EvaluateGameEndSlasherScoreEvents(ADBDPlayerState* playerState)
{
    if (IsValid(playerState) == false || playerState->IsActorBeingDestroyed() == true)
    {
        return;
    }

    int32 TotalCount = 0;
    int32 DeadCount = 0;
    int32 SacrificedCount = 0;
    int32 NoneCount = 0;
    int32 DisconnectedCount = 0;

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        for (auto It = GameInstance->_persistentData->_cachedPlayerScoreMap.CreateConstIterator(); It; ++It)
        {
            const FCachedPlayerScoreData& ScoreData = It.Value();

            if (ScoreData.Role == EPlayerRole::VE_Camper)
            {
                TotalCount++;

                EGameState EndState = ScoreData.PlayerGameState;

                switch (EndState)
                {
                    case EGameState::VE_Dead:
                        DeadCount++;
                        break;

                    case EGameState::VE_Sacrificed:
                        SacrificedCount++;
                        break;

                    case EGameState::VE_None:
                        NoneCount++;
                        break;

                    case EGameState::VE_Disconnected:
                    case EGameState::VE_ManuallyLeftMatch:
                        DisconnectedCount++;
                        break;
                }
            }
        }
    }

    if (TotalCount > 0 && (DeadCount + DisconnectedCount + SacrificedCount) >= TotalCount)
    {
        playerState->FireScoreEvent(EDBDScoreTypes::DBDSlasherScore_NoEscape, 1.0f, true);
    }

    playerState->FireScoreEvent(EDBDScoreTypes::DBDSlasherScore_SacrificedCount, static_cast<float>(SacrificedCount), true);

    playerState->FireScoreEvent(EDBDScoreTypes::DBDSlasherScore_CamperDisconnect, static_cast<float>(NoneCount + DisconnectedCount), true);

    playerState->FireScoreEvent(EDBDScoreTypes::DBDSlasherScore_SacrificePercent, static_cast<float>(NoneCount), true);

    ADBDPlayer* SlasherCharacter = Cast<ADBDPlayer>(this->GetCharacter());

    if (SlasherCharacter != nullptr)
    {
        if (IsValid(SlasherCharacter) == true)
        {
            if ((DeadCount + DisconnectedCount + SacrificedCount) == GameInstance->GetMaxSurvivorCount())
            {
                UPerkManager* PerkManager = SlasherCharacter->GetPerkManager();

                if (IsValid(PerkManager) == true)
                {
                    if (PerkManager->HasAllCharacterPerksEquipped() == true)
                    {
                        playerState->FireScoreEvent(EDBDScoreTypes::DBDPlayerScore_FinishWithPerks, 1.0f, true);
                    }
                }
            }

            UStalkerComponent* StalkerComponent = Cast<UStalkerComponent>(SlasherCharacter->GetComponentByClass(UStalkerComponent::StaticClass()));

            if (IsValid(StalkerComponent) == true)
            {
                if (StalkerComponent->_campersKilled == 4)
                {
                    playerState->FireScoreEvent(EDBDScoreTypes::DBDSlasherScore_StalkerKillAllCampers, 1.0f, true);
                }
            }
        }
    }
}

void ADBDPlayerController::PawnLeavingGame()
{
    if (this->Role == ROLE_Authority)
    {
        if (this->_theFence != nullptr)
        {
            if (IsValid(this->_theFence) == true && this->_theFence->IsActorBeingDestroyed() == false)
            {
                this->_theFence->Destroy(false, true);

                this->_theFence = nullptr;
            }
        }

        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
        ADBDPlayer* DBDCharacter = Cast<ADBDPlayer>(this->Character);

        if (this->OnPawnLeavingGame.IsBound() == true)
        {
            this->OnPawnLeavingGame.Broadcast(DBDCharacter);
        }

        if (this->OnPawnLeavingGameRaw.IsBound() == true)
        {
            this->OnPawnLeavingGameRaw.Broadcast(DBDCharacter);
        }

        if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
        {
            if (DBDPlayerState->_inParadise == false)
            {
                this->AuthorityOnCamperDisconnect();
            }
        }
    }

    Super::PawnLeavingGame();
}

void ADBDPlayerController::AuthorityOnCamperDisconnect()
{
    if (this->Role == ROLE_Authority)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
        {
            ACamperPlayer* CamperCharacter = Cast<ACamperPlayer>(this->GetCharacter());

            if (IsValid(CamperCharacter) == true && CamperCharacter->IsActorBeingDestroyed() == false && CamperCharacter->IsValidImpl())
            {
                if (DBDPlayerState->_inParadise == false && CamperCharacter->DisconnectScoringDone == false)
                {
                    FRotator DropRotation = FRotator::ZeroRotator;

                    USceneComponent* RootComp = CamperCharacter->GetRootComponent();
                    if (RootComp != nullptr)
                    {
                        DropRotation = RootComp->GetComponentRotation();
                    }

                    FVector DropLocation = FVector::ZeroVector;

                    USceneComponent* DropOffPosition = CamperCharacter->_itemDropOffPosition;
                    if (DropOffPosition != nullptr)
                    {
                        DropLocation = DropOffPosition->GetComponentLocation();
                    }

                    CamperCharacter->TryDropCurrentItemOnDeath(DropLocation, DropRotation);

                    ADBDGameState* GameState = this->GetWorld()->GetGameState<ADBDGameState>();

                    if (IsValid(GameState) == true && GameState->IsActorBeingDestroyed() == false)
                    {
                        ASlasherPlayer* Slasher = GameState->Slasher;
                        if (IsValid(Slasher) == true && Slasher->IsActorBeingDestroyed() == false && Slasher->IsValidImpl())
                        {
                            APlayerState* SlasherPlayerState = Slasher->PlayerState;
                            if (IsValid(SlasherPlayerState) == true && SlasherPlayerState->IsActorBeingDestroyed() == false)
                            {
                                float DrainPercent = CamperCharacter->GetPercentDrainTimer();

                                DBDPlayerState->FireScoreEvent(EDBDScoreTypes::DBDSlasherScore_SacrificePercent, DrainPercent, true);

                                CamperCharacter->Authority_SetDrainTimerPercentLeft(0.0f);

                                CamperCharacter->DisconnectScoringDone = true;
                            }
                        }
                    }
                }
            }
        }

        UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (IsValid(GameInstance) == true)
        {
            ADBDPlayer* DBDPlayer = Cast<ADBDPlayer>(this->Character);

            if (IsValid(DBDPlayer) == true && DBDPlayer->IsActorBeingDestroyed() == false && DBDPlayer->IsValidImpl())
            {
                GameInstance->NotifyPlayerDisconnect(DBDPlayer);
            }
        }
    }
}

void ADBDPlayerController::SpectateKillerInEditor()
{
    UWorld* World = this->GetWorld();
    if (World == nullptr)
    {
        return;
    }

    AGameStateBase* GameState = World->GetGameState();
    if (GameState == nullptr)
    {
        return;
    }

    for (int32 i = 0; i < GameState->PlayerArray.Num(); ++i)
    {
        ADBDPlayerState* CurrentPlayerState = GameState->PlayerArray[i];

        if (CurrentPlayerState != nullptr)
        {
            if (CurrentPlayerState->GameRole == EPlayerRole::VE_Camper)
            {
                ADBDPlayerController* CamperController = Cast<ADBDPlayerController>(CurrentPlayerState->GetOwner());

                if (IsValid(CamperController) == true)
                {
                    ADBDPlayerState* MyPlayerState = Cast<ADBDPlayerState>(this->PlayerState);
                    CamperController->Server_SetSpectatorModeInEditor(true, MyPlayerState);

                    FViewTargetTransitionParams TransitionParams;
                    TransitionParams.BlendTime = 0.0f;
                    TransitionParams.BlendExp = 2.0f;
                    TransitionParams.BlendFunction = VTBlend_Cubic;
                    TransitionParams.bLockOutgoing = false;

                    CamperController->SetViewTarget(this->GetCharacter(), TransitionParams);

                    return;
                }
            }
        }
    }
}

void ADBDPlayerController::SpectateSurvivorInEditor()
{
    UWorld* World = this->GetWorld();
    if (World == nullptr)
    {
        return;
    }

    AGameStateBase* GameState = World->GetGameState();
    if (GameState == nullptr)
    {
        return;
    }

    ADBDPlayerController* FirstSurvivorController = nullptr;
    ADBDPlayerController* SecondSurvivorController = nullptr;
    ADBDPlayerState* TargetPlayerState = nullptr;

    for (int32 i = 0; i < GameState->PlayerArray.Num(); ++i)
    {
        ADBDPlayerState* CurrentPlayerState = Cast<ADBDPlayerState>(GameState->PlayerArray[i]);

        if (CurrentPlayerState != nullptr)
        {
            if (CurrentPlayerState->GameRole == EPlayerRole::VE_Camper)
            {
                if (FirstSurvivorController == nullptr)
                {
                    FirstSurvivorController = Cast<ADBDPlayerController>(CurrentPlayerState->GetOwner());
                }
                else
                {
                    SecondSurvivorController = Cast<ADBDPlayerController>(CurrentPlayerState->GetOwner());
                    TargetPlayerState = CurrentPlayerState;
                    break;
                }
            }
        }
    }

    if (IsValid(FirstSurvivorController) == true && IsValid(SecondSurvivorController) == true)
    {
        FirstSurvivorController->Server_SetSpectatorModeInEditor(true, TargetPlayerState);

        FViewTargetTransitionParams TransitionParams;
        TransitionParams.BlendTime = 0.0f;
        TransitionParams.BlendExp = 2.0f;
        TransitionParams.BlendFunction = VTBlend_Cubic;
        TransitionParams.bLockOutgoing = false;

        AActor* TargetActor = SecondSurvivorController->GetCharacter();
        FirstSurvivorController->SetViewTarget(TargetActor, TransitionParams);
    }
}

void ADBDPlayerController::Client_SetSpectatorModeInEditor_Implementation(bool on, ADBDPlayerState* spectatingPlayerState)
{
    APlayerState* CurrentPlayerState = this->PlayerState;

    this->_spectating = on;

    if (CurrentPlayerState != nullptr)
    {
        CurrentPlayerState->bIsSpectator = on;
    }
}

void ADBDPlayerController::Server_SetSpectatorModeInEditor_Implementation(bool on, ADBDPlayerState* spectatingPlayerState)
{
    this->Client_SetSpectatorModeInEditor(on, spectatingPlayerState);

    APlayerState* CurrentPlayerState = this->PlayerState;

    this->_spectating = on;

    if (CurrentPlayerState != nullptr)
    {
        CurrentPlayerState->bIsSpectator = on;
    }
}

void ADBDPlayerController::Local_WriteGameEndStats()
{
    if (this->IsLocalController() == true)
    {
        UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (IsValid(GameInstance) == true)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

            if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
            {
                if (GameInstance->HasWrittenGameEndStats == false)
                {
                    GameInstance->HasWrittenGameEndStats = true;

                    if (GameInstance->GetCurrentGametypeAffectsProgression() == false)
                    {
                        UE_LOG(GameFlow, Log, TEXT("WriteGameEndStats: Gametype does not affect progression"));
                        return;
                    }

                    this->Local_EvaluateBadges();

                    DBDPlayerState->FullUpdateUserGameStatsCache();

                    FUserGameStats& UserStats = DBDPlayerState->_cachedUserGameStats;
                    int32 SkullsToAdd = UserStats.Skulls;

                    DBDPlayerState->LogScoreEvents();

                    FOnlineLeaderboardWrite WriteObject;
                    WriteObject.UpdateMethod = ELeaderboardUpdateMethod::KeepBest;

                    FUniqueNetIdRepl UniqueId = DBDPlayerState->GetUniqueId();

                    FPlayerPersistentData* PersistentData = GameInstance->_persistentData->GetPlayerPersistentData(UniqueId);

                    if (PersistentData != nullptr)
                    {
                        PersistentData->AddFearTokens(UserStats->FearTokens);

                        int32 TotalExp = UserStats->GetTotalExperiencePostGame();
                        PersistentData->AddExperience(TotalExp, TEXT("GameEnd"), DBDPlayerState);

                        int32 MaxSkulls = GameInstance->DesignTunables->GetMaxSkulls();

                        if (DBDPlayerState->GameRole == EPlayerRole::VE_Slasher)
                        {
                            int32 CurrentSkulls = PersistentData->SavedData.SharedData.SlasherSkulls;

                            if (CurrentSkulls + SkullsToAdd > MaxSkulls)
                            {
                                SkullsToAdd = MaxSkulls - CurrentSkulls;
                            }
                            else if (CurrentSkulls + SkullsToAdd < 0)
                            {
                                SkullsToAdd = -CurrentSkulls;
                            }

                            WriteObject.SetIntStat(DBDProfileStats::DBD_KILLER_SKULLS, SkullsToAdd);
                            PersistentData->SavedData.SharedData.SlasherSkulls += SkullsToAdd;
                        }
                        else if (Role == EPlayerRole::VE_Camper)
                        {
                            int32 CurrentSkulls = PersistentData->SavedData.SharedData.CamperSkulls;

                            if (CurrentSkulls + SkullsToAdd > MaxSkulls)
                            {
                                SkullsToAdd = MaxSkulls - CurrentSkulls;
                            }
                            else if (CurrentSkulls + SkullsToAdd < 0)
                            {
                                SkullsToAdd = -CurrentSkulls;
                            }

                            WriteObject.SetIntStat(DBDProfileStats::DBD_CAMPER_SKULLS, SkullsToAdd);
                            PersistentData->SavedData.SharedData.CamperSkulls += SkullsToAdd;
                        }

                        UDBDPersistentData::CopyLocalCacheData(PersistentData, DBDPlayerState);

                        GameInstance->GameEventTracker->FireGameflowEvent(EDBDScoreTypes::DBDPlayerScore_AwardSkulls, static_cast<float>(SkullsToAdd), DBDPlayerState);

                        bool bMaxedAllCategories = (UserGameStats->_experiences.Num() == 4);

                        for (auto It = UserGameStats->_experiences.CreateConstIterator(); It; ++It)
                        {
                            int32 ExperienceScore = It.Value();

                            if (ExperienceScore < 5000)
                            {
                                bMaxedAllCategories = false;
                            }

                            float MaxCategoryScore = GameInstance->DesignTunables->GetTunableValue(TunableValues::SCORE_CATEGORY_MAX);
                            if (static_cast<float>(ExperienceScore) >= MaxCategoryScore)
                            {
                                GameInstance->GameEventTracker->FireGameflowEvent(
                                    EDBDScoreTypes::DBDPlayerScore_ExperienceOneCategory,
                                    static_cast<float>(ExperienceScore),
                                    DBDPlayerState
                                );
                            }
                        }

                        if (bMaxedAllCategories == true)
                        {
                            GameInstance->GameEventTracker->FireGameflowEvent(
                                EDBDScoreTypes::DBDPlayerScore_MaxExperienceAllCategories,
                                1.0f,
                                DBDPlayerState
                            );
                        }

                        float Penalty = GameInstance->DesignTunables->GetTunableValue(TunableValues::DISCONNECT_LEAVE_PENALTY);
                        float Reward = GameInstance->DesignTunables->GetTunableValue(TunableValues::DISCONNECT_FINISH_GAME_REWARD);
                        int32 totalMinutes = static_cast<int32>(Penalty * 2.0f - 0.5f) / 2 + static_cast<int32>(Reward * 2.0f - 0.5f) / 2;
                        FTimespan DisconnectTime = FTimespan::FromMinutes(totalMinutes);

                        PersistentData->SavedData.LocalData.LastConnectedLoadout.Clear();
                        PersistentData->SavedData.LocalData.DisconnectPenaltyTime -= DisconnectTime;
                        PersistentData->SavedData.LocalData._ongoingGameTime = FDateTime::MinValue();

                        FString GameHashStr = FString::Printf(TEXT("%llu"), 0ULL);
                        BHVRCrashUtils::SetGameHashValue(GameHashStr);

                        UE_LOG(GameFlow, Log, TEXT("WriteGameEndStats: Skulls: %i BloodPoints: %i FearTokens: %i"), SkullsToAdd, TotalExp, PersistentData->FearTokens);

                        this->Server_UpdateReplicatedSkulls(SkullsToAdd);

                        this->LogProfileStatWrite(WriteObject);
                        this->WritePlayerStats(WriteObject);

                        this->_uploadStatsNeeded = true;

                        GameInstance->_playerDataFacade->SaveFullProfile(false);
                    }
                }
            }
        }
    }
}

void ADBDPlayerController::Local_EvaluateBadges()
{
    if (this->IsLocalController() == true)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (IsValid(DBDPlayerState) == true)
        {
            UDBDBadgeEvaluatorComponent* BadgeEvaluator = DBDPlayerState->BadgeEvaluator;

            if (IsValid(BadgeEvaluator) == true)
            {
                BadgeEvaluator->EvaluateAllBadges();

                UDBDBadgeRewardData BadgeRewardData;
                BadgeEvaluator->Local_GetRewardedBadges(BadgeRewardData);

                FString AllBadgesDebugStr = TEXT("All Badges: ");

                if (BadgeRewardData.AllRewardedBadges.Num() <= 0)
                {
                    AllBadgesDebugStr += TEXT("None");
                }
                else
                {
                    for (int32 i = 0; i < BadgeRewardData.AllRewardedBadges.Num(); ++i)
                    {
                        FString BadgeName = BadgeRewardData.AllRewardedBadges[i]->Name.ToString();

                        AllBadgesDebugStr += BadgeName;

                        if (i != BadgeRewardData.AllRewardedBadges.Num() - 1)
                        {
                            AllBadgesDebugStr += TEXT(", ");
                        }
                    }
                }

                FString SecondaryBadgeName = TEXT("None");
                int32 SecondaryPips = 0;

                if (BadgeRewardData.SecondaryBadge != nullptr)
                {
                    SecondaryBadgeName = BadgeRewardData.SecondaryBadge->Name.ToString();
                    SecondaryPips = BadgeRewardData.SecondaryBadge->PipsToAward;
                }

                FString SecondaryBadgeDebugStr = FString::Printf(TEXT("Secondary Badge (%d Pips): %s"), SecondaryPips, *SecondaryBadgeName);

                FString PrimaryBadgeName = TEXT("None");
                int32 PrimaryPips = 0;

                if (BadgeRewardData.PrimaryBadge != nullptr)
                {
                    PrimaryBadgeName = BadgeRewardData.PrimaryBadge->Name.ToString();
                    PrimaryPips = BadgeRewardData.PrimaryBadge->PipsToAward;
                }

                FString FullDebugStr = FString::Printf(TEXT("[Badge Pips] Primary:%d, Secondary:%d, Total:%d"),
                    PrimaryPips, SecondaryPips, PrimaryPips + SecondaryPips);

                TArray<FAnalyticsEventAttribute> AnalyticsAttributes;

                UBHVRAnalytics::AddAttributes(AnalyticsAttributes, TEXT("PrimaryPips_i"), PrimaryPips);
                UBHVRAnalytics::AddAttributes(AnalyticsAttributes, TEXT("SecondaryPips_i"), SecondaryPips);
                UBHVRAnalytics::AddAttributes(AnalyticsAttributes, TEXT("TotalPips_i"), PrimaryPips + SecondaryPips);

                UDBDAnalytics::RecordClientProgress(TEXT("BadgePipsAwarded"), AnalyticsAttributes);

            }
        }
    }
}

void ADBDPlayerController::SetYawScale(float yawScale, float adjustTime)
{
    this->_yawInputScalingTimer.Reset(adjustTime);

    this->_previousConstantYawScale = this->_constantYawScale;
    this->_previousAbsoluteYawScale = this->_absoluteYawScale;

    this->_resettingYawScaling = false;

    this->_targetYawInputScaling = yawScale;

    if (adjustTime <= 0.0f)
    {
        this->UpdateAxisScaling(0.0f, true);
    }
}

float ADBDPlayerController::GetOriginalYawScale(bool isUsingGamepad) const
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == false)
    {
        return 0.0f;
    }

    ADBDPlayer* ControlledPlayer = this->GetControlledPlayer();
    ASlasherPlayer* SlasherPlayer = Cast<ASlasherPlayer>(ControlledPlayer);

    bool bIsSlasher = false;

    if (IsValid(SlasherPlayer) == true && SlasherPlayer->IsValidImpl())
    {
        bIsSlasher = true;
    }

    float BaseScale = 0.0f;
    float MinTunable = 0.0f;
    float MaxTunable = 0.0f;

    UDBDDesignTunables* DesignTunables = GameInstance->DesignTunables;

    if (bIsSlasher == true)
    {
        if (isUsingGamepad == true)
        {
            BaseScale = this->_slasherGamepadScale;
            MinTunable = DesignTunables->GetTunableValue(TunableValues::SLASHER_YAW_SCALE_MIN_GAMEPAD);
            MaxTunable = DesignTunables->GetTunableValue(TunableValues::SLASHER_YAW_SCALE_MAX_GAMEPAD);
        }
        else
        {
            BaseScale = this->_slasherMouseScale;
            MinTunable = DesignTunables->GetTunableValue(TunableValues::SLASHER_YAW_SCALE_MIN_MOUSE_5);
            MaxTunable = DesignTunables->GetTunableValue(TunableValues::SLASHER_YAW_SCALE_MAX_MOUSE);
        }
    }
    else
    {
        if (isUsingGamepad == true)
        {
            BaseScale = this->_camperGamepadScale;
            MinTunable = DesignTunables->GetTunableValue(TunableValues::CAMPER_YAW_SCALE_MIN_GAMEPAD);
            MaxTunable = DesignTunables->GetTunableValue(TunableValues::CAMPER_YAW_SCALE_MAX_GAMEPAD);
        }
        else
        {
            BaseScale = this->_camperMouseScale;
            MinTunable = DesignTunables->GetTunableValue(TunableValues::CAMPER_YAW_SCALE_MIN_MOUSE);
            MaxTunable = DesignTunables->GetTunableValue(TunableValues::CAMPER_YAW_SCALE_MAX_MOUSE);
        }
    }

    float ClampedScale = FMath::Clamp(BaseScale, 0.0f, 1.0f);

    return MinTunable + (MaxTunable - MinTunable) * ClampedScale;
}

void ADBDPlayerController::SetPitchScale(float PitchScale, float adjustTime)
{
    this->_pitchInputScalingTimer.Reset(adjustTime);

    this->_previousConstantPitchScale = this->_constantPitchScale;
    this->_previousAbsolutePitchScale = this->_absolutePitchScale;

    this->_resettingPitchScaling = false;

    this->_targetPitchInputScaling = PitchScale;

    if (adjustTime <= 0.0f)
    {
        this->UpdateAxisScaling(0.0f, true);
    }
}

float ADBDPlayerController::GetOriginalPitchScale(bool isUsingGamepad) const
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == false)
    {
        return 0.0f;
    }

    ADBDPlayer* ControlledPlayer = this->GetControlledPlayer();
    ASlasherPlayer* SlasherPlayer = Cast<ASlasherPlayer>(ControlledPlayer);

    bool bIsSlasher = false;
    if (IsValid(SlasherPlayer) == true && SlasherPlayer->IsValidImpl())
    {
        bIsSlasher = true;
    }

    float BaseScale = 0.0f;
    float MinTunable = 0.0f;
    float MaxTunable = 0.0f;

    UDBDDesignTunables* DesignTunables = GameInstance->DesignTunables;

    if (bIsSlasher == true)
    {
        if (isUsingGamepad == true)
        {
            BaseScale = this->_slasherGamepadScale;
            MinTunable = DesignTunables->GetTunableValue(TunableValues::SLASHER_PITCH_SCALE_MIN_GAMEPAD);
            MaxTunable = DesignTunables->GetTunableValue(TunableValues::SLASHER_PITCH_SCALE_MAX_GAMEPAD);
        }
        else
        {
            BaseScale = this->_slasherMouseScale;
            MinTunable = DesignTunables->GetTunableValue(TunableValues::SLASHER_PITCH_SCALE_MIN_MOUSE);
            MaxTunable = DesignTunables->GetTunableValue(TunableValues::SLASHER_PITCH_SCALE_MAX_MOUSE);
        }
    }
    else
    {
        if (isUsingGamepad == true)
        {
            BaseScale = this->_camperGamepadScale;
            MinTunable = DesignTunables->GetTunableValue(TunableValues::CAMPER_PITCH_SCALE_MIN_GAMEPAD);
            MaxTunable = DesignTunables->GetTunableValue(TunableValues::CAMPER_PITCH_SCALE_MAX_GAMEPAD);
        }
        else
        {
            BaseScale = this->_camperMouseScale;
            MinTunable = DesignTunables->GetTunableValue(TunableValues::CAMPER_PITCH_SCALE_MIN_MOUSE);
            MaxTunable = DesignTunables->GetTunableValue(TunableValues::CAMPER_PITCH_SCALE_MAX_MOUSE);
        }
    }

    float ClampedScale = FMath::Clamp(BaseScale, 0.0f, 1.0f);

    return MinTunable + (MaxTunable - MinTunable) * ClampedScale;
}

void ADBDPlayerController::DBDAddPitchInput(float Val, bool constant)
{
    float pitchScale = 0.0f;

    if (constant)
    {
        pitchScale = this->_constantPitchScale;
    }
    else
    {
        pitchScale = this->_absolutePitchScale;
    }

    float finalInput = 0.0f;

    if (this->IsLookInputIgnored() == false)
    {
        finalInput = pitchScale * Val;
    }

    this->RotationInput.Pitch += finalInput;
}

void ADBDPlayerController::DBDAddYawInput(float Val, bool constant)
{
    float yawScale = 0.0f;

    if (constant)
    {
        yawScale = this->_constantYawScale;
    }
    else
    {
        yawScale = this->_absoluteYawScale;
    }

    float finalInput = 0.0f;

    if (!this->IsLookInputIgnored())
    {
        finalInput = yawScale * Val;
    }

    this->RotationInput.Yaw += finalInput;
}
