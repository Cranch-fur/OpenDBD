ADBDPlayerControllerBase::ADBDPlayerControllerBase(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    this->_playerDataRequested = false;
    this->_hasFinishedPlaying = false;
    this->_uploadStatsNeeded = false;

    this->_slasherGamepadScale = 0.5f;
    this->_slasherMouseScale = 0.5f;
    this->_camperGamepadScale = 0.5f;
    this->_camperMouseScale = 0.5f;

    this->CheatClass = UDBDCheatManager::StaticClass();
}

void ADBDPlayerControllerBase::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    this->FearMarketManager = NewObject<UFearMarketManager>(this);

    if (IsValid(this->FearMarketManager))
    {
        this->FearMarketManager->_gameInstance = gameInstance;
    }
}

void ADBDPlayerControllerBase::BeginPlay()
{
    Super::BeginPlay();
    this->RefreshAxisScalingFromSettings();
}

void ADBDPlayerControllerBase::BeginDestroy()
{
    if (this->_uploadStatsNeeded == true)
    {
        UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (IsValid(gameInstance) == true)
        {
            if (gameInstance->_initializedFromCloud == true)
            {
                this->_uploadStatsNeeded = false;

                UPlayerProfileDAL* playerProfileDAL = gameInstance->PlayerProfileDAL;

                if (IsValid(playerProfileDAL) == true)
                {
                    playerProfileDAL->UploadCurrentPlayerStats();

                    Super::BeginDestroy();
                    return;
                }

                UE_LOG(LogDBDGeneral, Log, TEXT("Failed to Upload Current Player Stats during the player controller destruction because the PlayerProfileDAL is invalid."));
            }
            else
            {
                UE_LOG(LogDBDGeneral, Log, TEXT("Failed to Upload Current Player Stats during the player controller destruction because the Game Instance is invalid."));
            }
        }
    }

    Super::BeginDestroy();
}

ADBDPlayerState* ADBDPlayerControllerBase::GetDBDPlayerState()
{
    return Cast<ADBDPlayerState>(this->PlayerState);
}

void ADBDPlayerControllerBase::Reset()
{
    Super::Reset();
}

void ADBDPlayerControllerBase::InitPlayerState()
{
    Super::InitPlayerState();

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (this->IsLocalController() == true && IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
    {
        IOnlinePresencePlugin& OnlinePresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>("OnlinePresence");

        DBDPlayerState->MirrorsId = OnlinePresenceModule.GetMirrorsId();
    }
}

bool ADBDPlayerControllerBase::Server_SendClientAuthentication_Validate(const FString& authClientTicket, uint64 SteamId, uint32 ticketLength)
{
    return true;
}

TSharedPtr<const FUniqueNetId> ADBDPlayerControllerBase::GetUniqueIDForLocalPlayer() const
{
    ULocalPlayer* localPlayer = Cast<ULocalPlayer>(this->Player);

    if (IsValid(localPlayer) == true)
    {
        return localPlayer->GetPreferredUniqueNetId();
    }

    return TSharedPtr<const FUniqueNetId>(nullptr);
}

void ADBDPlayerControllerBase::Server_BuildProceduralLevelFromMap_Implementation(const FString& map)
{
    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    UWorld* world = this->GetWorld();

    if (world != nullptr)
    {
        AGameMode* authorityGameMode = world->GetAuthGameMode();

        if (IsValid(authorityGameMode) == true && authorityGameMode->IsActorBeingDestroyed() == false && IsValid(gameInstance) == true)
        {
            gameInstance->PaperTileAssetName = map;
        }
    }
}

void ADBDPlayerControllerBase::Server_BuildProceduralLevelFromSeed_Implementation(int32_t seed)
{
    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    UWorld* world = this->GetWorld();

    if (world != nullptr)
    {
        AGameMode* authorityGameMode = world->GetAuthGameMode();

        if (IsValid(authorityGameMode) == true && authorityGameMode->IsActorBeingDestroyed() == false && IsValid(gameInstance) == true)
        {
            gameInstance->GenerationSeed = seed;
        }
    }
}

void ADBDPlayerControllerBase::OnRep_PlayerState()
{
    Super::OnRep_PlayerState();

    if (this->_playerDataRequested == true)
    {
        this->Local_TrySendPlayerData();
    }
}

void ADBDPlayerControllerBase::Client_RequestPlayerProfile_Implementation(bool fromOfflineLobby)
{
    this->_playerDataRequested = true;

    UDBDGameInstance* gameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(gameInstance) == true)
    {
        if (gameInstance->ShouldResetPlayerData(fromOfflineLobby) == true)
        {
            gameInstance->_playerDataFacade->ForceReloadProfile();
        }
    }

    this->Local_TrySendPlayerData();
}

void ADBDPlayerControllerBase::Local_TrySendPlayerData()
{
    if (this->IsLocalController() == false)
    {
        return;
    }

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(GameInstance) == true && IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
    {
        FPlayerPersistentData* LocalPlayerPersistentData = GameInstance->GetLocalPlayerPersistentData();

        if (LocalPlayerPersistentData != nullptr)
        {
            this->_playerDataRequested = false;

            IOnlinePresencePlugin& OnlinePresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>("OnlinePresence");

            DBDPlayerState->MirrorsId = OnlinePresenceModule.GetMirrorsId();

            FPlayerLoadoutData PlayerLoadoutData(LocalPlayerPersistentData->CurrentLoadout);
            FPlayerSavedProfileDataShared PlayerSharedData(LocalPlayerPersistentData->SavedData.SharedData);

            this->Server_ReceivePlayerProfile(OnlinePresenceModule.GetMirrorsId(), PlayerSharedData, PlayerLoadoutData);
        }
    }
}

void ADBDPlayerControllerBase::Server_ReceivePlayerProfile_Implementation(const FString& mirrorsId, FPlayerSavedProfileDataShared savedProfileData, FPlayerLoadoutData playerLoadout)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        FUniqueNetIdRepl UniqueNetIdCopy = this->PlayerState->UniqueId;

        FPlayerLoadoutData LoadoutDataCopy(playerLoadout);
        FPlayerSavedProfileDataShared ProfileDataCopy(savedProfileData);

        GameInstance->AuthorityReceivePlayerData(UniqueNetIdCopy, ProfileDataCopy, LoadoutDataCopy);
    }

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(DBDPlayerState) == true)
    {
        DBDPlayerState->MirrorsId = mirrorsId;
    }
}

bool ADBDPlayerControllerBase::Server_ReceivePlayerProfile_Validate(const FString& mirrorsId, FPlayerSavedProfileDataShared savedProfileData, FPlayerLoadoutData playerLoadout)
{
    return true;
}

void ADBDPlayerControllerBase::Authority_FinishedPlaying()
{
    if (this->Role == ROLE_Authority)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        TArray<FBadgeAnalyticEntry> analyticsBadgeData;

        if (IsValid(DBDPlayerState) == true)
        {
            UDBDBadgeEvaluatorComponent* BadgeEvaluator = DBDPlayerState->BadgeEvaluator;

            if (BadgeEvaluator != nullptr)
            {
                const TArray<UDBDBadge*>& AllBadges = BadgeEvaluator->Authority_GetAllBadges();

                for (int32 i = 0; i < AllBadges.Num(); ++i)
                {
                    UDBDBadge* Badge = AllBadges[i];

                    if (Badge != nullptr)
                    {
                        FBadgeAnalyticEntry entry;

                        entry.Key = Badge->BadgeID.ToString();
                        entry.Value = Badge->GetProgress();

                        analyticsBadgeData.Add(entry);
                    }
                }
            }
        }

        this->Client_FinishedPlaying(analyticsBadgeData);
    }
}

void ADBDPlayerControllerBase::Client_FinishedPlaying_Implementation(const TArray<FBadgeAnalyticEntry>& badgeData)
{
    this->Local_FinishedPlaying_Internal(badgeData);
}

void ADBDPlayerControllerBase::Local_FinishedPlaying_Internal(const TArray<FBadgeAnalyticEntry>* badgeData)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        GameInstance->OnLeavingOnlineMultiplayer();

        if (this->_hasFinishedPlaying == false && this->IsLocalController() == true)
        {
            ADBDGameState* GameState = GameInstance->GetGameState();

            if (IsValid(GameState) == true && GameState->IsActorBeingDestroyed() == false)
            {
                if (GameState->_sessionId.IsValid())
                {
                    this->Local_WriteGameEndStats();

                    ADBDPlayer* Player = Cast<ADBDPlayer>(this->Pawn);
                    if (IsValid(Player) == true && Player->IsActorBeingDestroyed() == false && Player->IsValidImpl())
                    {
                        Player->OnFinishedPlaying();
                    }

                    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

                    if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
                    {
                        DBDPlayerState->FlushScoreAnalyticsToServer();
                        this->_hasFinishedPlaying = true;

                        float Duration = GameInstance->_persistentData->_gamePersistentData.SessionInfos.GameSeconds;
                        FString MatchIdStr = GameState->_sessionId.ToString(EGuidFormats::Digits);

                        EPlayerRole PlayerRole = DBDPlayerState->GameRole;
                        EGameType GameType = GameInstance->_persistentData->_gamePersistentData.SessionInfos.GameType;

                        GameInstance->_analyticsManager.ReportAnalytics.InitializeReport(PlayerRole, GameType, MatchIdStr);

                        ACamperPlayer* CamperPlayer = Cast<ACamperPlayer>(this->Character);

                        if (IsValid(CamperPlayer) == true && CamperPlayer->IsActorBeingDestroyed() == false && CamperPlayer->IsValidImpl())
                        {
                            UDBDBadgeEvaluatorComponent* BadgeEvaluator = DBDPlayerState->BadgeEvaluator;

                            if (BadgeEvaluator != nullptr)
                            {
                                UDBDBadgeRewardData RewardBadgeData;
                                BadgeEvaluator->Local_GetRewardedBadges(RewardBadgeData);

                                bool bDisconnected = DBDPlayerState->PlayerData._playerGameState == EGameState::VE_Disconnected ||
                                                     DBDPlayerState->PlayerData._playerGameState == EGameState::VE_ManuallyLeftMatch;

                                const FUserGameStats& UserStats = DBDPlayerState->GetUserGameStats(false);

                                FPostGame_SurvivorAnalytics SurvivorAnalytics(
                                    CamperPlayer,
                                    bDisconnected,
                                    UserStats,
                                    RewardBadgeData.PrimaryBadge,
                                    RewardBadgeData.SecondaryBadge,
                                    Duration,
                                    MatchIdStr);

                                UBHVRAnalytics::AddTableRow<FPostGame_SurvivorAnalytics>(&SurvivorAnalytics);
                            }

                            GameInstance->_analyticsManager.GameplaySurvivorAnalytics.SendAnalytics(MatchIdStr);

                            TArray<FAnalyticsEventAttribute> Attributes;

                            FString EndStateStr;
                            if (CamperPlayer->IsDrainTimerExpired() == true || CamperPlayer->IsHooked() == true)
                            {
                                EndStateStr = TEXT("Sacrificed");
                            }
                            else if (CamperPlayer->IsDyingTimerExpired() == true)
                            {
                                EndStateStr = TEXT("BledOut");
                            }
                            else if (CamperPlayer->IsEscaped() == true)
                            {
                                EndStateStr = TEXT("Escaped");
                            }
                            else
                            {
                                EndStateStr = TEXT("Murdered");
                            }
                            UBHVRAnalytics::AddAttributes<>(Attributes, TEXT("SurvivorEndState"), EndStateStr);

                            ECamperDamageState DamageState = CamperPlayer->GetDamageState();
                            UBHVRAnalytics::AddAttributes<>(Attributes, TEXT("DamageState"), Enum::ToString(DamageState));

                            int32 HookCount = CamperPlayer->GetHookedCount();
                            UBHVRAnalytics::AddAttributes<>(Attributes, TEXT("HookedCount"), HookCount);

                            UTileMatrix* TileMatrix = Cast<UTileMatrix>(GameInstance->Builder->_tileMatrix);
                            if (TileMatrix != nullptr)
                            {
                                UProceduralGenerationData* ProceduralGenerationData = GameInstance->Builder->ProceduralGenerationData;

                                USceneComponent* RootComp = CamperPlayer->GetRootComponent();
                                if (RootComp != nullptr)
                                {
                                    FVector Location = RootComp->GetComponentLocation();

                                    int32 TileX = static_cast<int32>(Location.X / ProceduralGenerationData->ProceduralTileWidth);
                                    int32 TileY = static_cast<int32>(Location.Y / ProceduralGenerationData->ProceduralTileHeight);

                                    if (TileMatrix->ValidMatrixTile(TileX, TileY) == true)
                                    {
                                        ATile* EndedTile = TileMatrix->GetTile(TileX, TileY);
                                        if (IsValid(EndedTile) == true)
                                        {
                                            FString TileNameStr = EndedTile->GetFName().ToString();
                                            UBHVRAnalytics::AddAttributes<>(Attributes, TEXT("SurvivorEndedOnTile"), TileNameStr);
                                        }
                                        else
                                        {
                                            UBHVRAnalytics::AddAttributes<>(Attributes, TEXT("SurvivorEndedOnTile"), TEXT("OutsideOfGame"));
                                        }
                                    }
                                    else
                                    {
                                        UBHVRAnalytics::AddAttributes<>(Attributes, TEXT("SurvivorEndedOnTile"), TEXT("OutsideOfGame"));
                                    }
                                }
                            }

                            UDBDBadgeEvaluatorComponent* BadgeEvaluatorForAttr = DBDPlayerState->BadgeEvaluator;
                            if (BadgeEvaluatorForAttr != nullptr)
                            {
                                UDBDBadgeRewardData RewardBadgeDataAttr;
                                BadgeEvaluatorForAttr->Local_GetRewardedBadges(RewardBadgeDataAttr);

                                if (RewardBadgeDataAttr.PrimaryBadge != nullptr)
                                {
                                    FString PrimaryBadgeStr = RewardBadgeDataAttr.PrimaryBadge->ID == FName("_EMPTY_") ? NAME_None : RewardBadgeDataAttr.PrimaryBadge->ID.ToString();
                                    UBHVRAnalytics::AddAttributes<>(Attributes, TEXT("badge_first"), PrimaryBadgeStr);
                                }

                                if (RewardBadgeDataAttr.SecondaryBadge != nullptr)
                                {
                                    FString SecondaryBadgeStr = RewardBadgeDataAttr.SecondaryBadge->ID == FName("_EMPTY_") ? NAME_None : RewardBadgeDataAttr.SecondaryBadge->ID.ToString();
                                    UBHVRAnalytics::AddAttributes<>(Attributes, TEXT("badge_second"), SecondaryBadgeStr);
                                }
                            }

                            for (int32 i = 0; i < badgeData->Num(); ++i)
                            {
                                const FBadgeAnalyticEntry& Entry = (*badgeData)[i];

                                UBHVRAnalytics::AddAttributes<>(Attributes, *Entry.Key, Entry.Value);

                                FBadgeProgressionAnalytics ProgressionEvent;
                                ProgressionEvent.MatchId = MatchIdStr;
                                ProgressionEvent.BadgeId = Entry.Key;
                                ProgressionEvent.BadgeValue = Entry.Value;

                                IOnlinePresencePlugin& PresencePlugin = IOnlinePresencePlugin::Get();
                                ProgressionEvent.ClientId = PresencePlugin.GetPlatformAccountId(MatchIdStr);
                                ProgressionEvent.Platform = UDBDAnalytics::GetPlatformName();

                                UBHVRAnalytics::AddTableRow<FBadgeProgressionAnalytics>(&ProgressionEvent);
                            }

                            DBDPlayerState->AddDataForAnalytics(Attributes);
                            UDBDAnalytics::RecordClientProgress(TEXT("GameEnded"), Attributes);
                            UDBDAnalytics::SetAsPostGame();
                        }
                        else if (PlayerRole == EPlayerRole::VE_Slasher)
                        {
                            UDBDBadgeEvaluatorComponent* BadgeEvaluatorKiller = DBDPlayerState->BadgeEvaluator;

                            if (BadgeEvaluatorKiller != nullptr)
                            {
                                UDBDBadgeRewardData RewardBadgeDataKiller;
                                BadgeEvaluatorKiller->Local_GetRewardedBadges(RewardBadgeDataKiller);

                                const FUserGameStats& UserStatsKiller = DBDPlayerState->GetUserGameStats(false);

                                FPostGame_KillerAnalytics KillerAnalytics(
                                    GameInstance->_persistentData->_cachedPlayerScoreMap,
                                    UserStatsKiller,
                                    RewardBadgeDataKiller.PrimaryBadge,
                                    RewardBadgeDataKiller.SecondaryBadge,
                                    Duration,
                                    MatchIdStr);

                                UBHVRAnalytics::AddTableRow<FPostGame_KillerAnalytics>(&KillerAnalytics);
                            }

                            GameInstance->_analyticsManager.GameplayKillerAnalytics.SendAnalytics(Duration, MatchIdStr);
                        }
                    }
                }
            }
        }
    }
}

void ADBDPlayerControllerBase::Client_GameEnded_Implementation()
{
    this->Local_FinishedPlaying_Internal(nullptr);
}

void ADBDPlayerControllerBase::Server_UpdateReplicatedSkulls_Implementation(int32 skullsToAdd)
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(DBDPlayerState) == true)
    {
        EPlayerRole PlayerRole = DBDPlayerState->GameRole;

        if (PlayerRole == EPlayerRole::VE_Slasher)
        {
            DBDPlayerState->SlasherData.SlasherSkulls += skullsToAdd;
        }
        else if (PlayerRole == EPlayerRole::VE_Camper)
        {
            DBDPlayerState->CamperData.CamperSkulls += skullsToAdd;
        }
    }
}

void ADBDPlayerControllerBase::SetUploadStatNeeded(bool value)
{
    this->_uploadStatsNeeded = value;
}

void ADBDPlayerControllerBase::Tick(float DeltaTime)
{
    Super::Tick(DeltaTime);

    if (this->_uploadStatsNeeded == false)
    {
        return;
    }

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        if (GameInstance->_initializedFromCloud == true)
        {
            APlayerController* LocalPlayerController = GameInstance->GetLocalPlayerController();
            ADBDPlayerControllerBase* DBDLocalPlayerController = Cast<ADBDPlayerControllerBase>(LocalPlayerController);

            if (this->_statUploadHandle.IsValid() == false && this->_statReadHandle.IsValid() == false && this->_statInitHandle.IsValid() == false)
            {
                this->_uploadStatsNeeded = false;

                this->_statUploadHandle = GameInstance->PlayerProfileDAL->OnUserStatUploadComplete.AddUObject(this, &ADBDPlayerControllerBase::Local_ProfileStatsPostUpload);

                GameInstance->PlayerProfileDAL->UploadCurrentPlayerStats();
            }
        }
    }
}

void ADBDPlayerControllerBase::SetupInputComponent()
{
    Super::SetupInputComponent();

    this->PlayerInput->LoadConfig();

    TArray<FName> supportedMappings;

    for (int32 i = 0; i < this->PlayerInput->ActionMappings.Num(); ++i)
    {
        const FInputActionKeyMapping& Mapping = this->PlayerInput->ActionMappings[i];

        supportedMappings.AddUnique(Mapping.ActionName);
    }

    const UInputSettings* DefaultInputSettings = GetDefault<UInputSettings>();

    if (DefaultInputSettings != nullptr)
    {
        const TArray<FInputActionKeyMapping>& DefaultActionMappings = DefaultInputSettings->GetActionMappings();
        for (int32 i = 0; i < DefaultActionMappings.Num(); ++i)
        {
            const FInputActionKeyMapping& DefaultMapping = DefaultActionMappings[i];

            if (supportedMappings.Contains(DefaultMapping.ActionName) == false)
            {
                this->PlayerInput->AddActionMapping(DefaultMapping);
            }
        }
    }
}

void ADBDPlayerControllerBase::Local_InitMirrorCurrencies()
{
    TBaseDelegate<void, bool, const FString&, int32> getCurrencyDelegate;
    getCurrencyDelegate.BindUObject(this, &ADBDPlayerControllerBase::Local_MirrorsGetCurrencyComplete);

    this->_getCurrencyHandle = getCurrencyDelegate.GetHandle();

    TSharedRef<IDataStorePresenceSubsystem> DataStoreSubsystem = IOnlinePresencePlugin::DataStore();

    DataStoreSubsystem->GetCurrencyBalance(DBDMirrorsSaveConstants::MIRRORS_CURRENCY_BLOODPOINTS, getCurrencyDelegate);
}

void ADBDPlayerControllerBase::Local_MirrorsGetCurrencyComplete(bool success, const FString& responseMessage, int32 balanceValue)
{
    this->_getCurrencyHandle.Invalidate();

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        if (success == false)
        {
            UE_LOG(GameFlow, Warning, TEXT("[GetCurrencyComplete] Failed to get currency from wallet: %s"), *responseMessage);

            this->OnMirrorCurrenciesLoadComplete.Broadcast(false);
            return;
        }

        if (balanceValue <= 0)
        {
            this->OnMirrorCurrenciesLoadComplete.Broadcast(true);
            return;
        }

        FString ReasonMessage = TEXT("Available bloodpoints");

        TBaseDelegate<void, bool, const FString&, int32> withdrawDelegate;
        withdrawDelegate.BindUObject(this, &ADBDPlayerControllerBase::Local_MirrorsWithdrawComplete, balanceValue);

        TSharedRef<IDataStorePresenceSubsystem> DataStoreSubsystem = IOnlinePresencePlugin::DataStore();

        DataStoreSubsystem->WithdrawCurrency(DBDMirrorsSaveConstants::MIRRORS_CURRENCY_BLOODPOINTS, balanceValue, ReasonMessage, withdrawDelegate);
    }
}

void ADBDPlayerControllerBase::Local_MirrorsWithdrawComplete(bool success, const FString& responseMessage, int32 balanceValue, int32 amountWithdrawn)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        if (success == true)
        {
            FPlayerPersistentData* LocalPlayerPersistentData = GameInstance->GetLocalPlayerPersistentData();

            if (LocalPlayerPersistentData != nullptr)
            {
                LocalPlayerPersistentData->AddBonusExperience(amountWithdrawn);

                GameInstance->_playerDataFacade->SaveFullProfile(false);
            }

            if (balanceValue > 0)
            {
                UE_LOG(GameFlow, Warning, TEXT("[WithdrawComplete] Balance still available from wallet."));
            }

            this->OnMirrorCurrenciesLoadComplete.Broadcast(true);
        }
        else
        {
            UE_LOG(GameFlow, Warning, TEXT("[WithdrawComplete] Failed to withdraw from wallet: %s"), *responseMessage);

            this->OnMirrorCurrenciesLoadComplete.Broadcast(false);
        }
    }
}

void ADBDPlayerControllerBase::DBD_SetFearMarketDate(FString dateString)
{
    FDateTime date;
    FDateTime::ParseIso8601(*dateString, date);

    this->FearMarketManager->OnFearMarketDataReceived.AddUniqueDynamic(this, &ADBDPlayerControllerBase::ReceivedFearMarketData);

    this->FearMarketManager->_fearMarketOverrideDate = date;

    if (this->FearMarketManager->_getTimeHandle.IsValid() == false)
    {
        this->FearMarketManager->_getTimeHandle = UDBDTimeUtilities::OnTimeReceivedDelegate.AddUObject(this->FearMarketManager, &UFearMarketManager::GenerateNewFearMarket);
    }

    UDBDTimeUtilities::GetNetDateTime();
}

void ADBDPlayerControllerBase::RegenerateFearMarketData()
{
    if (IsValid(this->FearMarketManager) == true)
    {
        this->FearMarketManager->OnFearMarketDataReceived.AddUniqueDynamic(this, &ADBDPlayerControllerBase::ReceivedFearMarketData);

        if (this->FearMarketManager->_getTimeHandle.IsValid() == false)
        {
            this->FearMarketManager->_getTimeHandle = UDBDTimeUtilities::OnTimeReceivedDelegate.AddUObject(this->FearMarketManager, &UFearMarketManager::GenerateNewFearMarket);
        }

        UDBDTimeUtilities::GetNetDateTime();
    }
}

void ADBDPlayerControllerBase::ReceivedFearMarketData(bool success, FFearMarketOfferingInstance fearMarketData)
{
    if (IsValid(this->FearMarketManager) == true)
    {
        this->FearMarketManager->OnFearMarketDataReceived.RemoveDynamic(this, &ADBDPlayerControllerBase::ReceivedFearMarketData);
    }

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        if (success == true)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

            if (IsValid(DBDPlayerState) == true)
            {
                FUniqueNetIdRepl UniqueIdCopy = DBDPlayerState->GetUniqueId();

                FPlayerPersistentData* PersistentData = GameInstance->_persistentData->GetPlayerPersistentData(UniqueIdCopy);

                if (PersistentData != nullptr)
                {
                    PersistentData->SavedData.LocalData.FearMarket.CopyData(fearMarketData);
                }
            }
        }
    }

    this->OnFearMerketDataRecievedUI.Broadcast(success);
}

void ADBDPlayerControllerBase::Local_InitProfileStats()
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        UPlayerProfileDAL* ProfileDAL = GameInstance->PlayerProfileDAL;

        if (ProfileDAL != nullptr)
        {
            this->_statInitHandle = ProfileDAL->OnUserStatReadComplete.AddUObject(this, &ADBDPlayerControllerBase::Local_ProfileStatsPostInitialization);
        }
    }

    this->Local_LoadProfileStats();
}

void ADBDPlayerControllerBase::Local_LoadProfileStats()
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        TSharedPtr<const FUniqueNetId> localPlayerUniqueId = this->GetUniqueIDForLocalPlayer();

        if (localPlayerUniqueId.IsValid() == true)
        {
            if (this->_statReadHandle.IsValid() == false)
            {
                UPlayerProfileDAL* ProfileDAL = GameInstance->PlayerProfileDAL;

                if (ProfileDAL != nullptr)
                {
                    this->_statReadHandle = ProfileDAL->OnUserStatReadComplete.AddUObject(this, &ADBDPlayerControllerBase::Local_LoadProfileStatsPostRead);
                }
            }

            if (GameInstance->PlayerProfileDAL != nullptr)
            {
                GameInstance->PlayerProfileDAL->RequestFullPlayerStats(localPlayerUniqueId.ToSharedRef());
            }
            return;
        }
    }

    this->OnCloudLoadStatsComplete.Broadcast(false);
}

void ADBDPlayerControllerBase::Local_LoadProfileStatsPostRead(bool bWasSuccessful)
{
    bool bResultSuccess = false;

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        if (bWasSuccessful == true)
        {
            TSharedPtr<const FUniqueNetId> localPlayerUniqueId = this->GetUniqueIDForLocalPlayer();

            if (localPlayerUniqueId.IsValid() == true)
            {
                UPlayerProfileDAL* ProfileDAL = GameInstance->PlayerProfileDAL;
                UDBDPersistentData* PersistentData = GameInstance->_persistentData;

                if (ProfileDAL != nullptr && PersistentData != nullptr)
                {
                    int32 KillerSkulls = 0;
                    ProfileDAL->GetCurrentPlayerStat(DBDProfileStats::DBD_KILLER_SKULLS, KillerSkulls);
                    PersistentData->_localPlayerPersistentData.SavedData.SharedData.SlasherSkulls = KillerSkulls;

                    int32 CamperSkulls = 0;
                    ProfileDAL->GetCurrentPlayerStat(DBDProfileStats::DBD_CAMPER_SKULLS, CamperSkulls);
                    PersistentData->_localPlayerPersistentData.SavedData.SharedData.CamperSkulls = CamperSkulls;

                    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

                    UDBDPersistentData::CopyLocalCacheData(&PersistentData->_localPlayerPersistentData, DBDPlayerState);

                    this->LogProfileStatRead(&PersistentData->_localPlayerPersistentData);

                    if (IsValid(DBDPlayerState) == true)
                    {
                        FUniqueNetIdRepl UniqueIdCopy = this->PlayerState->GetUniqueId();
                        PersistentData->OnSavedDataChanged(UniqueIdCopy, DBDPlayerState);
                    }

                    bResultSuccess = true;
                }
            }
        }

        if (GameInstance->PlayerProfileDAL != nullptr)
        {
            GameInstance->PlayerProfileDAL->OnUserStatReadComplete.Remove(this->_statReadHandle);
            this->_statReadHandle.Invalidate();
        }
    }

    this->OnCloudLoadStatsComplete.Broadcast(bResultSuccess);
}

void ADBDPlayerControllerBase::Local_SendCharacterData()
{
    return;
}

void ADBDPlayerControllerBase::Local_ProfileStatsPostInitialization(bool bWasSuccessful)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        UAchievementHandlerComponent* AchievementHandler = Cast<UAchievementHandlerComponent>(this->PlayerState->GetComponentByClass(UAchievementHandlerComponent::StaticClass()));

        if (IsValid(AchievementHandler) == true)
        {
            UPlayerProfileDAL* ProfileDAL = GameInstance->PlayerProfileDAL;
            if (ProfileDAL != nullptr)
            {
                ProfileDAL->OnUserStatReadComplete.Remove(this->_statInitHandle);
                this->_statInitHandle.Invalidate();
            }

            UDBDPersistentData* PersistentData = GameInstance->_persistentData;

            if (PersistentData != nullptr && IsValid(this->PlayerState) == true)
            {
                FUniqueNetIdRepl UniqueIdCopy = this->PlayerState->GetUniqueId();

                FPlayerPersistentData* PlayerPersistentData = PersistentData->GetPlayerPersistentData(UniqueIdCopy);

                if (PlayerPersistentData != nullptr)
                {
                    AchievementHandler->CheckAchievementsOnStartup(PlayerPersistentData);
                }
            }
        }
    }
}

void ADBDPlayerControllerBase::Local_ProfileStatsPostUpload(FName SessionName, bool bWasSuccessful)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        UPlayerProfileDAL* ProfileDAL = GameInstance->PlayerProfileDAL;

        if (ProfileDAL != nullptr)
        {
            ProfileDAL->OnUserStatUploadComplete.Remove(this->_statUploadHandle);

            this->_statUploadHandle.Invalidate();
        }
    }

    if (this->_uploadStatsNeeded == true)
    {
        this->Local_LoadProfileStats();
    }
}

void ADBDPlayerControllerBase::ResetPreGameCachedValues()
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        if (IsValid(DBDPlayerState) == true)
        {
            UDBDPersistentData* PersistentData = GameInstance->_persistentData;

            if (PersistentData != nullptr)
            {
                FUniqueNetIdRepl UniqueIdCopy = DBDPlayerState->GetUniqueId();

                FPlayerPersistentData* PlayerPersistentData = PersistentData->GetPlayerPersistentData(UniqueIdCopy);

                if (PlayerPersistentData != nullptr)
                {
                    PlayerPersistentData->PreviousSlasherSkulls = PlayerPersistentData->SavedData.SharedData.SlasherSkulls;
                    PlayerPersistentData->PreviousCamperSkulls = PlayerPersistentData->SavedData.SharedData.CamperSkulls;
                    PlayerPersistentData->PreviousExperience = PlayerPersistentData->GetExperience(false);
                }
            }
        }
    }
}

void ADBDPlayerControllerBase::LogProfileStatWrite(const FOnlineLeaderboardWrite& writeObject) const
{
    if (UE_LOG_ACTIVE(GameFlow, Verbose))
    {
        for (FOnlineKeyValuePairs<FName, FVariantData>::TConstIterator It(writeObject.Properties); It; ++It)
        {
            const FName& StatName = It.Key();
            const FVariantData& StatData = It.Value();

            if (StatData.GetType() == EOnlineKeyValuePairDataType::Int32)
            {
                int32 val;
                StatData.GetValue(val);

                UE_LOG(GameFlow, Verbose, TEXT("Writing Profile Stat %s: %i"), *StatName.ToString(), val);
            }
            else if (StatData.GetType() == EOnlineKeyValuePairDataType::Float)
            {
                float OutData;
                StatData.GetValue(OutData);

                UE_LOG(GameFlow, Verbose, TEXT("Writing Profile Stat %s: %f"), *StatName.ToString(), OutData);
            }
            else
            {
                UE_LOG(GameFlow, Verbose, TEXT("Writing Profile Stat %s: UNKNOWN VALUE TYPE"), *StatName.ToString());
            }
        }
    }
}

void ADBDPlayerControllerBase::LogProfileStatRead(const FPlayerPersistentData* persistentData) const
{
    if (UE_LOG_ACTIVE(GameFlow, Verbose))
    {
        FString KillerStat = DBDProfileStats::DBD_KILLER_SKULLS.ToString();

        UE_LOG(GameFlow, Verbose, TEXT("Reading Profile Stat %s: %i"), *KillerStat, persistentData->SavedData.SharedData.SlasherSkulls);

        if (UE_LOG_ACTIVE(GameFlow, Verbose))
        {
            FString CamperStat = DBDProfileStats::DBD_CAMPER_SKULLS.ToString();

            UE_LOG(GameFlow, Verbose, TEXT("Reading Profile Stat %s: %i"), *CamperStat, persistentData->SavedData.SharedData.CamperSkulls);
        }
    }
}

void ADBDPlayerControllerBase::WritePlayerStats(FOnlineLeaderboardWrite& writeObject)
{
    TSharedPtr<const FUniqueNetId> localPlayerUniqueId = this->GetUniqueIDForLocalPlayer();

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (localPlayerUniqueId.IsValid() == true && IsValid(GameInstance) == true)
    {
        if (GameInstance->_initializedFromCloud == true)
        {
            UPlayerProfileDAL* ProfileDAL = GameInstance->PlayerProfileDAL;

            if (ProfileDAL != nullptr)
            {
                ProfileDAL->UpdatePlayerStats(localPlayerUniqueId.ToSharedRef(), writeObject);
            }
        }
    }
}

int32 ADBDPlayerControllerBase::GetCamperIndex() const
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(DBDPlayerState) == true)
    {
        return DBDPlayerState->SelectedCamperIndex;
    }

    return INDEX_NONE;
}

int32 ADBDPlayerControllerBase::GetSlasherIndex() const
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(DBDPlayerState) == true)
    {
        return DBDPlayerState->SelectedSlasherIndex;
    }

    return INDEX_NONE;
}

void ADBDPlayerControllerBase::Server_SelectCamper_Implementation(int32 camperIndex)
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
    {
        DBDPlayerState->SelectedCamperIndex = camperIndex;
    }
}

void ADBDPlayerControllerBase::Server_SelectSlasher_Implementation(int32 slasherIndex)
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(DBDPlayerState) == true)
    {
        DBDPlayerState->SelectedSlasherIndex = slasherIndex;
    }
}

void ADBDPlayerControllerBase::SetCurrentCharacterPrestigeDates(FDateTime date)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

        FCharacterSavedProfileData* CharacterData = GameInstance->GetCharacterSavedProfileDataForPlayerState(DBDPlayerState);

        if (CharacterData != nullptr)
        {
            for (int32 i = 0; i < CharacterData->PrestigeEarnedDates.Num(); ++i)
            {
                CharacterData->PrestigeEarnedDates[i] = date;
            }
        }
    }
}

void ADBDPlayerControllerBase::DBD_SetCurrentCharacterPrestigeDatesNow()
{
    this->SetCurrentCharacterPrestigeDates(FDateTime::UtcNow());
}

void ADBDPlayerControllerBase::DBD_SetCurrentCharacterPrestigeDatesPast()
{
    this->SetCurrentCharacterPrestigeDates(FDateTime::MinValue());
}

void ADBDPlayerControllerBase::DBD_SetCurrentCharacterPrestigeDatesFuture()
{
    this->SetCurrentCharacterPrestigeDates(FDateTime::MaxValue());
}

void ADBDPlayerControllerBase::DBD_FillAllScoreCategories()
{
    this->DBD_FillScoreCategory(0);
    this->DBD_FillScoreCategory(1);
    this->DBD_FillScoreCategory(2);
    this->DBD_FillScoreCategory(3);
}

void ADBDPlayerControllerBase::DBD_FillScoreCategory(int32 category)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        UDBDDesignTunables* DesignTunables = GameInstance->DesignTunables;

        if (DesignTunables != nullptr)
        {
            float ThresholdValue = DesignTunables->GetTunableValue(TunableValues::SCORE_TO_SKULLREWARD_THRESHOLD, false);

            this->DBD_FireTestScore(category, ThresholdValue);
        }
    }
}

void ADBDPlayerControllerBase::DBD_FireTestScore(int32 category, float value)
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
    {
        EDBDScoreTypes ScoreTypeToFire;
        EDBDScoreTypes SlasherScoreFallback;

        switch (category)
        {
            case 1:
                ScoreTypeToFire = EDBDScoreTypes::DBDCamperScore_CheatSurvival;
                SlasherScoreFallback = EDBDScoreTypes::DBDSlasherScore_CheatBrutality;
                break;
            case 2:
                ScoreTypeToFire = EDBDScoreTypes::DBDCamperScore_CheatAltruism;
                SlasherScoreFallback = EDBDScoreTypes::DBDSlasherScore_CheatDeviousness;
                break;
            case 3:
                ScoreTypeToFire = EDBDScoreTypes::DBDCamperScore_CheatBoldness;
                SlasherScoreFallback = EDBDScoreTypes::DBDSlasherScore_CheatHunter;
                break;
            default:
                ScoreTypeToFire = EDBDScoreTypes::DBDCamperScore_CheatObjectives;
                SlasherScoreFallback = EDBDScoreTypes::DBDSlasherScore_CheatSacrifice;
                break;
        }

        if (DBDPlayerState->GameRole == EPlayerRole::VE_Slasher)
        {
            ScoreTypeToFire = SlasherScoreFallback;
        }

        this->Server_CheatFireScoreEvent(ScoreTypeToFire, value);
    }
}

void ADBDPlayerControllerBase::DBD_UpdateLocalStats()
{
    this->Local_LoadProfileStats();
}

void ADBDPlayerControllerBase::Server_CheatFireScoreEvent_Implementation(EDBDScoreTypes scoreType, float value)
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false)
    {
        DBDPlayerState->FireScoreEvent(scoreType, value, true);
    }
}

void ADBDPlayerControllerBase::SendAuthTicket(bool toClient, const FAuthenticationInfo& localAuth)
{
    IOnlinePresencePlugin& PresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence"));

    if (PresenceModule.HasPlatformDataStore() == false)
    {
        FString authTicket = localAuth.TicketToString();
        uint64 steamID = localAuth.GetID();

        uint32 ticketLength = (authTicket.Len() > 0) ? (authTicket.Len() - 1) : 0;

        if (UE_LOG_ACTIVE(LogDBDAuthentication, VeryVerbose))
        {
            const TCHAR* DirectionStr = toClient ? TEXT("to client") : TEXT("to server");
            UE_LOG(LogDBDAuthentication, VeryVerbose, TEXT("sending auth ticket %s: steamID %llu, ticket %s, ticket length %u"), DirectionStr, steamID, *authTicket, ticketLength);
        }

        if (toClient == true)
        {
            this->Client_SendServerAuthentication(authTicket, steamID, ticketLength);
        }
        else
        {
            this->Server_SendClientAuthentication(authTicket, steamID, ticketLength);
        }
    }
}

void ADBDPlayerControllerBase::Client_SendServerAuthentication_Implementation(const FString& authServerTicket, uint64 steamID, uint32 ticketLength)
{
    this->AuthenticateRemoteTicket(authServerTicket, steamID, ticketLength);
}

void ADBDPlayerControllerBase::Server_SendClientAuthentication_Implementation(const FString& authClientTicket, uint64 steamID, uint32 ticketLength)
{
    if (this->AuthenticateRemoteTicket(authClientTicket, steamID, ticketLength) == true)
    {
        ADBDPlayerState_Lobby* LobbyPlayerState = Cast<ADBDPlayerState_Lobby>(this->PlayerState);

        if (IsValid(LobbyPlayerState) == true)
        {
            LobbyPlayerState->ValidateSelectedCharacter();
        }
    }
}

bool ADBDPlayerControllerBase::AuthenticateRemoteTicket(const FString& authServerTicket, uint64 steamID, uint32 ticketLength)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        UDBDAuthentication* Authentication = GameInstance->GetAuthentication();

        if (IsValid(Authentication) == true)
        {
            return Authentication->AuthenticateRemoteTicket(authServerTicket, steamID, ticketLength, this);
        }
    }

    return false;
}

void ADBDPlayerControllerBase::Server_SendMessage_Implementation(int32 playerId, const FString& playerName, const FString& msg)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        if (GameInstance->ChatManager.IsValid() == true)
        {
            int32 playerIndex = INDEX_NONE;
            for (int32 i = 0; i < GameInstance->PlayerIds.Num(); ++i)
            {
                if (GameInstance->PlayerIds[i] == playerId)
                {
                    playerIndex = i;
                    break;
                }
            }

            AChatManager* ChatManager = GameInstance->ChatManager.Get();
            if (ChatManager != nullptr)
            {
                ChatManager->Multicast_DisplayMessage(playerIndex, playerName, msg);
            }
        }
    }
}

void ADBDPlayerControllerBase::DBD_DebugSendChatMessage(FString msg)
{
    FString playerName;
    bool bSentMessage = false;

    ULocalPlayer* LocalPlayer = Cast<ULocalPlayer>(this->Player);

    if (IsValid(LocalPlayer) == true)
    {
        playerName = LocalPlayer->GetNickname();

        UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

        if (IsValid(GameInstance) == true)
        {
            if (GameInstance->ChatManager.IsValid() == true)
            {
                this->Server_SendMessage(0, playerName, msg);
                bSentMessage = true;
            }
        }
    }

    if (bSentMessage == false)
    {
        if (GEngine != nullptr)
        {
            GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Red, TEXT("You must be in the online lobby to use this debug function!"));
        }
    }
}

void ADBDPlayerControllerBase::Server_EACMessageFromClient_Implementation(const TArray<uint8>& message, uint32 messageLength)
{
    UE_LOG(LogDBDEasyAntiCheat, Verbose, TEXT("RPC Message from client"));

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        UDBDEasyAntiCheat* EACManager = GameInstance->GetEAC();

        if (IsValid(EACManager) == true)
        {
            EACManager->Authority_HandleMessageFromClient(this, message, messageLength);
        }
    }
}

void ADBDPlayerControllerBase::Client_EACMessageFromServer_Implementation(const TArray<uint8>& message, uint32 messageLength)
{
    UE_LOG(LogDBDEasyAntiCheat, Verbose, TEXT("RPC Message from server"));

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        UDBDEasyAntiCheat* EACManager = GameInstance->GetEAC();

        if (IsValid(EACManager) == true)
        {
            EACManager->Slave_HandleMessageFromServer(message, messageLength);
        }
    }
}

void ADBDPlayerControllerBase::Client_ValidateServer_Implementation()
{
    UE_LOG(LogDBDEasyAntiCheat, Verbose, TEXT("RPC to validate server"));

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        UDBDEasyAntiCheat* EACManager = GameInstance->GetEAC();

        if (IsValid(EACManager) == true)
        {
            EACManager->Slave_Connected();
        }
    }
}

void ADBDPlayerControllerBase::ClientWasKickedImpl(EDisconnectErrors kickReason, uint32 errorCode, const FString& additionalInfo)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == true)
    {
        GameInstance->RegisterDisconnectError(kickReason, errorCode, additionalInfo, false);
    }
}

bool ADBDPlayerControllerBase::InputKey(FKey Key, EInputEvent EventType, float AmountDepressed, bool bGamepad)
{
    if (this->_onKeyPressedEvent.IsBound() == true)
    {
        this->_onKeyPressedEvent.Broadcast(Key);

        return false;
    }
    else
    {
        return Super::InputKey(Key, EventType, AmountDepressed, bGamepad);
    }
}

bool ADBDPlayerControllerBase::InputAxis(FKey Key, float Delta, float DeltaTime, int32 NumSamples, bool bGamepad)
{
    if (this->_onKeyPressedEvent.IsBound() == true)
    {
        return false;
    }
    else
    {
        return Super::InputAxis(Key, Delta, DeltaTime, NumSamples, bGamepad);
    }
}

void ADBDPlayerControllerBase::DBD_BuildFromMap(FString map)
{
    this->Server_BuildProceduralLevelFromMap(map);
}

void ADBDPlayerControllerBase::DBD_BuildFromSeed(int seed)
{
    this->Server_BuildProceduralLevelFromSeed(seed);
}

void ADBDPlayerControllerBase::RefreshAxisScalingFromSettings()
{
    if (GEngine != nullptr)
    {
        UDBDGameUserSettings* GameUserSettings = Cast<UDBDGameUserSettings>(GEngine->GetGameUserSettings());

        if (IsValid(GameUserSettings) == true)
        {
            this->_slasherMouseScale = GameUserSettings->GetKillerMouseSensitivity() * 0.01f;

            this->_slasherGamepadScale = GameUserSettings->GetKillerControllerSensitivity() * 0.01f;

            this->_camperMouseScale = GameUserSettings->GetSurvivorMouseSensitivity() * 0.01f;

            this->_camperGamepadScale = GameUserSettings->GetSurvivorControllerSensitivity() * 0.01f;
        }
    }
}

void ADBDPlayerControllerBase::Server(const FString& commandLine)
{
    if (this->Role == ENetRole::ROLE_Authority)
    {
        if (GEngine != nullptr)
        {
            UWorld* CurrentWorld = this->GetWorld();
            FOutputDeviceRedirector* OutputRedirector = FOutputDeviceRedirector::Get();

            GEngine->Exec(CurrentWorld, *commandLine, OutputRedirector);
        }
    }
    else
    {
        this->CallConsoleCmdOnServer_Server(commandLine);
    }
}

void ADBDPlayerControllerBase::CallConsoleCmdOnServer_Server_Implementation(const FString& commandLine)
{
    if (GEngine != nullptr)
    {
        UWorld* CurrentWorld = this->GetWorld();
        FOutputDeviceRedirector* OutputRedirector = FOutputDeviceRedirector::Get();

        GEngine->Exec(CurrentWorld, *commandLine, OutputRedirector);
    }
}
