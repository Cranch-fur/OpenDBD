void ADBDGame_Start::AuthTicketReceived(AuthenticatedPresenceBase* Auth, bool Authority)
{
    if (Authority == false)
    {
        return;
    }

    FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence")).AuthenticationResultEvent.Remove(this->_generateAuthTicketHandle);

    if (FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence")).IsConnected() == false ||
        FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence")).IsUninitializedDataStore() ||
        FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence")).IsUninitializedMatchmaking())
    {
        this->GameInitComplete(ELoadCompleteState::FailedBlockingNotConnected);
        return;
    }

    this->SetLoadProgress(ELoadProgress::StartEAC);

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == false)
    {
        this->GameInitComplete(ELoadCompleteState::FailedEAC);
        return;
    }

    UDBDEasyAntiCheat* EasyAntiCheat = DBDGameInstance->_eac;
    if (IsValid(EasyAntiCheat) == false)
    {
        this->GameInitComplete(ELoadCompleteState::FailedEAC);
        return;
    }

    this->_initEACHandle = EasyAntiCheat->OnInitComplete.AddUObject(this, &ADBDGame_Start::EACInitComplete);
    EasyAntiCheat->CreateClient();
}




EDeferredError ADBDGame_Start::ConsumeDeferredError()
{
    EDeferredError _deferredErrorValue = this->_deferredError;
    this->_deferredError = EDeferredError::None;
    return _deferredErrorValue;
}




void ADBDGame_Start::EACInitComplete(bool success)
{
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == true)
    {
        UDBDEasyAntiCheat* EACComponent = DBDGameInstance->_eac;
        if (IsValid(EACComponent) == true)
        {
            EACComponent->OnInitComplete.Remove(this->_initEACHandle);
        }
    }

    if (success == true)
    {
        this->InitPlayerProfile();
    }
    else
    {
        this->GameInitComplete(ELoadCompleteState::FailedEAC);
    }
}




void ADBDGame_Start::GameInitComplete(ELoadCompleteState completionState)
{
    UWorld* World = this->GetWorld();
    FTimerManager& TimerManager = World->GetTimerManager();
    TimerManager.ClearTimer(this->_timeoutHandle);
    this->_timeoutHandle.Invalidate();

    if (completionState == ELoadCompleteState::Success)
    {
        UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (IsValid(DBDGameInstance) == true)
        {
            FPlayerPersistentData* PersistentData = DBDGameInstance->GetLocalPlayerPersistentData();
            if (PersistentData != nullptr)
            {
                PersistentData->ValidateData(false);
            }
        }
    }

    FString ProgressString = Enum::ToString(this->_loadProgress);
    FString StateString = Enum::ToString(this->_loadCompletionState);
    FString ResponseString = FString::Printf(TEXT("%s : %s"), *StateString, *ProgressString);

    this->SendMirrorsAnalytics(completionState == ELoadCompleteState::Success, ResponseString, FDateTime::UtcNow());
    this->SetLoadProgress(ELoadProgress::Complete);
    this->_loadCompletionState = completionState;

    UE_LOG(GameFlow, Log, TEXT("[GameInit] New Init Complete State: %s"), *Enum::ToString(completionState));

    this->OnDBDInitComplete.Broadcast(completionState, this->_loadProgress);
}




void ADBDGame_Start::InitDBD()
{
    this->SetLoadProgress(ELoadProgress::Init);

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == false)
    {
        this->GameInitComplete(ELoadCompleteState::FailedBlockingNotConnected);
        return;
    }

    FTimerManager& TimerManager = this->GetWorld()->GetTimerManager();
    TimerManager.SetTimer(this->_timeoutHandle, this, &ADBDGame_Start::OnInitTimeout, 30.0f, false);

    this->SetLoadProgress(ELoadProgress::CheckingPlatformService);

    if (FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence")).IsInitialized() == false)
    {
        this->GameInitComplete(ELoadCompleteState::FailedBlockingNotConnected);
        return;
    }

    this->SetLoadProgress(ELoadProgress::ConnectingToMirrors);

    this->_generateAuthTicketHandle = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence")).AuthenticationResultEvent.AddUObject(this, &ADBDGame_Start::AuthTicketReceived);
    FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence")).Connect();
}




void ADBDGame_Start::InitPlayerProfile()
{
    this->SetLoadProgress(ELoadProgress::LoadingProfile);

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == false)
    {
        return;
    }

    ADBDPlayerControllerBase* LocalPlayerController = DBDGameInstance->GetLocalDBDPlayerController();
    if (LocalPlayerController == nullptr)
    {
        return;
    }

    if (IsValid(LocalPlayerController) == false || LocalPlayerController->IsActorBeingDestroyed() == true || IsValid(LocalPlayerController) == false)
    {
        return;
    }

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(LocalPlayerController->PlayerState);
    UDBDPersistentData* PersistentData = DBDGameInstance->_persistentData;

    UDBDPersistentData::CopyData(DBDPlayerState, &PersistentData->_localPlayerPersistentData, true);
    FPlayerLoadoutData::Clear(&PersistentData->_localPlayerPersistentData.CurrentLoadout);

    FUniqueNetIdRepl UniqueId = LocalPlayerController->PlayerState->UniqueId;
    UDBDPersistentData::AddKeepPlayerDataID(PersistentData, &UniqueId);
    IOnlinePresencePlugin::DataStore()->GrantPromoItems();

    DBDGameInstance->DBD_UpdateSteamInventory();

    this->_loadProfileHandle = DBDGameInstance->_playerDataFacade->OnLoadProfileComplete.AddUObject(this, &ADBDGame_Start::OnPlayerProfileLoadComplete);

    if (DBDGameInstance->_playerDataFacade->_isLoadingFile)
    {
        UE_LOG(GameFlow, Warning, TEXT("We should never have an ongoing load queued when we start the game init flow, but it can happen in XB1 edge cases."));
    }

    if (DBDGameInstance->_playerDataFacade->LoadFullProfile() == false)
    {
        UE_LOG(GameFlow, Warning, TEXT("Issues with the Local_CloudLoadProfile. Can happen in XB1 edge cases"));
    }
}




void ADBDGame_Start::LoadPlayerCurrenciesFromMirrors()
{
    this->SetLoadProgress(ELoadProgress::LoadingMirrorCurrencies);

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == false)
    {
        return;
    }

    ADBDPlayerControllerBase* LocalDBDPlayerController = DBDGameInstance->GetLocalDBDPlayerController();
    if (LocalDBDPlayerController == nullptr)
    {
        return;
    }

    if (IsValid(LocalDBDPlayerController) == false || LocalDBDPlayerController->IsActorBeingDestroyed() == true || IsValid(LocalDBDPlayerController) == false)
    {
        return;
    }

    this->_loadCurrenciesHandle = LocalDBDPlayerController->OnMirrorCurrenciesLoadComplete.AddUObject(this, &ADBDGame_Start::OnPlayerCurrenciesLoadComplete);
    LocalDBDPlayerController->Local_InitMirrorCurrencies();
}




void ADBDGame_Start::OnInitTimeout()
{
    FString ResponseString = TEXT("Init Timeout");
    this->SendMirrorsAnalytics(false, ResponseString, FDateTime::UtcNow());
    this->GameInitComplete(ELoadCompleteState::FailedBlockingNoDBDServer);
}




void ADBDGame_Start::OnPlayerCurrenciesLoadComplete(bool success)
{
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == true)
    {
        ADBDPlayerControllerBase* LocalDBDPlayerController = DBDGameInstance->GetLocalDBDPlayerController();
        if (LocalDBDPlayerController != nullptr)
        {
            if (IsValid(LocalDBDPlayerController) == true && LocalDBDPlayerController->IsActorBeingDestroyed() == false && IsValid(LocalDBDPlayerController) == true)
            {
                LocalDBDPlayerController->OnMirrorCurrenciesLoadComplete.Remove(this->_loadCurrenciesHandle);
                this->_loadCurrenciesHandle.Reset();
            }
        }
    }

    this->GameInitComplete(ELoadCompleteState::Success);
}




void ADBDGame_Start::OnPlayerProfileLoadComplete(bool success, const FString& errorString)
{
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == true)
    {
        DBDGameInstance->_playerDataFacade->OnLoadProfileComplete.Remove(this->_loadProfileHandle);
        this->_loadProfileHandle.Reset();
    }

    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;
    UBHVRAnalytics::AddAttributes(AnalyticsAttributes, FString(TEXT("ProfileLoadSuccess_i")), (int32)(success != 0));

    if (success == false)
    {
        UBHVRAnalytics::AddAttributes(AnalyticsAttributes, FString(TEXT("ProfileLoadError_szni")), errorString);
    }

    UBHVRAnalytics::RecordEvent(FString(TEXT("SaveFileLoad")), AnalyticsAttributes);

    if (success == false)
    {
        this->GameInitComplete(ELoadCompleteState::FailedRecoverableProfileLoad);
    }
    else
    {
        this->LoadPlayerCurrenciesFromMirrors();
    }
}




void ADBDGame_Start::SendMirrorsAnalytics(bool success, FString responseString, FDateTime callTime)
{
    TArray<FAnalyticsEventAttribute> attributes;

    UBHVRAnalytics::AddAttributes(attributes, FString(TEXT("Success_i")), (int32)(success != 0));

    if (success == false)
    {
        UBHVRAnalytics::AddAttributes(attributes, FString(TEXT("Response_sz")), responseString);
    }

    int32 MillisecondsToRespond = (int32)(((FDateTime::UtcNow().GetTicks() - callTime.GetTicks()) / 10000) % 1000);
    UBHVRAnalytics::AddAttributes(attributes, FString(TEXT("MillisecondsToRespond_i")), MillisecondsToRespond);

    UBHVRAnalytics::RecordEvent(FString(TEXT("MirrorsLoginRequest")), attributes);
}




void ADBDGame_Start::SetLoadProgress(ELoadProgress newProgress)
{
    this->_loadProgress = newProgress;
    UE_LOG(GameFlow, Log, TEXT("[GameInit] New Init Progress: %s"), *Enum::ToString(newProgress));
}




void ADBDGame_Start::StartPlay()
{
    Super::StartPlay();

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    DBDGameInstance->InitProceduralGenerationData();

    DBDOnlineUtils::CheckOnlineSubsystem();
}
