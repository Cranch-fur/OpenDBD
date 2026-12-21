ADBDGameState::ADBDGameState(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	this->LeaveSpectateRequested = false;
	this->SecondsLeftInLobby = -1;
	this->_lightingGenerated = false;
	this->_introCompleted = false;
	this->_killerIntroCompleted = 0.0f;
	this->_gameLevelLoaded = false;
	this->_levelReadyToPlay = false;
	this->_playerDistributionReady = false;
	this->_usingWeakenedMechanic = false;
	this->_gameHasBeenSetup = false;
	this->_obsessionTarget = nullptr;
	this->_gamePresetDataInit = true;
	this->_gamePresetData._allowDlcContent = true;
	this->_gamePresetData._privateMatch = true;
	this->PrimaryActorTick.bTickEvenWhenPaused = true;
}

void ADBDGameState::AddHeartbeatEmitter(AActor* toAdd)
{
    this->_heartbeatEmitters.Add(toAdd);
}

void ADBDGameState::AddOnFindFriendSessionCompleteDelegate()
{
    if (this->_onFindFriendSessionCompleteDelegateHandle.IsValid() == false)
    {
        const FName PresenceModuleName = FName("OnlinePresence");

        IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

        bool bIsModuleReady = LoadedModule->IsConnected();

        if (bIsModuleReady == true)
        {
            TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

            FFindFriendSessionCompleteDelegate NewDelegate;
            NewDelegate.BindUObject(this, &ADBDGameState::OnFindFriendSessionComplete);

            MatchmakingSubsystem->AddOnFindFriendSessionCompleteDelegate_Handle(this->_onFindFriendSessionCompleteDelegateHandle, NewDelegate);

        }
    }
}

void ADBDGameState::AddOnJoinSessionCompleteDelegate()
{
    if (this->_onJoinSessionsCompleteDelegateHandle.IsValid() == false)
    {
        const FName PresenceModuleName = FName("OnlinePresence");

        IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

        bool bIsModuleReady = LoadedModule->IsConnected();

        if (bIsModuleReady == true)
        {
            TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

            FJoinSessionCompleteDelegate NewDelegate;
            NewDelegate.BindUObject(this, &ADBDGameState::OnJoinSessionComplete);

            MatchmakingSubsystem->AddOnJoinSessionCompleteDelegate_Handle(this->_onJoinSessionsCompleteDelegateHandle, NewDelegate);

        }
    }
}

void ADBDGameState::AddOnJoinSessionErrorDelegate()
{
    if (this->_onOnJoinSessionErrorDelegateHandle.IsValid() == false)
    {
        const FName PresenceModuleName = FName("OnlinePresence");

        IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

        bool bIsModuleReady = LoadedModule->IsConnected();

        if (bIsModuleReady == true)
        {
            TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

            FJoinSessionErrorDelegate NewDelegate;
            NewDelegate.BindUObject(this, &ADBDGameState::OnJoinSessionError);

            MatchmakingSubsystem->AddOnJoinSessionErrorDelegate_Handle(this->_onOnJoinSessionErrorDelegateHandle, NewDelegate);

        }
    }
}

void ADBDGameState::AddOnJoinSessionLogDelegate()
{
    if (this->_onJoinSessionLogDelegateHandle.IsValid() == false)
    {
        const FName PresenceModuleName = FName("OnlinePresence");

        IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

        bool bIsModuleReady = LoadedModule->IsConnected();

        if (bIsModuleReady == true)
        {
            TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

            FJoinSessionLogDelegate NewDelegate;
            NewDelegate.BindUObject(this, &ADBDGameState::OnLobbySessionLog);

            MatchmakingSubsystem->AddOnJoinSessionLogDelegate_Handle(this->_onJoinSessionLogDelegateHandle, NewDelegate);

        }
    }
}

void ADBDGameState::AddOnLobbySessionFoundDelegate()
{
    if (this->_onLobbySessionFoundDelegateHandle.IsValid() == false)
    {
        const FName PresenceModuleName = FName("OnlinePresence");

        IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

        bool bIsModuleReady = LoadedModule->IsConnected();

        if (bIsModuleReady == true)
        {
            TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

            FLobbySessionFoundDelegate NewDelegate;
            NewDelegate.BindUObject(this, &ADBDGameState::OnLobbySessionFound);

            MatchmakingSubsystem->AddOnLobbySessionFoundDelegate_Handle(this->_onLobbySessionFoundDelegateHandle, NewDelegate);
        }
    }
}

void ADBDGameState::AddTrap(AInteractable* toAdd)
{
    this->_traps.Add(toAdd);
}

void ADBDGameState::Authority_BroadcastMatchChanges(const FGamePresetData& gamePresetData)
{
    this->_gamePresetData = gamePresetData;

    this->UpdateCharactersFromGamePreset(gamePresetData);

    this->OnRep_GamePresetData();
}

void ADBDGameState::Authority_EnableObsession()
{
    if (this->Role == ROLE_Authority)
    {
        bool bRequiresGameInstanceCall = false;

        if (this->_obsessionTarget == nullptr)
        {
            bRequiresGameInstanceCall = true;
        }
        else
        {
            if (this->_obsessionTarget->IsPendingKill() == true)
            {
                bRequiresGameInstanceCall = true;
            }
            else if (this->_obsessionTarget->bActorIsBeingDestroyed == true)
            {
                bRequiresGameInstanceCall = true;
            }
            else
            {
                bool bIsTargetValid = this->_obsessionTarget->IsValidImpl();

                if (bIsTargetValid == false)
                {
                    bRequiresGameInstanceCall = true;
                }
            }
        }

        if (bRequiresGameInstanceCall == true)
        {
            TFunction<void(class UDBDGameInstance*)> GameInstanceCallback = [this](class UDBDGameInstance* GameInstance)
                {
                };

            UDBDUtilities::CallIfGameInstanceValid(this, GameInstanceCallback);
        }
    }
}

void ADBDGameState::Authority_EscapeThroughHatch()
{
    UWorld* World = this->GetWorld();

    if (World == nullptr)
    {
        return;
    }

    UGameInstance* BaseGameInstance = World->GetGameInstance();

    if (BaseGameInstance == nullptr)
    {
        return;
    }

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(BaseGameInstance);

    if (DBDGameInstance == nullptr)
    {
        return;
    }

    if (this->Role == ROLE_Authority)
    {
        this->_camperEscapedThroughHatch += 1;

        if (this->_camperEscapedThroughHatch == 4)
        {
            for (APlayerState* PlayerState : this->PlayerArray)
            {
                if (PlayerState == nullptr)
                {
                    continue;
                }

                ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

                if (DBDPlayerState == nullptr)
                {
                    continue;
                }

                if (DBDPlayerState->bActorIsBeingDestroyed == false)
                {
                    EPlayerRole PlayerStatus = DBDPlayerState->GameRole;

                    if (PlayerStatus == VE_Camper)
                    {
                        AActor* OwnerActor = DBDPlayerState->GetOwner();

                        if (OwnerActor == nullptr)
                        {
                            continue;
                        }

                        ADBDPlayerController* PlayerController = Cast<ADBDPlayerController>(OwnerActor);

                        if (PlayerController == nullptr)
                        {
                            continue;
                        }

                        UGameEventTracker* GameEventTracker = DBDGameInstance->GameEventTracker;

                        if (GameEventTracker == nullptr)
                        {
                            continue;
                        }

                        APawn* TargetActor = PlayerController->Pawn;

                        float EventValue = 1.0f;
                        GameEventTracker->FireGameEvent(EDBDScoreTypes::DBDCamperScore_AllEscapeThroughHatch, EventValue, TargetActor, nullptr);
                    }
                }
            }
        }
    }
}

void ADBDGameState::Authority_EvaluateObsessionTarget(ADBDPlayer* potentialTarget)
{
    if (this->Role == ROLE_Authority)
    {
        if (potentialTarget == nullptr)
        {
            return;
        }

        ACamperPlayer* CamperTarget = Cast<ACamperPlayer>(potentialTarget);

        if (CamperTarget == nullptr)
        {
            return;
        }

        if (CamperTarget->bActorIsBeingDestroyed == true)
        {
            return;
        }

        bool CamperTarget_IsValidImpl = CamperTarget->IsValidImpl();

        if (CamperTarget_IsValidImpl == false)
        {
            return;
        }

        this->_totalObsessionWeight += 1;

        if (this->_obsessionTarget == nullptr)
        {
            this->_obsessionTarget = CamperTarget;
            return;
        }

        if (this->_obsessionTarget->bActorIsBeingDestroyed == true)
        {
            this->_obsessionTarget = CamperTarget;
            return;
        }

        bool _obsessionTarget_IsValidImpl = this->_obsessionTarget->IsValidImpl();

        if (_obsessionTarget_IsValidImpl == false)
        {
            this->_obsessionTarget = CamperTarget;
            return;
        }

        float CurrentTargetWeight = this->_obsessionTarget->GetObsessionTargetWeight();

        if (CurrentTargetWeight <= 0.0f)
        {
            this->_obsessionTarget = CamperTarget;
            return;
        }

        if (this->_totalObsessionWeight > 0)
        {
            int32_t RandValue = rand();
            float NormalizedRand = (float)RandValue * 0.0000305185094f;

            int32_t ThresholdInt = 1 / this->_totalObsessionWeight;
            float ThresholdFloat = (float)ThresholdInt;

            if (NormalizedRand <= ThresholdFloat)
            {
                this->_obsessionTarget = CamperTarget;
            }
        }
    }
}

void ADBDGameState::Authority_SetActivatedGeneratorCount(int32_t value)
{
    if ((this->Role == ROLE_Authority) == false)
    {
        return;
    }

    int32_t cachedGeneratorCount = this->_activatedGeneratorCount;

    this->_activatedGeneratorCount = value;

    if (cachedGeneratorCount == value)
    {
        return;
    }

    this->OnActivatedGeneratorCountChanged.Broadcast(value);

    this->OnActivatedGeneratorCountChangedDynamic.Broadcast(this->_activatedGeneratorCount);
}

void ADBDGameState::Authority_SetAllPlayerLoaded()
{
    if ((this->Role == ROLE_Authority) == false)
    {
        return;
    }

    this->AuthorityOnAllPlayerLoaded.Broadcast();
}

void ADBDGameState::Authority_SetHatchOpen(uint8_t opened)
{
    if ((this->Role == ROLE_Authority) == false)
    {
        return;
    }

    this->_isHatchOpen = opened;

    this->OnHatchOpened.Broadcast(opened);
}

void ADBDGameState::Authority_SetLevelReadyToPlay()
{
    if ((this->Role == ROLE_Authority) == false)
    {
        return;
    }

    this->_levelReadyToPlay = true;

    this->OnLevelReadyToPlay.Broadcast();

    this->OnBeforeLevelStarts();
}

void ADBDGameState::Authority_SetServerJoiningData(const FServerJoiningData* joiningData)
{
    this->_serverJoiningData.SessionId = joiningData->SessionId;

    this->_serverJoiningData.SessionIdStr = joiningData->SessionIdStr;

    this->_serverJoiningData.Step = joiningData->Step;

    this->_serverJoiningData.Settings = joiningData->Settings;

    EServerJoiningDataType step = this->_serverJoiningData.Step;

    if (step == EServerJoiningDataType::KillerServerFound)
    {
        this->KillerServerFound(&this->_serverJoiningData);
        return;
    }

    if (step == EServerJoiningDataType::TravelToKiller)
    {
        this->TravelToKillerServer();
    }
}

void ADBDGameState::Authority_SetSurvivorLeft(int32_t survivorRemaining)
{
    if (this->Role == ROLE_Authority)
    {
        this->_survivorLeft = survivorRemaining;

        int32_t Parameters = survivorRemaining;

        this->OnSurvivorsLeftChanged.ProcessMulticastDelegate<UObject>(&Parameters);
    }
}

void ADBDGameState::Authority_SignalEscapeDoorActivated()
{
    if ((this->Role == ROLE_Authority) == false)
    {
        return;
    }

    this->_escapeDoorActivated = true;

    this->OnEscapeDoorActivated.ProcessMulticastDelegate<UObject>(nullptr);

    this->OnEscapeDoorActivatedHud.Broadcast();

    UGameInstance* gameInstance = this->GetGameInstance();

    UDBDGameInstance* DBDGameInst = Cast<UDBDGameInstance>(gameInstance);

    if (DBDGameInst == nullptr)
    {
        return;
    }

    UGameEventTracker::FireGameEvent(
        DBDGameInst->GameEventTracker,
        EDBDScoreTypes::DBDCamperScore_PowerExitGates,
        1.0f,
        nullptr,
        nullptr
    );
}

void ADBDGameState::ClearOnFindFriendSessionCompleteDelegate()
{
    if (this->_onFindFriendSessionCompleteDelegateHandle.IsValid() == false)
    {
        const FName PresenceModuleName = FName("OnlinePresence");

        IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

        bool bIsModuleReady = LoadedModule->IsConnected();

        if (bIsModuleReady == true)
        {
            TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

            MatchmakingSubsystem->ClearOnFindFriendSessionCompleteDelegate_Handle(&this->_onFindFriendSessionCompleteDelegateHandle);
        }
    }
}

void ADBDGameState::ClearOnJoinSessionCompleteDelegate()
{
    if (this->_onJoinSessionsCompleteDelegateHandle.IsValid() == false)
    {
        const FName PresenceModuleName = FName("OnlinePresence");

        IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

        bool bIsModuleReady = LoadedModule->IsConnected();

        if (bIsModuleReady == true)
        {
            TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

            MatchmakingSubsystem->ClearOnJoinSessionCompleteDelegate_Handle(&this->_onJoinSessionsCompleteDelegateHandle);
        }
    }
}

void ADBDGameState::ClearOnJoinSessionLogDelegate()
{
    if (this->_onJoinSessionLogDelegateHandle.IsValid() == false)
    {
        const FName PresenceModuleName = FName("OnlinePresence");

        IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

        bool bIsModuleReady = LoadedModule->IsConnected();

        if (bIsModuleReady == true)
        {
            TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

            MatchmakingSubsystem->ClearOnJoinSessionLogDelegate_Handle(&this->_onJoinSessionLogDelegateHandle);
        }
    }
}

void ADBDGameState::ClearOnLobbySessionFoundDelegate()
{
    if (this->_onLobbySessionFoundDelegateHandle.IsValid() == false)
    {
        const FName PresenceModuleName = FName("OnlinePresence");

        IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

        bool bIsModuleReady = LoadedModule->IsConnected();

        if (bIsModuleReady == true)
        {
            TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

            MatchmakingSubsystem->ClearOnLobbySessionFoundDelegate_Handle(&this->_onLobbySessionFoundDelegateHandle);
        }
    }
}

void ADBDGameState::DefaultTimer()
{
    AGameState::DefaultTimer();

    float currentElapsedTime = this->ElapsedTime;

    FAkAudioDevice* audioDevice = FAkAudioDevice::Get();

    audioDevice->SetRTPCValue(TEXT("AudioRTPC_Gameplay_Time"), currentElapsedTime, 0, nullptr);
}

float ADBDGameState::GetHeartbeatEmitterTerrorRadius(class AActor* emitter) const
{
    UGameInstance* BaseGameInstance = this->GetGameInstance();
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(BaseGameInstance);

    if (this->Slasher == nullptr)
    {
        return 0.0f;
    }

    if (IsValid(this->Slasher) == false)
    {
        return 0.0f;
    }

    if (this->Slasher->bActorIsBeingDestroyed == true)
    {
        return 0.0f;
    }

    bool bIsSlasherStateValid = this->Slasher->IsValidImpl();

    if (bIsSlasherStateValid == false)
    {
        return 0.0f;
    }

    if (DBDGameInstance == nullptr)
    {
        return 0.0f;
    }

    if (IsValid(DBDGameInstance) == false)
    {
        return 0.0f;
    }

    UDBDDesignTunables* DesignTunables = DBDGameInstance->DesignTunables;

    if (DesignTunables == nullptr)
    {
        return 0.0f;
    }

    if (IsValid(DesignTunables) == false)
    {
        return 0.0f;
    }

    UPerkManager* PerkManager = this->Slasher->GetPerkManager_VTableFunc_0x10();

    float PerkModifier = UPerkManager::GetPerkModifier(PerkManager, EGameplayModifierType::VE_ModifyEmittersTerrorRadiusAdditive, VE_All);

    float TunableValue = UDBDDesignTunables::GetTunableValue(DesignTunables, data_143621c88, 0);

    return PerkModifier + TunableValue;
}

void ADBDGameState::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    AGameState::GetLifetimeReplicatedProps(OutLifetimeProps);

    DOREP_LIFETIME(ADBDGameState, _activatedGeneratorCount);
    DOREP_LIFETIME(ADBDGameState, _builtLevelData);
    DOREP_LIFETIME(ADBDGameState, _gameLevelLoaded);
    DOREP_LIFETIME(ADBDGameState, _escapeDoorActivated);
    DOREP_LIFETIME(ADBDGameState, _isHatchOpen);
    DOREP_LIFETIME(ADBDGameState, _levelOfferings);
    DOREP_LIFETIME(ADBDGameState, _levelReadyToPlay);
    DOREP_LIFETIME(ADBDGameState, _playerDistributionReady);
    DOREP_LIFETIME(ADBDGameState, _sessionId);
    DOREP_LIFETIME(ADBDGameState, CamperCount);
    DOREP_LIFETIME(ADBDGameState, CamperDeadCount);
    DOREP_LIFETIME(ADBDGameState, CamperEscaped);
    DOREP_LIFETIME(ADBDGameState, CamperInMeatLockerCount);
    DOREP_LIFETIME(ADBDGameState, GeneratorNeeded);
    DOREP_LIFETIME(ADBDGameState, IsGameEnded);
    DOREP_LIFETIME(ADBDGameState, _survivorLeft);
    DOREP_LIFETIME(ADBDGameState, PlayersReadyToStart);
    DOREP_LIFETIME(ADBDGameState, SecondsLeftInLobby);
    DOREP_LIFETIME(ADBDGameState, WaitingForEscape);
    DOREP_LIFETIME(ADBDGameState, _obsessionTarget);
    DOREP_LIFETIME(ADBDGameState, _serverJoiningData);
    DOREP_LIFETIME(ADBDGameState, _gamePresetData);
    DOREP_LIFETIME(ADBDGameState, _usingWeakenedMechanic);
}

APawn* ADBDGameState::GetLocalPlayerBasePawn() const
{
    UWorld* World = this->GetWorld();

    if (World == nullptr)
    {
        return nullptr;
    }

    UGameInstance* GameInstance = World->OwningGameInstance;

    if (GameInstance == nullptr)
    {
        return nullptr;
    }

    UClass* DBDGameInstanceClass = UDBDGameInstance::StaticClass();

    if (GameInstance->IsA(DBDGameInstanceClass) == false)
    {
        return nullptr;
    }

    if (IsValid(GameInstance) == false)
    {
        return nullptr;
    }

    APlayerController* PlayerController = GameInstance->GetFirstLocalPlayerController(nullptr);

    if (PlayerController == nullptr)
    {
        return nullptr;
    }

    if (IsValid(PlayerController) == false)
    {
        return nullptr;
    }

    APawn* Pawn = PlayerController->GetPawn();

    if (Pawn == nullptr)
    {
        return nullptr;
    }

    if (IsValid(Pawn) == false)
    {
        return nullptr;
    }

    return Pawn;
}

ADBDPlayer* ADBDGameState::GetLocalPlayerPawn() const
{
    class UWorld* World = this->GetWorld();

    if (World == nullptr)
    {
        return nullptr;
    }

    class UGameInstance* GameInstance = World->OwningGameInstance;

    if (GameInstance == nullptr)
    {
        return nullptr;
    }

    class UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    if (DBDGameInstance == nullptr)
    {
        return nullptr;
    }

    class APlayerController* PlayerController = GameInstance->GetFirstLocalPlayerController(nullptr);

    if (IsValid(PlayerController) == false)
    {
        return nullptr;
    }

    class APawn* Pawn = PlayerController->Pawn;

    if (IsValid(Pawn) == false)
    {
        return nullptr;
    }

    class ADBDPlayer* DBDPlayer = Cast<ADBDPlayer>(Pawn);

    if (DBDPlayer == nullptr)
    {
        return nullptr;
    }

    bool bConditionMet = DBDPlayer->IsValidImpl();

    if (bConditionMet == false)
    {
        return nullptr;
    }

    return DBDPlayer;
}

ADBDPlayerState* ADBDGameState::GetLocalPlayerState() const
{
    UWorld* World = this->GetWorld();

    if (World == nullptr)
    {
        return nullptr;
    }

    UGameInstance* GameInstance = World->GetGameInstance();

    if (GameInstance == nullptr)
    {
        return nullptr;
    }

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);
    if (DBDGameInstance == nullptr)
    {
        return nullptr;
    }

    APlayerController* LocalPlayerController = DBDGameInstance->GetFirstLocalPlayerController();

    if (LocalPlayerController == nullptr)
    {
        return nullptr;
    }

    if (LocalPlayerController->IsPendingKillOrUnreachable() == true)
    {
        return nullptr;
    }

    APlayerState* PlayerState = LocalPlayerController->PlayerState;

    if (PlayerState == nullptr)
    {
        return nullptr;
    }

    if (PlayerState->IsPendingKillOrUnreachable() == true)
    {
        return nullptr;
    }

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);
    if (DBDPlayerState == nullptr)
    {
        return nullptr;
    }

    return DBDPlayerState;
}

int32 ADBDGameState::GetNumberOfActiveSurvivors() const
{
    int32 NumberOfActiveSurvivors = 0;

    for (TObjectIterator<ACamperPlayer> It; It; ++It)
    {
        ACamperPlayer* CamperPlayer = *It;

        if (CamperPlayer != nullptr)
        {
            if (CamperPlayer->IsDead() == false && CamperPlayer->IsInParadise() == false)
            {
                NumberOfActiveSurvivors++;
            }
        }
    }

    return NumberOfActiveSurvivors;
}

int32_t ADBDGameState::GetNumberOfOtherActiveSurvivors(class ACamperPlayer* exception) const
{
    TArray<UObject*> Results;

    int32_t activeSurvivorsCount = 0;

    GetObjectsOfClass(ACamperPlayer::StaticClass(), Results, true, RF_ClassDefaultObject, EInternalObjectFlags::None);

    int32_t arrayNum = Results.Num();
    for (int32_t i = 0; i < arrayNum; i = i + 1)
    {
        class ACamperPlayer* camperPlayer = (ACamperPlayer*)Results[i];

        if (camperPlayer == nullptr)
        {
            continue;
        }

        bool isUnreachable = camperPlayer->IsUnreachable();
        if (isUnreachable == false)
        {
            bool isDead = camperPlayer->IsDead();
            if (isDead == false)
            {
                bool isInParadise = camperPlayer->IsInParadise();
                if (isInParadise == false)
                {
                    if (camperPlayer != exception)
                    {
                        activeSurvivorsCount++;
                    }
                }
            }
        }
    }

    return activeSurvivorsCount;
}

int32_t ADBDGameState::GetObserverCount() const
{
    int32_t observerCount = 0;

    for (APlayerState* playerState : this->PlayerArray)
    {
        if (playerState == nullptr)
        {
            continue;
        }

        ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(playerState);

        if (dbdPlayerState == nullptr)
        {
            continue;
        }

        EPlayerRole observerStateField = dbdPlayerState->GameRole;

        if (*observerStateField == VE_Observer)
        {
            observerCount++;
        }
    }

    return observerCount;
}

void ADBDGameState::GetPlayerRoleCounts(int32_t* survivorCount, int32_t* killerCount, int32_t* spectatorCount) const
{
    *spectatorCount = 0;
    *killerCount = 0;
    *survivorCount = 0;

    for (APlayerState* PlayerState : this->PlayerArray)
    {
        if (PlayerState != nullptr)
        {
            if (PlayerState->IsA(ADBDPlayerState::StaticClass() ) == true)
            {
                if (PlayerState->IsPendingKill() == false && PlayerState->bActorIsBeingDestroyed == false)
                {
                    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

                    if (DBDPlayerState != nullptr)
                    {
                        uint8_t PlayerRole = DBDPlayerState->GameRole;

                        if (PlayerRole == 1)
                        {
                            *killerCount += 1;
                        }
                        else if (PlayerRole == 2)
                        {
                            *survivorCount += 1;
                        }
                        else if (PlayerRole == 3)
                        {
                            *spectatorCount += 1;
                        }
                    }
                }
            }
        }
    }
}

ADBDPlayerState* ADBDGameState::GetPlayerStateByIDString(class FString* id) const
{
    if (this->PlayerArray.Num() > 0)
    {
        for (int32 i = 0; i < this->PlayerArray.Num(); ++i)
        {
            APlayerState* playerState = this->PlayerArray[i];

            if (playerState != nullptr)
            {
                ADBDPlayerState* dbdPlayerState = Cast<ADBDPlayerState>(playerState);

                if (dbdPlayerState != nullptr)
                {
                    const FUniqueNetId* uniqueNetId = dbdPlayerState->UniqueId.GetUniqueNetId().Get();

                    if (uniqueNetId != nullptr)
                    {
                        bool bIsValid = uniqueNetId->IsValid();

                        if (bIsValid == true)
                        {
                            int32 idSize = uniqueNetId->GetSize();

                            if (idSize > 0)
                            {
                                const uint8* idBytes = uniqueNetId->GetBytes();

                                if (idBytes != nullptr)
                                {
                                    FString resultString;
                                    int32 newMax = idSize * 2;

                                    if (newMax != 0)
                                    {
                                        resultString.GetCharArray().ResizeTo(newMax);
                                    }

                                    if (idSize != 0)
                                    {
                                        for (int32 j = 0; j < idSize; ++j)
                                        {
                                            ByteToHex(idBytes[j], &resultString);
                                        }
                                    }

                                    if (resultString == *id)
                                    {
                                        return dbdPlayerState;
                                    }
                                }
                            }
                        }
                    }
                }
            }
        }
    }

    return nullptr;
}

bool ADBDGameState::GetSelectedOffering(int32 index, FSelectedOffering* selectedOffering) const
{
    if (index >= this->_levelOfferings.Offerings.Num())
    {
        return false;
    }

    if (selectedOffering == nullptr)
    {
        return false;
    }

    *selectedOffering = this->_levelOfferings.Offerings[index];

    return true;
}

void ADBDGameState::HandleSurvivorGroupTransition()
{
    UWorld* World = this->GetWorld();

    AGameMode* UnknownWorldObject = World->AuthorityGameMode;

    if (!IsValid(UnknownWorldObject) || UnknownWorldObject->IsPendingKill())
    {
        return;
    }

    if (this->_currentSurvivorGroupTransitionStep != ESurvivorGroupTransitionSteps::JoiningKiller)
    {
        if (this->_currentSurvivorGroupTransitionStep == ESurvivorGroupTransitionSteps::TravellingToKiller && this->PlayerArray.Num() == 1)
        {
            this->_currentSurvivorGroupTransitionStep = ESurvivorGroupTransitionSteps::Idle;

            ADBDGameState* CurrentGameState = Cast<ADBDGameState>(World->OwningGameInstance);

            if (IsValid(CurrentGameState))
            {
                if (CurrentGameState->PlayerArray.Num() > 0)
                {
                    APlayerState* FirstPlayerState = CurrentGameState->PlayerArray[0];
                    if (IsValid(FirstPlayerState))
                    {
                        UOnlineSystemHandler* OnlineHandler = Cast<UOnlineSystemHandler>(FirstPlayerState->Owner);
                        if (IsValid(OnlineHandler))
                        {
                            FName SessionName = FName("SWF_TravellingSWFHost_szni");
                            OnlineHandler->TravelToSession(SessionName);

                            FString AnalyticsEventString = TEXT("SWF_TravellingSWFHost_szni");
                            TArray<FAnalyticsEventAttribute> AnalyticsAttributes;
                            AnalyticsAttributes.Add(FAnalyticsEventAttribute(TEXT("SessionId"), this->_serverJoiningData.SessionIdStr));

                            UBHVRAnalytics::RecordEvent(AnalyticsEventString, AnalyticsAttributes);
                        }
                    }
                }
            }
        }

        FString AnalyticsEventString = TEXT("SurviveWithFriend");
        TArray<FAnalyticsEventAttribute> AnalyticsAttributes;
        UBHVRAnalytics::RecordEvent(AnalyticsEventString, AnalyticsAttributes);
    }
    else
    {
        bool bAllPlayersReady = true;

        for (int32 i = 0; i < this->PlayerArray.Num(); ++i)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerArray[i]);
            if (IsValid(DBDPlayerState))
            {
                EKillerJoiningState PlayerStateStatus = DBDPlayerState->_killerJoiningState;
                if (PlayerStateStatus == EKillerJoiningState::Disconnected)
                {
                    bAllPlayersReady = false;
                }
            }
        }

        if (bAllPlayersReady == false)
        {
            return;
        }

        bool bShouldTravel = false;

        for (int32 i = 0; i < this->PlayerArray.Num(); ++i)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerArray[i]);
            if (IsValid(DBDPlayerState))
            {
                EKillerJoiningState PlayerStateStatus = DBDPlayerState->_killerJoiningState;
                if (PlayerStateStatus == EKillerJoiningState::ConnectionFailed)
                {
                    bShouldTravel = true;
                    break;
                }
            }
        }

        if (bShouldTravel == true)
        {
            this->_currentSurvivorGroupTransitionStep = ESurvivorGroupTransitionSteps::TravellingToKiller;
            this->_travelToKillerServer = true;

            this->SetGameType(EGameType::Online);

            FGuid SessionIdCopy = this->_serverJoiningData.SessionId;
            FString SessionIdStrCopy = this->_serverJoiningData.SessionIdStr;

            this->_serverJoiningData.SessionIdStr.Empty();
            this->_serverJoiningData.Step = EServerJoiningDataType::TravelToKiller;
            this->_serverJoiningData.Settings.Empty();

            if (this->_serverJoiningData.Step == EServerJoiningDataType::KillerServerFound)
            {
                this->KillerServerFound(&this->_serverJoiningData);
            }
            else if (this->_serverJoiningData.Step == EServerJoiningDataType::TravelToKiller)
            {
                this->TravelToKillerServer();
            }

            FString AnalyticsEventString = TEXT("SWF_TravelSWF_MembersToKiller_szni");
            TArray<FAnalyticsEventAttribute> AnalyticsAttributes;
            AnalyticsAttributes.Add(FAnalyticsEventAttribute(TEXT("SessionId"), this->_serverJoiningData.SessionIdStr));

            UBHVRAnalytics::RecordEvent(AnalyticsEventString, AnalyticsAttributes);
        }
        else
        {
            for (int32 i = 0; i < this->PlayerArray.Num(); ++i)
            {
                ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerArray[i]);
                if (IsValid(DBDPlayerState))
                {
                    DBDPlayerState->_killerJoiningState = Disconnected;
                }
            }

            this->_currentSurvivorGroupTransitionStep = ESurvivorGroupTransitionSteps::Idle;
            this->_serverJoiningData.SessionIdStr.Empty();
            this->_serverJoiningData.Step = EServerJoiningDataType::Idle;
            this->_serverJoiningData.Settings.Empty();

            if (this->_serverJoiningData.Step == EServerJoiningDataType::KillerServerFound)
            {
                this->KillerServerFound(&this->_serverJoiningData);
            }
            else if (this->_serverJoiningData.Step == EServerJoiningDataType::TravelToKiller)
            {
                this->TravelToKillerServer();
            }

            this->Multicast_JoinKillerServerFailed();

            ADBDGameState* CurrentGameState = Cast<ADBDGameState>(World->GetGameState());
            if (IsValid(CurrentGameState))
            {
                if (CurrentGameState->PlayerArray.Num() > 0)
                {
                    APlayerState* FirstPlayerState = CurrentGameState->PlayerArray[0];
                    if (IsValid(FirstPlayerState))
                    {
                        UOnlineSystemHandler* OnlineHandler = Cast<UOnlineSystemHandler>(FirstPlayerState->Owner);
                        if (IsValid(OnlineHandler))
                        {
                            bool HandlerStatus = OnlineHandler->_quickmatchCancelled;
                            if (HandlerStatus == false)
                            {
                                this->_killerServerSearchAttempt += 1;

                                UGameInstance* GameInstance = this->GetGameInstance();
                                ULocalPlayer* FirstPlayer = GameInstance->GetFirstGamePlayer();

                                FString SessionIdOut;
                                OnlineHandler->StartQuickmatch(FirstPlayer, this->PlayerArray.Num(), 0, SessionIdOut, 0xFFFFFFFF);
                            }
                        }
                    }
                }
            }

            FString JoinFailedStr = TEXT("SWF_KillerServerJoinedFailed_Id_szni");
            FString AnalyticsEventString = TEXT("SWF_JoinKillerConnectionFailed_SteamId_szni");

            TArray<FAnalyticsEventAttribute> AnalyticsAttributes;

            TArray<uint32> JoinedIds = this->JoinedKillerIds;

            FString JoinedIdsString;

            AnalyticsAttributes.Add(FAnalyticsEventAttribute(TEXT("JoinedKillers"), JoinedIdsString));
            UBHVRAnalytics::RecordEvent(AnalyticsEventString, AnalyticsAttributes);
        }
    }
}

void ADBDGameState::InitGamePresetData()
{
    UWorld* CurrentWorld = this->GetWorld();

    if (CurrentWorld == nullptr)
    {
        return;
    }

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(CurrentWorld->GetGameInstance());

    if (GameInstance == nullptr)
    {
        return;
    }

    if (GameInstance->IsA(UDBDGameInstance::StaticClass()) == false)
    {
        return;
    }

    if (IsValid(GameInstance) == false)
    {
        return;
    }

    FGamePresetData* presetdata_ptr = &this->_gamePresetData;
    presetdata_ptr->Init(GameInstance);

    GameInstance->_persistentData->ApplyGamePresetData(presetdata_ptr);
}

void ADBDGameState::IntroCompleted()
{
    if (this->_introCompleted == true || this->IsGameEnded == true)
    {
        return;
    }

    this->_introCompleted = true;

    UWorld* World = this->GetWorld();

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(World->GetGameInstance());

    if (GameInstance == nullptr)
    {
        return;
    }

    for (FConstPlayerControllerIterator Iterator = World->GetPlayerControllerIterator(); Iterator; ++Iterator)
    {
        APlayerController* PlayerController = Iterator->Get();

        if (IsValid(PlayerController) == true)
        {
            if (PlayerController->IsLocalController() == true)
            {
                UDBDPlayerData* PlayerData = UDBDPlayerData::GetPlayerData(PlayerController->Pawn);

                if (IsValid(PlayerData) == true)
                {
                    PlayerData->SetIntroCompleted();
                }
            }
        }
    }

    GameInstance->OnEnteringOnlineMultiplayer();
}

bool ADBDGameState::IsEscapeDoorActivated()
{
    return this->_escapeDoorActivated;
}

bool ADBDGameState::IsEscapeDoorOpen() const
{
    ADBDGameMode* GameMode = UDBDUtilities::GetDBDGameMode(nullptr);

    if (GameMode != nullptr)
    {
        if (GameMode->IsPendingKill() == false)
        {
            if (GameMode->bActorIsBeingDestroyed == false)
            {
                return GameMode->EscapeOpened;
            }
        }
    }

    return 0;
}

bool ADBDGameState::IsHatchOpen() const
{
    return this->_isHatchOpen;
}

bool ADBDGameState::IsHatchVisible() const
{
    return (this->_activatedGeneratorCount > this->_survivorLeft);
}

bool ADBDGameState::IsLevelReady()
{
    UWorld* World = this->GetWorld();

    UDBDGameInstance* DBDGameInstance = nullptr;

    if (World != nullptr)
    {
        UGameInstance* GameInstance = World->GetGameInstance();
        DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);
    }

    if (DBDGameInstance != nullptr)
    {
        if (DBDGameInstance->Builder.IsValid() == true)
        {
            AProceduralLevelBuilder* ProceduralLevelBuilder = DBDGameInstance->Builder.Get();

            if (ProceduralLevelBuilder != nullptr)
            {
                bool bIsLevelSpawned = ProceduralLevelBuilder->HasLevelBeenSpawned(&(this->_builtLevelData.Dependencies), this->_builtLevelData.TileCount);

                if (bIsLevelSpawned == false)
                {
                    return false;
                }
            }
        }
    }

    return true;
}

bool ADBDGameState::IsLevelSetupDone() const
{
    UWorld* World = this->GetWorld();

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(World->GetGameInstance());

    if (GameInstance != nullptr)
    {
        if (GameInstance->IsA(UDBDGameInstance::StaticClass()) == true)
        {
            if (GameInstance->IsPendingKill() == false)
            {
                ADBDPlayerState* LocalPlayerState = GameInstance->GetLocalPlayerState();

                if (LocalPlayerState != nullptr)
                {
                    if (LocalPlayerState->IsPendingKill() == false)
                    {
                        if (LocalPlayerState->bActorIsBeingDestroyed == false)
                        {
                            if (LocalPlayerState->GameRole == VE_Observer)
                            {
                                return this->_levelReadyToPlay;
                            }
                        }
                    }
                }
            }
        }
    }

    return this->_gameLevelLoaded;
}

bool ADBDGameState::IsObsessionTargetAlive()
{
    if (this->_obsessionTarget == nullptr)
    {
        return this->_cachedObsessionEscaped;
    }

    if (this->_obsessionTarget->IsPendingKill() == false)
    {
        if (this->_obsessionTarget->bActorIsBeingDestroyed == false)
        {
            if (this->_obsessionTarget->IsPendingKill() == false)
            {
                if (this->_obsessionTarget->IsValidImpl() == true)
                {
                    bool isEscaped = this->_obsessionTarget->IsEscaped();

                    this->_cachedObsessionEscaped = isEscaped;

                    uint8_t isDead = this->_obsessionTarget->IsDead();

                    if (isDead == false)
                    {
                        return true;
                    }
                    else
                    {
                        return false;
                    }
                }
            }
        }
    }

    return this->_cachedObsessionEscaped;
}

bool ADBDGameState::IsObsessionTargetAliveInLevel()
{
    if (this->_obsessionTarget != nullptr)
    {
        if (this->_obsessionTarget->IsPendingKill() == false && this->_obsessionTarget->bActorIsBeingDestroyed == false)
        {
            if (this->_obsessionTarget->IsPendingKill() == false)
            {
                if (this->_obsessionTarget->IsValidImpl() != false)
                {
                    if (this->_obsessionTarget->IsDead() == false)
                    {
                        if (this->_obsessionTarget->IsInParadise() == false)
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

bool ADBDGameState::IsOfferingReceived() const
{
    return this->_levelOfferings.OfferingReady;
}

bool ADBDGameState::IsOnePlayerLeft()
{
    return (this->_survivorLeft == 1);
}

void ADBDGameState::KillerServerFound(const FServerJoiningData* joinParams)
{
    this->_currentSurvivorGroupTransitionStep = ESurvivorGroupTransitionSteps::JoiningKiller;

    UWorld* world = this->GetWorld();
    if (world == nullptr)
    {
        return;
    }

    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(world->GetGameInstance());
    if (gameInstance == nullptr)
    {
        return;
    }

    if (gameInstance->IsPendingKill() == true)
    {
        return;
    }

    UGameFlowContextSystem* contextSystem = gameInstance->_contextSystem;
    if (contextSystem == nullptr)
    {
        return;
    }

    if (contextSystem->IsPendingKill() == true)
    {
        return;
    }

    UOnlineSystemHandler* onlineSystemHandler = contextSystem->m_OnlineSystemHandler;
    if (onlineSystemHandler == nullptr)
    {
        return;
    }

    if (onlineSystemHandler->IsPendingKill() == true)
    {
        return;
    }

    ADBDPlayerState* playerState = UDBDGameInstance::GetPrimaryPlayerState(gameInstance);
    if (playerState == nullptr)
    {
        return;
    }

    if (playerState->IsPendingKill() == true)
    {
        return;
    }

    if (playerState->bActorIsBeingDestroyed == true)
    {
        return;
    }

    this->AddOnJoinSessionCompleteDelegate();

    this->AddOnLobbySessionFoundDelegate();

    this->AddOnJoinSessionLogDelegate();

    this->AddOnJoinSessionErrorDelegate();

    IOnlinePresencePlugin* onlinePresencePlugin = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence"));
    if (onlinePresencePlugin == nullptr)
    {
        return;
    }

    bool isPresenceAvailable = onlinePresencePlugin->IsAvailable();
    if (isPresenceAvailable == false)
    {
        return;
    }

    TSharedPtr<FOnlineSessionSearchResult> searchResult = MakeShareable(new FOnlineSessionSearchResult());
    if (searchResult.IsValid() == false)
    {
        return;
    }

    FServerJoiningData::FillSessionFromJoinParams(joinParams, searchResult.Get());

    TSharedRef<IMatchmakingPresenceSubsystem> matchmakingSubsystem = onlinePresencePlugin->Matchmaking();

    bool bMatchmakingStarted = matchmakingSubsystem->JoinSession(playerState->UniqueId.UniqueNetId.Object, NAME_GameSession, searchResult);

    if (bMatchmakingStarted == false)
    {
        TArray<FAttribute> failureAttributes;
        FString eventName = FString(TEXT("SWF_JoinServer_Failed_szni"));

        UBHVRAnalytics::AddAttributes(failureAttributes, eventName, TEXT("Failed_AlreadyInSearch"));

        FString analyticsCategory = FString(TEXT("SurviveWithFriend"));

        UBHVRAnalytics::RecordEvent(analyticsCategory, failureAttributes);

    }

}

void ADBDGameState::Multicast_JoinKillerServerFailed_Implementation()
{
    UWorld* World = this->GetWorld();
    if (World == nullptr)
    {
        return;
    }

    UGameInstance* GameInstance = World->GetGameInstance();
    if (GameInstance == nullptr)
    {
        return;
    }

    if (GameInstance->IsA(UDBDGameInstance::StaticClass()) == false)
    {
        return;
    }

    if (IsValid(GameInstance) == false)
    {
        return;
    }

    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;

    FDBDJoinParamSetting* JoinParamSetting = this->_serverJoiningData.Settings.FindByPredicate([](const FDBDJoinParamSetting& Setting)
        {
            return true;
        });

    FString ParamValue = TEXT("");
    if (JoinParamSetting != nullptr)
    {
        ParamValue = JoinParamSetting->Value;
    }

    AnalyticsAttributes.Add(FAnalyticsEventAttribute(TEXT("SWF_KillerServerJoinedFailed_Id_szni"), ParamValue));

    UBHVRAnalytics::RecordEvent(TEXT("SurviveWithFriend"), AnalyticsAttributes);

    if (GEngine != nullptr)
    {
        FString DebugMessage = FString::Printf(TEXT("Multicast_JoinKillerServerFailed_Implementation"));
        GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Blue, DebugMessage, true, FVector2D::UnitVector);
    }

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);
    if (DBDGameInstance != nullptr)
    {
        UOnlineSystemHandler* OnlineHandler = DBDGameInstance->OnlineSystemHandler;
        if (OnlineHandler != nullptr)
        {
            if (IsValid(OnlineHandler) == true)
            {
                FName SessionName = FName(TEXT("GameSession"));
                UOnlineSystemHandler::DestroyExistingSession(OnlineHandler, SessionName, 0);
            }
        }

        UDBDPersistentData* PersistentData = DBDGameInstance->_persistentData;
        if (PersistentData != nullptr)
        {
            PersistentData->SetGameType(EGameType::SurvivorGroup);
        }
    }
}

void ADBDGameState::Multicast_KillerSearchStarted_Implementation()
{
    this->_killerServerSearchStarted = true;
}

void ADBDGameState::Multicast_KillerServerSearchFailed_Implementation()
{
    this->_killerServerSearchFailed = true;
}

void ADBDGameState::Multicast_SetBuiltLevelData_Implementation(const FName* themeName, const FName* themeWeather, const FString* mapName, int32_t tileCount, const TArray<FDependency, FDefaultAllocator>* levelDependencies)
{
    this->_builtLevelData.ThemeName = *themeName;

    this->_builtLevelData.ThemeWeather = *themeWeather;

    this->_builtLevelData.MapName = *mapName;

    this->_builtLevelData.TileCount = tileCount;

    this->_builtLevelData.Dependencies = *levelDependencies;
}

void ADBDGameState::Multicast_SetGameEnded_Implementation(bool hasServerLeftGame)
{
    this->SetServerLeftGame(hasServerLeftGame);

    UGameInstance* GameInstance = this->GetGameInstance();

    if (GameInstance == nullptr)
    {
        return;
    }

    UClass* DBDGameInstanceClass = UDBDGameInstance::StaticClass();
    if (GameInstance->IsA(DBDGameInstanceClass) == false)
    {
        return;
    }

    if (GameInstance->IsPendingKill() == true)
    {
        return;
    }

    UDBDGameInstance* DBDGameInstance = static_cast<UDBDGameInstance*>(GameInstance);

    ADBDPlayerControllerBase* LocalPlayerController = DBDGameInstance->GetLocalDBDPlayerController();

    if (LocalPlayerController == nullptr)
    {
        return;
    }

    if (LocalPlayerController->IsPendingKill() == true || LocalPlayerController->bActorIsBeingDestroyed == true)
    {
        return;
    }

    if (LocalPlayerController->IsPendingKill() == false)
    {
        LocalPlayerController->Client_GameEnded();
    }
}

void ADBDGameState::Multicast_SetGameLevelLoaded_Implementation()
{
    if (this->_gameLevelLoaded)
        return;

    this->_gameLevelLoaded = true;

    this->SetupGameLoaded();
}

void ADBDGameState::Multicast_SetKillerGoalPoints_Implementation(FUniqueNetIdRepl playerId, int32_t killerGoals)
{
    if (GetLocalRole() == ROLE_Authority) return;

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GetGameInstance());
    if (!DBDGameInstance) return;

    UDBDPersistentData* PersistentData = DBDGameInstance->_persistentData;
    if (PersistentData)
    {
        FCachedPlayerScoreData* ScoreCache = PersistentData->GetPlayerScoreCache(playerId);

        if (ScoreCache)
        {
            ScoreCache->KillerGoalPoints = killerGoals;
        }
    }
}

void ADBDGameState::Multicast_SetServerLeftGame_Implementation(bool hasServerLeft)
{
    this->SetServerLeftGame(hasServerLeft);
}

void ADBDGameState::Multicast_UpdateCharacterFromGamePreset_Implementation(ADBDPlayerState_Menu* playerState_Menu, FGamePresetData* gamePresetData)
{
    UGameInstance* GameInstance = this->GetGameInstance();

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    UDBDPersistentData*  = DBDGameInstance->_persistentData;

    PersistentData->ApplyGamePresetData(gamePresetData);

    this->UpdateCharactersFromGamePreset(gamePresetData);

}

void ADBDGameState::OnBeforeLevelStarts()
{
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GetGameInstance());

    if (IsValid(DBDGameInstance))
    {
        ADBDPlayerController* DBDPlayerController = Cast<ADBDPlayerController>(DBDGameInstance->GetFirstLocalPlayerController());

        if (IsValid(DBDPlayerController))
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(DBDPlayerController->PlayerState);

            if (IsValid(DBDPlayerState))
            {
            }
        }
    }

    if (FSlateApplication::IsInitialized())
    {
        FSlateApplication& SlateApp = FSlateApplication::Get();

        SlateApp.ClearAllUserFocus(EFocusCause::SetDirectly);
        SlateApp.SetUserFocusToGameViewport(0, EFocusCause::SetDirectly);
    }
}

void ADBDGameState::OnFindFriendSessionComplete(int32_t LocalUserNum, uint8_t bWasSuccessful, const FOnlineSessionSearchResult* SearchResult)
{
    this->ClearOnFindFriendSessionCompleteDelegate();

    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;

    if (bWasSuccessful != false && SearchResult->Session.OwningUserId.Get() != nullptr)
    {
        FOnlineSessionInfo* SessionInfo = SearchResult->Session.SessionInfo.Get();

        if (SessionInfo != nullptr && SessionInfo->IsValid() != false)
        {
            const TCHAR* OwningUserNameStr;

            if (SearchResult->Session.OwningUserName.Len() == 0)
            {
                OwningUserNameStr = TEXT("");
            }
            else
            {
                OwningUserNameStr = *SearchResult->Session.OwningUserName;
            }

            FString JoinLobbyLog = FString::Printf(
                TEXT("JoiningLobbySession %s PCon : %d JInProg : %d JVPres : %d Advert : %d"),
                OwningUserNameStr,
                SearchResult->Session.NumOpenPublicConnections,
                SearchResult->Session.SessionSettings.bAllowJoinInProgress,
                SearchResult->Session.SessionSettings.bAllowJoinViaPresence,
                SearchResult->Session.SessionSettings.bShouldAdvertise
            );

            FString EventFailCheck = TEXT("SWF_JoinServerFail_Check_szni");

             AddAttributes(AnalyticsAttributes, EventFailCheck, JoinLobbyLog);

            UE_LOG(GameFlow, Log, TEXT("SWF_JoinServerFail_Check_szni %s"), *JoinLobbyLog);
        }
    }

    FString EventName = TEXT("SurviveWithFriend");

     UBHVRAnalytics::RecordEvent(EventName, AnalyticsAttributes);

    UWorld* World = this->GetWorld();

    if (World != nullptr)
    {
        UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(World->GetGameInstance());

        if (GameInstance != nullptr && GameInstance->IsA(UDBDGameInstance::StaticClass()) != false && IsValid(GameInstance) != false)
        {
            ADBDPlayerState* LocalPlayerState = GameInstance->GetLocalPlayerState();

            if (LocalPlayerState != nullptr)
            {
                LocalPlayerState->Server_KillerServerJoined(false);
            }
        }
    }
}

void ADBDGameState::OnJoinSessionComplete(class FName sessionName, enum EOnJoinSessionCompleteResult::Type result)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetWorld()->GetGameInstance());

    if (GameInstance != nullptr)
    {
        this->ClearOnLobbySessionFoundDelegate();

        this->ClearOnJoinSessionCompleteDelegate();

        this->ClearOnJoinSessionErrorDelegate();

        this->ClearOnJoinSessionLogDelegate();

        UGameFlowContextSystem* ContextSystem = GameInstance->_contextSystem;
        if (ContextSystem != nullptr)
        {
            UOnlineSystemHandler* OnlineSystemHandler = ContextSystem->m_OnlineSystemHandler;
            if (OnlineSystemHandler != nullptr)
            {
                OnlineSystemHandler->OnJoinSessionsCompleteDelegate.Remove(this->_onJoinSessionsCompleteDelegateHandle);
            }
        }

        if (result == EOnJoinSessionCompleteResult::Success)
        {
            IOnlinePresencePlugin* OnlinePresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence"));
            if (OnlinePresenceModule->IsConnected())
            {
                TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = OnlinePresenceModule->GetMatchmaking();

                FOnlineSession SearchResult = MatchmakingSubsystem->GetNamedSession();

                UOnlineSystemHandler* GameInstanceOnlineHandler = GameInstance->GetOnlineSystemHandler();
                if (GameInstanceOnlineHandler != nullptr)
                {
                    GameInstanceOnlineHandler->SetJoinParamsFromSession(SearchResult);

                    GameInstanceOnlineHandler->OnJoinSessionComplete(sessionName, EOnJoinSessionCompleteResult::Success);
                }
            }
        }
        else
        {
            IOnlinePresencePlugin* OnlinePresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence"));
            if (OnlinePresenceModule->IsConnected())
            {
                TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = OnlinePresenceModule->GetMatchmaking();

                FString BaseErrorStr = FString(TEXT("SWF_KillerServerJoinedFailed_i"));
                FString ErrorIdStr = FString(TEXT("SWF_KillerServerJoinedFailed_Id_szni"));
                FString SessionExistsStr = FString(TEXT("Failed_SessionAlreadyExists"));
                FString EventNameStr = FString(TEXT("SurviveWithFriend"));

                UBHVRAnalytics::RecordEvent(EventNameStr, BaseErrorStr, this->_serverJoiningData.Settings);

                this->AddOnFindFriendSessionCompleteDelegate();

                bool bSessionExists = MatchmakingSubsystem->HasSession(0, this->_serverJoiningData.SessionId);

                if (bSessionExists == false)
                {
                    FOnlineSession EmptySearchResult;

                    this->OnFindFriendSessionComplete(0, false, EmptySearchResult);
                }
            }
        }
    }
}

void ADBDGameState::OnJoinSessionError(FString* joinError)
{
    if (joinError == nullptr)
    {
        return;
    }

    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;

    FString AttributeName = FString(TEXT("SWF_JoinServer_Failed_szni"));

    UBHVRAnalytics::AddAttributes(AnalyticsAttributes, AttributeName, *joinError);

    FString EventName = FString(TEXT("SurviveWithFriend"));

    UBHVRAnalytics::RecordEvent(EventName, AnalyticsAttributes);

    const TCHAR* LogData = TEXT("");
    if (joinError->Len() == 0)
    {
        LogData = TEXT("");
    }
    else
    {
        LogData = **joinError;
    }

    UE_LOG(LogGameFlow, Log, TEXT("SWF_JoinServer_Failed %s"), LogData);

}

void ADBDGameState::OnLobbySessionFound(uint8_t bWasSuccessful)
{
    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;

    FString JoinServerAttribute = TEXT("SWF_JoinServer_LobbySessionFound_ini");

    UBHVRAnalytics::AddAttributes(AnalyticsAttributes, JoinServerAttribute, bWasSuccessful);

    FString EventName = TEXT("SurviveWithFriend");

    UBHVRAnalytics::RecordEvent(EventName, AnalyticsAttributes);

    if (GameFlow.Verbosity >= ELogVerbosity::Log)
    {
        UE_LOG(LogGameFlow, Log, TEXT("LobbySessionFound %d"), SuccessfulInt);
    }
}

void ADBDGameState::OnLobbySessionLog(FString* joinLog)
{
    if (joinLog == nullptr)
    {
        return;
    }

    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;

    AddAttributes(AnalyticsAttributes, FString(TEXT("SWF_JoinServer_Log_szni")), *joinLog);

    UBHVRAnalytics::RecordEvent(FString(TEXT("SurviveWithFriend")), AnalyticsAttributes);

    UE_LOG(LogGameFlow, Log, TEXT("JoinServer_Log %s"), **joinLog);

}

void ADBDGameState::OnRep_ActivatedGeneratorCount(int32_t oldValue)
{
    if (oldValue == this->_activatedGeneratorCount)
    {
        return;
    }

    this->OnActivatedGeneratorCountChanged.Broadcast(this->_activatedGeneratorCount);

    this->OnActivatedGeneratorCountChangedDynamic.Broadcast(this->_activatedGeneratorCount);
}

void ADBDGameState::OnRep_EscapeDoorActivated(uint8_t oldValue)
{
    if (oldValue == false && this->_escapeDoorActivated != oldValue)
    {
        this->OnEscapeDoorActivated.Broadcast();

        this->OnEscapeDoorActivatedHud.Broadcast();
    }
}

void ADBDGameState::OnRep_GamePresetData()
{
    UWorld* World = this->GetWorld();

    if (World == nullptr)
    {
        return;
    }

    UGameInstance* BaseGameInstance = World->GetGameInstance();

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(BaseGameInstance);

    if (IsValid(GameInstance) == false)
    {
        return;
    }

    UDBDPersistentData* PersistentData = GameInstance->PersistentData;

    UDBDPersistentData::ApplyGamePresetData(PersistentData, &this->_gamePresetData);

    this->_gameDataUpdatedDelegate.Broadcast(this);
}

void ADBDGameState::OnRep_HatchOpened(uint8_t oldValue)
{
    this->OnHatchOpened.Broadcast(this->_isHatchOpen);
}

void ADBDGameState::OnRep_OnLevelLoaded(uint8_t oldValue)
{
    if (oldValue == false && this->_gameLevelLoaded == true)
    {
        this->SetupGameLoaded();
    }
}

void ADBDGameState::OnRep_OnLevelReadyToPlay(uint8_t oldValue)
{
    this->OnLevelReadyToPlay.Broadcast();

    this->OnBeforeLevelStarts();
}

void ADBDGameState::OnRep_ServerJoiningData()
{
    EServerJoiningDataType Step = this->_serverJoiningData.Step;

    if (Step == KillerServerFound)
        this->KillerServerFound(&this->_serverJoiningData);

    if (Step == TravelToKiller)
        this->TravelToKillerServer();
}

void ADBDGameState::OnRep_SessionId(FGuid oldValue)
{
    UDBDAnalytics::_sessionId = this->_sessionId;
}

void ADBDGameState::OnRep_SurvivorLeft(int32_t oldValue)
{
    this->OnSurvivorsLeftChanged.Broadcast(this->_survivorLeft);
}

FDelegateHandle ADBDGameState::RegisterGameDataListener(const TBaseDelegate<void, ADBDGameState*>& delegate)
{
    return this->_gameDataUpdatedDelegate.Add(delegate);
}

void ADBDGameState::RemoveHeartbeatEmitter(AActor* toRemove)
{
    this->_heartbeatEmitters.Remove(toRemove);
}

void ADBDGameState::RemoveTrap(AInteractable* toRemove)
{
    this->_traps.Remove(toRemove);
}

void ADBDGameState::ResetGameLevelLoaded()
{
    this->_gameLevelLoaded = false;
    this->_levelOfferings.OfferingReady = false;
    this->_lightingGenerated = false;
}

void ADBDGameState::Server_UpdateGameRole()
{
    if (this->Role != ROLE_Authority)
    {
        return;
    }

    TArray<FString> UniquePlayerStrings;

    for (APlayerState* PlayerState : this->PlayerArray)
    {
        if (PlayerState != nullptr)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

            if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
            {
                if (DBDPlayerState->GameRole == VE_Slasher)
                {
                    FString PlayerString = DBDPlayerState->PlayerName;

                    if (UniquePlayerStrings.Contains(PlayerString) == false)
                    {
                        UniquePlayerStrings.Add(PlayerString);
                    }
                }
            }
        }
    }

    if (UniquePlayerStrings.Num() == 1)
    {
        this->_playerDistributionReady = true;
    }
    else
    {
        this->_playerDistributionReady = false;
    }
}

void ADBDGameState::SetBuiltLevelData(const FName& themeName, const FName& themeWeather, const FString& mapName, int32_t tileCount, const TArray<FDependency>& levelDependencies)
{
    if (this->Role != ROLE_Authority)
    {
        return;
    }

    this->_builtLevelData.ThemeName = themeName;
    this->_builtLevelData.ThemeWeather = themeWeather;
    this->_builtLevelData.MapName = mapName;
    this->_builtLevelData.TileCount = tileCount;
    this->_builtLevelData.Dependencies = levelDependencies;

    this->Multicast_SetBuiltLevelData(themeName, themeWeather, mapName, tileCount, levelDependencies);
}

void ADBDGameState::SetGameLevelLoaded()
{
    if (this->Role == ROLE_Authority)
    {
        this->_gameLevelLoaded = true;

        this->SetupGameLoaded();

        this->Multicast_SetGameLevelLoaded();

        for (APlayerState* PlayerState : this->PlayerArray)
        {
            if (PlayerState != nullptr)
            {
                ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

                if (DBDPlayerState != nullptr)
                {
                    if (DBDPlayerState->GameRole == VE_Observer)
                    {
                        DBDPlayerState->AuthoritySetInParadise(true);
                    }
                }
            }
        }
    }

    this->SpawnClipManager();
}

void ADBDGameState::SetGameSelectedOffering(const TArray<FSelectedOffering>& offerings)
{
    if (this->Role == ROLE_Authority)
    {
        this->_levelOfferings.OfferingReady = true;
        this->_levelOfferings.Offerings = offerings;
    }
}

void ADBDGameState::SetGameType(EGameType type)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(GetWorld()->OwningGameInstance);

    if (!IsValid(GameInstance))
    {
        return;
    }

    UDBDPersistentData* PersistentData = GameInstance->_persistentData;

    if (!IsValid(PersistentData))
    {
        return;
    }

    TSharedPtr<const FUniqueNetId> OwningUserId = nullptr;
    PersistentData->SetGameType(type, OwningUserId);
}

void ADBDGameState::SetServerLeftGame(bool hasServerLeftGame)
{
    this->HasServerLeftTheGame = hasServerLeftGame;

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(GetGameInstance());

    if (!IsValid(GameInstance))
    {
        return;
    }

    GameInstance->_serverLeftGame = hasServerLeftGame;
}

void ADBDGameState::SetupGameLoaded()
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(GetGameInstance());

    if (!IsValid(GameInstance))
    {
        return;
    }

    if (this->_gameHasBeenSetup)
    {
        return;
    }

    this->_gameHasBeenSetup = true;

    UWorld* World = GetWorld();
    if (World != nullptr && World->WorldType != EWorldType::PIE)
    {
        UDBDAnalytics::MarkAsPIE();
    }

    UDBDAnalytics::RecordClientProgress(TEXT("EnteredGame"));
}

void ADBDGameState::SortOfferings()
{
    for (FSelectedOffering& Offering : this->_levelOfferings.Offerings)
    {
        ADBDGameState* GameState = Cast<ADBDGameState>(GetGameInstance()->GetWorld()->GetGameState());
    }

    ADBDGameState* GameState = Cast<ADBDGameState>(GetGameInstance()->GetWorld()->GetGameState());
    this->_levelOfferings.Offerings.Sort(FOfferingSort(GameState));
}

void ADBDGameState::SpawnClipManager()
{
    FActorSpawnParameters SpawnParameters;
    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
    SpawnParameters.Name = FName(TEXT("Clipper"));

    FVector Location(50000.0f, 50000.0f, 50000.0f);
    FRotator Rotation(0.0f, 0.0f, 0.0f);

    this->_clipManager = GetWorld()->SpawnActor<AClipManager>(AClipManager::StaticClass(), Location, Rotation, SpawnParameters);
    this->_clipManager->SetReplicates(true);
    this->_clipManager->bHidden = true;
    this->_clipManager->NetPriority = 0.0001f;
}

void ADBDGameState::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(GetWorld()->OwningGameInstance);

    if (!IsValid(GameInstance))
    {
        return;
    }

    APlayerController* LocalController = GameInstance->GetFirstLocalPlayerController(nullptr);

    if (LocalController == nullptr || !IsValid(LocalController) || LocalController->IsPendingKillPending())
    {
        return;
    }

    if (!this->_lightingGenerated && this->_builtLevelData.ThemeName != NAME_None)
    {
        ADBDPlayerState* LocalPlayerState = GetLocalPlayerState();
        UDBDPlayerData* PlayerData = UDBDPlayerData::GetPlayerData(GameInstance->GetFirstLocalPlayerController(nullptr)->GetPawn());

        if (!IsValid(LocalPlayerState) || !IsValid(PlayerData))
        {
            return;
        }

        if (IsLevelReady())
        {
            this->_lightingGenerated = true;

            if (UE_LOG_ACTIVE(GameFlow, VeryVerbose))
            {
                UE_LOG(LogDBD, Log, TEXT("GameState : Level is ready to play"));
            }

            FAkAudioDevice::Get()->SetState(TEXT("Theme"), *this->_builtLevelData.ThemeName.ToString());
            FAkAudioDevice::Get()->SetState(TEXT("Weather"), *this->_builtLevelData.ThemeWeather.ToString());

            GameInstance->GenerateLighting(this->_builtLevelData.ThemeName);

            TArray<AActor*> OutActors;
            UGameplayStatics::GetAllActorsOfClass(GetWorld(), AInteractable::StaticClass(), OutActors);

            for (AActor* Actor : OutActors)
            {
                AInteractable* Interactable = Cast<AInteractable>(Actor);
                if (IsValid(Interactable))
                {
                    Interactable->OnLevelReadyToPlay();
                }
            }
        }
    }
}

void ADBDGameState::TravelToKillerServer()
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(GetWorld()->OwningGameInstance);

    if (!IsValid(GameInstance))
    {
        return;
    }

    this->_travelToKillerServer = true;
    SetGameType(EGameType::Online);

    UOnlineSystemHandler* OnlineHandler = GameInstance->GetOnlineSystemHandler();
    OnlineHandler->TravelToSession(NAME_GameSession);
}

void ADBDGameState::ClearOnJoinSessionErrorDelegate()
{
    const FName PresenceModuleName = FName("OnlinePresence");

    IOnlinePresencePlugin* LoadedModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(PresenceModuleName);

    bool bIsModuleReady = LoadedModule->IsConnected();

    if (bIsModuleReady == true)
    {
        TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = LoadedModule->GetMatchmaking();

        MatchmakingSubsystem->ClearOnJoinSessionErrorDelegate_Handle(&this->_onOnJoinSessionErrorDelegateHandle);
    }

    this->_onOnJoinSessionErrorDelegateHandle.Reset();
}

void ADBDGameState::UnregisterGameDataListener(FDelegateHandle handle)
{
    this->_gameDataUpdatedDelegate.Remove(handle);
}

void ADBDGameState::UpdateCharacterFromGamePreset(APlayerState* playerState, const FGamePresetData& gamePresetData)
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(playerState);

    if (DBDPlayerState == nullptr)
    {
        return;
    }

    if (gamePresetData._offeringAvailabilities.Num() == 0)
    {
        DBDPlayerState->SetRandomOffering();
    }

    if (gamePresetData._perkAvailabilities.Num() == 0)
    {
        DBDPlayerState->ClearPerks();
    }

    if (gamePresetData._itemAvailabilities.Num() == 0)
    {
        if (gamePresetData._itemAddonAvailabilities.Num() == 0)
        {
            if (DBDPlayerState->GameRole != EPlayerRole::VE_Slasher)
            {
                DBDPlayerState->SetRandomItem();
            }
            else
            {
                DBDPlayerState->SetRandomPower();
            }
        }
    }

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(GetWorld()->OwningGameInstance);

    if (IsValid(GameInstance))
    {
        FPlayerPersistentData* PersistentData = GameInstance->GetPlayerPersistentDataForPlayerState(DBDPlayerState);
        if (PersistentData != nullptr)
        {
            PersistentData->Local_UpdateCharacterDataFromGamePreset(gamePresetData);
        }
    }

    DBDPlayerState->OnRep_PlayerGameState();
}

void ADBDGameState::UpdateCharactersFromGamePreset(const FGamePresetData& gamePresetData)
{
    for (APlayerState* PlayerState : this->PlayerArray)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

        UpdateCharacterFromGamePreset(PlayerState, gamePresetData);
        DBDPlayerState->OnRep_PlayerGameState();
    }
}
