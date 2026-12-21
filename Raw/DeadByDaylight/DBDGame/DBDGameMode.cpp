ADBDGameMode::ADBDGameMode(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	this->StartWithSlasher = true;
	this->EscapeOpened = false;
	this->_currentLevelLoadingStep = ELevelLoadingStep::WaitingForPlayersToBeSpawned;
	this->_debugCurrentCamperIndex = 0;
	this->kGameLevelLoadedMaxTime = 540.0f;
	this->_killerGoalPoints = 0;
	this->_dcCheckNeedsResponse = false;
	this->_networkCheckFailCount = 0;
	this->_networkCheckIndex = 0;
	this->_networkCheckResults = 0;
	this->PlayerStateClass = ADBDPlayerState::StaticClass();
	this->_gameLevelLoadingTimeOutTimer.Reset(this->kGameLevelLoadedMaxTime);
	this->_levelLoadingTimeoutSent = false;
}

void ADBDGameMode::AddToKillerGoalCounter(FName tunableValue, FUniqueNetIdRepl *id, KillerGoalCountStrategy type)
{
    ADBDGameState *DBDGameState = Cast<ADBDGameState>(this->GameState);

    UDBDGameInstance *DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (DBDGameInstance && DBDGameState)
    {
        float TunableFloatValue = UDBDUtilities::GetBadgeTunableValue(tunableValue);

        FUniqueNetIdRepl PlayerIdCopy = *id;

        int32 PointsDelta = (int32)TunableFloatValue;

        UDBDPersistentData *PersistentDataManager = DBDGameInstance->_persistentData;

        FCachedPlayerScoreData *ScoreData = PersistentDataManager->GetPlayerScoreCache(PlayerIdCopy);

        if (ScoreData)
        {
            if (type == KillerGoalCountStrategy::Set)
            {
                PointsDelta -= ScoreData->KillerGoalPoints;
            }

            ScoreData->KillerGoalPoints += PointsDelta;

            DBDGameState->Multicast_SetKillerGoalPoints(PlayerIdCopy, ScoreData->KillerGoalPoints);

            this->_killerGoalPoints += PointsDelta;
        }
    }
}

bool ADBDGameMode::CanSpectate_Implementation(APlayerController *Viewer, APlayerState *ViewTarget)
{
    ADBDPlayerController *DbDViewerController = Cast<ADBDPlayerController>(Viewer);
    ADBDPlayerState *DbDViewTargetState = Cast<ADBDPlayerState>(ViewTarget);

    if (DbDViewerController == nullptr || DbDViewTargetState == nullptr)
    {
        return Super::CanSpectate_Implementation(Viewer, ViewTarget);
    }

    ADBDPlayerState *DbDViewerState = Cast<ADBDPlayerState>(Viewer->PlayerState);

    if (DbDViewerState)
    {
        EPlayerRole ViewerRole = DbDViewerState->GameRole;
        if (ViewerRole == VE_Slasher)
        {
            return false;
        }

        EPlayerRole TargetRole = DbDViewTargetState->GameRole;

        if (TargetRole == VE_Slasher)
        {
            ADBDPlayerState *ViewerStateCheck = DbDViewerController->GetDBDPlayerState();

            if (ViewerStateCheck)
            {
                EPlayerRole ViewerCheckRole = ViewerStateCheck->GameRole;
                if (ViewerCheckRole != VE_Observer)
                {
                    return false;
                }
            }
            else
            {
                return false;
            }
        }

        if (TargetRole == VE_Observer)
        {
            return false;
        }

        EGameState TargetBlockSpectate = DbDViewTargetState->PlayerData->_playerGameState;
        if (TargetBlockSpectate != VE_Active)
        {
            return false;
        }

        return true;
    }

    return false;
}

void ADBDGameMode::CheckGameEnded()
{
    ADBDGameState *DbdGameState = Cast<ADBDGameState>(this->GameState);

    UDBDGameInstance *DbdGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (DbdGameState == nullptr || DbdGameInstance == nullptr)
    {
        return;
    }

    UWorld *World = GetWorld();

    if (World == nullptr)
    {
        return;
    }

    if (DbdGameState->IsGameEnded)
    {
        return;
    }

    if (World->WorldType == PIE)
    {
        return;
    }

    static IConsoleVariable *CVarIgnoreGameEndConditions = IConsoleManager::Get().FindConsoleVariable(TEXT("IgnoreGameEndConditions"));
    if (CVarIgnoreGameEndConditions && CVarIgnoreGameEndConditions->GetInt() != 0)
    {
        return;
    }

    bool bShouldEndGame = true;
    int32 KillerCount = 0;
    int32 SurvivorCount = 0;

    IOnlinePresencePlugin *PresencePlugin = IOnlinePresencePlugin::Get();

    bool bPluginAvailable = false;
    if (PresencePlugin)
    {
        bPluginAvailable = PresencePlugin->IsConnected();
    }

    if (bPluginAvailable == false)
    {
        bShouldEndGame = true;
    }
    else
    {
        for (APlayerState *PlayerState : DbdGameState->PlayerArray)
        {
            ADBDPlayerState *DbdPlayerState = Cast<ADBDPlayerState>(PlayerState);

            if (DbdPlayerState == nullptr)
            {
                continue;
            }

            TSharedPtr<IMatchmakingPresenceSubsystem> Matchmaking = PresencePlugin->GetMatchmaking();
            bool bPresenceValid = Matchmaking->IsPlayerInSession(DbdPlayerState->SessionName, DbdPlayerState->UniqueId);

            if (bPresenceValid == false)
            {
                continue;
            }

            bool bIsPlayerActive = true;

            uint8 IsDisconnectedFlag = DbdPlayerState->PlayerData->_playerGameState;

            if (IsDisconnectedFlag != VE_Active && this->_currentLevelLoadingStep >= ELevelLoadingSteps::LoadingCompleted)
            {
                bIsPlayerActive = false;
            }

            if (DbdPlayerState->bIsInactive)
            {
                bIsPlayerActive = false;
            }

            if (bIsPlayerActive)
            {
                EPlayerRole PlayerRole = DbdPlayerState->GameRole;

                if (PlayerRole == VE_Camper)
                {
                    SurvivorCount++;

                    bShouldEndGame = false;
                }
                else if (PlayerRole == VE_Slasher)
                {
                    KillerCount++;
                }
            }
        }

        if (KillerCount == 0)
        {
            bShouldEndGame = true;
        }
    }

    if (DbdGameState->Role == ROLE_Authority)
    {
        DbdGameState->_survivorLeft = SurvivorCount;
        DbdGameState->OnSurvivorsLeftChanged.Broadcast(SurvivorCount);
    }

    DbdGameState->IsGameEnded = bShouldEndGame;

    if (bShouldEndGame)
    {
        this->HandleMatchEnded(false);
    }
}

void ADBDGameMode::CheckLoadoutAndThemeStatus(UDBDGameInstance *instance)
{
    ADBDGameState *DbdGameState = Cast<ADBDGameState>(this->GameState);

    if (DbdGameState == nullptr)
    {
        return;
    }

    int32 TotalPlayerArrayNum = DbdGameState->PlayerArray.Num();
    int32 ObserverCount = DbdGameState->GetObserverCount();
    int32 ExpectedPlayerCount = TotalPlayerArrayNum - ObserverCount;

    int32 ReadyPlayerCount = this->GetPlayerReadyCount(instance);

    bool bIsTimerDone = this->GameLevelLoadingTimeOutTimer.IsDone();

    if (!bIsTimerDone && ReadyPlayerCount < ExpectedPlayerCount)
    {
        return;
    }

    this->SetCurrentLoadingStep(ELevelLoadingSteps::WaitingForIntroToBeDone);

    ADBDGameState *CurrentGameState = instance->GetGameState();
    if (CurrentGameState)
    {
        CurrentGameState->SetGameLevelLoaded();
    }

    this->CheckPlayerCountAdjustement(instance);

    this->_matchStartTime = FDateTime::UtcNow();

    this->NetworkCheckFailTimer.Reset(1.0f);

    CurrentGameState = instance->GetGameState();

    if (CurrentGameState && CurrentGameState->Role == ROLE_Authority)
    {
        int32 ActualSurvivors = ExpectedPlayerCount - 1;

        CurrentGameState->SurvivorsLeft = ActualSurvivors;

        CurrentGameState->OnSurvivorsLeftChanged.Broadcast(ActualSurvivors);
    }

    this->SetCurrentLoadingStep(ELevelLoadingSteps::LoadingCompleted);

    CurrentGameState = instance->GetGameState();

    if (CurrentGameState && CurrentGameState->Role == ROLE_Authority)
    {
        CurrentGameState->LevelReadyToPlay = true;

        CurrentGameState->OnLevelReadyToPlay.Broadcast();

        CurrentGameState->OnBeforeLevelStarts();
    }

    this->CheckGameEnded();
}

void ADBDGameMode::CheckMapLoadingStatus(float deltaSeconds)
{
    UGameInstance *GameInstance = this->GetGameInstance();
    UDBDGameInstance *DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    ADBDGameState *DBDGameState = nullptr;
    bool bIsStateValid = false;

    if (DBDGameInstance)
    {
        World *WorldContext = GetWorld();

        if (WorldContext)
        {
            AGameState *RawGameState = WorldContext->GameState;

            if (RawGameState)
            {
                DBDGameState = Cast<ADBDGameState>(RawGameState);
            }
        }

        if (DBDGameState)
        {
            bool bFlagIsSet = DBDGameState->bActorIsBeingDestroyed;

            if (bFlagIsSet == false)
            {
                bIsStateValid = true;
            }
        }
    }

    if (bIsStateValid)
    {
        TWeakObjectPtr<AProceduralLevelBuilder> UnknownWeakPtr = DBDGameInstance->Builder;

        bool bWeakPtrPointsToValidObject = false;
        if (UnknownWeakPtr.IsValid())
        {
            AProceduralLevelBuilder *WeakPtrTarget = UnknownWeakPtr.Get();
            if (WeakPtrTarget)
            {
                if (WeakPtrTarget->_buildingDone)
                {
                    bWeakPtrPointsToValidObject = true;
                }
            }
        }

        if (bWeakPtrPointsToValidObject)
        {
            this->_gameLevelLoadingTimeOutTimer->Update(deltaSeconds);

            if (this->_gameLevelLoadingTimeOutTimer->IsDone() && this->_levelLoadingTimeoutSent == false)
            {
                UBHVRAnalytics::RecordEvent(TEXT("GameLevelLoadingTimeOut"), TArray<FAnalyticsEventAttribute>());

                this->_levelLoadingTimeoutSent = true;
            }

            ELevelLoadingSteps CurrentStep = this->_currentLevelLoadingStep;

            if (CurrentStep == WaitingForPlayersToBeSpawned)
            {
                this->CheckPlayerLoadingStatus(DBDGameInstance);
            }
            else if (CurrentStep == WaitingForLoadoutAndTheme)
            {
                this->CheckLoadoutAndThemeStatus(DBDGameInstance);

                if (this->_currentLevelLoadingStep == LoadingCompleted)
                {
                    this->CheckSurvivorDisconnectBeforeMatchStart();
                }
            }

            return;
        }
    }

    if (DBDGameInstance)
    {
        TWeakObjectPtr<AProceduralLevelBuilder> UnknownWeakPtr = DBDGameInstance->Builder;

        if (UnknownWeakPtr.IsValid())
        {
            AProceduralLevelBuilder *WeakPtrTarget = UnknownWeakPtr.Get();

            bool bIsBuilt = WeakPtrTarget->_buildingDone;

            if (bIsBuilt == false)
            {
                const TCHAR *StatusString = TEXT("");

                if (WeakPtrTarget->_generatedData.GenerationLogs == nullptr)
                {
                    StatusString = TEXT("");
                }
                else
                {
                    StatusString = WeakPtrTarget->_generatedData.GenerationLogs;
                }

                FString LogMessage = FString::Printf(TEXT("LoadingStatus -> WaitingForLevelToBeBuilt %s"), StatusString);

                UDBDAnalytics::Log(LogMessage, TEXT("D:\\Jenkins\\workspace\\DBD_DocCube_Ship\\UnrealEngine\\DeadByDaylight\\Source\\DeadByDaylight\\DBDGame\\DBDGameMode.cpp"), 212);
            }
        }
    }
}

void ADBDGameMode::CheckPlayerCountAdjustement(UDBDGameInstance *instance)
{
    TWeakObjectPtr<AProceduralLevelBuilder> &BuilderWeakPtr = instance->Builder;

    if (BuilderWeakPtr.IsValid())
    {
        ADBDGameState *GameState = instance->GetGameState();

        int32 SurvivorCount = 0;
        int32 KillerCount = 0;

        for (int32 i = 0; i < GameState->PlayerArray.Num(); i++)
        {
            APlayerState *PlayerState = GameState->PlayerArray[i];

            if (PlayerState)
            {
                ADBDPlayerState *DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

                if (DBDPlayerState)
                {
                    EPlayerRole GameRole = DBDPlayerState->GameRole;

                    if (GameRole == VE_Slasher)
                    {
                        KillerCount++;
                    }
                    else if (GameRole == VE_Camper)
                    {
                        SurvivorCount++;
                    }
                }
            }
        }

        int32 CurrentPlayerCount = KillerCount + SurvivorCount;

        UDBDOersistentData *PersistentData = instance->_persistentData;

        int32 StoredPlayerCount = PersistentData->_gamePersistentData.PlayerCount;

        if (CurrentPlayerCount < StoredPlayerCount)
        {
            AProceduralLevelBuilder *Builder = BuilderWeakPtr.Get();

            Builder->AdjustGeneratorCount(CurrentPlayerCount);

            StoredPlayerCount = CurrentPlayerCount;

            this->UpdateGeneratorNeeded();

            ADBDGameState *CurrentGameState = UDBDGameInstance::GetGameState(instance);

            if (CurrentGameState->Role == ROLE_Authority)
            {
                int32 ActivatedGenCount = CurrentGameState->_activatedGeneratorCount;
                int32 PreviousCount = ActivatedGenCount;

                ActivatedGenCount = 0;

                if (PreviousCount != 0)
                {
                    FOnActivatedGeneratorCountChanged &DelegateRef = CurrentGameState->OnActivatedGeneratorCountChanged;
                    DelegateRef.Broadcast(0);

                    FActivatedGeneratorCountChangedDynamicEvent &OnGenCountChangedDynamic = CurrentGameState->OnActivatedGeneratorCountChangedDynamic;
                    OnGenCountChangedDynamic.Broadcast(0);
                }
            }
        }

        UWorld *World = this->GetWorld();

        if (World)
        {
            for (TActorIterator<AInteractable> It(World); It; ++It)
            {
                AInteractable *Interactable = *It;

                if (Interactable && Interactable->IsPendingKill() == false)
                {
                    Interactable->ProceduralLevelDependencyItemAdjusted();
                }
            }
        }
    }
}

void ADBDGameMode::CheckPlayerLoadingStatus(UDBDGameInstance *instance)
{
    ADBDGameState *DBDGameState = this->GetGameState<ADBDGameState>();

    if (DBDGameState)
    {
        int32 TotalPlayers = DBDGameState->PlayerArray.Num();
        int32 ObserverCount = DBDGameState->GetObserverCount();
        int32 ExpectedPlayers = TotalPlayers - ObserverCount;

        int32 ReadyPlayers = this->GetPlayerReadyCount(instance);

        bool bTimerDone = this->_gameLevelLoadingTimeOutTimer->IsDone();

        if (!bTimerDone && ReadyPlayers < ExpectedPlayers)
        {
            return;
        }
    }

    FName ThemeName = FName("Default");

    FName ThemeWeather = FName("DefaultWeather");

    FString MapNameData;
    int32 TileCount = 0;
    TArray<FDependency> LevelDependencies;

    TWeakObjectPtr<AProceduralLevelBuilder> &WeakBuilder = instance->Builder;

    if (WeakBuilder.IsValid())
    {
        AProceduralLevelBuilder *Builder = WeakBuilder.Get();

        UMapData *ThemeInfo = Builder->_mapData;
        if (ThemeInfo)
        {
            ThemeName = ThemeInfo->ThemeName;
            ThemeWeather = ThemeInfo->ThemeWeather;
        }

        MapNameData = Builder->_generatedData.UsedPaperTileMap;

        TileCount = Builder->_tileSpawnCount;

        TArray<FDependency> BuilderDependencies = Builder->_generatedData.LevelDependencies;

        if (BuilderDependencies != LevelDependencies)
        {
            LevelDependencies = BuilderDependencies;
        }
    }

    ADBDGameState *TargetGameState = Cast<ADBDGameState>(instance->GetGameState());

    if (TargetGameState)
    {
        if (TargetGameState->Role == ROLE_Authority)
        {
            FBuiltLevelData &BuiltData = TargetGameState->_builtLevelData;

            BuiltData.ThemeName = ThemeName;
            BuiltData.ThemeWeather = ThemeWeather;
            BuiltData.MapName = MapNameData;
            BuiltData.TileCount = TileCount;
            BuiltData.Dependencies = LevelDependencies;

            TargetGameState->Multicast_SetBuiltLevelData(ThemeName, ThemeWeather, MapNameData, TileCount, LevelDependencies);
        }
    }

    ADBDGameState *FinalGameState = Cast<ADBDGameState>(instance->GetGameState());

    if (FinalGameState)
    {
        if (FinalGameState->Role == ROLE_Authority)
        {
            FAllPlayerLoadedEvent &AllPlayersLoadedDelegate = FinalGameState->AuthorityOnAllPlayerLoaded;

            if (AllPlayersLoadedDelegate->IsBound())
            {
                AllPlayersLoadedDelegate->Broadcast();
            }
        }
    }

    this->SetCurrentLoadingStep(ELevelLoadingSteps::WaitingForLoadoutAndTheme);

    this->CreatePlayersLoadout();
}

void ADBDGameMode::CheckSurvivorDisconnectBeforeMatchStart()
{
    UDBDGameInstance *DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (DBDGameInstance == nullptr)
    {
        return;
    }

    UDBDPersistentData *PersistentData = DBDGameInstance->_persistentData;

    if (PersistentData == nullptr)
    {
        return;
    }

    TMap<FString, FCachedPlayerScoreData> &CachedPlayerMap = PersistentData->_cachedPlayerScoreMap;

    for (auto It = CachedPlayerMap.CreateIterator(); It; ++It)
    {
        FString CachedPlayerIdString = It.Key();

        FUniqueNetIdRepl CachedNetId;
        CachedNetId.SetUniqueNetId(MakeShareable(new FUniqueNetIdString(CachedPlayerIdString)));

        bool bIsPlayerFoundInMatch = false;

        UWorld *World = this->GetWorld();

        if (World)
        {
            AGameState *GameState = World->GetGameState();

            if (GameState)
            {
                for (int32 i = 0; i < GameState->PlayerArray.Num(); i++)
                {
                    APlayerState *CurrentPlayerState = GameState->PlayerArray[i];

                    if (CurrentPlayerState)
                    {
                        if (CurrentPlayerState->UniqueId == CachedNetId)
                        {
                            bIsPlayerFoundInMatch = true;
                            break;
                        }
                    }
                }
            }
        }

        if (bIsPlayerFoundInMatch == false)
        {
            FName ScoreTypeId = FName(TEXT("Killer_ObjectivePoints_SurvivorDisconnectBeforeMatchStart"));

            this->AddToKillerGoalCounter(ScoreTypeId, CachedNetId, 1);
        }
    }

    if (CachedPlayerMap.Num() > 0)
    {
        CachedPlayerMap.CompactStable();
    }
}

AActor *ADBDGameMode::ChoosePlayerStart_Implementation(AController *Player)
{
    APlayerStart *AssignedStart = this->GetAssignedSpawnPoint(Player);

    if (AssignedStart && AssignedStart->IsPendingKill() == false)
    {
        return AssignedStart;
    }

    if (this->_proceduralMode)
    {
        APlayerStart *KillerSpawn = this->GetKillerSpawnPoint();

        ADBDPlayerState *DBDPlayerState = Cast<ADBDPlayerState>(Player->PlayerState);

        UDBDGameInstance *DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (DBDPlayerState && DBDGameInstance && KillerSpawn && KillerSpawn->IsPendingKill() == false)
        {
            EPlayerRole GameRole = DBDPlayerState->GameRole;

            if (GameRole == VE_Slasher)
            {
                return KillerSpawn;
            }
            else if (GameRole == VE_Observer)
            {
                return this->GetObserverSpawnPoint();
            }
            else
            {
                bool bHasShroudOffering = DBDGameInstance->HasOfferingOfType(FarKiller);

                if (bHasShroudOffering)
                {
                    return this->GetAvailableStartPoint();
                }
                else
                {
                    bool bHasFarOffering = DBDGameInstance->HasOfferingOfType(FarKiller, DBDPlayerState->PlayerId);

                    if (bHasFarOffering)
                    {
                        return this->GetFurthestAvailableStartPoint(KillerSpawn);
                    }
                    else
                    {
                        return this->GetClosestAvailableStartPoint(KillerSpawn);
                    }
                }
            }
        }

        return nullptr;
    }
    else
    {
        for (TActorIterator<APlayerStart> It(this->GetWorld()); It; ++It)
        {
            APlayerStart *CurrentStart = *It;

            if (this->IsSpawnpointAllowed(CurrentStart, Player))
            {
                return CurrentStart;
            }
        }

        return nullptr;
    }
}

void ADBDGameMode::ClearKillerGoalPoints()
{
    this->_killerGoalPoints = 0;
}

void ADBDGameMode::CompleteEscapeRequirements()
{
    AGameState* CurrentGameState = this->GameState;

    if (CurrentGameState == nullptr)
    {
        return;
    }

    ADBDGameState* DBDGameState = Cast<ADBDGameState>(CurrentGameState);

    if (DBDGameState == nullptr)
    {
        return;
    }

    if (IsValid(DBDGameState) == false)
    {
        return;
    }

    if (DBDGameState->IsActorBeingDestroyed())
    {
        return;
    }

    DBDGameState->Authority_SignalEscapeDoorActivated();
}

void ADBDGameMode::CreatePlayersLoadout()
{
    UWorld* World = this->GetWorld();

    for (FConstControllerIterator Iterator = World->GetControllerIterator(); Iterator; ++Iterator)
    {
        AController* Controller = Iterator->Get();

        if (Controller == nullptr)
        {
            continue;
        }

        APawn* ControlledPawn = Controller->GetPawn();

        ADBDPlayer* DBDPlayer = Cast<ADBDPlayer>(ControlledPawn);

        if (DBDPlayer == nullptr)
        {
            continue;
        }

        if (IsValid(DBDPlayer) == false)
        {
            continue;
        }

        if (DBDPlayer->IsActorBeingDestroyed())
        {
            continue;
        }

        bool bShouldCreate = DBDPlayer->IsValidImpl();

        if (bShouldCreate)
        {
            DBDPlayer->AuthorityHandleLoadoutOnSpawn();
        }
    }
}

APlayerStart* ADBDGameMode::CreatePlayerStart(const USceneComponent* spawnPoint, FName tag)
{
    FActorSpawnParameters SpawnParameters;
    SpawnParameters.Instigator = this->Instigator;

    SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

    FRotator Rotation = spawnPoint->GetComponentRotation();

    FVector Location = spawnPoint->GetComponentLocation() + (FVector::UpVector * 100.0f);

    UWorld* World = this->GetWorld();

    class ADBDPlayerStart* NewPlayerStart = nullptr;

    if (World)
    {
        NewPlayerStart = World->SpawnActor<ADBDPlayerStart>(ADBDPlayerStart::StaticClass(), Location, Rotation, SpawnParameters);
    }

    if (NewPlayerStart)
    {
        NewPlayerStart->PlayerStartTag = tag;

        NewPlayerStart->UsageCount = 0;
    }

    return NewPlayerStart;
}

void ADBDGameMode::Escaped(class APlayerState* EscapedPlayer)
{
    if (EscapedPlayer)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(EscapedPlayer);

        if (DBDPlayerState)
        {
            if (IsValid(DBDPlayerState) && DBDPlayerState->IsActorBeingDestroyed() == false)
            {
                DBDPlayerState->AuthoritySetInParadise(false);
            }
        }
    }

    this->CheckGameEnded();
}

APlayerStart* ADBDGameMode::GetAssignedSpawnPoint(AController* NewPlayer) const
{
    TArray<APlayerStart*> SurvivorSpawnPoints;
    const_cast<ADBDGameMode*>(this)->GetSurvivorSpawnPoints(SurvivorSpawnPoints);

    for (int32 i = 0; i < SurvivorSpawnPoints.Num(); ++i)
    {
        class APlayerStart* SpawnPoint = SurvivorSpawnPoints[i];

        if (SpawnPoint == nullptr)
        {
            continue;
        }

        class ADBDPlayerStart* DBDSpawnPoint = Cast<ADBDPlayerStart>(SpawnPoint);

        if (DBDSpawnPoint == nullptr)
        {
            continue;
        }

        int32 NewPlayerId = NewPlayer->PlayerState->PlayerId;

        int32 AssignedId = DBDSpawnPoint->AssociatedPlayerId;

        if (AssignedId == NewPlayerId)
        {
            return SpawnPoint;
        }
    }

    return nullptr;
}

APlayerStart* ADBDGameMode::GetAvailableStartPoint() const
{
    TArray<APlayerStart*> SurvivorSpawnPoints;

    const_cast<ADBDGameMode*>(this)->GetSurvivorSpawnPoints(SurvivorSpawnPoints);

    for (int32 i = 0; i < SurvivorSpawnPoints.Num(); ++i)
    {
        class APlayerStart* CandidateStart = SurvivorSpawnPoints[i];

        if (CandidateStart == nullptr)
        {
            continue;
        }

        class ADBDPlayerStart* DBDStart = Cast<ADBDPlayerStart>(CandidateStart);

        if (DBDStart == nullptr)
        {
            continue;
        }

        int32 AssignedPlayerId = DBDStart->AssociatedPlayerId;

        if (AssignedPlayerId == -1)
        {
            return CandidateStart;
        }
    }

    if (SurvivorSpawnPoints.Num() > 0)
    {
        return SurvivorSpawnPoints[0];
    }

    return nullptr;
}

APlayerStart* ADBDGameMode::GetClosestAvailableStartPoint(APlayerStart* spawnPoint) const
{
    float MinDistanceSquared = FLT_MAX;

    class APlayerStart* ClosestStartPoint = nullptr;

    TArray<APlayerStart*> SurvivorSpawnPoints;

    const_cast<ADBDGameMode*>(this)->GetSurvivorSpawnPoints(SurvivorSpawnPoints);

    FVector GoalLocation = FVector::ZeroVector;

    if (spawnPoint)
    {
        USceneComponent* GoalRoot = spawnPoint->GetRootComponent();
        if (GoalRoot)
        {
            GoalLocation = GoalRoot->GetComponentLocation();
        }
    }

    for (int32 i = 0; i < SurvivorSpawnPoints.Num(); ++i)
    {
        class APlayerStart* CandidatePoint = SurvivorSpawnPoints[i];

        if (CandidatePoint == nullptr)
        {
            continue;
        }

        class ADBDPlayerStart* DBDCandidate = Cast<ADBDPlayerStart>(CandidatePoint);

        if (DBDCandidate == nullptr)
        {
            continue;
        }

        int32 AssignedID = DBDCandidate->AssociatedPlayerId;

        if (AssignedID != -1)
        {
            continue;
        }

        FVector CandidateLocation = FVector::ZeroVector;
        USceneComponent* CandidateRoot = DBDCandidate->GetRootComponent();

        if (CandidateRoot)
        {
            CandidateLocation = CandidateRoot->GetComponentLocation();
        }

        float CurrentDistanceSquared = FVector::DistSquared(GoalLocation, CandidateLocation);

        if (CurrentDistanceSquared < MinDistanceSquared)
        {
            MinDistanceSquared = CurrentDistanceSquared;
            ClosestStartPoint = CandidatePoint;
        }
    }

    return ClosestStartPoint;
}

UClass* ADBDGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
    UGameInstance* GameInstance = GetGameInstance();
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);
    ADBDPlayerControllerBase* CastedController = Cast<ADBDPlayerControllerBase>(InController);

    if (CastedController == nullptr || DBDGameInstance == nullptr)
    {
        bool bShouldLog = false;

        if (bShouldLog)
        {
            UE_LOG(LogTemp, Warning, TEXT("GetDefaultPawnClassForController called with null controller, or non ADBDPlayer"));
        }
        return nullptr;
    }

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(InController->PlayerState);

    if (DBDPlayerState && DBDPlayerState->GameRole == VE_Camper)
    {
        int32 CamperIndex = CastedController->GetCamperIndex();

        UClass* CamperClass = DBDGameInstance->GetGameCharacterSynchronous(CamperIndex);

        if (IsValid(CamperClass))
        {
            return CamperClass;
        }

        int32 RandomCamperIndex = DBDGameInstance->GetRandomCamperIndex();
        return DBDGameInstance->GetGameCharacterSynchronous(RandomCamperIndex);
    }

    ADBDPlayerState* ControllerDBDState = CastedController->GetDBDPlayerState();

    if (ControllerDBDState && ControllerDBDState->GameRole == VE_Observer)
    {
        return DBDGameInstance->GetGameCharacterSynchronous(-1);
    }

    int32 SlasherIndex = InController->GetSlasherIndex();

    UWorld* World = this->GetWorld();

    if (World->WorldType == PIE && SlasherIndex == -1)
    {
        SlasherIndex = 0x10000000;
    }

    UClass* SlasherClass = DBDGameInstance->GetGameCharacterSynchronous(SlasherIndex);

    if (IsValid(SlasherClass))
    {
        return SlasherClass;
    }

    int32 RandomSlasherIndex = DBDGameInstance->GetRandomSlasherIndex();
    return DBDGameInstance->GetGameCharacterSynchronous(RandomSlasherIndex);
}

FTimespan ADBDGameMode::GetElapsedMatchTime() const
{
    FDateTime CurrentTime = FDateTime::UtcNow();

    FDateTime StartTime = this->_matchStartTime;

    FTimespan ElapsedTime = CurrentTime - StartTime;

    return ElapsedTime;
}

APlayerStart* ADBDGameMode::GetFurthestAvailableStartPoint(class APlayerStart* spawnPoint) const
{
    float MaxDistanceSquared = -1.0f;

    class APlayerStart* FurthestStartPoint = nullptr;

    TArray<APlayerStart*> SurvivorSpawnPoints;

    const_cast<ADBDGameMode*>(this)->GetSurvivorSpawnPoints(SurvivorSpawnPoints);

    FVector OriginLocation = FVector::ZeroVector;

    if (spawnPoint)
    {
        USceneComponent* OriginRoot = spawnPoint->GetRootComponent();
        if (OriginRoot)
        {
            OriginLocation = OriginRoot->GetComponentLocation();
        }
    }

    for (int32 i = 0; i < SurvivorSpawnPoints.Num(); ++i)
    {
        class APlayerStart* CandidatePoint = SurvivorSpawnPoints[i];

        if (CandidatePoint == nullptr)
        {
            continue;
        }

        class ADBDPlayerStart* DBDCandidate = Cast<ADBDPlayerStart>(CandidatePoint);

        if (DBDCandidate == nullptr)
        {
            continue;
        }

        int32 AssignedID = DBDCandidate->AssociatedPlayerId;

        if (AssignedID != -1)
        {
            continue;
        }

        FVector CandidateLocation = FVector::ZeroVector;
        USceneComponent* CandidateRoot = DBDCandidate->GetRootComponent();

        if (CandidateRoot)
        {
            CandidateLocation = CandidateRoot->GetComponentLocation();
        }

        float CurrentDistanceSquared = FVector::DistSquared(OriginLocation, CandidateLocation);

        if (CurrentDistanceSquared > MaxDistanceSquared)
        {
            MaxDistanceSquared = CurrentDistanceSquared;
            FurthestStartPoint = CandidatePoint;
        }
    }

    return FurthestStartPoint;
}

int32_t ADBDGameMode::GetKillerGoalPoints()
{
    return this->_killerGoalPoints;
}

APlayerStart* ADBDGameMode::GetKillerSpawnPoint() const
{
    UWorld* World = this->GetWorld();

    for (TActorIterator<APlayerStart> It(World); It; ++It)
    {
        class APlayerStart* SpawnPoint = *It;

        if (IsValid(SpawnPoint) == false)
        {
            continue;
        }

        if (SpawnPoint->IsActorBeingDestroyed())
        {
            continue;
        }

        FName PlayerStartTag = SpawnPoint->PlayerStartTag;

        FString TagString = PlayerStartTag.ToString();
        FString BaseName = TEXT("Slasher");

        if (TagString.StartsWith(BaseName))
        {
            FString Suffix = TagString.RightChop(BaseName.Len());

            if (Suffix.IsNumeric())
            {
                int32 ExtractedNumber = FCString::Atoi(*Suffix);

                int32 CalculatedIndex = ExtractedNumber + 1;

                int32 StoredIndex = SpawnPoint->PlayerStartTag.Number;

                if (CalculatedIndex == StoredIndex)
                {
                    return SpawnPoint;
                }
            }
        }
    }

    return nullptr;
}

APlayerStart* ADBDGameMode::GetObserverSpawnPoint() const
{
    UWorld* World = this->GetWorld();

    for (TActorIterator<APlayerStart> It(World); It; ++It)
    {
        class APlayerStart* SpawnPoint = *It;

        if (IsValid(SpawnPoint) == false)
        {
            continue;
        }

        if (SpawnPoint->IsActorBeingDestroyed())
        {
            continue;
        }

        FName PlayerStartTag = SpawnPoint->PlayerStartTag;

        FString TagString = PlayerStartTag.ToString();
        FString BaseName = TEXT("Observer");

        if (TagString.StartsWith(BaseName))
        {
            FString Suffix = TagString.RightChop(BaseName.Len());

            if (Suffix.IsNumeric())
            {
                int32 ExtractedNumber = FCString::Atoi(*Suffix);

                int32 CalculatedIndex = ExtractedNumber + 1;

                int32 StoredIndex = SpawnPoint->PlayerStartTag.Number;

                if (CalculatedIndex == StoredIndex)
                {
                    return SpawnPoint;
                }
            }
        }
    }

    return nullptr;
}

int32 ADBDGameMode::GetPlayerReadyCount(UDBDGameInstance* instance)
{
    this->_readyDebugString.Empty();

    int32 ReadyCount = 0;

    UWorld* World = this->GetWorld();

    for (FConstControllerIterator Iterator = World->GetControllerIterator(); Iterator; ++Iterator)
    {
        AController* Controller = Iterator->Get();

        if (Controller == nullptr)
        {
            continue;
        }

        FString PlayerStatusKey = TEXT("");

        APawn* ControlledPawn = Controller->GetPawn();
        UDBDPlayerData* PlayerData = UDBDPlayerData::GetPlayerData(ControlledPawn);

        bool bIsPlayerDataValid = false;
        if (PlayerData)
        {
            if (IsValid(PlayerData) && PlayerData->IsActorBeingDestroyed() == false)
            {
                bIsPlayerDataValid = true;
            }
        }

        if (bIsPlayerDataValid == false)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(Controller->PlayerState);

            bool bIsPlayerStateValid = false;
            if (DBDPlayerState)
            {
                if (IsValid(DBDPlayerState) && DBDPlayerState->IsActorBeingDestroyed() == false)
                {
                    bIsPlayerStateValid = true;
                }
            }

            if (bIsPlayerStateValid && DBDPlayerState->GameRole == VE_Observer)
            {
                this->_readyDebugString += TEXT("Observer");
            }
            else
            {
                this->_readyDebugString += TEXT("Invalid Pawn (Check CharacterDB)");
            }
        }

        else
        {
            ELevelLoadingSteps CurrentStep = this->_currentLevelLoadingStep;

            bool bIsReady = false;

            if (CurrentStep == WaitingForPlayersToBeSpawned)
            {
                {
                    UE_LOG(LogLoading, Verbose, TEXT("User: %s %s: %i"),
                        *ControllerExt::GetPlayerName(Controller),
                        *Enum::ToString(this->_currentLevelLoadingStep),
                        PlayerData->_gameLevelLoaded);
                }

                if (PlayerData->_gameLevelLoaded != 0)
                {
                    bIsReady = true;
                }
            }

            else if (CurrentStep == 2)
            {
                {
                    UE_LOG(LogLoading, Verbose, TEXT("User: %s %s: (IsLoadoutSpawned: %i - IsLightSpawned: %i)"),
                        *ControllerExt::GetPlayerName(Controller),
                        *Enum::ToString(this->_currentLevelLoadingStep),
                        UDBDPlayerData::IsLoadoutSpawned(PlayerData),
                        UDBDPlayerData::IsLightSpawned(PlayerData));
                }

                if (UDBDPlayerData::IsLoadoutSpawned(PlayerData) &&
                    UDBDPlayerData::IsLightSpawned(PlayerData))
                {
                    bIsReady = true;
                }
            }

            else if (CurrentStep == WaitingForIntroToBeDone)
            {
                {
                    UE_LOG(LogLoading, Verbose, TEXT("User: %s %s: %i"),
                        *ControllerExt::GetPlayerName(Controller),
                        *Enum::ToString(this->_currentLevelLoadingStep),
                        UDBDPlayerData::IsIntroCompleted(PlayerData));
                }

                if (UDBDPlayerData::IsIntroCompleted(PlayerData))
                {
                    bIsReady = true;
                }
            }

            if (bIsReady)
            {
                ReadyCount = ReadyCount + 1;
                PlayerStatusKey.AppendInt(1);
            }
            else
            {
                PlayerStatusKey.AppendInt(0);
            }
        }

        if (this->_readyDebugString.IsEmpty() == false)
        {
            this->_readyDebugString += TEXT(" | ");
        }

        if (PlayerStatusKey.IsEmpty() == false)
        {
            this->_readyDebugString += PlayerStatusKey;
        }
    }

    int32 TotalPlayers = 0;
    if (this->GameState)
    {
        TotalPlayers = this->GameState->PlayerArray.Num();
    }

    FString StepString = Enum::ToString(this->_currentLevelLoadingStep);

    FString LogMessage = FString::Printf(TEXT("LoadingStatus -> %s current client ready count : %d / %d : %s"),
        *StepString,
        ReadyCount,
        TotalPlayers,
        *this->_readyDebugString);

    UDBDAnalytics::Log(TEXT("LoadingStatus"), TEXT("ReadyState"), LogMessage);

    return ReadyCount;
}

AProceduralLevelBuilder* ADBDGameMode::GetProceduralLevelBuilder()
{
    UGameInstance* GameInstance = this->GetGameInstance();

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    if (DBDGameInstance == nullptr)
    {
        return nullptr;
    }

    if (IsValid(DBDGameInstance) == false)
    {
        return nullptr;
    }

    TWeakObjectPtr<AProceduralLevelBuilder> ProceduralLevelBuilderWeakPtr = DBDGameInstance->Builder;

    UObject* BuilderObject = ProceduralLevelBuilderWeakPtr->Get();

    return static_cast<AProceduralLevelBuilder*>(BuilderObject);
}

TArray<APlayerStart*> ADBDGameMode::GetSurvivorSpawnPoints() const
{
    TArray<APlayerStart*> Result;

    UWorld* World = this->GetWorld();

    for (TActorIterator<APlayerStart> It(World); It; ++It)
    {
        class APlayerStart* SpawnPoint = *It;

        if (IsValid(SpawnPoint) == false)
        {
            continue;
        }

        if (SpawnPoint->IsActorBeingDestroyed())
        {
            continue;
        }

        FName PlayerStartTag = SpawnPoint->PlayerStartTag;

        FString TagString = PlayerStartTag.ToString();
        FString BaseName = TEXT("Camper");
        int32 CalculatedIndex = 0;
        bool bMatchesBaseName = false;

        if (TagString.Equals(BaseName, ESearchCase::IgnoreCase))
        {
            CalculatedIndex = 0;
            bMatchesBaseName = true;
        }

        else if (TagString.StartsWith(BaseName, ESearchCase::IgnoreCase))
        {
            FString Suffix = TagString.RightChop(BaseName.Len());
            if (Suffix.IsNumeric())
            {
                CalculatedIndex = FCString::Atoi(*Suffix) + 1;
                bMatchesBaseName = true;
            }
        }

        if (bMatchesBaseName)
        {
            int32 StoredIndex = SpawnPoint.PlayerStartTag.Number;

            if (CalculatedIndex == StoredIndex)
            {
                Result.Add(SpawnPoint);
            }
        }
    }

    return Result;
}

void ADBDGameMode::GuidedActionModified()
{
    this->CheckGameEnded();
}

void ADBDGameMode::HandleMatchEnded(uint8 serverHasLeftMatch)
{
    this->UpdateJoinability(false);

    this->SetPlayersGameEnded((bool)serverHasLeftMatch);

    UGameInstance* GameInstance = this->GetGameInstance();
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    if (DBDGameInstance)
    {
        ULocalPlayer* LocalPlayer = GameInstance->GetLocalPlayerByIndex(0);

        if (LocalPlayer)
        {
            FLocalPlayerContext PlayerContext(LocalPlayer, nullptr);
            APawn* LocalPawn = PlayerContext.GetPawn();

            ADBDPlayer* DBDPlayer = Cast<ADBDPlayer>(LocalPawn);

            if (IsValid(DBDPlayer) && !DBDPlayer->IsActorBeingDestroyed())
            {
                bool bCheck1 = DBDPlayer->IsValidImpl();
                bool bCheck2 = DBDPlayer->IsLocallyControlled();

                if (bCheck1 && bCheck2)
                {
                    DBDPlayer->Local_NotifyMatchEnded();
                }
            }
        }
    }

    if (DBDGameInstance == nullptr)
    {
        return;
    }

    FName OfferingValue = DBDGameInstance->GetOfferingsValue("KillerSelectionModifier", -1);

    if (OfferingValue.IsNone())
    {
        return;
    }

    ULocalPlayer* LocalPlayer = GameInstance->GetLocalPlayerByIndex(0);
    if (LocalPlayer == nullptr)
    {
        return;
    }

    APlayerController* PC = LocalPlayer->PlayerController;
    if (PC == nullptr || PC->PlayerState == nullptr)
    {
        return;
    }

    APlayerState* PlayerState = PC->PlayerState;

    if (!IsValid(PlayerState) || PlayerState->IsActorBeingDestroyed())
    {
        return;
    }

    UDBDPersistentData* PersistentDataManager = DBDGameInstance->_persistentData;

    FUniqueNetIdRepl UniqueId = PlayerState->UniqueId;

    FPlayerPersistentData* PersistentData = PersistentDataManager->GetPlayerPersistentData(UniqueId);

    if (PersistentData)
    {
        PersistentData->SavedData.SharedData.SelectedSlasherIndex = 0x10000000;
    }
}

void ADBDGameMode::HostGame()
{
    if (this->Role == ROLE_Authority)
    {
        int32 PlayerCount = 0;
        if (this->GameState)
        {
            PlayerCount = this->GameState->PlayerArray.Num();
        }

        UGameInstance* GameInstance = this->GetGameInstance();

        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

        if (DBDGameInstance)
        {
            UDBDPersistentData* PersistentData = DBDGameInstance->_persistentData;
            if (PersistentData)
            {
                PersistentData->_gamePersistentData.PlayerCount = PlayerCount;
            }
        }

        UWorld* World = this->GetWorld();

        if (World)
        {
            FString MapURL = UIConstants::MAPS_ROOT_0 + UIConstants::MAP_NAME_PARADISE_0;

            World->ServerTravel(MapURL, false, false);
        }
    }
}

void ADBDGameMode::InitGameState()
{
    Super::InitGameState();

    ANetworkFenceActor::Authority_ResetFence();

    AGameState* CurrentGameState = this->GameState;
    ADBDGameState* DBDGameState = Cast<ADBDGameState>(CurrentGameState);

    if (DBDGameState && IsValid(DBDGameState) && !DBDGameState->IsActorBeingDestroyed())
    {
        FGuid NewSessionId = FGuid::NewGuid();

        DBDGameState->_sessionId = NewSessionId;

        UDBDAnalytics::_sessionId = NewSessionId;
    }

    UGameInstance* GameInstance = this->GetGameInstance();
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    if (DBDGameInstance && IsValid(DBDGameInstance))
    {
        UGameEventTracker* EventTracker = DBDGameInstance->GameEventTracker;

        if (EventTracker)
        {
            EventTracker->OnGameplayEvent.AddDynamic(this, &ADBDGameMode::OnGameplayEvent);
        }
    }
}

FString ADBDGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
    UGameInstance* GameInstance = this->GetGameInstance();
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    APlayerState* PlayerState = NewPlayerController->PlayerState;
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

    if (DBDGameInstance)
    {
        if (DBDPlayerState)
        {
            FString RoleOptionString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::ROLE);

            int32 RoleOptionValue = 0;
            if (RoleOptionString.IsEmpty() == false)
            {
                RoleOptionValue = FCString::Atoi(*RoleOptionString);
            }

            FString NameOptionString = UGameplayStatics::ParseOption(Options, TEXT("Name"));

            if (NameOptionString.IsEmpty())
            {
                NameOptionString = FString(in_pszStateGroup);
            }

            if (NameOptionString.Len() > 20)
            {
                NameOptionString = NameOptionString.Left(20);
            }

            if (RoleOptionValue > 1)
            {
                FUniqueNetIdRepl PlayerUniqueId = DBDPlayerState->UniqueId;

                FPlayerPersistentData* PersistentData = UDBDPersistentData::GetPlayerPersistentData(PlayerUniqueId);

                if (PersistentData)
                {
                    bool bIsLocalController = NewPlayerController->IsLocalController();

                    UDBDPersistentData::CopyData(PersistentData, DBDPlayerState, bIsLocalController);

                    DBDPlayerState->SetGameRole(PersistentData->GameRole, false);
                }
            }
        }
    }

    if (DBDPlayerState)
    {
        if (DBDPlayerState->GameRole == EPlayerRole::VE_None)
        {
            EPlayerRole NewRole = EPlayerRole::VE_Camper;

            if (this->StartWithSlasher)
            {
                AGameState* CurrentGameState = this->GetGameState();

                if (CurrentGameState)
                {
                    if (CurrentGameState->PlayerArray.Num() == 1)
                    {
                        NewRole = EPlayerRole::VE_Slasher;
                    }
                }
            }

            DBDPlayerState->SetGameRole(NewRole, false);
        }
    }

    return Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
}

void ADBDGameMode::InitStartSpot_Implementation(AActor* StartSpot, AController* NewPlayer)
{
    if (StartSpot == nullptr)
    {
        return;
    }

    ADBDPlayerStart* DBDPlayerStart = Cast<ADBDPlayerStart>(StartSpot);

    if (DBDPlayerStart)
    {
        if (IsValid(DBDPlayerStart))
        {
            if (IsValid(NewPlayer))
            {
                APlayerState* PlayerState = NewPlayer->PlayerState;

                if (PlayerState)
                {
                    int32 PlayerId = PlayerState->PlayerId;

                    DBDPlayerStart->AssociatedPlayerId = PlayerId;
                }
            }
        }
    }
}

bool ADBDGameMode::IsSpawnpointAllowed(APlayerStart* SpawnPoint, AController* Player)
{
    APlayerState* GenericPlayerState = Player->PlayerState;

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(GenericPlayerState);

    if (DBDPlayerState == nullptr)
    {
        return false;
    }

    EPlayerRole GameRole = DBDPlayerState->GameRole;

    if (GameRole == VE_Slasher)
    {
        if (SpawnPoint->PlayerStartTag == FName("Slasher"))
        {
            return true;
        }
    }

    else if (GameRole == VE_Camper)
    {
        if (SpawnPoint->PlayerStartTag == FName("Camper"))
        {
            return true;
        }
    }

    else if (GameRole == VE_Observer)
    {
        if (SpawnPoint->PlayerStartTag == FName("Observer"))
        {
            return true;
        }
    }

    return false;
}

void ADBDGameMode::Killed(APlayerState* KilledPlayer, bool shouldCheckGameEnded)
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(KilledPlayer);

    if (IsValid(DBDPlayerState))
    {
        DBDPlayerState->AuthoritySetInParadise(true);
    }

    if (shouldCheckGameEnded)
    {
        this->CheckGameEnded();
    }
}

void ADBDGameMode::LevelLoaded(const FString& levelName)
{
    this->RestartGame();
}

APlayerController* ADBDGameMode::Login(UPlayer* NewPlayer, ENetRole RemoteRole, const FString& Portal, const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
    ENetMode NetMode = this->GetNetMode();

    UWorld* World = NewPlayer->GetWorld();

    bool bIsListenServerOrPIE = false;

    if (NetMode == ENetMode::NM_ListenServer)
    {
        bIsListenServerOrPIE = true;
    }
    else
    {
        if (World)
        {
            if (World->WorldType == EWorldType::PIE)
            {
                bIsListenServerOrPIE = true;
            }
        }
    }

    if (bIsListenServerOrPIE == false)
    {
        this->HUDClass = AHUD::StaticClass();

        this->PlayerStateClass = ADBDPlayerState::StaticClass();
    }

    APlayerController* NewPlayerController = Super::Login(NewPlayer, RemoteRole, Portal, Options, UniqueId, ErrorMessage);

    if (NewPlayerController)
    {
        if (IsValid(NewPlayerController))
        {
            NewPlayerController->ClientSetHUD(this->HUDClass);
        }
    }

    return NewPlayerController;
}

void ADBDGameMode::OnGameplayEvent(EDBDScoreTypes gameplayEventType, float amount, AActor* instigator, AActor* target)
{
    AActor* SubjectActor = nullptr;

    if (instigator && instigator->IsA(ACamperPlayer::StaticClass()) && IsValid(instigator))
    {
        SubjectActor = instigator;
    }

    else if (target && target->IsA(ACamperPlayer::StaticClass()) && IsValid(target))
    {
        SubjectActor = target;
    }

    if (SubjectActor)
    {
        ADBDPlayer* DBDPlayer = Cast<ADBDPlayer>(SubjectActor);

        if (DBDPlayer)
        {
            ADBDPlayerController* PlayerController = DBDPlayer->GetPlayerController();

            if (PlayerController && IsValid(PlayerController))
            {
                APlayerState* PlayerState = PlayerController->PlayerState;

                if (PlayerState && IsValid(PlayerState))
                {
                    FName ObjectiveTag;
                    bool bShouldProcessEvent = false;

                    KillerGoalCountStrategy GoalStrategy = KillerGoalCountStrategy::Add;

                    switch (gameplayEventType)
                    {
                        case EDBDScoreTypes::DBDSlasherScore_Kill:
                            ObjectiveTag = FName(TEXT("Killer_ObjectivePoints_Killed"));
                            bShouldProcessEvent = true;
                            break;

                        case EDBDScoreTypes::DBDSlasherScore_BleedOut:
                            ObjectiveTag = FName(TEXT("Killer_ObjectivePoints_BleedOut"));
                            bShouldProcessEvent = true;
                            break;

                        case EDBDScoreTypes::DBDSlasherScore_SacrificeSuccess:
                            ObjectiveTag = FName(TEXT("Killer_ObjectivePoints_Sacrificed"));
                            bShouldProcessEvent = true;
                            break;

                        case EDBDScoreTypes::DBDSlasherScore_CamperHookedFirstTime:
                            ObjectiveTag = FName(TEXT("Killer_ObjectivePoints_HookedFirstTime"));
                            bShouldProcessEvent = true;
                            break;

                        case EDBDScoreTypes::DBDSlasherScore_CamperEnterHookStrugglePhase:
                            ObjectiveTag = FName(TEXT("Killer_ObjectivePoints_HookedStrugglePhase"));
                            bShouldProcessEvent = true;
                            break;

                        case EDBDScoreTypes::DBDSlasherScore_CamperDisconnectedDuringMatch:
                            ObjectiveTag = FName(TEXT("Killer_ObjectivePoints_SurvivorDisconnect"));
                            GoalStrategy = KillerGoalCountStrategy::Set;
                            bShouldProcessEvent = true;
                            break;

                        default:
                            break;
                    }

                    if (bShouldProcessEvent)
                    {
                        FUniqueNetIdRepl PlayerUniqueId = PlayerState->UniqueId;

                        this->AddToKillerGoalCounter(ObjectiveTag, PlayerUniqueId, GoalStrategy);
                    }
                }
            }
        }
    }
}

void ADBDGameMode::ProceduralLevelBuilt()
{
    this->_currentLevelLoadingStep = WaitingForPlayersToBeSpawned;

    AProceduralLevelBuilder* ProceduralLevelBuilder = this->GetProceduralLevelBuilder();

    if (ProceduralLevelBuilder)
    {
        this->_proceduralMode = true;

        UGameInstance* GameInstance = this->GetGameInstance();
        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

        if (DBDGameInstance)
        {
            DBDGameInstance->ParadiseData.Empty();
        }

        const USceneComponent* KillerSpawnPoint = ProceduralLevelBuilder->_generatedData.KillerSpawnPoint;

        this->CreatePlayerStart(KillerSpawnPoint, FName("Slasher"));

        TArray<const USceneComponent*>& SurvivorSpawnPoints = ProceduralLevelBuilder->_generatedData.SurvivorSpawnPoints;

        for (int32 i = 0; i < SurvivorSpawnPoints.Num(); i++)
        {
            const USceneComponent* SurvivorPoint = SurvivorSpawnPoints[i];
            if (SurvivorPoint)
            {
                this->CreatePlayerStart(SurvivorPoint, FName("Camper"));
            }
        }

        FActorSpawnParameters SpawnInfo;
        SpawnInfo.Instigator = this->Instigator;
        SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;

        UClass* PlayerStartClass = ADBDPlayerStart::StaticClass();
        UWorld* World = this->GetWorld();

        APlayerStart* ObserverStart = World->SpawnActor<APlayerStart>(PlayerStartClass, FVector::ZeroVector, FRotator::ZeroRotator, SpawnInfo);

        if (ObserverStart)
        {
            ObserverStart->PlayerStartTag = FName("Observer");
        }

        if (this->MatchState == MatchState::InProgress)
        {
            this->RestartGame();
        }
        else
        {
            this->SetMatchState(MatchState::EnteringMap);

            this->bUseSeamlessTravel = false;

            this->StartPlay();
        }

        for (TActorIterator<AInteractable> It(this->GetWorld()); It; ++It)
        {
            AInteractable* Interactable = *It;
            if (Interactable)
            {
                Interactable->ProceduralLevelBuilt();
            }
        }

        this->UpdateGeneratorNeeded();
    }
}

void ADBDGameMode::RestartGame()
{
    this->UpdateJoinability(true);

    this->EscapeOpened = false;

    if (this->HasMatchStarted())
    {
        for (FConstPlayerControllerIterator Iterator = this->GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
        {
            AController* Controller = Iterator->Get();

            if (Controller && Controller->PlayerState)
            {
                if (Controller->PlayerState->bIsSpectator == false)
                {
                    this->PlayerStateClass = Controller->PlayerState->GetClass();

                    Controller->PlayerState->Destroy(false, true);

                    APawn* ControlledPawn = Controller->GetPawn();
                    if (ControlledPawn)
                    {
                        if (ControlledPawn->IsA(ADBDPlayer::StaticClass()))
                        {
                            Controller->UnPossess();
                            ControlledPawn->Destroy(false, true);
                        }
                    }

                    Controller->InitPlayerState();

                    this->RestartPlayer(Controller);
                }
            }
        }

        this->_gameRestarted = true;
    }
}

void ADBDGameMode::SetCurrentLoadingStep(ELevelLoadingSteps inStep)
{
    if (UE_GET_LOG_VERBOSITY(LogLoading) >= ELogVerbosity::VeryVerbose)
    {
        FString StepStringLog = Enum::ToString(inStep);

        UE_LOG(LogLoading, VeryVerbose, TEXT("Current Loading Step : %s"), *StepStringLog);
    }

    this->_currentLevelLoadingStep = inStep;

    FString StepName = Enum::ToString(inStep);
    FString AnalyticsEventName = FString(TEXT("LoadingStep/")) + StepName;

    TArray<FAnalyticsEventAttribute> Attributes;

    UBHVRAnalytics::RecordEvent(AnalyticsEventName, Attributes);
}

void ADBDGameMode::SetPlayersGameEnded(bool serverHasLeftMatch)
{
    for (FConstPlayerControllerIterator Iterator = this->GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
    {
        APlayerController* Controller = Iterator->Get();

        if (Controller)
        {
            ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(Controller);

            if (IsValid(DBDController))
            {
                APlayerState* PlayerState = DBDController->PlayerState;

                if (PlayerState)
                {
                    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

                    if (IsValid(DBDPlayerState))
                    {
                        DBDController->AuthorityEvaluateGameEndInternalState();
                    }
                }
            }
        }
    }

    AGameState* CurrentGameState = this->GameState;
    if (CurrentGameState)
    {
        ADBDGameState* DBDGameState = Cast<ADBDGameState>(CurrentGameState);

        if (IsValid(DBDGameState))
        {
            if (serverHasLeftMatch)
            {
                DBDGameState->Multicast_SetGameEnded(serverHasLeftMatch);
            }
        }
    }

    for (FConstPlayerControllerIterator Iterator = this->GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
    {
        APlayerController* Controller = Iterator->Get();
        if (Controller)
        {
            ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(Controller);

            if (IsValid(DBDController))
            {
                DBDController->AuthorityEvaluateGameEndScoreEvents();

                ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(DBDController->PlayerState);

                if (IsValid(DBDPlayerState))
                {
                    bool bCondition1 = (DBDPlayerState->GameRole == VE_Slasher);

                    EGameState StatusByte = DBDPlayerState->PlayerData._playerGameState;
                    bool bCondition2 = (StatusByte == VE_Active || StatusByte == VE_None);

                    if (bCondition1 || bCondition2)
                    {
                        DBDPlayerState->AuthoritySetInParadise(false);
                    }
                }
            }
        }
    }
}

APawn* ADBDGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
    APawn* ResultPawn = Super::SpawnDefaultPawnFor_Implementation(NewPlayer, StartSpot);

    if (ResultPawn)
    {
        return ResultPawn;
    }

    int32 AttemptCount = 1;
    FActorSpawnParameters SpawnInfo;
    SpawnInfo.Instigator = this->Instigator;

    do
    {
        if (AttemptCount > 10)
        {
            goto ForceSpawn;
        }

        if (UE_GET_LOG_VERBOSITY(ProceduralLevelGeneration) >= ELogVerbosity::VeryVerbose)
        {
            FString ClassName = TEXT("None");

            UClass* PawnClassToSpawn = this->DefaultPawnClass;
            if (PawnClassToSpawn)
            {
                if (PawnClassToSpawn->IsChildOf(APawn::StaticClass()))
                {
                    ClassName = PawnClassToSpawn->GetName();
                }
            }

            UE_LOG(ProceduralLevelGeneration, VeryVerbose, TEXT("Spawn attempt %s of %d"), *ClassName, AttemptCount);
        }

        FRotator StartRotation(ForceInit);
        FVector StartLocation(ForceInit);

        if (StartSpot && StartSpot->GetRootComponent())
        {
            USceneComponent* StartRoot = StartSpot->GetRootComponent();

            FQuat ComponentQuat = StartRoot->GetComponentQuat();
            StartRotation = ComponentQuat.Rotator();

            StartLocation = StartRoot->GetComponentLocation();
        }
        else
        {
            StartRotation = FRotator::ZeroRotator;
            StartLocation = FVector::ZeroVector;
        }

        StartLocation.Z += (float)(AttemptCount * 100);

        UClass* PawnClass = this->GetDefaultPawnClassForController(NewPlayer);

        AttemptCount++;
        ResultPawn = this->GetWorld()->SpawnActor<APawn>(PawnClass, StartLocation, StartRotation, SpawnInfo);

    } while (ResultPawn == nullptr);

    if (ResultPawn)
    {
        if (IsValid(ResultPawn))
        {
            return ResultPawn;
        }
    }

ForceSpawn:

    SpawnInfo.bNoFail = true;
    SpawnInfo.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;

    FRotator ForcedRotation = FRotator::ZeroRotator;
    FVector ForcedLocation = FVector::ZeroVector;

    if (StartSpot && StartSpot->GetRootComponent())
    {
        USceneComponent* StartRoot = StartSpot->GetRootComponent();

        FQuat ComponentQuat = StartRoot->GetComponentQuat();
        ForcedRotation = ComponentQuat.Rotator();

        ForcedLocation = StartRoot->GetComponentLocation();
    }

    ForcedLocation.Z += (float)(AttemptCount * 100);

    UClass* ForcedPawnClass = this->GetDefaultPawnClassForController(NewPlayer);
    ResultPawn = this->GetWorld()->SpawnActor<APawn>(ForcedPawnClass, ForcedLocation, ForcedRotation, SpawnInfo);

    if (UE_GET_LOG_VERBOSITY(ProceduralLevelGeneration) >= ELogVerbosity::VeryVerbose)
    {
        FString ClassName = TEXT("None");
        if (this->DefaultPawnClass && this->DefaultPawnClass->IsChildOf(APawn::StaticClass()))
        {
            ClassName = this->DefaultPawnClass->GetName();
        }

        UE_LOG(ProceduralLevelGeneration, VeryVerbose, TEXT("Fall back forced Spawn for %s"), *ClassName);
    }

    return ResultPawn;
}

void ADBDGameMode::StartMatch()
{
   Super::StartMatch();
   this->UpdateJoinability(true);
}

void ADBDGameMode::StartNewPlayer(APlayerController* NewPlayer)
{
    UGameInstance* GameInstance = this->GetGameInstance();
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    APlayerState* PlayerState = NewPlayer->PlayerState;
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerState);

    if (DBDGameInstance)
    {
        if (DBDPlayerState)
        {
            FUniqueNetIdRepl PlayerUniqueId = DBDPlayerState->UniqueId;

            FPlayerPersistentData* PersistentData = UDBDPersistentData::GetPlayerPersistentData(PlayerUniqueId);

            if (PersistentData)
            {
                bool bIsLocalController = NewPlayer->IsLocalController();

                UDBDPersistentData::CopyData(PersistentData, DBDPlayerState, bIsLocalController);

                DBDPlayerState->SetGameRole(PersistentData->GameRole, false);
            }
        }
    }

    if (DBDPlayerState)
    {
        if (DBDPlayerState->GameRole == EPlayerRole::VE_None)
        {
            EPlayerRole NewRole = EPlayerRole::VE_Camper;

            AGameState* CurrentGameState = this->GameState;

            if (this->StartWithSlasher)
            {
                if (CurrentGameState && CurrentGameState->PlayerArray.Num() == 1)
                {
                    NewRole = EPlayerRole::VE_Slasher;
                }
            }

            DBDPlayerState->SetGameRole(NewRole, false);
        }
    }

    Super::StartNewPlayer(NewPlayer);
}

void ADBDGameMode::StartPlay()
{
    Super::StartPlay();

    UGameInstance* GameInstance = this->GetGameInstance();
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);

    if (DBDGameInstance)
    {
        USequencer* SacrificeSequencer = DBDGameInstance->GetSacrificeSequencer();

        if (SacrificeSequencer)
        {
            SacrificeSequencer->Reset();
        }
    }
}

void ADBDGameMode::StartTravel()
{
    for (FConstPlayerControllerIterator Iterator = this->GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
    {
        APlayerController* Controller = Iterator->Get();

        if (Controller)
        {
            APlayerState* PlayerState = Controller->PlayerState;
            if (PlayerState)
            {
                if (PlayerState->IsA(ADBDPlayerState::StaticClass()))
                {
                    bool bIsReady = PlayerState->IsReadyToTravel;

                    if (bIsReady == false)
                    {
                        return;
                    }
                }
            }
        }
    }

    FString TravelURL = UIConstants::MAPS_ROOT_0;

    FString OfflineLobbyName = UIConstants::MAP_NAME_OFFLINE_LOBBY_0;

    if (OfflineLobbyName.IsEmpty() == false)
    {
        TravelURL += OfflineLobbyName;
    }

    this->GetWorld()->ServerTravel(TravelURL, false, false);
}

void ADBDGameMode::Tick(float DeltaSeconds)
{
  Super::Tick(DeltaSeconds);
  this->CheckMapLoadingStatus(DeltaSeconds);
}

void ADBDGameMode::UpdateGeneratorNeeded()
{
    AGameState* LocalGameState = this->GameState;

    if (LocalGameState == nullptr)
    {
        return;
    }

    ADBDGameState* DbdGameState = Cast<ADBDGameState>(LocalGameState);

    if (DbdGameState == nullptr)
    {
        return;
    }

    if (DbdGameState->IsPendingKill())
    {
        return;
    }

    if (DbdGameState->bAutoDestroyWhenFinished)
    {
        return;
    }

    UGameInstance* LocalGameInstance = this->GetGameInstance();

    UDBDGameInstance* DbdGameInstance = Cast<UDBDGameInstance>(LocalGameInstance);

    if (DbdGameInstance)
    {
        UDBDPersistentData* PersistentData = DbdGameInstance->_persistentData;

        if (PersistentData)
        {
            int32 ValueToCopy = PersistentData->_gamePersistentData.PlayerCount;

            DbdGameState->GeneratorNeeded = ValueToCopy;
        }
    }
}

void ADBDGameMode::UpdateJoinability(bool inGame)
{
    UWorld* World = this->GetWorld();

    if (World == nullptr)
    {
        return;
    }

    if (World->IsPendingKill())
    {
        return;
    }

    if (World->IsPlayInEditor())
    {
        return;
    }

    UGameInstance* GameInstance = this->GetGameInstance();

    if (GameInstance == nullptr)
    {
        return;
    }

    UDBDGameInstance* DbdGameInstance = Cast<UDBDGameInstance>(GameInstance);

    if (DbdGameInstance == nullptr)
    {
        return;
    }

    if (DbdGameInstance->IsPendingKill())
    {
        return;
    }

    UGameFlowContextSystem* ContextSystem = DbdGameInstance->_contextSystem;

    if (ContextSystem == nullptr)
    {
        return;
    }

    if (ContextSystem->IsPendingKill())
    {
        return;
    }

    UOnlineSystemHandler* OnlineSystemHandler = ContextSystem->m_OnlineSystemHandler;

    if (OnlineSystemHandler == nullptr)
    {
        return;
    }

    UDBDServerInstance* ServerInstance = OnlineSystemHandler->_serverInstance;

    if (ServerInstance == nullptr)
    {
        return;
    }

    if (ServerInstance->IsPendingKill())
    {
        return;
    }

    const FString* SessionState = nullptr;

    if (inGame)
    {
        static const FString SessionStateGame = TEXT("GAME");
        SessionState = &SessionStateGame;
    }
    else
    {
        static const FString SessionStateNone = TEXT("NONE");
        SessionState = &SessionStateNone;
    }

    ServerInstance->UpdateHostSettings(*SessionState);
}
