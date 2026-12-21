void UDBDGameInstance::AddActorKnowledgeCollection(UActorKnowledgeCollection* collection)
{
    if (collection == nullptr)
    {
        return;
    }

    if (collection->IsPendingKill() == false)
    {
        this->_actorKnowledgeCollections.AddUnique(collection);
    }
}




void UDBDGameInstance::AddAudioBank(UAkAudioBank* bank)
{
    if (bank == nullptr)
    {
        return;
    }

    if (bank->IsPendingKill() == false)
    {
        this->_audioBanks.AddUnique(bank);
    }
}




void UDBDGameInstance::AddPlayer(ADBDPlayer* player)
{
    this->_players.AddUnique(player);
}




void UDBDGameInstance::ApplyOfferingModification()
{
    // Retrieve the lighting modification value. 
    // 0x18 (24) corresponds to the LightingModification enum/tag.
    // 0xffffffff corresponds to INDEX_NONE (-1).
    float lightingModification = this->GetOfferingsModification(EOfferingEffectType::LightingModification, -1);

    // Retrieve the fog modification value.
    // 0x19 (25) corresponds to the FogModification enum/tag.
    float fogModification = this->GetOfferingsModification(EOfferingEffectType::FogModification, -1);

    // The disassembly adds 1.0f to the fog modification result before use.
    // addss xmm7, dword [rel __real@3f800000]
    float adjustedFogValue = fogModification + 1.0f;

    // Retrieve the Lighting Helper and apply the lighting modification.
    // Note: The disassembly does not perform a nullptr check on the result of GetLightingHelper.
    ULightingHelper* lightingHelper = this->GetLightingHelper();
    lightingHelper->SetOfferingExposureMultiplier(lightingModification);

    // Check if the procedural level builder (WeakPtr at offset 0x178) is valid.
    if (this->Builder.IsValid())
    {
        // Resolve the weak pointer to get the builder instance.
        AProceduralLevelBuilder* levelBuilder = (AProceduralLevelBuilder*)this->Builder.Get();

        // Apply the adjusted fog value.
        levelBuilder->OfferingAdjustFog(adjustedFogValue);
    }
}




bool UDBDGameInstance::AreExtraConditionsMet() const
{
    // The function utilizes a Critical Section (offset 0x5c0) to ensure thread safety 
    // while accessing the shared array.
    // The disassembly explicitly attempts 'TryEnterCriticalSection' first, and falls back 
    // to 'EnterCriticalSection' if the lock cannot be acquired immediately.
    // We treat this as a standard Lock operation on the member variable.
    
    // Note: Casting 'this' to non-const might be required if the CriticalSection member 
    // is not marked as 'mutable' in the header.
    const_cast<UDBDGameInstance*>(this)->LoadAudioCriticalSection.Lock();

    // Read the number of elements in the pending load data array (offset 0x438).
    int32_t pendingBanksCount = this->_asyncAudioBanksPendingLoadData.Num();

    // Release the Critical Section lock.
    const_cast<UDBDGameInstance*>(this)->LoadAudioCriticalSection.Unlock();

    // If there are no pending banks (count is 0), the conditions are met.
    if (pendingBanksCount == 0)
    {
        return true;
    }

    return false;
}




void UDBDGameInstance::AuthorityReceivePlayerData(FUniqueNetIdRepl id, FPlayerSavedProfileDataShared playerProfileData, FPlayerLoadoutData playerLoadout)
{
    ADBDGameMode* DBDGameMode = static_cast<ADBDGameMode*>(this->GetWorld()->GetAuthGameMode());
    if (DBDGameMode == nullptr || DBDGameMode->IsPendingKill() == true || DBDGameMode->IsActorBeingDestroyed() == true || DBDGameMode->IsPendingKill() == true)
    {
        return;
    }

    FPlayerPersistentData LocalPersistentData;

    FPlayerPersistentData* ExistingData = UDBDPersistentData::GetPlayerPersistentData(this->_persistentData, id);
    FPlayerPersistentData* DataToWrite = &LocalPersistentData;
    if (ExistingData != nullptr)
    {
        DataToWrite = ExistingData;
    }

    DataToWrite->SavedData.SharedData.PlayerName = playerProfileData.PlayerName;
    DataToWrite->SavedData.SharedData.SteamId = playerProfileData.SteamId;
    DataToWrite->SavedData.SharedData.SelectedCamperIndex = playerProfileData.SelectedCamperIndex;
    DataToWrite->SavedData.SharedData.SelectedSlasherIndex = playerProfileData.SelectedSlasherIndex;
    DataToWrite->SavedData.SharedData.SelectedCharacterCustomization = playerProfileData.SelectedCharacterCustomization;
    DataToWrite->SavedData.SharedData.SlasherSkulls = playerProfileData.SlasherSkulls;
    DataToWrite->SavedData.SharedData.CamperSkulls = playerProfileData.CamperSkulls;
    DataToWrite->SavedData.SharedData.CamperStreak = playerProfileData.CamperStreak;

    DataToWrite->CurrentLoadout = playerLoadout;

    DataToWrite->PreviousSlasherSkulls = DataToWrite->SavedData.SharedData.SlasherSkulls;
    DataToWrite->PreviousCamperSkulls = DataToWrite->SavedData.SharedData.CamperSkulls;

    int32_t MaxExperience = FPlayerPersistentData::GetMaxExperience(DataToWrite);
    int32_t CurrentExperience = DataToWrite->SavedData.LocalData._experience;
    if (CurrentExperience < 0)
    {
        MaxExperience = 0;
    }
    else if (CurrentExperience < MaxExperience)
    {
        MaxExperience = CurrentExperience;
    }
    DataToWrite->PreviousExperience = MaxExperience;

    UDBDPersistentData::SetPlayerPersistentData(this->_persistentData, id, DataToWrite);

    AGameState* GameState = DBDGameMode->GameState;
    for (int32_t i = GameState->PlayerArray.Num() - 1; i >= 0; --i)
    {
        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(GameState->PlayerArray[i]);
        if (DBDPlayerState != nullptr)
        {
            if (DBDPlayerState->PlayerName.Equals(playerProfileData.PlayerName, ESearchCase::IgnoreCase))
            {
                UDBDPersistentData::CopyData(DBDPlayerState, DataToWrite, false);
                UDBDPersistentData::CopyData(DataToWrite, DBDPlayerState, false);
                DBDPlayerState->ForceNetUpdate();
                break;
            }
        }
    }

    UDBDServerInstance* ServerInstance = this->GetOnlineSystemHandler()->_serverInstance;
    if (IsValid(ServerInstance))
    {
        FString gameType;
        ServerInstance->UpdateHostSettings(gameType);
    }
}




void UDBDGameInstance::BeginLoadingScreen(const FString& MapName)
{
    // Create a local instance of loading screen attributes structure
    // This corresponds to the stack allocation at the beginning of the function
    FLoadingScreenAttributes LoadingScreenAttributes;

    // 14024766c: Set movies to be skippable (0x1)
    LoadingScreenAttributes.bMoviesAreSkippable = true;

    // 14024766c: Set wait for manual stop to false (0x0)
    LoadingScreenAttributes.bWaitForManualStop = false;

    // 140247676: The MoviePaths TArray is zero-initialized (memset in ASM) automatically by the constructor
    
    // 14024768b - 140247693: Set the minimum display time. 
    // The value 0xbf800000 corresponds to float -1.0f
    LoadingScreenAttributes.MinimumLoadingScreenDisplayTime = -1.0f;

    // 140247699: Set playback type to Normal (MT_Normal = 0)
    LoadingScreenAttributes.PlaybackType = EMoviePlaybackType::MT_Normal;

    // 14024769d: Set auto-completion to false
    LoadingScreenAttributes.bAutoCompleteWhenLoadingCompletes = false;

    // 1402476a1 - 14024773d: Create the widget and assign it to the attributes.
    // The massive block of assembly involving FReferenceControllerBase is the 
    // internal inlined code for TSharedPtr assignment/construction.
    LoadingScreenAttributes.WidgetLoadingScreen = FLoadingScreenAttributes::NewTestLoadingScreenWidget();

    GetMoviePlayer()->SetupLoadingScreen(LoadingScreenAttributes);
}




void UDBDGameInstance::ClearOnCloseRequested()
{
    // Unbind the delegate located at offset 0x440.
    // The generic FDelegateBase::Unbind is called to clear the bindings.
    this->_onCloseRequested.Unbind();
}




bool UDBDGameInstance::ConsumeDetectedNetworkConnectionFailure()
{
    // Capture the current state of the network failure flag
    const bool bWasFailureDetected = this->_networkFailureDetected;

    // Reset the internal flag to false (0) so it isn't processed again
    this->_networkFailureDetected = false;

    // Return the state as it was before the reset
    return bWasFailureDetected;
}




bool UDBDGameInstance::ConsumeShowingNetworkError()
{
    // Capture the current state of the network error flag
    // The disassembly reads the byte at offset 0x9b1
    bool bWasShowing = this->_showingNetworkError;

    // Reset the flag to false (0)
    // The disassembly writes 0 to the byte at offset 0x9b1
    this->_showingNetworkError = false;

    // Return the state as it was before the reset
    return bWasShowing;
}




bool UDBDGameInstance::ConsumeTravelToSplash()
{
    // Capture the current value of the member variable before modifying it.
    // Based on the disassembly 'movzx eax, byte [rcx+0x9b0]', this reads a byte/bool value.
    const bool bWasTraveling = this->_travelingToSplash;

    // Reset the member variable to false (0).
    // This effectively "consumes" the flag so it cannot be triggered again immediately.
    this->_travelingToSplash = false;

    // Return the original value found before the reset.
    return bWasTraveling;
}




void UDBDGameInstance::CreateEACInterface()
{
    if (IsValid(this->_eac))
    {
        return;
    }

    this->_eac = NewObject<UDBDEasyAntiCheat>(GetTransientPackage());
    this->_eac->_gameInstance = this;
}




void UDBDGameInstance::DBDApplyOfferingModification(float lightModifier, float fogModifier)
{
    // Retrieve the lighting helper.
    // The disassembly shows a call to GetLightingHelper, followed immediately by using the result
    // to call SetOfferingExposureMultiplier, without an explicit null check in between.
    class ULightingHelper* LightingHelper = this->GetLightingHelper();
    LightingHelper->SetOfferingExposureMultiplier(lightModifier);

    // Check if the Builder weak pointer is valid.
    // The disassembly explicitly calls FWeakObjectPtr::IsValid on the member at 0x178.
    if (this->Builder.IsValid())
    {
        // Dereference the weak pointer to get the actual object instance.
        class AProceduralLevelBuilder* LevelBuilder = this->Builder.Get();
        
        // Apply the fog modifier to the level builder.
        LevelBuilder->OfferingAdjustFog(fogModifier);
    }
}




void UDBDGameInstance::DBDDeleteLocalSaveFile()
{
    FName SubsystemName;
    IOnlineSubsystem* OnlineSub = IOnlineSubsystem::Get(SubsystemName);

    IOnlineUserCloudPtr UserCloud = OnlineSub->GetUserCloudInterface();
    if (UserCloud.IsValid())
    {
        TSharedPtr<const FUniqueNetId> UniqueNetId = this->GetLocalPlayerByIndex(0)->GetPreferredUniqueNetId();

        UserCloud->DeleteUserFile(*UniqueNetId, TEXT("ProfileSaves/") + UniqueNetId->GetHexEncodedString() + TEXT(".profje"), true, true);
        UserCloud->DeleteUserFile(*UniqueNetId, TEXT("ProfileSaves/") + UniqueNetId->GetHexEncodedString() + TEXT(".profj"), true, true);
        UserCloud->DeleteUserFile(*UniqueNetId, TEXT("ProfileSaves/") + UniqueNetId->GetHexEncodedString() + TEXT(".profjce"), true, true);
        UserCloud->DeleteUserFile(*UniqueNetId, TEXT("ProfileSaves/") + UniqueNetId->GetHexEncodedString() + TEXT(".profjc"), true, true);
        UserCloud->DeleteUserFile(*UniqueNetId, TEXT("ProfileSaves/") + UniqueNetId->GetHexEncodedString() + TEXT(".profv"), true, true);
        UserCloud->DeleteUserFile(*UniqueNetId, TEXT("ProfileSaves/") + UniqueNetId->GetHexEncodedString() + TEXT(".prof"), true, true);
        UserCloud->DeleteUserFile(*UniqueNetId, TEXT("ProfileSaves/") + UniqueNetId->GetHexEncodedString() + TEXT(".profd"), true, true);
    }
}




void UDBDGameInstance::DBDForceLoad()
{
    this->_playerDataFacade->LoadFullProfile();

    if (this->GetWorld() == nullptr)
    {
        return;
    }

    if (GEngine == nullptr || GEngine->IsPendingKill() == true)
    {
        return;
    }

    APlayerController* LocalPlayerController = GEngine->GetFirstLocalPlayerController(this->GetWorld());
    if (LocalPlayerController == nullptr)
    {
        return;
    }

    ADBDPlayerControllerBase* DBDController = Cast<ADBDPlayerControllerBase>(LocalPlayerController);
    if (DBDController == nullptr)
    {
        return;
    }

    if (DBDController->IsPendingKill() == true || DBDController->IsActorBeingDestroyed() == true || DBDController->IsPendingKill() == true)
    {
        return;
    }

    DBDController->Local_LoadProfileStats();
}




void UDBDGameInstance::DBDForceSave()
{
    // The disassembly performs a "tail call" optimization (JMP instead of CALL+RET).
    // It accesses the _playerDataFacade member variable (offset 0x3c0) to use as the 'this' context for the next call.
    // The register 'edx' is zeroed out (xor edx, edx), passing '0' as the first argument to the function.
    // In UE4, '0' usually represents 'false' for boolean flags or 'nullptr' for delegates.
    this->_playerDataFacade->SaveFullProfile(false);
}




void UDBDGameInstance::DBDLogFindSessions(int32_t searchType, int32_t rank, bool ignoreVersion)
{
    ULocalPlayer* LocalPlayer = this->GetFirstGamePlayer();

    UGameFlowContextSystem* ContextSystem = this->_contextSystem;
    if (ContextSystem == nullptr || ContextSystem->IsPendingKill() == true)
    {
        return;
    }

    UOnlineSystemHandler* OnlineSystemHandler = ContextSystem->m_OnlineSystemHandler;
    if (OnlineSystemHandler == nullptr)
    {
        return;
    }

    if (OnlineSystemHandler->IsPendingKill() == true || LocalPlayer == nullptr)
    {
        return;
    }

    if (LocalPlayer->IsPendingKill() == true)
    {
        return;
    }

    if (ContextSystem == nullptr || ContextSystem->IsPendingKill() == true)
    {
        OnlineSystemHandler = nullptr;
    }

    OnlineSystemHandler->LogFindSessionSearch(LocalPlayer->GetPreferredUniqueNetId(), searchType, rank, ignoreVersion);
}




void UDBDGameInstance::DBDToggleLightingLoaded()
{
    FLatentActionInfo LatentInfo;
    LatentInfo.Linkage = -1;
    LatentInfo.UUID = -1;
    LatentInfo.ExecutionFunction = NAME_None;
    LatentInfo.CallbackTarget = nullptr;

    if (UGameplayStatics::GetStreamingLevel(this, FName(TEXT("Ambiant01")))->bShouldBeLoaded)
    {
        UGameplayStatics::UnloadStreamLevel(this, FName(TEXT("Ambiant01")), LatentInfo);
    }
    else
    {
        UGameplayStatics::LoadStreamLevel(this, FName(TEXT("Ambiant01")), true, true, LatentInfo);
    }
}




void UDBDGameInstance::DBD_AddAllItemsAddonsOfferingsToInventory(int32_t amount)
{
    const FString ItemDBId = TEXT("/Game/Data/ItemDB.ItemDB");
    const FString AddonDBId = TEXT("/Game/Data/ItemAddonDB.ItemAddonDB");
    const FString OfferingDBId = TEXT("/Game/Data/OfferingDB.OfferingDB");

    UDataTable* ItemTable = nullptr;
    if (UDBDDesignTunables::_databases.Contains(ItemDBId))
    {
        ItemTable = UDBDDesignTunables::_databases[ItemDBId];
    }

    TArray<FName> RowNames = ItemTable->GetRowNames();
    for (const FName& ItemID : RowNames)
    {
        if (amount > 0)
        {
            for (int32_t i = amount; i > 0; --i)
            {
                this->DBD_AddItemToInventory(ItemID);
            }
        }
    }

    UDataTable* AddonTable = nullptr;
    if (UDBDDesignTunables::_databases.Contains(AddonDBId))
    {
        AddonTable = UDBDDesignTunables::_databases[AddonDBId];
    }

    RowNames = AddonTable->GetRowNames();
    for (const FName& AddonID : RowNames)
    {
        if (amount > 0)
        {
            for (int32_t j = amount; j > 0; --j)
            {
                this->DBD_AddItemAddonToInventory(AddonID);
            }
        }
    }

    UDataTable* OfferingTable = nullptr;
    if (UDBDDesignTunables::_databases.Contains(OfferingDBId))
    {
        OfferingTable = UDBDDesignTunables::_databases[OfferingDBId];
    }

    RowNames = OfferingTable->GetRowNames();
    for (const FName& OfferingID : RowNames)
    {
        if (amount > 0)
        {
            for (int32_t k = amount; k > 0; --k)
            {
                this->DBD_AddOfferingToInventory(OfferingID);
            }
        }
    }
}

void UDBDGameInstance::DBD_AddAllPerksToInventory(int32_t amount)
{
    const FString PerkDBId = TEXT("/Game/Data/PerkDB.PerkDB");

    UDataTable* PerkTable = nullptr;
    if (UDBDDesignTunables::_databases.Contains(PerkDBId))
    {
        PerkTable = UDBDDesignTunables::_databases[PerkDBId];
    }

    TArray<FName> RowNames = PerkTable->GetRowNames();
    for (const FName& PerkID : RowNames)
    {
        if (amount > 0)
        {
            for (int32_t i = amount; i > 0; --i)
            {
                this->DBD_AddPerkToInventory(PerkID);
            }
        }
    }
}




void UDBDGameInstance::DBD_AddBloodPoints(int32_t count)
{
    // Retrieve the persistent data for the local player.
    // /* UNDEFINED ELEMENT */ - GetLocalPlayerPersistentData is a custom function.
    struct FPlayerPersistentData* PersistentData = this->GetLocalPlayerPersistentData();
    // Verify the data exists before proceeding.
    if (PersistentData == nullptr)
    {
        return;
    }

    // Define the source of the currency addition.
    // The assembly manually constructs a string "Cheat" here.
    FString Source = FString(TEXT("Cheat"));

    // Retrieve the player state.
    ADBDPlayerState* PlayerState = this->GetLocalPlayerState();

    // Add the experience points (BloodPoints) to the persistent data.
    PersistentData->AddExperience(count, Source, PlayerState);

    // Save the profile immediately.
    this->_playerDataFacade->SaveFullProfile(false);
}




void UDBDGameInstance::DBD_AddCamperSkulls(int32_t count)
{
    // Call the generic AddSkulls function.
    // The disassembly passes '0' as the third argument, which represents the Camper role.
    // /* UNDEFINED ELEMENT */
    this->DBD_AddSkulls(count, 0);
}




void UDBDGameInstance::DBD_AddEverythingToInventory()
{
    const FString ItemDBId = TEXT("/Game/Data/ItemDB.ItemDB");
    const FString AddonDBId = TEXT("/Game/Data/ItemAddonDB.ItemAddonDB");
    const FString PerkDBId = TEXT("/Game/Data/PerkDB.PerkDB");
    const FString OfferingDBId = TEXT("/Game/Data/OfferingDB.OfferingDB");

    TArray<FName> RowNames;
    UDataTable* TableToProcess = nullptr;

    if (UDBDDesignTunables::_databases.Contains(ItemDBId))
    {
        TableToProcess = UDBDDesignTunables::_databases[ItemDBId];
    }
    else
    {
        TableToProcess = nullptr;
    }

    RowNames = TableToProcess->GetRowNames();
    for (const FName& ItemID : RowNames)
    {
        this->DBD_AddItemToInventory(ItemID);
    }

    if (UDBDDesignTunables::_databases.Contains(AddonDBId))
    {
        TableToProcess = UDBDDesignTunables::_databases[AddonDBId];
    }
    else
    {
        TableToProcess = nullptr;
    }

    RowNames = TableToProcess->GetRowNames();
    for (const FName& AddonID : RowNames)
    {
        this->DBD_AddItemAddonToInventory(AddonID);
    }

    if (UDBDDesignTunables::_databases.Contains(PerkDBId))
    {
        TableToProcess = UDBDDesignTunables::_databases[PerkDBId];
    }
    else
    {
        TableToProcess = nullptr;
    }

    RowNames = TableToProcess->GetRowNames();
    for (const FName& PerkID : RowNames)
    {
        this->DBD_AddPerkToInventory(PerkID);
    }

    if (UDBDDesignTunables::_databases.Contains(OfferingDBId))
    {
        TableToProcess = UDBDDesignTunables::_databases[OfferingDBId];
    }
    else
    {
        TableToProcess = nullptr;
    }

    RowNames = TableToProcess->GetRowNames();
    for (const FName& OfferingID : RowNames)
    {
        this->DBD_AddOfferingToInventory(OfferingID);
    }
}




void UDBDGameInstance::DBD_AddFearTokens(int32_t count)
{
    // 1. Get the data structure
    FPlayerPersistentData* playerData = this->GetLocalPlayerPersistentData();
    // Null check (safety)
    if (playerData == nullptr)
    {
        return;
    }

    // 2. Get the hard cap for tokens
    int32_t maxTokens = playerData->GetMaxFearTokens();

    // 3. Get current tokens from offset 0x300
    int32_t currentTokens = playerData->SavedData.LocalData._fearTokens;
    
    // 4. Calculate proposed new amount
    int32_t newAmount = currentTokens + count;

    // 5. Clamping Logic
    // If the addition resulted in a negative number, floor it at 0.
    if (newAmount < 0)
    {
        newAmount = 0;
    }
    // If the new amount is still less than max, keep it.
    // If it is greater than max, cap it at maxTokens.
    else if (newAmount > maxTokens)
    {
        newAmount = maxTokens;
    }

    // 6. Write back to memory
    playerData->SavedData.LocalData._fearTokens = newAmount;

    // 7. Save the profile
    this->_playerDataFacade->SaveFullProfile(false);
}




void UDBDGameInstance::DBD_AddItemAddonToInventory(FName ItemAddonID)
{
    // 1. Retrieve the Item Data from Design Tunables
    // Accessing 'DesignTunables' at offset 0xf0 based on disassembly [rcx+0xf0]
    // The return type is inferred as a struct/class containing 'Role' (0xd8) and 'DisplayName' (0x18)
    /* UNDEFINED ELEMENT - UDBDDesignTunables::GetItemAddonData is a custom function */
    FItemAddonProperties* itemAddonData = this->DesignTunables->GetItemAddonData(ItemAddonID);

    // 2. Validate Item Data. If null, handle error.
    if (itemAddonData == nullptr)
    {
        FString errorMessage = FString::Printf(TEXT("Invalid addon ID"));
        GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, errorMessage);
        return;
    }

    // 3. Get Local Player State
    /* UNDEFINED ELEMENT - Custom helper function in this GameInstance */
    ADBDPlayerState* localPlayerState = this->GetLocalPlayerState();

    // 4. Determine Player Role
    // The disassembly (14024efaf - 14024f00e) performs a raw inline IsValid check 
    // using GUObjectArray logic and checks specific internal flags (byte+0x140).
    // We translate this to the standard UE4 IsValid check and retrieval of the role.
    EPlayerRole playerGameRole = EPlayerRole::VE_None;

    if (IsValid(localPlayerState) == true && localPlayerState->IsActorBeingDestroyed() == false && IsValid(localPlayerState) == true)
    {
        playerGameRole = localPlayerState->GameRole;
    }

    // 5. Get Saved Profile Data
    /* UNDEFINED ELEMENT - Custom function to retrieve save data */
    FCharacterSavedProfileData* savedProfileData = this->GetCharacterSavedProfileDataForPlayerState(localPlayerState);
    if (savedProfileData == nullptr)
    {
        return;
    }

    // 6. Check Role Compatibility
    // Accessing 'Role' from itemAddonData at offset 0xd8 based on disassembly [rsi+0xd8]
    // Logic: If the item has a specific role (not None/0), it must match the player's role.
    EPlayerRole itemRole = itemAddonData->Role;
    if (itemRole != EPlayerRole::VE_None)
    {
        if (itemRole != playerGameRole)
        {
            return;
        }
    }

    // 7. Add Item to Inventory
    // Call FCharacterSavedProfileData::AddNamedItemToInventory
    savedProfileData->AddNamedItemToInventory(ItemAddonID);

    // 8. Prepare Success Message
    // Accessing 'DisplayName' (FText) at offset 0x18 based on disassembly [rsi+0x18]
    FString itemName = itemAddonData->DisplayName.ToString();
    FString successMessage = FString::Printf(TEXT("Added item addon %s"), *itemName);

    // 9. Display Success Message
    GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, successMessage);
}




void UDBDGameInstance::DBD_AddItemToInventory(FName ItemID)
{
    // 1. Retrieve the Item Data from Design Tunables
    // Accessing 'DesignTunables' at offset 0xf0.
    // The disassembly sets r8b to 1 before the call (14024f142), indicating a boolean 'true' second argument.
    /* UNDEFINED ELEMENT - UDBDDesignTunables::GetItemData is a custom function */
    FItemData* itemData = this->DesignTunables->GetItemData(ItemID, true);

    // 2. Validate Item Data. If null, handle error.
    if (itemData == nullptr)
    {
        FString errorMessage = FString::Printf(TEXT("Invalid item ID"));
        GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, errorMessage);
        return;
    }

    // 3. Get Local Player State
    /* UNDEFINED ELEMENT - Custom helper function in this GameInstance */
    ADBDPlayerState* localPlayerState = this->GetLocalPlayerState();

    // 4. Determine Player Role
    // The disassembly performs manual IsValid checks on the UObjectArray and internal flags.
    EPlayerRole playerGameRole = EPlayerRole::VE_None;

    if (IsValid(localPlayerState) == true && localPlayerState->IsActorBeingDestroyed() == false && IsValid(localPlayerState) == true)
    {
        playerGameRole = localPlayerState->GameRole;
    }

    // 5. Get Saved Profile Data
    /* UNDEFINED ELEMENT - Custom function to retrieve save data */
    FCharacterSavedProfileData* savedProfileData = this->GetCharacterSavedProfileDataForPlayerState(localPlayerState);

    if (savedProfileData == nullptr)
    {
        return;
    }

    // 6. Check Role Compatibility
    // Accessing 'Role' from itemData at offset 0xd8 based on disassembly [rsi+0xd8]
    // Logic: If the item has a specific role requirement (not None/0), it must match the player's role.
    EPlayerRole itemRole = itemData->Role;
    if (itemRole != EPlayerRole::VE_None)
    {
        if (itemRole != playerGameRole)
        {
            return;
        }
    }

    // 7. Add Item to Inventory
    // Call FCharacterSavedProfileData::AddNamedItemToInventory
    savedProfileData->AddNamedItemToInventory(ItemID);

    // 8. Prepare Success Message
    // Accessing 'DisplayName' (FText) at offset 0x18 based on disassembly [rsi+0x18]
    FString itemName = itemData->DisplayName.ToString();
    FString successMessage = FString::Printf(TEXT("Added item %s"), *itemName);

    // 9. Display Success Message
    // Display success message in Green (FColor::Green)
    GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, successMessage);
}




void UDBDGameInstance::DBD_AddOfferingToInventory(FName ItemID)
{
    // 1. Retrieve the Offering Data from Design Tunables
    // Accessing 'DesignTunables' at offset 0xf0.
    // The disassembly sets r8b to 1 before the call (14024f302), indicating a boolean 'true' second argument.
    /* UNDEFINED ELEMENT - UDBDDesignTunables::GetOfferingData is a custom function */
    FOfferingProperties* offeringData = this->DesignTunables->GetOfferingData(ItemID, true);

    // 2. Validate Offering Data. If null, handle error.
    if (offeringData == nullptr)
    {
        FString errorMessage = FString::Printf(TEXT("Invalid item ID"));
        GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, errorMessage);
        return;
    }

    // 3. Get Local Player State
    /* UNDEFINED ELEMENT - Custom helper function in this GameInstance */
    ADBDPlayerState* localPlayerState = this->GetLocalPlayerState();

    // 4. Determine Player Role
    // The disassembly performs manual IsValid checks on the UObjectArray and internal flags.
    EPlayerRole playerGameRole = EPlayerRole::VE_None;

    if (IsValid(localPlayerState) == true && localPlayerState->IsActorBeingDestroyed() == false && IsValid(localPlayerState) == true)
    {
        playerGameRole = localPlayerState->GameRole;
    }

    // 5. Check Save Data Validity
    // The code first checks if save data exists before checking roles.
    /* UNDEFINED ELEMENT - Custom function to retrieve save data */
    if (this->GetCharacterSavedProfileDataForPlayerState(localPlayerState) == nullptr)
    {
        return;
    }

    // 6. Check Role Compatibility
    // Accessing 'Role' from offeringData at offset 0xd8 based on disassembly [rsi+0xd8]
    // Logic: If the offering has a specific role requirement (not None/0), it must match the player's role.
    EPlayerRole offeringRole = offeringData->Role;
    if (offeringRole != EPlayerRole::VE_None)
    {
        if (offeringRole != playerGameRole)
        {
            return;
        }
    }

    // 7. Re-acquire Data and Add Item
    // Note: The disassembly explicitly calls GetLocalPlayerState and GetCharacterSavedProfileDataForPlayerState 
    // AGAIN here (14024f3bb - 14024f3c6) before adding the item, despite having done so earlier.
    ADBDPlayerState* currentPlayerState = this->GetLocalPlayerState();
    FCharacterSavedProfileData* savedProfileData = this->GetCharacterSavedProfileDataForPlayerState(currentPlayerState);
    
    // Call FCharacterSavedProfileData::AddNamedItemToInventory
    savedProfileData->AddNamedItemToInventory(ItemID);

    // 8. Prepare Success Message
    // Accessing 'DisplayName' (FText) at offset 0x18 based on disassembly [rsi+0x18]
    FString offeringName = offeringData->DisplayName.ToString();
    FString successMessage = FString::Printf(TEXT("Added offering %s"), *offeringName);

    // 9. Display Success Message
    // Display success message in Green (FColor::Green)
    GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, successMessage);
}




void UDBDGameInstance::DBD_AddPerkToInventory(FName PerkID)
{
    // 1. Retrieve the Perk Data from Design Tunables
    // Accessing 'DesignTunables' at offset 0xf0.
    // The disassembly sets r8b to 1 before the call (14024f4d2), indicating a boolean 'true' second argument.
    /* UNDEFINED ELEMENT - UDBDDesignTunables::GetPerkData is a custom function */
    FPerkProperties* perkData = this->DesignTunables->GetPerkData(PerkID, true);

    // 2. Validate Perk Data. If null, handle error.
    if (perkData == nullptr)
    {
        FString errorMessage = FString::Printf(TEXT("Invalid perk ID"));
        GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, errorMessage);
        return;
    }

    // 3. Get Local Player State
    /* UNDEFINED ELEMENT - Custom helper function in this GameInstance */
    ADBDPlayerState* localPlayerState = this->GetLocalPlayerState();

    // 4. Determine Player Role
    // The disassembly performs manual IsValid checks on the UObjectArray and internal flags.
    EPlayerRole playerGameRole = EPlayerRole::VE_None;

    if (IsValid(localPlayerState) == true && localPlayerState->IsActorBeingDestroyed() == false && IsValid(localPlayerState) == true)
    {
        playerGameRole = localPlayerState->GameRole;
    }

    // 5. Get Saved Profile Data
    /* UNDEFINED ELEMENT - Custom function to retrieve save data */
    FCharacterSavedProfileData* savedProfileData = this->GetCharacterSavedProfileDataForPlayerState(localPlayerState);

    if (savedProfileData == nullptr)
    {
        return;
    }

    // 6. Check Role Compatibility
    // Accessing 'Role' from perkData at offset 0xd8 based on disassembly [rbx+0xd8]
    EPlayerRole perkRole = perkData->Role;

    if (perkRole != EPlayerRole::VE_None)
    {
        if (perkRole != playerGameRole)
        {
            return;
        }
    }

    // 7. Check Perk Tags (Restriction Check)
    const FName RestrictedTag(TEXT("Disabled"));
    for (const FName& Tag : perkData->Tags)
    {
        // Comparing raw FName values (pointers in UE4 often optimize to index comparisons)
        if (Tag == RestrictedTag)
        {
            return;
        }
    }

    // 8. Add Perk to Inventory
    // Call FCharacterSavedProfileData::AddNamedItemToInventory
    savedProfileData->AddNamedItemToInventory(PerkID);

    // 9. Prepare Success Message
    // Accessing 'DisplayName' (FText) at offset 0x18 based on disassembly [rbx+0x18]
    FString perkName = perkData->DisplayName.ToString();
    FString successMessage = FString::Printf(TEXT("Added perk %s"), *perkName);

    // 10. Display Success Message
    // Display success message in Green (FColor::Green)
    GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Green, successMessage);
}




void UDBDGameInstance::DBD_AddSkulls(int32_t camperSkullsCount, int32_t slasherSkullsCount)
{
    ULocalPlayer* localPlayer = this->GetLocalPlayerByIndex(0);
    TSharedPtr<const FUniqueNetId> uniqueNetId = localPlayer->GetPreferredUniqueNetId();

    FOnlineLeaderboardWrite writeObject;
    writeObject.SetIntStat(DBDProfileStats::DBD_CAMPER_SKULLS, camperSkullsCount);
    writeObject.SetIntStat(DBDProfileStats::DBD_KILLER_SKULLS, slasherSkullsCount);

    this->PlayerProfileDAL->UpdatePlayerStats(uniqueNetId.ToSharedRef(), writeObject);
    this->PlayerProfileDAL->UploadCurrentPlayerStats();

    FPlayerPersistentData* persistentData = this->GetLocalPlayerPersistentData();
    if (persistentData)
    {
        persistentData->SavedData.SharedData.SlasherSkulls += slasherSkullsCount;
        persistentData->SavedData.SharedData.CamperSkulls += camperSkullsCount;
    }

    APlayerController* playerController = localPlayer->PlayerController;
    if (playerController)
    {
        ADBDPlayerControllerBase* dbdController = Cast<ADBDPlayerControllerBase>(playerController);
        if (IsValid(dbdController) == true && dbdController->IsActorBeingDestroyed() == false && IsValid(dbdController) == true)
        {
            dbdController->Local_LoadProfileStats();
        }
    }
}




void UDBDGameInstance::DBD_AddSlasherSkulls(int32_t count)
{
    this->DBD_AddSkulls(0, count);
}




void UDBDGameInstance::DBD_AddToRitual(int32_t index, float value)
{
    ADBDPlayerState* PlayerState = this->GetLocalPlayerState();
    if (PlayerState == nullptr)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == true || PlayerState->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == false)
    {
        PlayerState->RitualHandler->CheatAddToRitual(index, value);
    }
}




void UDBDGameInstance::DBD_AddToStat(FName statName, float amount)
{
    ULocalPlayer* LocalPlayer = this->GetLocalPlayerByIndex(0);
    TSharedPtr<const FUniqueNetId> UniqueNetId = LocalPlayer->GetPreferredUniqueNetId();

    FOnlineLeaderboardWrite WriteObject;
    FString FloatSuffix = TEXT("_float");
    FString StatNameStr = statName.ToString();
    int32 FoundIndex = StatNameStr.Find(FloatSuffix, ESearchCase::IgnoreCase, ESearchDir::FromStart, -1);

    if (FoundIndex == -1)
    {
        WriteObject.SetIntStat(statName, (int32)amount);
    }
    else
    {
        WriteObject.SetFloatStat(statName, amount);
    }

    this->PlayerProfileDAL->UpdatePlayerStats(UniqueNetId.ToSharedRef(), WriteObject);
    this->PlayerProfileDAL->UploadCurrentPlayerStats();

    APlayerController* PlayerController = LocalPlayer->PlayerController;
    if (PlayerController)
    {
        ADBDPlayerControllerBase* DBDController = Cast<ADBDPlayerControllerBase>(PlayerController);
        if (IsValid(DBDController) == true && DBDController->IsActorBeingDestroyed() == false && IsValid(DBDController) == true)
        {
            DBDController->Local_LoadProfileStats();
        }
    }
}




void UDBDGameInstance::DBD_AnalyticsTest()
{
    // Initialize a string variable with the value "Test".
    // The assembly at 14024fcec (ResizeGrow) and 14024fd15 (Convert) represents the constructor of FString from a literal.
    FString InProgressType = TEXT("Test");

    // Initialize an empty array of analytics attributes.
    // 14024fd1f: The stack space is zeroed out, representing an empty TArray constructor.
    TArray<FAnalyticsEventAttribute> attr;

    // Call the static function to record client progress.
    // 14024fd2e call UDBDAnalytics::RecordClientProgress
    // RCX = Address of InProgressType
    // RDX = Address of attr
    UDBDAnalytics::RecordClientProgress(InProgressType, attr);

    // End of function. 
    // The code from 14024fd33 to 14024fd85 in disassembly is the automatic destruction (destructors) 
    // of 'attr' and 'InProgressType' as they go out of scope.
    // The loop in disassembly iterates through 'attr' to free potential FStrings inside FAnalyticsEventAttribute,
    // then frees the array buffer, and finally frees the 'InProgressType' string buffer.
}




void UDBDGameInstance::DBD_AssignNewRitual()
{
    ADBDPlayerState* PlayerState = this->GetLocalPlayerState();
    if (PlayerState == nullptr)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == true || PlayerState->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == false)
    {
        PlayerState->RitualHandler->AssignNewRitual();
    }
}




void UDBDGameInstance::DBD_ChangeSteamOverlayPosition(int32_t position, int32_t verticalOffset, int32_t horizontalOffset)
{
    FName ModuleName = FName(TEXT("OnlinePresence"));
    IOnlinePresencePlugin& OnlinePresencePlugin = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(ModuleName);
    OnlinePresencePlugin.SetNotificationPosition(static_cast<EPresenceNotificationPosition>(position));
}




void UDBDGameInstance::DBD_CheckForNewContent() const
{
    if (this->_contextSystem == nullptr)
    {
        return;
    }

    IOnlinePresencePlugin::DataStore()->GetLocalAppBuildId();

    UGameUserSettings* GenericSettings = UEngine::GetGameUserSettings(GEngine);
    if (GenericSettings == nullptr)
    {
        return;
    }

    UDBDGameUserSettings* DBDSettings = Cast<UDBDGameUserSettings>(GenericSettings);
    if (DBDSettings == nullptr)
    {
        return;
    }

    if (DBDSettings->IsPendingKill())
    {
        return;
    }

    TArray<FNewContentDetails*> NewContentDetailsArray = this->DesignTunables->GetNewContentDetails();

    if (NewContentDetailsArray.Num() > 0)
    {
        int32 MaxWeightFound = -1;
        for (int32 Index = 0; Index < NewContentDetailsArray.Num(); Index++)
        {
            FNewContentDetails* ContentItem = NewContentDetailsArray[Index];
            if (ContentItem)
            {
                int32 ItemWeight = ContentItem->Weight;
                if (ItemWeight >= MaxWeightFound)
                {
                    MaxWeightFound = ItemWeight;
                }
            }
        }

        if (MaxWeightFound != DBDSettings->HighestWeightSeenNews)
        {
            UGameFlowContextSystem* ContextSystem = this->_contextSystem;
            std::shared_ptr<CTX::ContextGroup> PromptContextGroup = ContextSystem->m_SystemPromptsContextGroup;
            PromptContextGroup->RequestTransition(1, 0x5C, true);
        }
    }
}




void UDBDGameInstance::DBD_ClearInventory()
{
    ADBDPlayerState* LocalPlayerState = this->GetLocalPlayerState();
    FCharacterSavedProfileData* CharacterSavedProfileData = this->GetCharacterSavedProfileDataForPlayerState(LocalPlayerState);
    CharacterSavedProfileData->RemoveAllInventoryNamed([](FName) { return true; });
}




void UDBDGameInstance::DBD_DestroySteamInventory()
{
    UDBDPersistentData* PersistentData = this->_persistentData;
    TArray<FCloudInventoryItem>& CloudInventory = PersistentData->_cloudInventory;
    int32_t ArrayNum = CloudInventory.Num();
    if (ArrayNum == 0)
    {
        return;
    }

    TArray<FCloudInventoryItem> InventoryCopy = CloudInventory;
    for (const FCloudInventoryItem& CurrentItem : InventoryCopy)
    {
        TSharedRef<IDataStorePresenceSubsystem> DataStoreRef = IOnlinePresencePlugin::DataStore();
        IDataStorePresenceSubsystem* DataStoreObject = &DataStoreRef.Get();
        DataStoreObject->DestroyItem(CurrentItem.DefinitionId, 1);
    }
}




void UDBDGameInstance::DBD_DisplayCurrentUserStat(FName statName)
{
    ULocalPlayer* LocalPlayer = this->GetLocalPlayerByIndex(0);
    if (IsValid(LocalPlayer) == false)
    {
        return;
    }

    int32 Value = 0;
    bool bRetrievalSuccess = this->PlayerProfileDAL->GetCurrentPlayerStat(statName, &Value);

    FString DebugMessage;
    if (bRetrievalSuccess)
    {
        DebugMessage = FString::Printf(TEXT("%s : %i"), *statName.ToString(), Value);
    }
    else
    {
        DebugMessage = FString::Printf(TEXT("%s : Could not retrieve."), *statName.ToString());
    }

    GEngine->AddOnScreenDebugMessage(-1, 10.0f, FColor::Cyan, DebugMessage, true, FVector2D::UnitVector);
}




void UDBDGameInstance::DBD_DumpSessions()
{
    UWorld* World = this->GetWorld();
    if (IsValid(World) == false)
    {
        return;
    }

    AGameMode* AuthorityGameMode = World->AuthorityGameMode;
    if (AuthorityGameMode == nullptr)
    {
        return;
    }

    if (AuthorityGameMode->IsPendingKill() == true || AuthorityGameMode->IsActorBeingDestroyed() == true || AuthorityGameMode->IsPendingKill() == true)
    {
        return;
    }

    AGameSession* GameSession = AuthorityGameMode->GameSession;
    if (GameSession == nullptr)
    {
        return;
    }

    if (GameSession->IsA(ADBDGameSession::StaticClass()) == false)
    {
        return;
    }

    if (GameSession->IsPendingKill() == true || GameSession->IsActorBeingDestroyed() == true || GameSession->IsPendingKill() == true)
    {
        return;
    }

    GameSession->DumpSessionState();
}




void UDBDGameInstance::DBD_GenerateBloodWeb(int32 level)
{
    ADBDPlayerState* localPlayerState = this->GetLocalPlayerState();
    FCharacterSavedProfileData* characterSavedProfileData = this->GetCharacterSavedProfileDataForPlayerState(localPlayerState);
    if (characterSavedProfileData == nullptr)
    {
        return;
    }

    characterSavedProfileData->BloodWebLevel = level;
    this->GetBloodWebManager()->BuildWebInPlace();
    this->_playerDataFacade->SaveFullProfile(false);
}




void UDBDGameInstance::DBD_GenerateNewRandomRitual()
{
    ADBDPlayerState* PlayerState = this->GetLocalPlayerState();
    if (PlayerState == nullptr)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == true || PlayerState->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == false)
    {
        FDateTime CurrentTime = FDateTime::UtcNow();
        PlayerState->RitualHandler->TryGenerateCachedRitual(CurrentTime, true, true);
    }
}




void UDBDGameInstance::DBD_GenerateNewRitual(FName name)
{
    ADBDPlayerState* PlayerState = this->GetLocalPlayerState();
    if (PlayerState == nullptr)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == true || PlayerState->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == false)
    {
        PlayerState->RitualHandler->TryGenerateCachedRitualWithKey(name);
    }
}




void UDBDGameInstance::DBD_GetRegion()
{
    this->RegionFinder->GetBestRegion();
}




void UDBDGameInstance::DBD_GotoSplashScreen(bool showDefaultDialogueOnSplashScreen)
{
    UGameFlowContextSystem* contextSystem = this->_contextSystem;
    std::shared_ptr<CTX::ContextGroup> gameFlowContextGroup = contextSystem->m_GameFlowContextGroup;

    if (Scaleform::GFx::AS3::VectorBase<long>::GetArraySize(gameFlowContextGroup.get()) != 13)
    {
        std::shared_ptr<CTX::ContextGroup> overlayContextGroup = this->_contextSystem->m_OverlayContextGroup;
        overlayContextGroup->RequestContextEnd();

        this->SetIsDisconnected(false);
        this->_isProfileOffline = false;

        uint32_t transitionId = 41;
        if (showDefaultDialogueOnSplashScreen == false)
        {
            transitionId = 45;
        }

        this->TravelToSplashScreen(transitionId);
    }
}




void UDBDGameInstance::DBD_LeaveMatch()
{
    UGameFlowContextSystem* contextSystem = this->_contextSystem;
    std::shared_ptr<CTX::ContextGroup> gameFlowContextGroup = contextSystem->m_GameFlowContextGroup;

    if (Scaleform::GFx::AS3::VectorBase<long>::GetArraySize(gameFlowContextGroup.get()) == 3 ||
        Scaleform::GFx::AS3::VectorBase<long>::GetArraySize(gameFlowContextGroup.get()) == 5)
    {
        ADBDPlayerController* LocalPC = Cast<ADBDPlayerController>(this->GetLocalDBDPlayerController());
        if (IsValid(LocalPC) == true && LocalPC->IsActorBeingDestroyed() == false && IsValid(LocalPC) == true)
        {
            UWorld* World = this->GetWorld();
            if (IsValid(World) == true)
            {
                ADBDPlayerState* LocalPS = this->GetLocalPlayerState();
                if (IsValid(LocalPS) == true && LocalPS->IsActorBeingDestroyed() == false && IsValid(LocalPS) == true)
                {
                    LocalPS->Local_SetAsLeftMatch();
                }

                LocalPC->Server_LeaveGame();
                LocalPC->Client_GameEnded();

                if (this->GetWorld()->InternalGetNetMode() == ENetMode::NM_ListenServer)
                {
                    LocalPC->Server_EndGame(true);
                }

                this->OnGameRoundOver();
            }
        }

        std::shared_ptr<CTX::ContextGroup> overlayContextGroup = this->_contextSystem->m_OverlayContextGroup;
        overlayContextGroup->RequestContextEnd();

        std::shared_ptr<CTX::ContextGroup> navigationContextGroup = this->_contextSystem->m_NavigationContextGroup;
        navigationContextGroup->RequestTransition(1, 0, 1);

        gameFlowContextGroup->RequestTransition(4, 2, 1);
    }
}




void UDBDGameInstance::DBD_LogBloodWebDefinition()
{
    UDBDBloodWebDefinition* NewBloodWebDefinition = NewObject<UDBDBloodWebDefinition>(GetTransientPackage());
    NewBloodWebDefinition->LogToConsole();
}




void UDBDGameInstance::DBD_PrintAudioConfig() const
{
    FAkAudioDevice* AudioDevice = FAkAudioDevice::Get();
    if (AudioDevice == nullptr)
    {
        return;
    }

    const TCHAR* PanningRuleString = TEXT("Headphones");
    if (AudioDevice->GetPanningRule() == AkPanningRule_Speakers)
    {
        PanningRuleString = TEXT("Speakers");
    }

    FString PanningOutput = FString::Printf(TEXT("Panning Rule: %s"), PanningRuleString);
    GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, PanningOutput);

    AkChannelConfig Config;
    AudioDevice->GetSpeakerConfiguration(Config);

    FString NumChannelsOutput = FString::Printf(TEXT("NumChannels: %i"), Config.uNumChannels);
    GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, NumChannelsOutput);

    uint32 RawConfigValue = *reinterpret_cast<uint32*>(&Config);
    uint32 ConfigTypeIndex = RawConfigValue >> 12;

    const TCHAR* ConfigName = TEXT("None");
    if (ConfigTypeIndex == 3)
    {
        ConfigName = TEXT("Stereo");
    }
    else if (ConfigTypeIndex == 4)
    {
        ConfigName = TEXT("Mono");
    }
    else if (ConfigTypeIndex == 0x60F)
    {
        ConfigName = TEXT("5.1");
    }
    else if (ConfigTypeIndex == 0x63F)
    {
        ConfigName = TEXT("7.1");
    }
    else
    {
        ConfigName = TEXT("None");
    }

    FString ConfigOutput = FString::Printf(TEXT("Config: %s"), ConfigName);
    GEngine->AddOnScreenDebugMessage(-1, 5.0f, FColor::Red, ConfigOutput);
}




void UDBDGameInstance::DBD_RemoveRitual(FName toRemove)
{
    ADBDPlayerState* PlayerState = this->GetLocalPlayerState();
    if (PlayerState == nullptr)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == true || PlayerState->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == false)
    {
        PlayerState->RitualHandler->DismissRitual(toRemove);
    }
}




void UDBDGameInstance::DBD_ResetAllRituals()
{
    ADBDPlayerState* PlayerState = this->GetLocalPlayerState();
    if (PlayerState == nullptr)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == true || PlayerState->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (PlayerState->IsPendingKill() == false)
    {
        PlayerState->RitualHandler->ResetRituals();
    }
}




void UDBDGameInstance::DBD_ResetCurrentUserStat(FName statName, bool andUpload)
{
    ULocalPlayer* LocalPlayer = this->GetLocalPlayerByIndex(0);
    if (LocalPlayer == nullptr || LocalPlayer->IsPendingKill() == true)
    {
        return;
    }

    this->PlayerProfileDAL->ResetCurrentPlayerStat(statName, andUpload);
}




void UDBDGameInstance::DBD_ResetCurrentUserStats(bool andUpload, bool andUpdateData)
{
    ULocalPlayer* LocalPlayer = this->GetLocalPlayerByIndex(0);
    if (LocalPlayer == nullptr || LocalPlayer->IsPendingKill() == true)
    {
        return;
    }

    TSharedPtr<const FUniqueNetId> UniqueNetId = LocalPlayer->GetPreferredUniqueNetId();
    this->PlayerProfileDAL->ResetCurrentPlayerStats(UniqueNetId.ToSharedRef(), 1, andUpload);

    APlayerController* PlayerController = LocalPlayer->PlayerController;
    if (PlayerController)
    {
        ADBDPlayerControllerBase* DBDController = Cast<ADBDPlayerControllerBase>(PlayerController);
        if (IsValid(DBDController) == true && DBDController->IsActorBeingDestroyed() == false && IsValid(DBDController) == true)
        {
            if (andUpdateData != 0)
            {
                DBDController->Local_LoadProfileStats();
            }
        }
    }
}




void UDBDGameInstance::DBD_ResetInventory()
{
    ADBDPlayerState* LocalPlayerState = this->GetLocalPlayerState();
    FCharacterSavedProfileData* SavedProfileData = this->GetCharacterSavedProfileDataForPlayerState(LocalPlayerState);
    if (SavedProfileData == nullptr)
    {
        return;
    }

    SavedProfileData->RemoveAllInventoryNamed([](FName) { return true; });
    this->_playerDataFacade->SaveFullProfile(false);
}




void UDBDGameInstance::DBD_SendFriendInvite()
{
    FName SubsystemName = NAME_None;
    IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get(SubsystemName);
    if (OnlineSubsystem == nullptr)
    {
        return;
    }

    if (this->_persistentData == nullptr)
    {
        return;
    }

    if (this->_persistentData->IsPendingKill() == true)
    {
        return;
    }

    IOnlineExternalUIPtr ExternalUIInterface = OnlineSubsystem->GetExternalUIInterface();
    if (ExternalUIInterface.IsValid())
    {
        UOnlineSystemHandler* OnlineSystemHandler = this->GetOnlineSystemHandler();
        ULocalPlayer* LocalPlayer = this->GetLocalPlayer();
        ExternalUIInterface->ShowInviteUI(LocalPlayer->ControllerId, OnlineSystemHandler->_sessionName);
    }
}




void UDBDGameInstance::DBD_SetBonusEventsDate(FString dateString)
{
    FDateTime ParsedDate(1, 1, 1, 0, 0, 0, 0);
    FDateTime::ParseIso8601(*dateString, ParsedDate);
    this->BonusPointsEvents = this->DesignTunables->GetBonusPointsEvents(ParsedDate);
    this->ShouldRequestBonusPointsEvents = false;
}




void UDBDGameInstance::DBD_SetCursorDefaultSpeed(float value)
{
    // 1. Check if the AnalogCursor is valid.
    // Accessing member variable AnalogCursor at offset 0x380.
    // In UE4, if this is a TSharedPtr, we access the internal object.
    if (this->AnalogCursor.IsValid())
    {
        // 2. Forward the call to the Analog Cursor instance.
        // ASM: jne FDBDAnalogCursor::SetCursorDefaultSpeed
        // The compiler optimized this into a tail call because the arguments match.
        this->AnalogCursor->SetCursorDefaultSpeed(value);
    }
}




void UDBDGameInstance::DBD_SetCursorStickIgnore(float value)
{
    // 1. Check if the AnalogCursor is valid.
    // Accessing member variable AnalogCursor at offset 0x380.
    if (this->AnalogCursor.IsValid())
    {
        // 2. Forward the call to the Analog Cursor instance.
        // ASM: jne FDBDAnalogCursor::SetCursorStickIgnore
        // The compiler optimized this into a tail call.
        this->AnalogCursor->SetCursorStickIgnore(value);
    }
}




void UDBDGameInstance::DBD_SetCursorStickySpeed(float value)
{
    // 1. Check if the AnalogCursor is valid.
    // Accessing member variable AnalogCursor at offset 0x380.
    if (this->AnalogCursor.IsValid())
    {
        // 2. Forward the call to the Analog Cursor instance.
        // ASM: jne FDBDAnalogCursor::SetCursorStickySpeed
        // Tail call optimization passes 'this' (the cursor object) and 'value' directly.
        this->AnalogCursor->SetCursorStickySpeed(value);
    }
}




void UDBDGameInstance::DBD_SetStatsUploadEnabled(bool enabled)
{
    // 1. Set the internal flag.
    // ASM: mov byte [rcx+0x60a], dl
    // Accessing member variable _achievementStatsUploadEnabled at offset 0x60a.
    this->_achievementStatsUploadEnabled = enabled;
}




void UDBDGameInstance::DBD_StartQuickPlay()
{
    UGameFlowContextSystem* contextSystem = this->_contextSystem;
    std::shared_ptr<CTX::ContextGroup> gameFlowContextGroup = contextSystem->m_GameFlowContextGroup;

    if (Scaleform::GFx::AS3::VectorBase<long>::GetArraySize(gameFlowContextGroup.get()) == 14 ||
        Scaleform::GFx::AS3::VectorBase<long>::GetArraySize(gameFlowContextGroup.get()) == 1)
    {
        std::shared_ptr<CTX::ContextGroup> overlayContextGroup = this->_contextSystem->m_OverlayContextGroup;
        overlayContextGroup->RequestContextEnd();

        std::shared_ptr<CTX::ContextGroup> systemPromptsContextGroup = this->_contextSystem->m_SystemPromptsContextGroup;
        systemPromptsContextGroup->RequestContextEnd();

        gameFlowContextGroup->RequestTransition(1, 0, 1);

        std::shared_ptr<CTX::ContextGroup> navigationContextGroup = this->_contextSystem->m_NavigationContextGroup;
        navigationContextGroup->RequestTransition(2, 0x47, 1);
    }
}




void UDBDGameInstance::DBD_TestDiceRoll(float BaseProbability, float MultiplicativeModifier, float AdditiveModifier)
{
    // The disassembly clears the first argument (ECX = 0) and performs a jump (tail call) to the dice roller.
    // This indicates that the DiceRoller function accepts a context object as the first parameter, 
    // which is explicitly set to nullptr in this test function.

    /* UNDEFINED ELEMENT */
    UDBDDiceRoller::CalculateRollResult(nullptr, BaseProbability, MultiplicativeModifier, AdditiveModifier);
}




void UDBDGameInstance::DBD_TestRegion()
{
    // Access the RegionFinder member variable.
    // The assembly performs a tail call (JMP) to PingRegions, effectively passing
    // 'this->RegionFinder' as the 'this' pointer for the function call.
    // No null check is performed on the pointer before the call.

    /* UNDEFINED ELEMENT */
    this->RegionFinder->PingRegions();
}




void UDBDGameInstance::DBD_TestSaveFile(FString name)
{
    FString LongFileName = FPaths::GameSavedDir() + TEXT("Test/LongJson.txt");

    FString JsonString;
    DBDSaveUtils::DBDPersistentDataToJsonString(&this->_persistentData->_localPlayerPersistentData.SavedData, JsonString, 0);
    FFileHelper::SaveStringToFile(JsonString, *LongFileName, FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get());

    FString ShortFileName = FPaths::GameSavedDir() + TEXT("Test/ShortJson.txt");
    DBDSaveUtils::DBDPersistentDataToJsonStringCondensed(&this->_persistentData->_localPlayerPersistentData.SavedData, JsonString);
    FFileHelper::SaveStringToFile(JsonString, *ShortFileName, FFileHelper::EEncodingOptions::AutoDetect, &IFileManager::Get());
}




void UDBDGameInstance::DBD_TestTickedDiceRoll(float BaseProbability, float ticks, float MultiplicativeModifier, float AdditiveModifier)
{
    // The disassembly clears the first argument (ECX = 0) and performs a jump (tail call) to the dice roller.
    // This indicates that the DiceRoller function accepts a context object as the first parameter, 
    // which is explicitly set to nullptr in this test function.

    /* UNDEFINED ELEMENT */
    UDBDDiceRoller::CalculateTickedRollResult(nullptr, BaseProbability, ticks, MultiplicativeModifier, AdditiveModifier);
}




void UDBDGameInstance::DBD_ToggleOnlineRole()
{
    ADBDPlayerState* LocalPlayerState = this->GetLocalPlayerState();
    if (IsValid(LocalPlayerState) == false || LocalPlayerState->IsActorBeingDestroyed() == true || IsValid(LocalPlayerState) == false)
    {
        return;
    }

    EPlayerRole NewRole = (LocalPlayerState->GameRole == EPlayerRole::VE_Slasher) ? EPlayerRole::VE_Camper : EPlayerRole::VE_Slasher;
    LocalPlayerState->Server_SetGameRole(NewRole);
}




void UDBDGameInstance::DBD_UpdateSteamInventory()
{
    // Retrieve the DataStore subsystem from the OnlinePresencePlugin.
    // The disassembly indicates this returns a TSharedRef (or TSharedPtr assumed valid),
    // as it is accessed immediately without a null check.
    /* UNDEFINED ELEMENT */
    TSharedRef<IDataStorePresenceSubsystem> DataStore = IOnlinePresencePlugin::DataStore();

    // Call the virtual function at offset 0x178 (UpdateUserInventory).
    DataStore->UpdateUserInventory();

    // The TSharedRef goes out of scope here, triggering the reference counting cleanup 
    // observed in the disassembly (lines 14027b4fc - 14027b52d).
}




void UDBDGameInstance::EndAuthentication()
{
    // access _auth member
    // The assembly performs a null check followed by a validation of internal object flags 
    // via GUObjectArray. This is equivalent to the standard UE4 IsValid() check.
    if (IsValid(this->_auth))
    {
        /* UNDEFINED ELEMENT */
        this->_auth->CancelTickets();

        this->_auth = nullptr;
    }
}




void UDBDGameInstance::FinalNetworkConnectionCheck()
{
    if (this->_ConnectionStatus != EOnlineServerConnectionStatus::Type::NoNetworkConnection)
    {
        IOnlinePresencePlugin& OnlinePresence = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName(TEXT("OnlinePresence")));
        if (OnlinePresence.IsConnected() && this->IsMainProfileSignedIn(true))
        {
            UE_LOG(GameFlow, Warning, TEXT("FinalNetworkConnectionCheck: we are somehow still connected to a network. Reset Connection status from %d to %d"),
                (int32)this->_ConnectionStatus, (int32)EOnlineServerConnectionStatus::Type::Connected);

            this->_ConnectionStatus = EOnlineServerConnectionStatus::Type::Connected;
            return;
        }
    }

    this->_initializedFromCloud = false;
    this->ShowNetworkErrorPrompt();
    UE_LOG(GameFlow, Verbose, TEXT("vvv OnLeavingOnlineMultiplayer vvv"));
}




void UDBDGameInstance::FireSoundEvent(AActor* instigator, const FVector& location, bool shouldTrack, float audibleRange, ADBDPlayer* instigatingPlayer, bool isQuickAction)
{
    float finalAudibleRange = audibleRange;

    if (instigatingPlayer != nullptr)
    {
        if (instigatingPlayer->IsPendingKill() == false &&
            instigatingPlayer->IsActorBeingDestroyed() == false &&
            instigatingPlayer->IsPendingKill() == false &&
            instigatingPlayer->IsValidImpl() == true)
        {
            UPerkManager* perkManager = instigatingPlayer->GetPerkManager();

            EGameplayModifierType modifierType = EGameplayModifierType::VE_ModifyQuickActionLoudNoiseRange;
            if (isQuickAction == false)
            {
                modifierType = EGameplayModifierType::VE_ModifyLoudNoiseRangeFromSelf;
            }

            float modifierValue = perkManager->GetMultiplicativeModifierValue(modifierType);
            finalAudibleRange = finalAudibleRange * modifierValue;
        }
    }

    if (this->_soundEventSystem == nullptr)
    {
        return;
    }

    FVector locationCopy = location;
    this->_soundEventSystem->FireSoundEvent(instigator, locationCopy, shouldTrack, finalAudibleRange);
}




void UDBDGameInstance::ForceCloseGame()
{
    FSlateApplication::Get().CloseAllWindowsImmediately();
}




void UDBDGameInstance::GenerateBloodWebForCurrentCharacter()
{
    // Retrieve the pointer to the BloodWebManager from the current GameInstance.
    // Based on the disassembly, the result is moved to RCX, which acts as the 'this' pointer 
    // for the subsequent function call.
    /* UNDEFINED ELEMENT */
    UBloodwebManager* BloodWebManager = this->GetBloodWebManager();

    // Call the function to build the web.
    // The disassembly shows a 'jmp' instruction (tail call optimization) instead of a 'call' + 'ret'.
    // This means the function returns immediately after executing BuildWebInPlace.
    /* UNDEFINED ELEMENT */
    BloodWebManager->BuildWebInPlace();
}




AActor* UDBDGameInstance::GenerateLighting(FName mapTheme)
{
    // Call virtual function at index 0x21 (offset 0x108).
    // Based on the pseudo code return type, this retrieves the World context.
    /* UNDEFINED VTABLE */
    UWorld* World = this->GetWorld();

    // Retrieve the helper object responsible for lighting generation.
    /* UNDEFINED ELEMENT */
    ULightingHelper* LightingHelper = this->GetLightingHelper();

    // Generate the lighting actor using the helper, passing the World and mapTheme.
    // The result is saved to be returned later (stored in RBX in assembly).
    /* UNDEFINED ELEMENT */
    AActor* Result = LightingHelper->GenerateLighting(World, mapTheme);

    // Apply modifications from offerings. This function does not take arguments
    // other than 'this' and does not use the 'Result' variable.
    /* UNDEFINED ELEMENT */
    this->ApplyOfferingModification();

    // Return the actor generated by the lighting helper.
    return Result;
}




UDBDAuthentication* UDBDGameInstance::GetAuthentication()
{
    if (IsValid(this->_auth) == false)
    {
        FName AuthName = FName("authentication");
        this->_auth = NewObject<UDBDAuthentication>(this, UDBDAuthentication::StaticClass(), AuthName);
        this->_auth->Initialize(this);
    }

    return this->_auth;
}




FBloodWebPersistentData* UDBDGameInstance::GetBloodWebData() const
{
    ADBDPlayerState* PlayerState = this->GetLocalPlayerState();
    FCharacterSavedProfileData* SavedProfileData = this->GetCharacterSavedProfileDataForPlayerState(PlayerState);
    if (SavedProfileData == nullptr)
    {
        return nullptr;
    }

    return &SavedProfileData->BloodWebData;
}




UBloodwebManager* UDBDGameInstance::GetBloodWebManager()
{
    if (IsValid(this->BloodwebManager) == false)
    {
        FName ManagerName = FName("BloodwebManager");
        this->BloodwebManager = NewObject<UBloodwebManager>(this, UBloodwebManager::StaticClass(), ManagerName);
    }

    return this->BloodwebManager;
}




FName UDBDGameInstance::GetCharacterDefaultItem(int32 inCharacterIndex)
{
    // Retrieve the DesignTunables object stored in the GameInstance (offset 0xF0).
    /* UNDEFINED ELEMENT */
    UDBDDesignTunables* Tunables = this->DesignTunables;

    // Call the function to get the character description based on the index.
    // The DesignTunables object becomes the 'this' pointer for this call.
    /* UNDEFINED ELEMENT */
    struct FCharacterDescription* CharacterDescription = Tunables->GetCharacterDescription(inCharacterIndex);
    // Check if the pointer returned is null.
    if (CharacterDescription == nullptr)
    {
        // If no description is found, return "None".
        // The assembly invokes the FName constructor with "None" directly into the return memory.
        return FName("None");
    }

    // Return the DefaultItem field from the character description structure (offset 0xF0).
    /* UNDEFINED ELEMENT */
    return CharacterDescription->DefaultItem;
}




FCharacterSavedProfileData* UDBDGameInstance::GetCharacterSavedProfileDataForPlayerState(const ADBDPlayerState* playerState) const
{
    if (IsValid(playerState) == false || playerState->IsActorBeingDestroyed() == true || IsValid(playerState) == false)
    {
        return nullptr;
    }

    FPlayerPersistentData* persistentData = this->GetLocalPlayerPersistentData();
    if (persistentData == nullptr)
    {
        return nullptr;
    }

    int32 characterId = playerState->GetCurrentCharacterID();
    if (characterId < 0)
    {
        return nullptr;
    }

    return &persistentData->SavedData.LocalData.CharacterData.FindOrAdd(characterId);
}




bool UDBDGameInstance::GetCurrentGametypeAffectsProgression() const
{
    return (this->_persistentData->_gamePersistentData.SessionInfos.GameType & 0xFD) == EGameType::Online;
}




bool UDBDGameInstance::GetCurrentGametypeOnFriendInvite() const
{
    uint8_t gameType = this->_persistentData->_gamePersistentData.SessionInfos.GameType;
    return gameType == EGameType::PartyMode || gameType == EGameType::SurvivorGroup;
}




int32 UDBDGameInstance::GetDeadOrDisconnectedCampersCount(ADBDPlayerState* exception) const
{
    if (IsValid(exception) == false || exception->IsActorBeingDestroyed() == true || IsValid(exception) == false)
    {
        return 0;
    }

    FString ExceptionIdStr = exception->UniqueId->GetHexEncodedString();

    int32 ResultCount = 0;
    for (auto It = this->_cachePlayerStatus.CreateConstIterator(); It; ++It)
    {
        const FString& PlayerId = It.Key();
        const uint8 PlayerStatus = It.Value();

        if (PlayerId.Equals(ExceptionIdStr, ESearchCase::IgnoreCase))
        {
            continue;
        }

        if (PlayerStatus == 2 || PlayerStatus == 6 || PlayerStatus == 7)
        {
            ResultCount++;
        }
    }

    return ResultCount;
}




UDBDEasyAntiCheat* UDBDGameInstance::GetEAC() const
{
    return this->_eac;
}




ANetworkFenceActor* UDBDGameInstance::GetFence() const
{
    return this->_localFence.Get();
}




UClass* UDBDGameInstance::GetGameCharacterSynchronous(int32_t InCharacterIndex)
{
    FCharacterDescription* Description = UDBDDesignTunables::GetCharacterDescription(this->DesignTunables, InCharacterIndex);
    if (Description == nullptr)
    {
        return nullptr;
    }

    if (Description->GamePawn.Get() != nullptr)
    {
        return Description->GamePawn.Get();
    }

    return Cast<UClass>(this->AssetLoader.SynchronousLoad(Description->GamePawn.ToStringReference()));
}




ADBDGameState* UDBDGameInstance::GetGameState() const
{
    if (IsValid(this->GetWorld()) == false)
    {
        return nullptr;
    }

    AGameState* GameState = this->GetWorld()->GameState;
    if (GameState == nullptr)
    {
        return nullptr;
    }

    return Cast<ADBDGameState>(GameState);
}




TArray<ASlasherPlayer*> UDBDGameInstance::GetInGameKillers() const
{
    TArray<ASlasherPlayer*> InGameKillers;

    for (int32 Index = 0; Index < this->_players.Num(); Index++)
    {
        ADBDPlayer* PlayerCandidate = this->_players[Index];
        if (PlayerCandidate == nullptr)
        {
            continue;
        }

        ASlasherPlayer* SlasherPlayer = Cast<ASlasherPlayer>(PlayerCandidate);
        if (SlasherPlayer == nullptr)
        {
            continue;
        }

        if (SlasherPlayer->IsPendingKill() == true || SlasherPlayer->IsActorBeingDestroyed() == true || SlasherPlayer->IsPendingKill() == true || SlasherPlayer->IsValidImpl() == false || SlasherPlayer->IsInParadise() == true)
        {
            continue;
        }

        InGameKillers.Add(SlasherPlayer);
    }

    return InGameKillers;
}




TArray<ADBDPlayer*> UDBDGameInstance::GetInGamePlayers() const
{
    TArray<ADBDPlayer*> InGamePlayers;

    for (int32 Index = 0; Index < this->_players.Num(); Index++)
    {
        ADBDPlayer* PlayerCandidate = this->_players[Index];
        if (PlayerCandidate == nullptr)
        {
            continue;
        }

        if (PlayerCandidate->IsPendingKill() == true || PlayerCandidate->IsActorBeingDestroyed() == true || PlayerCandidate->IsPendingKill() == true || PlayerCandidate->IsValidImpl() == false || PlayerCandidate->IsInParadise() == true)
        {
            continue;
        }

        InGamePlayers.Add(PlayerCandidate);
    }

    return InGamePlayers;
}




TArray<ACamperPlayer*> UDBDGameInstance::GetInGameSurvivors() const
{
    // Initialize the return array
    // ASM: 140257bc0 mov qword [rdx], 0x0
    TArray<ACamperPlayer*> InGameSurvivors;

    // Iterate through the _players array stored in the GameInstance
    // ASM: 140257bd9 movsxd rax, dword [rcx+0x5f0] (ArrayNum)
    for (int32 Index = 0; Index < this->_players.Num(); Index++)
    {
        // Retrieve the player pointer from the array
        ADBDPlayer* PlayerCandidate = this->_players[Index];
        // Basic null check
        // ASM: 140257c03 test rbx, rbx
        if (PlayerCandidate == nullptr)
        {
            continue;
        }

        // Cast check
        // ASM: 140257c13 call ACamperPlayer::GetPrivateStaticClass
        // ASM: 140257c28 cmp ecx, dword [rax+0x8c] (ClassTree comparison)
        // This logic confirms we are casting to ACamperPlayer.
        ACamperPlayer* CamperPlayer = Cast<ACamperPlayer>(PlayerCandidate);

        // If the player is not an ACamperPlayer, skip to the next iteration
        if (CamperPlayer == nullptr)
        {
            continue;
        }

        if (CamperPlayer->IsPendingKill() == true || CamperPlayer->IsActorBeingDestroyed() == true || CamperPlayer->IsPendingKill() == true || CamperPlayer->IsValidImpl() == false || CamperPlayer->IsInParadise() == true)
        {
            continue;
        }

        // If all checks pass, add the CamperPlayer to the result list
        // ASM: 140257ca1 - 140257cb5 (Array Add logic)
        InGameSurvivors.Add(CamperPlayer);
    }

    return InGameSurvivors;
}




ADBDPlayerState* UDBDGameInstance::GetKillerPlayerState() const
{
    ADBDGameState* GameState = this->GetGameState();
    if (GameState == nullptr || GameState->IsPendingKill() == true || GameState->IsActorBeingDestroyed() == true || GameState->IsPendingKill() == true)
    {
        return nullptr;
    }

    for (int32 i = 0; i < GameState->PlayerArray.Num(); i++)
    {
        APlayerState* CurrentPlayerState = GameState->PlayerArray[i];
        if (CurrentPlayerState == nullptr)
        {
            continue;
        }

        ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(CurrentPlayerState);
        if (DBDPlayerState == nullptr)
        {
            continue;
        }

        if (DBDPlayerState->IsPendingKill() == true || DBDPlayerState->IsActorBeingDestroyed() == true || DBDPlayerState->IsPendingKill() == true)
        {
            continue;
        }

        if (DBDPlayerState->GameRole == EPlayerRole::VE_Slasher)
        {
            return DBDPlayerState;
        }
    }

    return nullptr;
}




ABaseSky* UDBDGameInstance::GetLevelLighting()
{
    return this->GetLightingHelper()->_levelLighting;
}




ULightingInterpolator* UDBDGameInstance::GetLightInterpolator()
{
    return this->GetLightingHelper()->GetLightInterpolator();
}




ULightingHelper* UDBDGameInstance::GetLightingHelper()
{
    if (this->_ligthingHelper == nullptr || IsValid(this->_ligthingHelper) == false)
    {
        FName InName = FName("LightingHelper");
        this->_ligthingHelper = NewObject<ULightingHelper>(this, ULightingHelper::StaticClass(), InName, RF_NoFlags);
    }

    return this->_ligthingHelper;
}




FCharacterSavedProfileData* UDBDGameInstance::GetLocalCharacterSavedProfileData() const
{
    return this->GetCharacterSavedProfileDataForPlayerState(this->GetLocalPlayerState());
}




ADBDPlayerControllerBase* UDBDGameInstance::GetLocalDBDPlayerController() const
{
    APlayerController* LocalController = this->GetFirstLocalPlayerController();
    if (LocalController == nullptr)
    {
        return nullptr;
    }

    ADBDPlayerControllerBase* DBDPlayerController = Cast<ADBDPlayerControllerBase>(LocalController);
    if (DBDPlayerController == nullptr || DBDPlayerController->IsPendingKill() == true || DBDPlayerController->IsActorBeingDestroyed() == true || DBDPlayerController->IsPendingKill() == true)
    {
        return nullptr;
    }

    return DBDPlayerController;
}




ULocalPlayer* UDBDGameInstance::GetLocalPlayer() const
{
    for (int32 i = 0; i < this->LocalPlayers.Num(); ++i)
    {
        ULocalPlayer* LocalPlayer = this->LocalPlayers[i];
        if (LocalPlayer == nullptr || LocalPlayer->IsPendingKill() == true)
        {
            continue;
        }

        APlayerController* PlayerController = LocalPlayer->PlayerController;
        if (PlayerController == nullptr || PlayerController->IsPendingKill() == true || PlayerController->IsActorBeingDestroyed() == true || PlayerController->IsPendingKill() == true)
        {
            continue;
        }

        return LocalPlayer;
    }

    return nullptr;
}




APlayerController* UDBDGameInstance::GetLocalPlayerController() const
{
    APlayerController* LocalController = this->GetFirstLocalPlayerController();
    if (LocalController == nullptr || LocalController->IsPendingKill() == true || LocalController->IsActorBeingDestroyed() == true || LocalController->IsPendingKill() == true)
    {
        return nullptr;
    }

    return LocalController;
}




FPlayerPersistentData* UDBDGameInstance::GetLocalPlayerPersistentData() const
{
    ULocalPlayer* LocalPlayerPtr = this->GetFirstGamePlayer();
    TWeakObjectPtr<ULocalPlayer> WeakPlayer(LocalPlayerPtr);

    if (WeakPlayer.IsValid() && WeakPlayer.Get()->IsValidLowLevel())
    {
        TSharedPtr<const FUniqueNetId> UniqueNetId = WeakPlayer.Get()->GetPreferredUniqueNetId();
        FUniqueNetIdRepl PlayerIdRepl(UniqueNetId);
        return this->_persistentData->GetPlayerPersistentData(PlayerIdRepl);
    }

    return nullptr;
}




ADBDPlayerState* UDBDGameInstance::GetLocalPlayerState() const
{
    APlayerController* LocalPlayerController = this->GetLocalPlayerController();
    if (LocalPlayerController == nullptr || LocalPlayerController->IsPendingKill() == true || LocalPlayerController->IsActorBeingDestroyed() == true || LocalPlayerController->IsPendingKill() == true)
    {
        return nullptr;
    }

    APlayerController* LocalController = this->GetFirstLocalPlayerController();
    if (LocalController == nullptr || LocalController->IsPendingKill() == true || LocalController->IsActorBeingDestroyed() == true || LocalController->IsPendingKill() == true)
    {
        return nullptr;
    }

    APlayerState* PlayerState = LocalController->PlayerState;
    if (PlayerState == nullptr)
    {
        return nullptr;
    }

    return Cast<ADBDPlayerState>(PlayerState);
}




ADBDPlayer* UDBDGameInstance::GetLocallyControlledCharacter() const
{
    ULocalPlayer* FoundLocalPlayer = nullptr;
    for (int32 i = 0; i < this->LocalPlayers.Num(); ++i)
    {
        ULocalPlayer* CurrentPlayer = this->LocalPlayers[i];
        if (CurrentPlayer != nullptr && CurrentPlayer->IsPendingKill() == false)
        {
            FoundLocalPlayer = CurrentPlayer;
            break;
        }
    }

    if (FoundLocalPlayer != nullptr)
    {
        FLocalPlayerContext PlayerContext(FoundLocalPlayer, nullptr);
        APawn* Pawn = PlayerContext.GetPawn();
        ADBDPlayer* DBDPlayer = Cast<ADBDPlayer>(Pawn);
        if (DBDPlayer != nullptr && DBDPlayer->IsPendingKill() == false && DBDPlayer->IsActorBeingDestroyed() == false && DBDPlayer->IsPendingKill() == false && DBDPlayer->IsValidImpl() == true && DBDPlayer->IsLocallyControlled() == true)
        {
            return DBDPlayer;
        }
    }

    return nullptr;
}




int32 UDBDGameInstance::GetMaxSurvivorCount() const
{
    if (this->Builder.IsValid() == false)
    {
        return 4;
    }

    UProceduralGenerationData* GenerationData = this->Builder.Get()->ProceduralGenerationData;
    if (GenerationData == nullptr)
    {
        return 4;
    }

    if (IsValid(GenerationData) == false)
    {
        return 4;
    }

    return this->Builder.Get()->ProceduralGenerationData->MaxSurvivorCount;
}




UClass* UDBDGameInstance::GetMenuCharacterSynchronous(int32_t inCharacterIndex)
{
    FCharacterDescription* Description = UDBDDesignTunables::GetCharacterDescription(this->DesignTunables, inCharacterIndex);
    if (Description == nullptr)
    {
        return nullptr;
    }

    if (Description->MenuPawn.Get() != nullptr)
    {
        return Description->MenuPawn.Get();
    }

    return Cast<UClass>(this->AssetLoader.SynchronousLoad(Description->MenuPawn.ToStringReference()));
}




FOfferingProperties* UDBDGameInstance::GetOffering(uint8_t index) const
{
    const FName OfferingName = this->GetOfferingName(index);
    return this->DesignTunables->GetOfferingData(OfferingName, true);
}




UOfferingHandler* UDBDGameInstance::GetOfferingHandler()
{
    if (this->_offeringHandler == nullptr || this->_offeringHandler->IsPendingKill())
    {
        FName HandlerName = FName("OfferingHandler");
        this->_offeringHandler = NewObject<UOfferingHandler>(this, UOfferingHandler::StaticClass(), HandlerName);
    }

    return this->_offeringHandler;
}




FName UDBDGameInstance::GetOfferingName(uint8_t index) const
{
    ADBDGameState* GameState = this->GetGameState();
    if (GameState == nullptr || GameState->IsPendingKill() == true || GameState->IsActorBeingDestroyed() == true || GameState->IsPendingKill() == true)
    {
        return NAME_None;
    }

    if (index < GameState->_levelOfferings.Offerings.Num())
    {
        return GameState->_levelOfferings.Offerings[index].OfferingName;
    }

    return NAME_None;
}




int32 UDBDGameInstance::GetOfferingOfTypeCount(EOfferingEffectType type) const
{
    if (this->HasOfferingOfType(type) == false)
    {
        return 0;
    }

    return this->_resultEffects01.Find(type)->Num();
}




int32 UDBDGameInstance::GetOfferingOwner(uint8 index) const
{
    ADBDGameState* GameState = this->GetGameState();
    if (GameState == nullptr || GameState->IsPendingKill() == true || GameState->IsActorBeingDestroyed() == true || GameState->IsPendingKill() == true)
    {
        return -1;
    }

    if ((int32)index >= GameState->_levelOfferings.Offerings.Num())
    {
        return -1;
    }

    return GameState->_levelOfferings.Offerings[index].ownerId;
}




int32 UDBDGameInstance::GetOfferingsCount() const
{
    ADBDGameState* GameState = this->GetGameState();
    if (GameState == nullptr || GameState->IsPendingKill() == true || GameState->IsActorBeingDestroyed() == true || GameState->IsPendingKill() == true)
    {
        return 0;
    }

    return GameState->_levelOfferings.Offerings.Num();
}




float UDBDGameInstance::GetOfferingsModification(EOfferingEffectType type, int32_t playerId) const
{
    float result = 0.0f;

    if (this->_resultEffects01.Num() == 0)
    {
        return result;
    }

    if (this->_resultEffects01.Find(type) == nullptr)
    {
        return 0.0f;
    }

    if (this->_resultEffects01.Find(type)->Contains(-1))
    {
        result = this->_resultEffects01.Find(type)->Find(-1)->Modifier;
    }

    if (playerId != -1)
    {
        if (this->_resultEffects01.Num() > 0)
        {
            if (this->_resultEffects01.Find(type)->Contains(playerId))
            {
                result += this->_resultEffects01.Find(type)->Find(playerId)->Modifier;
            }
        }
    }

    return result;
}




float UDBDGameInstance::GetOfferingsScoreModification(FScoreValue* scoreVal, int32_t playerID, EPlayerRole playerRole) const
{
    float totalModification = 0.0f;

    if (scoreVal == nullptr)
    {
        return 0.0f;
    }

    TArray<EOfferingEffectType> EffectTypes;
    FOffering::GetOfferingEffects(scoreVal, EffectTypes, playerRole);

    for (const EOfferingEffectType& Type : EffectTypes)
    {
        if (this->_resultEffects01.Find(Type) == nullptr)
        {
            continue;
        }

        if (this->_resultEffects01.Find(Type)->Contains(-1))
        {
            totalModification += this->_resultEffects01.Find(Type)->Find(-1)->Modifier;
        }

        if (playerID != -1)
        {
            if (this->_resultEffects01.Find(Type)->Contains(playerID))
            {
                totalModification += this->_resultEffects01.Find(Type)->Find(playerID)->Modifier;
            }
        }
    }

    return totalModification;
}




FName UDBDGameInstance::GetOfferingsValue(EOfferingEffectType type, int32_t playerId) const
{
    if (this->_resultEffects01.Num() == 0)
    {
        return NAME_None;
    }

    if (this->_resultEffects01.Find(type) == nullptr)
    {
        return NAME_None;
    }

    if (this->_resultEffects01.Find(type)->Contains(playerId))
    {
        return this->_resultEffects01.Find(type)->Find(playerId)->Value;
    }

    return NAME_None;
}




TSubclassOf<class UOnlineSession> UDBDGameInstance::GetOnlineSessionClass()
{
    class UClass* ResultClass = UDBDOnlineSessionClient::GetPrivateStaticClass(TEXT("/Script/DeadByDaylight"));
    return ResultClass;
}




class UOnlineSystemHandler* UDBDGameInstance::GetOnlineSystemHandler() const
{
    class UGameFlowContextSystem* ContextSystem = this->_contextSystem;
    if (IsValid(ContextSystem) == false)
    {
        return nullptr;
    }

    return ContextSystem->m_OnlineSystemHandler;
}




FPlayerPersistentData* UDBDGameInstance::GetPlayerPersistentDataForPlayerState(const class ADBDPlayerState* playerState) const
{
    if (playerState == nullptr || playerState->IsPendingKill() == true || playerState->IsActorBeingDestroyed() == true || playerState->IsPendingKill() == true)
    {
        return nullptr;
    }

    return UDBDPersistentData::GetPlayerPersistentData(this->_persistentData, playerState->UniqueId);
}




ADBDPlayerState* UDBDGameInstance::GetPrimaryPlayerState() const
{
    class APlayerController* PrimaryPlayerController = this->GetPrimaryPlayerController();
    if (PrimaryPlayerController == nullptr || PrimaryPlayerController->IsPendingKill() == true || PrimaryPlayerController->IsActorBeingDestroyed() == true || PrimaryPlayerController->IsPendingKill() == true)
    {
        return nullptr;
    }

    return SafeCast<class ADBDPlayerState>(PrimaryPlayerController->PlayerState);
}




int32 UDBDGameInstance::GetRandomCamperIndex()
{
    class UDBDDesignTunables* Tunables = this->DesignTunables;
    TArray<const class FCharacterDescription*> CharacterList;
    UDBDDesignTunables::GetCharactersByRole(Tunables, CharacterList, EPlayerRole::VE_Camper, false);

    int32 ArrayNum = CharacterList.Num();
    int32 SelectedIndex = 0;

    if (ArrayNum > 0)
    {
        int32 RandomVal = std::rand();
        float NormalizedRandom = (float)RandomVal * 0.000030518509f;
        int32 CalculatedIndex = (int32)(NormalizedRandom * (float)ArrayNum);
        int32 MaxIndex = ArrayNum - 1;
        if (CalculatedIndex <= MaxIndex)
        {
            SelectedIndex = CalculatedIndex;
        }
        else
        {
            SelectedIndex = MaxIndex;
        }
    }

    return CharacterList[SelectedIndex]->CharacterIndex;
}




int32 UDBDGameInstance::GetRandomSlasherIndex()
{
    class UDBDDesignTunables* DesignTunables = this->DesignTunables;
    TArray<const class FCharacterDescription*> ReturnArray;
    UDBDDesignTunables::GetCharactersByRole(DesignTunables, ReturnArray, EPlayerRole::VE_Slasher, false);

    int32 ArrayNum = ReturnArray.Num();
    int32 TargetIndex = 0;

    if (ArrayNum > 0)
    {
        int32 RandomVal = std::rand();
        float NormalizedRandom = (float)RandomVal * 0.000030518509f;
        int32 CalculatedIndex = (int32)(NormalizedRandom * (float)ArrayNum);
        int32 MaxIndex = ArrayNum - 1;
        if (CalculatedIndex <= MaxIndex)
        {
            TargetIndex = CalculatedIndex;
        }
        else
        {
            TargetIndex = MaxIndex;
        }
    }

    return ReturnArray[TargetIndex]->CharacterIndex;
}




URootMovie* UDBDGameInstance::GetRootMovie() const
{
    UGameFlowContextSystem* ContextSystem = this->_contextSystem;
    if (ContextSystem == nullptr)
    {
        return nullptr;
    }

    return ContextSystem->m_RootMovie;
}




USequencer* UDBDGameInstance::GetSacrificeSequencer()
{
    if (this->_sacrificeSequencer == nullptr || this->_sacrificeSequencer->IsPendingKill() == true)
    {
        FName SequencerName = FName(TEXT("SacrificeSequencer"));
        this->_sacrificeSequencer = NewObject<USequencer>(this, SequencerName, RF_NoFlags);
    }

    return this->_sacrificeSequencer;
}




UScreenController* UDBDGameInstance::GetScreenController() const
{
    UGameFlowContextSystem* ContextSystem = this->_contextSystem;
    if (ContextSystem == nullptr)
    {
        return nullptr;
    }

    URootMovie* RootMovie = ContextSystem->m_RootMovie;
    if (RootMovie == nullptr)
    {
        return nullptr;
    }

    return RootMovie->m_ScreenController;
}




void UDBDGameInstance::HandleDisconnectError()
{
    if (this->DisconnectError == EDisconnectErrors::None)
    {
        return;
    }

    switch (this->DisconnectError)
    {
        case EDisconnectErrors::SteamAuthFailure:
        {
            this->ShowSystemPrompt(0x5D);
            break;
        }
        case EDisconnectErrors::SteamAuthFailureKickedFromServer:
        {
            this->ShowSystemPrompt(0x5E);
            break;
        }
        case EDisconnectErrors::EACServerValidationFailure:
        {
            this->ShowSystemPrompt(0x5F);
            break;
        }
        case EDisconnectErrors::EACValidationFailureKickedFromServer:
        {
            this->ShowSystemPrompt(0x60);
            break;
        }
        case EDisconnectErrors::EACClientNotRunning:
        {
            this->ShowSystemPrompt(0x5B);
            break;
        }
        case EDisconnectErrors::EACClientIntegrityViolation:
        {
            this->ShowSystemPrompt(0x5A);
            break;
        }
        case EDisconnectErrors::PlayerRemovedOnSuspend:
        {
            this->ShowSystemPrompt(0x6F);
            break;
        }
        case EDisconnectErrors::LostConnectionToProfileService:
        {
            bool bIsSignedOut = !this->IsMainProfileSignedIn(true);
            FSimpleDelegate OnClosedDelegate;
            OnClosedDelegate.BindLambda([this, bIsSignedOut]()
            {
                this->DBD_GotoSplashScreen(bIsSignedOut);
            });
            this->ShowSystemPromptWithCallback(0x7D, OnClosedDelegate);
            break;
        }
        case EDisconnectErrors::MirrorsUnscheduledSessionDestruction:
        {
            this->ShowSystemPrompt(0x77);
            break;
        }
        case EDisconnectErrors::SessionKilledByMirrors:
        {
            this->ShowSystemPrompt(0x85);
            break;
        }
        default:
        {
            break;
        }
    }

    this->DisconnectError = EDisconnectErrors::None;
}




bool UDBDGameInstance::HasDetectedNetworkConnectionFailure()
{
    return this->_networkFailureDetected;
}




bool UDBDGameInstance::HasOfferingOfType(EOfferingEffectType type) const
{
    return this->_resultEffects01.Contains(type);
}




bool UDBDGameInstance::HasOfferingOfType(EOfferingEffectType type, int32_t playerId) const
{
    const TMap<int32, FOfferingEffect>* PlayerEffectsMap = this->_resultEffects01.Find(type);
    if (PlayerEffectsMap != nullptr)
    {
        return PlayerEffectsMap->Contains(playerId);
    }

    return false;
}




void UDBDGameInstance::Init()
{
    Super::Init();

    FCoreUObjectDelegates::PreLoadMap.AddUObject(this, &UDBDGameInstance::BeginLoadingScreen);
    FCoreUObjectDelegates::PostLoadMap.AddUObject(this, &UDBDGameInstance::EndLoadingScreen);

    IOnlinePresencePlugin& OnlinePresence = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence"));
    OnlinePresence.Initialize();

    this->StartGameEventSystem();

    if (this->_soundEventSystem == nullptr)
    {
        this->_soundEventSystem = new SoundEventSystem();
    }

    this->StartPersistenData();
    this->StartPlayerDataFacade();
    this->StartDesignTunables();
    this->StartRegionFinder();
    this->StartKeyDisplayInfo();

    CreateDumpThread();

    this->CreateEACInterface();
    this->InitializeInteractionProficiencies();

    this->_theHud = NewObject<UDBDHud>(GetTransientPackage());
    this->RegionFinder->PingRegions();

    this->PlayerProfileDAL = NewObject<UPlayerProfileDAL>(GetTransientPackage());
    this->_mapActorDB = NewObject<UMapActorDB>(GetTransientPackage());

    if (this->WorldContext && this->WorldContext->WorldType == EWorldType::PIE)
    {
        this->InitAnalogCursor();
        this->StartContextSystem();
        this->GetBloodWebManager()->Init(this, this->DesignTunables);
    }
    else
    {
        UDBDGameUserSettings* GameUserSettings = Cast<UDBDGameUserSettings>(GEngine->GetGameUserSettings());
        if (IsValid(GameUserSettings))
        {
            GameUserSettings->ApplyOptions();
        }
    }

    IOnlinePresencePlugin& PresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence"));
    PresenceModule.InventoryUpdatedEvent.AddUObject(this, &UDBDGameInstance::OnCloudInventoryUpdated);
    PresenceModule.UpdatePluginStateEvent.AddUObject(this, &UDBDGameInstance::OnUpdatePluginStateEvent);

    this->PlayerIds.AddZeroed(5);

    if (GameFlow.Verbosity >= 5)
    {
        UE_LOG(GameFlow, Log, TEXT("DBD Version Number: %s"), *GetDBDVersionNumber());
    }
}




void UDBDGameInstance::InitAnalogCursor()
{
    if (FParse::Param(FCommandLine::Get(), TEXT("NoAnalogCursor")))
    {
        return;
    }

    this->AnalogCursor = MakeShareable(new FDBDAnalogCursor());
    this->AnalogCursor->SetMode(AnalogCursorMode::Direct);
    this->AnalogCursor->SetDeadZone(0.3f);
    this->AnalogCursor->SetGameInstance(this);
    this->AnalogCursor->UpdateCursor();
}




void UDBDGameInstance::InitProceduralGenerationData()
{
    FString Path = "ProceduralGenerationData'/Game/ProceduralLevelGeneration/ProceduralGenerationData.ProceduralGenerationData'";

    FStringAssetReference TargetToStream;
    TargetToStream.SetPath(Path);

    TFunction<void()> Callback = [TargetToStream]()
    {
        UObject* LoadedObject = TargetToStream.TryLoad();
        if (IsValid(LoadedObject))
        {
            LoadedObject->AddToRoot();
        }
    };

    this->AssetLoader.RequestAsyncLoad(TargetToStream, MoveTemp(Callback), -1);
}




void UDBDGameInstance::InitSaveValidation(const FPlayerSavedProfileData* checkData)
{
    FSaveValidationData TempValidationData(checkData);
    this->_localSaveValidationData = MoveTemp(TempValidationData);

    if (GameFlow.Verbosity >= 5)
    {
        UE_LOG(GameFlow, Log, TEXT("Save validation data initialized. UID: %s"), *this->_localSaveValidationData.PlayerUID);
    }
}




void UDBDGameInstance::InitializeFence(ANetworkFenceActor* fence)
{
    if (this->_localFence == nullptr)
    {
        this->_localFence = fence;
        this->OnFenceInitialized.Broadcast();
    }
}




void UDBDGameInstance::InitializeInteractionProficiencies()
{
    this->_interactionProficiencies.Empty();

    if (IsValid(this->DesignTunables) == false)
    {
        return;
    }

    static const FString DBKey = TEXT("/Game/Data/InteractionProficienciesDB.InteractionProficienciesDB");
    if (UDBDDesignTunables::_databases.Contains(DBKey) == false)
    {
        return;
    }

    UDataTable* ProficiencyTable = UDBDDesignTunables::_databases[DBKey];
    if (IsValid(ProficiencyTable) == false)
    {
        return;
    }

    TArray<FInteractionProficiencyProperties*> OutRowArray;
    ProficiencyTable->GetAllRows<FInteractionProficiencyProperties>(TEXT("<UDBDGameInstance::InitializeInteractionProficiencies>"), OutRowArray);

    for (FInteractionProficiencyProperties* Row : OutRowArray)
    {
        if (Row == nullptr)
        {
            continue;
        }

        TAssetSubclassOf<UInteractionProficiency> ProficiencyBlueprint = Row->ProficiencyBlueprint;
        if (ProficiencyBlueprint.IsNull())
        {
            continue;
        }

        UObject* LoadedObject = this->AssetLoader.SynchronousLoad(ProficiencyBlueprint.ToStringReference());
        if (IsValid(LoadedObject))
        {
            UClass* ProficiencyClass = Cast<UClass>(LoadedObject);
            UInteractionProficiency* NewProficiency = NewObject<UInteractionProficiency>(this, ProficiencyClass);
            if (IsValid(NewProficiency))
            {
                NewProficiency->SetProperties(Row);
                this->_interactionProficiencies.Add(NewProficiency);
            }
        }
    }
}




bool UDBDGameInstance::IsActorKnown(ADBDPlayer* knowledgePossessor, AActor* possiblyKnownActor) const
{
    if (IsValid(knowledgePossessor) == false || knowledgePossessor->IsActorBeingDestroyed() == true || IsValid(knowledgePossessor) == false || knowledgePossessor->IsValidImpl() == false)
    {
        return false;
    }

    if (IsValid(knowledgePossessor->GetPerkManager()) == false || knowledgePossessor->GetPerkManager()->HasPerkFlag(EGameplayModifierFlag::VE_DisruptAuraReading, EGameplayModifierSource::VE_All))
    {
        return false;
    }

    for (UActorKnowledgeCollection* Collection : this->_actorKnowledgeCollections)
    {
        if (IsValid(Collection))
        {
            if (Collection->IsAvailable(knowledgePossessor) && Collection->Contains(possiblyKnownActor))
            {
                return true;
            }
        }
    }

    return false;
}




bool UDBDGameInstance::IsConnectedToNetwork()
{
    if (this->_ConnectionStatus == EOnlineServerConnectionStatus::Type::NoNetworkConnection)
    {
        return false;
    }

    IOnlinePresencePlugin& PresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence"));
    if (PresenceModule.IsConnected() == false)
    {
        return false;
    }

    return this->IsMainProfileSignedIn(true);
}




bool UDBDGameInstance::IsMainProfileSignedIn(bool validatePresencePlugin)
{
    if (validatePresencePlugin)
    {
        IOnlinePresencePlugin& PresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence"));
        if (PresenceModule.IsConnected() == false)
        {
            return false;
        }
    }

    const FName SubsystemName = NAME_None;
    IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get(SubsystemName);
    IOnlineIdentityPtr IdentityInterface = OnlineSubsystem->GetIdentityInterface();

    if (IdentityInterface.IsValid())
    {
        if (IdentityInterface->GetLoginStatus(0) == ELoginStatus::LoggedIn)
        {
            return true;
        }

        TSharedPtr<const FUniqueNetId> UniqueNetId = nullptr;
        ULocalPlayer* LocalPlayer = this->GetLocalPlayer();
        if (LocalPlayer)
        {
            UniqueNetId = LocalPlayer->GetCachedUniqueNetId();
        }
        else
        {
            UniqueNetId = IdentityInterface->GetUniquePlayerId(0);
        }

        if (UniqueNetId.IsValid())
        {
            if (IdentityInterface->GetLoginStatus(*UniqueNetId) == ELoginStatus::LoggedIn)
            {
                return true;
            }
        }
    }

    return false;
}




bool UDBDGameInstance::IsSplashTransition(uint32 transitionId) const
{
    return transitionId != 0x2B && transitionId > 0x28 && transitionId < 0x2F;
}




bool UDBDGameInstance::JoinSession(ULocalPlayer* LocalPlayer, const FOnlineSessionSearchResult& SearchResult)
{
    UGameFlowContextSystem* ContextSystem = this->_contextSystem;
    if (IsValid(ContextSystem))
    {
        UOnlineSystemHandler* OnlineSystemHandler = ContextSystem->m_OnlineSystemHandler;
        if (IsValid(OnlineSystemHandler))
        {
            FName SessionName = GameSessionName;
            int32 GameType = -1;
            const FName GameTypeKey = FName("GAMETYPE");
            SearchResult.Session.SessionSettings.Get<int32>(GameTypeKey, GameType);

            if (GameType == 2)
            {
                SessionName = PartySessionName;
            }

            return OnlineSystemHandler->JoinSession(LocalPlayer, SessionName, SearchResult);
        }
    }

    return false;
}




void UDBDGameInstance::MuteGameAudio(bool _shouldMute)
{
    if (this->GetWorld())
    {
        UWorld* World = this->GetWorld();
        APlayerController* FirstLocalPlayerController = UEngine::GetFirstLocalPlayerController(GEngine, World);
        if (FirstLocalPlayerController)
        {
            FString EventName;
            if (_shouldMute)
            {
                EventName = TEXT("AudioEvent_Master_Mute_ON");
            }
            else
            {
                EventName = TEXT("AudioEvent_Master_Mute_OFF");
            }

            FAkAudioDevice::Get()->PostEvent(EventName, FirstLocalPlayerController, 0, nullptr, nullptr, false);
        }
    }
}




void UDBDGameInstance::NotifyPlayerDisconnect(class ADBDPlayer* player)
{
    this->OnPlayerDisconnect.Broadcast(player);
}




void UDBDGameInstance::OfferingSequenceDone()
{
    if (GameFlow.Verbosity >= 5)
    {
        UE_LOG(GameFlow, Log, TEXT("UDBDGameInstance::OfferingSequenceDone"));
    }

    if (this->_simulationFlow != false)
    {
        return;
    }

    this->GetOfferingHandler()->ProcessOfferings(&this->_resultEffects01);

    FName characterName = this->GetOfferingsValue(EOfferingEffectType::KillerSelectionModifier, -1);
    if (characterName.IsNone())
    {
        return;
    }

    const int32 SlasherIndex = UDBDDesignTunables::GetCharacterIndexFromName(this->DesignTunables, characterName);
    if (SlasherIndex <= 0)
    {
        return;
    }

    ULocalPlayer* LocalPlayer = this->GetLocalPlayerByIndex(0);
    if (IsValid(LocalPlayer) == false)
    {
        return;
    }

    ADBDPlayerState* PlayerState = Cast<ADBDPlayerState>(LocalPlayer->PlayerController->PlayerState);
    if (IsValid(PlayerState) == false || PlayerState->IsActorBeingDestroyed() == true || IsValid(PlayerState) == false)
    {
        return;
    }

    FPlayerPersistentData* PlayerData = UDBDPersistentData::GetPlayerPersistentData(this->_persistentData, PlayerState->UniqueId);
    if (PlayerData == nullptr)
    {
        return;
    }

    PlayerData->SavedData.SharedData.SelectedSlasherIndex = SlasherIndex;
    PlayerData->SavedData.SharedData.SelectedCharacterCustomization.Empty();
    PlayerState->SelectedSlasherIndex = SlasherIndex;
    PlayerState->CleanLoadout();
}




void UDBDGameInstance::OnAdditionalContentInstalled()
{
    this->_isAdditionalContentInstalled = true;
}




void UDBDGameInstance::OnCloudInventoryUpdated(TSharedRef<TArray<FPresenceItemDetails>> newInventory, IOnlinePresencePlugin::EDataStore dataStore, bool isMain)
{
    UDBDPersistentData* PersistentData = this->_persistentData;
    if (IsValid(PersistentData) == false)
    {
        return;
    }

    const TArray<FPresenceItemDetails>& SourceItems = newInventory.Get();
    TArray<FCloudInventoryItem> NewInventory;
    NewInventory.Reserve(SourceItems.Num());
    for (const FPresenceItemDetails& SourceItem : SourceItems)
    {
        FCloudInventoryItem NewItem;
        NewItem.DefinitionId = SourceItem.ItemDefinition;
        NewItem.InstanceId = SourceItem.ItemId;
        NewInventory.Add(NewItem);
    }

    PersistentData->_cloudInventory = NewInventory;
}




void UDBDGameInstance::OnEnteringOnlineMultiplayer()
{
    if (GameFlow.Verbosity >= 6)
    {
        UE_LOG(GameFlow, Verbose, TEXT("^^^ OnEnteringOnlineMultiplayer ^^^"));
    }

    if (this->_ConnectionStatus == EOnlineServerConnectionStatus::Type::NoNetworkConnection)
    {
        return;
    }

    IOnlinePresencePlugin& PresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName("OnlinePresence"));
    if (PresenceModule.IsConnected())
    {
        this->IsMainProfileSignedIn(true);
    }
}




void UDBDGameInstance::OnGameRoundOver()
{
    AGameState* GameState = this->GetWorld()->GetGameState();
    for (APlayerState* PlayerState : GameState->PlayerArray)
    {
        if (IsValid(PlayerState) == true && PlayerState->IsActorBeingDestroyed() == false && IsValid(PlayerState) == true)
        {
            PlayerState->ForceNetUpdate();
        }
    }

    for (FConstPlayerControllerIterator Iterator = this->GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
    {
        APlayerController* PlayerController = Iterator->Get();
        ADBDPlayerControllerBase* DBDController = Cast<ADBDPlayerControllerBase>(PlayerController);
        if (IsValid(DBDController) == true && DBDController->IsActorBeingDestroyed() == false && IsValid(DBDController) == true)
        {
            DBDController->Client_GameEnded();
        }
        PlayerController->ForceNetUpdate();
    }

    GameState = this->GetWorld()->GetGameState();
    for (APlayerState* PlayerState : GameState->PlayerArray)
    {
        if (IsValid(PlayerState) == true && PlayerState->IsActorBeingDestroyed() == false && IsValid(PlayerState) == true)
        {
            if (PlayerState->bIsInactive)
            {
                PlayerState->ForceNetUpdate();
            }
        }
    }

    if (this->_persistentData->_gamePersistentData.SessionInfos.GameType == EGameType::Online)
    {
        UOnlineSystemHandler* OnlineSystemHandler = nullptr;
        if (IsValid(this->_contextSystem))
        {
            OnlineSystemHandler = this->_contextSystem->m_OnlineSystemHandler;
        }
        UOnlineSystemHandler::EndSessionOnReturnToMenu(OnlineSystemHandler);
        return;
    }

    if (this->GetWorld()->IsServer())
    {
        if (IsValid(this->GetWorld()->GetNetDriver()) == false)
        {
            return;
        }

        for (const auto& NetworkObjectInfo : this->GetWorld()->GetNetDriver()->GetNetworkObjectList().GetObjects())
        {
            AActor* ReplicatedActor = NetworkObjectInfo->Actor;
            if (ReplicatedActor != nullptr)
            {
                if (ReplicatedActor->IsA(AController::StaticClass()) && IsValid(ReplicatedActor) == true && ReplicatedActor->IsActorBeingDestroyed() == false && IsValid(ReplicatedActor) == true)
                {
                    continue;
                }
                if (ReplicatedActor->IsA(APlayerState::StaticClass()) && IsValid(ReplicatedActor) == true && ReplicatedActor->IsActorBeingDestroyed() == false && IsValid(ReplicatedActor) == true)
                {
                    continue;
                }
                if (ReplicatedActor->IsA(AGameState::StaticClass()) && IsValid(ReplicatedActor) == true && ReplicatedActor->IsActorBeingDestroyed() == false && IsValid(ReplicatedActor) == true)
                {
                    continue;
                }
            }
            if (ReplicatedActor->RemoteRole == ROLE_SimulatedProxy || ReplicatedActor->RemoteRole == ROLE_AutonomousProxy)
            {
                ReplicatedActor->Destroy(true, true);
            }
        }
    }
}




void UDBDGameInstance::OnGameRoundStarted()
{
    UGameFlowContextSystem* ContextSystem = this->_contextSystem;
    this->HasServerLeftMatch = false;
    this->HasWrittenGameEndStats = false;

    if (IsValid(ContextSystem))
    {
        UOnlineSystemHandler* OnlineSystemHandler = ContextSystem->m_OnlineSystemHandler;
        if (IsValid(OnlineSystemHandler))
        {
            OnlineSystemHandler->_connectionStatus.bHasLostServerConnection = false;
        }
    }

    ULocalPlayer* LocalPlayer = this->GetLocalPlayerByIndex(0);
    if (IsValid(LocalPlayer))
    {
        ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(LocalPlayer->PlayerController);
        if (IsValid(DBDController) == true && DBDController->IsActorBeingDestroyed() == false && IsValid(DBDController) == true)
        {
            DBDController->OnGameRoundStarted();
            if (IsValid(DBDController) == true && DBDController->IsActorBeingDestroyed() == false && IsValid(DBDController) == true)
            {
                ADBDPlayerState* DBDPlayerState = ADBDPlayerControllerBase::GetDBDPlayerState(DBDController);
                if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false && IsValid(DBDPlayerState) == true)
                {
                    FUniqueNetIdRepl PlayerId = DBDPlayerState->UniqueId;
                    FPlayerPersistentData* PlayerData = UDBDPersistentData::GetPlayerPersistentData(this->_persistentData, PlayerId);

                    ADBDGameState* GameState = this->GetGameState();
                    if (IsValid(GameState) == true && GameState->IsActorBeingDestroyed() == false && IsValid(GameState) == true)
                    {
                        for (APlayerState* ArrayPlayerState : GameState->PlayerArray)
                        {
                            ADBDPlayerState* ArrayDBDPlayerState = Cast<ADBDPlayerState>(ArrayPlayerState);
                            if (IsValid(ArrayDBDPlayerState) == true && ArrayDBDPlayerState->IsActorBeingDestroyed() == false && IsValid(ArrayDBDPlayerState) == true)
                            {
                                if (ArrayDBDPlayerState->GameRole == EPlayerRole::VE_Slasher)
                                {
                                    TArray<FAnalyticsEventAttribute> KillerAttributes;
                                    ADBDPlayerState::AddDataForAnalytics(ArrayDBDPlayerState, KillerAttributes);
                                    UDBDAnalytics::RecordClientProgress(TEXT("KillerInfo"), KillerAttributes);
                                    UDBDAnalytics::RecordGameProgress(TEXT("KillerInfo"), KillerAttributes);
                                }
                                else if (ArrayDBDPlayerState->GameRole == EPlayerRole::VE_Camper)
                                {
                                    TArray<FAnalyticsEventAttribute> SurvivorAttributes;
                                    ADBDPlayerState::AddDataForAnalytics(ArrayDBDPlayerState, SurvivorAttributes);
                                    UDBDAnalytics::RecordGameProgress(TEXT("SurvivorInfo"), SurvivorAttributes);
                                }
                            }
                        }
                    }

                    TArray<FAnalyticsEventAttribute> AnalyticsAttributes;
                    ADBDPlayerState::AddDataForAnalytics(DBDPlayerState, AnalyticsAttributes);

                    if (PlayerData != nullptr)
                    {
                        FPlayerPersistentData::SerializeDataForAnalytics(PlayerData, AnalyticsAttributes);

                        if (DBDPlayerState->GameRole == EPlayerRole::VE_Slasher || DBDPlayerState->GameRole == EPlayerRole::VE_Camper)
                        {
                            FString SessionId = this->GetGameState()->_sessionId.ToString();
                            FLoadOutAnalytics LoadoutAnalytics(*PlayerData, SessionId);
                            UBHVRAnalytics::AddTableRow<FLoadOutAnalytics>(&LoadoutAnalytics);
                        }
                    }

                    if (this->Builder.IsValid())
                    {
                        AProceduralLevelBuilder::AddGenerationDataToTelemetry(this->Builder.Get(), AnalyticsAttributes);
                    }

                    UDBDAnalytics::RecordClientProgress(TEXT("StartGame"), AnalyticsAttributes);

                    if (this->_persistentData->_gamePersistentData.SessionInfos.GameType != EGameType::PartyMode)
                    {
                        FString SessionId = this->GetGameState()->_sessionId.ToString();
                        FWaitTimeAnalyticsController::SendWaitTimeAnalytics(&this->_analyticsManager.WaitTimeAnalytics, SessionId);

                        FString MatchId = this->GetGameState()->_sessionId.ToString();
                        FMatchInfoAnalyticsController::SendAnalytics(&this->_analyticsManager.MatchInfoAnalytics, *DBDPlayerState, *this->DesignTunables, MatchId);
                    }
                }
            }
        }
    }

    this->_cachePlayerStatus.Empty();
}




void UDBDGameInstance::OnLeavingOnlineMultiplayer()
{
    // The disassembly shows a comparison of the 'GameFlow' category verbosity against 0x6 (Verbose).
    // If the check passes, it calls FMsg::Logf_Internal__VA.
    // In Unreal Engine source code, this entire logic sequence is encapsulated in the UE_LOG macro.
    // The log message is: "vvv OnLeavingOnlineMultiplayer vvv"
    // Original source file: DBDGameInstance.cpp, Line: 3015
    UE_LOG(GameFlow, Verbose, TEXT("vvv OnLeavingOnlineMultiplayer vvv"));
}




void UDBDGameInstance::OnNetworkConnectionLossDetected()
{
    bool bSessionIdsMatch = false;
    FName SessionName = GameSessionName;
    if (this->_persistentData->_gamePersistentData.SessionInfos.GameType == EGameType::SurvivorGroup)
    {
        SessionName = PartySessionName;
    }

    TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = IOnlinePresencePlugin::Matchmaking();
    FNamedOnlineSession* NamedSession = MatchmakingSubsystem->GetNamedSession(SessionName);
    if (NamedSession != nullptr)
    {
        FString LocalIdString = this->GetLocalPlayer()->GetPreferredUniqueNetId()->GetHexEncodedString();
        FString SessionIdString = NamedSession->OwningUserId->GetHexEncodedString();
        if (LocalIdString.Equals(SessionIdString, ESearchCase::IgnoreCase))
        {
            bSessionIdsMatch = true;
        }
    }

    if (bSessionIdsMatch)
    {
        this->FinalNetworkConnectionCheck();
    }
    else
    {
        FTimerDelegate TimerDelegate;
        TimerDelegate.BindUObject(this, &UDBDGameInstance::OnNetworkConnectionTimedOut);
        this->TimerManager->SetTimer(this->_onNetworkConnectionTimedOut, TimerDelegate, 15.0f, false);
    }
}




void UDBDGameInstance::OnNetworkConnectionTimedOut()
{
    this->TimerManager->ClearTimer(this->_onNetworkConnectionTimedOut);
    this->_onNetworkConnectionTimedOut.Invalidate();
    this->FinalNetworkConnectionCheck();
}




void UDBDGameInstance::OnSaveCorrupted()
{
    // The disassembly performs the comparison of _saveCorruptionPopupEnabled (cmp) 
    // and then unconditionally sets _saveCorruptionDetected to true (mov) 
    // before acting on the comparison result (je).

    // Set the flag indicating that a save file corruption has been detected.
    // Disassembly: mov byte [rcx+0x55a], 0x1
    this->_saveCorruptionDetected = true;

    // Check if the save corruption popup is enabled.
    // Disassembly: cmp byte [rcx+0x559], 0x0 -> je (jump if equal to 0/false)
    if (this->_saveCorruptionPopupEnabled == false)
    {
        return;
    }

    // If the popup is enabled, show the system prompt with ID 0x67 (103).
    // Disassembly: mov edx, 0x67 -> jmp UDBDGameInstance::ShowSystemPrompt
    this->ShowSystemPrompt(0x67);
}




void UDBDGameInstance::OnUpdatePluginStateEvent(IOnlinePresencePlugin::EPluginState State)
{
    // Check if plugin notifications are explicitly allowed.
    // Disassembly: cmp byte [rcx+0x9b2], 0x0 -> je 0x14026ce9e
    if (this->_allowPresencePluginNotifications == false)
    {
        // If notifications are disabled, check verbosity and log a warning.
        // Disassembly: 14026ceb3 (Label reached via jump from start)
        if (GameFlow.Verbosity >= 5)
        {
            UE_LOG(GameFlow, Log, TEXT("UDBDGameInstance::OnUpdatePluginStateEvent: Ignoring this call, we're not allowing notifications (_allowPresencePluginNotifications == false)."));
        }
        return;
    }

    // If notifications are allowed, verify we aren't already disconnected.
    // Disassembly: cmp byte [rcx+0x60b], 0x0 -> jne 0x14026ce9e
    if (this->_isDisconnected != false)
    {
        return;
    }

    // Check the incoming State. 0x4 typically represents a stable "Connected" state.
    // If the state is 0x4, we do nothing and return.
    // Disassembly: cmp dl, 0x4 -> je 0x14026ce9e
    if (State == IOnlinePresencePlugin::EPluginState::Connected)
    {
        return;
    }

    // ---------------------------------------------------------
    // If we are here, we have a connectivity issue (State != 0x4).
    // ---------------------------------------------------------

    // Check if the main profile (controller index 0) is signed in.
    // Disassembly: call UDBDGameInstance::IsMainProfileSignedIn
    if (this->IsMainProfileSignedIn(false) != false)
    {
        // Log the disconnection event if verbosity allows.
        if (GameFlow.Verbosity >= 5)
        {
            UE_LOG(GameFlow, Log, TEXT("Got connectivity issue and we are connected. Disconnecting."));
        }

        // Mark the instance as disconnected.
        // Disassembly: call UDBDGameInstance::SetIsDisconnected
        this->SetIsDisconnected(true);
    }
    else
    {
        // If the profile wasn't signed in, log that we are ignoring the call.
        if (GameFlow.Verbosity >= 5)
        {
            UE_LOG(GameFlow, Log, TEXT("UDBDGameInstance::OnUpdatePluginStateEvent: Ignoring this call, since the profile is offline and we should notify that."));
        }
    }

    // Retrieve the OnlineSystemHandler to handle matchmaking cancellation.
    // Disassembly: call UDBDGameInstance::GetOnlineSystemHandler
    UOnlineSystemHandler* onlineSystemHandler = this->GetOnlineSystemHandler();

    if (onlineSystemHandler)
    {
        // Check if a quick match is currently in progress.
        // Disassembly: call UOnlineSystemHandler::IsQuickmatchInProgress
        if (onlineSystemHandler->IsQuickmatchInProgress() != false)
        {
            // Cancel the matchmaking.
            // Disassembly: call UOnlineSystemHandler::CancelMatchmaking
            onlineSystemHandler->CancelMatchmaking();
        }
    }
}




void UDBDGameInstance::ProcessSystemPromptCallbackForId(uint32_t transitionId)
{
    // Try to find the multicast delegate associated with the provided transition ID.
    // The assembly code (0x14026f450 to 0x14026f4cd) represents the inlined logic of TMap::Find.
    // It calculates the hash, traverses the internal sparse array, and retrieves the pointer to the value.
    // We assume the value type is a standard FSimpleMulticastDelegate (void return, no params).
    auto* callbackDelegate = this->_systemPromptCallbackMap.Find(transitionId);

    // Check if the delegate exists in the map.
    // Disassembly checks if the resulting pointer is valid (test rbx, rbx).
    if (callbackDelegate)
    {
        // Broadcast the delegate to notify all bound listeners.
        // Disassembly: call ?Broadcast@?$TBaseMulticastDelegate@X$$V@@QEBAXXZ
        callbackDelegate->Broadcast();

        // Clear the delegate list explicitly before removing it from the map.
        // Disassembly: call FMulticastDelegateBase<struct FWeakObjectPtr>::Clear
        callbackDelegate->Clear();
    }

    // Remove the entry from the map using the transition ID.
    // Disassembly: jmp ?Remove@... (Tail call optimization)
    // The function ends by removing the key-value pair from the map.
    this->_systemPromptCallbackMap.Remove(transitionId);
}




void UDBDGameInstance::RegisterDisconnectError(EDisconnectErrors aCheatDisconnectError, uint32_t errorCode, const FString& additionalInfo, bool forceDisconnect)
{
    if (GameFlow.Verbosity >= 5)
    {
        UE_LOG(GameFlow, Log, TEXT("Registering Steam Auth or EAC Error (Error Type: %i; Error Code: %i)"), (int32)aCheatDisconnectError, errorCode);
    }

    if (forceDisconnect)
    {
        this->SetIsDisconnected(true);
    }

    this->DisconnectError = aCheatDisconnectError;
    this->LastAuthOrEACErrorCode = errorCode;
    this->AuthOrEACErrorAdditionalInfo = additionalInfo;
}




FDelegateHandle UDBDGameInstance::RegisterSoundEventListener(const TBaseDelegate<void, AActor*, FVector, bool, float>& delegateToRegister)
{
    // Initialize the result handle to an invalid state (ID = 0).
    // Disassembly: mov qword [rdx], 0x0
    // Note: In Unreal Engine, FDelegateHandle contains a 64-bit ID.
    FDelegateHandle resultHandle;
    resultHandle.Reset();

    // Check if the SoundEventSystem instance exists.
    // Disassembly: mov rcx, qword [rcx+0x3c8] -> test rcx, rcx -> je ...
    if (this->_soundEventSystem)
    {
        // Call the registration method on the SoundEventSystem and store the result.
        // The disassembly allocates stack space for the return value of the inner call, 
        // then copies the ID to the main return value.
        // Disassembly: call SoundEventSystem::RegisterSoundEventListener
        resultHandle = this->_soundEventSystem->RegisterSoundEventListener(delegateToRegister);
    }

    // Return the handle. In the ABI, this writes to the hidden pointer passed in RBX.
    return resultHandle;
}




void UDBDGameInstance::RemoveActorKnowledgeCollection(UActorKnowledgeCollection* collection)
{
    // Check if the collection pointer is null.
    // Disassembly: test rdx, rdx -> je ...
    if (collection == nullptr)
    {
        return;
    }

    // Check if the object is valid (specifically, ensuring it is not marked as PendingKill).
    // The disassembly performs a lookup in GUObjectArray and checks bit 29 (0x20000000), 
    // which corresponds to the internal 'Pending Kill' or 'Unreachable' flag.
    // If the object is pending kill, the function skips the removal logic.
    if (collection->IsPendingKill() == false)
    {
        this->_actorKnowledgeCollections.Remove(collection);
    }
}




void UDBDGameInstance::RemovePlayer(ADBDPlayer* player)
{
    this->_players.Remove(player);
}




AActor* UDBDGameInstance::ResetLighting(FName mapTheme)
{
    this->GetLightingHelper()->DestroyLighting();
    this->GetLightingHelper()->ResetExposure();

    UWorld* World = this->GetWorld();
    ABaseSky* NewLighting = this->GetLightingHelper()->GenerateLighting(World, mapTheme);

    this->ApplyOfferingModification();
    return NewLighting;
}




void UDBDGameInstance::SetAdditionalContentCheckEnabled(bool enabled)
{
    if (enabled)
    {
        if (this->_onAdditionalContentInstalled.IsValid() == false)
        {
            this->_onAdditionalContentInstalled = FCoreDelegates::OnAdditionalContentInstalled.AddUObject(this, &UDBDGameInstance::OnAdditionalContentInstalled);
        }
    }
    else
    {
        if (this->_onAdditionalContentInstalled.IsValid())
        {
            FCoreDelegates::OnAdditionalContentInstalled.Remove(this->_onAdditionalContentInstalled);
            this->_onAdditionalContentInstalled.Reset();
        }
    }
}




void UDBDGameInstance::SetCorruptedSaveMessageEnabled(bool enabled)
{
    this->_saveCorruptionPopupEnabled = enabled;

    if (this->_saveCorruptionDetected != false)
    {
        this->_saveCorruptionDetected = true;

        if (enabled != false)
        {
            this->ShowSystemPrompt(0x67);
        }
    }
}




void UDBDGameInstance::SetIsAppResumed(bool isAppResumed)
{
    this->_isAppResumed = isAppResumed;
}




void UDBDGameInstance::SetIsDisconnected(bool isDisconnected)
{
    if (GameFlow.Verbosity >= 5)
    {
        const TCHAR* NewStatusStr = isDisconnected ? TEXT("true") : TEXT("false");
        const TCHAR* OldStatusStr = this->_isDisconnected ? TEXT("true") : TEXT("false");
        UE_LOG(GameFlow, Log, TEXT("SetIsDisconnected from: %s to: %s"), OldStatusStr, NewStatusStr);
    }

    UGameFlowContextSystem* ContextSystem = this->_contextSystem;
    this->_isDisconnected = isDisconnected;

    if (IsValid(ContextSystem))
    {
        ContextSystem->LogCurrentContexts();
    }
}




void UDBDGameInstance::SetNetworkConnectionCheckingEnabled(bool enabled, bool skipTimeout)
{
    if (enabled)
    {
        if (this->IsConnectedToNetwork() == false)
        {
            if (skipTimeout != false)
            {
                this->FinalNetworkConnectionCheck();
            }
            else
            {
                this->OnNetworkConnectionLossDetected();
            }
        }

        IMatchmakingPresenceSubsystem::MatchmakingRequiresReconnectDelegate.BindLambda([this]()
        {
            this->_initializedFromCloud = false;
            this->ShowSystemPrompt(0x82);
            UE_LOG(GameFlow, Verbose, TEXT("vvv OnLeavingOnlineMultiplayer vvv"));
        });

        if (this->_onConnectionChangedHandle.IsValid() == false)
        {
            FOnConnectionStatusChangedDelegate ConnectionChangedDelegate = FOnConnectionStatusChangedDelegate::CreateLambda(
                [this](EOnlineServerConnectionStatus::Type LastConnectionState, EOnlineServerConnectionStatus::Type ConnectionState)
                {
                    this->_ConnectionStatus = ConnectionState;

                    if (ConnectionState == EOnlineServerConnectionStatus::Type::Normal ||
                        ConnectionState == EOnlineServerConnectionStatus::Type::Connected)
                    {
                        this->TimerManager->ClearTimer(this->_onNetworkConnectionTimedOut);
                        this->_onNetworkConnectionTimedOut.Invalidate();
                    }
                    else if (this->IsConnectedToNetwork() == false)
                    {
                        if (this->_networkConnectionMonitoringOnly == false)
                        {
                            this->OnNetworkConnectionLossDetected();
                        }
                        else
                        {
                            this->_networkFailureDetected = true;
                        }
                    }
                });

            IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();
            if (OnlineSubsystem != nullptr)
            {
                this->_onConnectionChangedHandle = OnlineSubsystem->AddOnConnectionStatusChangedDelegate_Handle(ConnectionChangedDelegate);
            }
        }
    }
    else
    {
        this->TimerManager->ClearTimer(this->_onNetworkConnectionTimedOut);
        this->_onNetworkConnectionTimedOut.Invalidate();

        FDelegateHandle ConnectionChangedHandle = this->_onConnectionChangedHandle;
        IOnlineSubsystem* OnlineSubsystem = IOnlineSubsystem::Get();
        if (OnlineSubsystem != nullptr)
        {
            OnlineSubsystem->ClearOnConnectionStatusChangedDelegate_Handle(ConnectionChangedHandle);
        }
        this->_onConnectionChangedHandle.Reset();

        IMatchmakingPresenceSubsystem::MatchmakingRequiresReconnectDelegate.Unbind();
    }
}




void UDBDGameInstance::SetNetworkConnectionMonitoringOnly(bool enabled)
{
    if (this->_networkConnectionMonitoringOnly == enabled)
    {
        return;
    }

    this->_networkConnectionMonitoringOnly = enabled;

    if (enabled != false)
    {
        this->_networkFailureDetected = false;
    }
}




void UDBDGameInstance::SetShowLoadingIcon(bool show)
{
    UUIController* UIController = nullptr;
    if (this->_contextSystem != nullptr)
    {
        URootMovie* RootMovie = this->_contextSystem->m_RootMovie;
        if (RootMovie != nullptr)
        {
            UIController = RootMovie->m_UIController;
        }
    }

    if (UIController != nullptr)
    {
        UIController->DisplayLoadingAnimation(show);
    }
}




bool UDBDGameInstance::ShouldResetPlayerData(bool fromOfflineLobby)
{
    if (this->_persistentData->_gamePersistentData.LastSessionInfos.GameType != EGameType::PartyMode)
    {
        return false;
    }

    if (fromOfflineLobby != false)
    {
        return true;
    }

    IOnlinePresencePlugin& OnlinePresence = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName(TEXT("OnlinePresence")));
    if (OnlinePresence.IsConnected() == false)
    {
        return true;
    }

    TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = IOnlinePresencePlugin::Matchmaking();
    FNamedOnlineSession* OnlineSession = MatchmakingSubsystem->GetNamedSession(GameSessionName);
    if (OnlineSession == nullptr)
    {
        return true;
    }

    if (OnlineSession->OwningUserId.IsValid() == false)
    {
        return true;
    }

    if (this->_persistentData->_gamePersistentData.LastSessionInfos.Host.IsValid() == false)
    {
        return true;
    }

    FString StoredHostHex = this->_persistentData->_gamePersistentData.LastSessionInfos.Host->GetHexEncodedString();
    FString SessionOwnerHex = OnlineSession->OwningUserId->GetHexEncodedString();
    if (SessionOwnerHex.Equals(StoredHostHex, ESearchCase::IgnoreCase))
    {
        return false;
    }

    return true;
}




void UDBDGameInstance::ShowNetworkErrorPrompt()
{
    // Check if the special UI flow for network errors is active.
    // Disassembly: cmp byte [rcx+0x614], 0x0 -> jne 0x140275e00
    if (this->_networkErrorSpecialUIFlow != false)
    {
        return;
    }

    // Check if the game is currently transitioning to the splash screen.
    // Disassembly: cmp byte [rcx+0x9b0], 0x0 -> je 0x140275da0
    if (this->_travelingToSplash != false)
    {
        // Check verbosity level (Warning = 3) before logging.
        // Disassembly: cmp byte [rel GameFlow], 0x3 -> jb 0x140275e00
        if (GameFlow.Verbosity >= 3)
        {
            // Log that the error prompt was suppressed.
            // Disassembly: call FMsg::Logf_Internal__VA
            UE_LOG(GameFlow, Warning, TEXT("UDBDGameInstance::ShowNetworkErrorPrompt: error not showed since we're traveling to splash screen"));
        }
        return;
    }

    // Check if a network error prompt is already being displayed.
    // Disassembly: cmp byte [rcx+0x9b1], 0x0 -> je 0x140275deb
    if (this->_showingNetworkError != false)
    {
        // Check verbosity level (Warning = 3).
        if (GameFlow.Verbosity >= 3)
        {
            // Log that the error prompt is already active.
            UE_LOG(GameFlow, Warning, TEXT("UDBDGameInstance::ShowNetworkErrorPrompt: already showing a network error"));
        }
        return;
    }

    // Mark that a network error prompt is now being shown.
    // Disassembly: mov byte [rcx+0x9b1], 0x1
    this->_showingNetworkError = true;

    // Trigger the system prompt with ID 0x77 (119).
    // Disassembly: mov edx, 0x77 -> jmp UDBDGameInstance::ShowSystemPrompt
    this->ShowSystemPrompt(0x77);
}




void UDBDGameInstance::ShowSystemPrompt(uint32_t transitionId) const
{
    if (this->_contextSystem == nullptr)
    {
        return;
    }

    std::shared_ptr<CTX::ContextGroup> systemPromptsContextGroup = this->_contextSystem->m_SystemPromptsContextGroup;
    systemPromptsContextGroup->RequestTransition(1, transitionId, 1);
}




void UDBDGameInstance::ShowSystemPromptWithCallback(uint32_t transitionId, FSimpleDelegate onClosed)
{
    // Find or add the multicast delegate associated with the provided transition ID.
    // The large block of assembly (from start to 0x140275fa3) represents the inlined logic of TMap::FindOrAdd.
    // It performs hash calculation, probing, and calls Emplace if the key is not found.
    FSimpleMulticastDelegate& promptDelegate = this->_systemPromptCallbackMap.FindOrAdd(transitionId);

    // Bind the provided callback delegate to the multicast delegate in the map.
    // Disassembly: call TBaseMulticastDelegate::Add
    promptDelegate.Add(onClosed);

    // Trigger the system prompt display for the given ID.
    // Disassembly: call UDBDGameInstance::ShowSystemPrompt
    this->ShowSystemPrompt(transitionId);

    // The 'onClosed' delegate passed by value goes out of scope here.
    // Disassembly: call FDelegateBase::Unbind -> call FMemory::Free
    // This is the destructor of the FSimpleDelegate parameter.
}




void UDBDGameInstance::Shutdown()
{
    if (IsValid(this->_contextSystem))
    {
        UOnlineSystemHandler* OnlineSystemHandler = this->_contextSystem->m_OnlineSystemHandler;
        if (IsValid(OnlineSystemHandler))
        {
            OnlineSystemHandler->DestroyExistingSession(GameSessionName, true);
            OnlineSystemHandler->DestroyExistingSession(PartySessionName, true);
        }
    }

    if (this->_contextSystem != nullptr)
    {
        this->_contextSystem->Terminate();
        this->_contextSystem = nullptr;
    }

    if (this->DesignTunables != nullptr)
    {
        this->DesignTunables = nullptr;
    }
    if (this->RegionFinder != nullptr)
    {
        this->RegionFinder = nullptr;
    }
    if (this->_playerDataFacade != nullptr)
    {
        this->_playerDataFacade = nullptr;
    }
    if (this->_persistentData != nullptr)
    {
        this->_persistentData = nullptr;
    }

    if (this->_soundEventSystem != nullptr)
    {
        delete this->_soundEventSystem;
        this->_soundEventSystem = nullptr;
    }

    if (IsValid(this->GameEventTracker))
    {
        this->GameEventTracker = nullptr;
    }

    FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName(TEXT("OnlinePresence"))).Disconnect();
    FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>(FName(TEXT("OnlinePresence"))).Shutdown();

    if (this->KeyDisplayInfo != nullptr)
    {
        this->KeyDisplayInfo = nullptr;
    }

    if (dumpThreadTask != nullptr)
    {
        dumpThreadTask->Stop();
        dumpThreadTask->thread_->WaitForCompletion();
        delete dumpThreadTask;
        dumpThreadTask = nullptr;
    }

    if (IsValid(this->_eac))
    {
        UDBDEasyAntiCheat::DestroySession(this->_eac);
        UDBDEasyAntiCheat::DestroyClient(this->_eac);
    }

    FSlateApplication::Get().SetInputPreProcessor(true, nullptr);
    this->AnalogCursor = nullptr;

    Super::Shutdown();
}




void UDBDGameInstance::SimulateOfferingSequence(const TArray<FName>& offerings, bool playSequence)
{
    this->_simulationFlow = true;

    UWorld* world = this->GetWorld();
    this->GetOfferingHandler()->SetupOfferingSimulation(world, offerings);

    if (playSequence == false)
    {
        this->GetOfferingHandler()->ProcessOfferings(&this->_resultEffects01);
    }
    else
    {
        this->StartOfferingSequence();
    }
}




void UDBDGameInstance::SimulatePerk(TArray<FName> perks, int32 level)
{
    TArray<ADBDPlayer*> inGamePlayers = this->GetInGamePlayers();

    for (ADBDPlayer* player : inGamePlayers)
    {
        if (IsValid(player) == false || player->IsActorBeingDestroyed() == true || IsValid(player) == false || player->IsValidImpl() == false)
        {
            continue;
        }

        for (const FName& perkId : perks)
        {
            FPerkProperties* perkData = UDBDDesignTunables::GetPerkData(this->DesignTunables, perkId, 1);
            if (perkData != nullptr)
            {
                if (perkData->Role == player->GetPlayerRole())
                {
                    int32 spawnLevel = 2;
                    if (level <= 2)
                    {
                        spawnLevel = level;
                    }

                    player->Server_SpawnPerk(perkId, spawnLevel);
                }
            }
        }
    }
}




void UDBDGameInstance::SoundBankLoadRequest(ULoadAsyncBankData* data)
{
    this->LoadAudioCriticalSection.Lock();
    this->_asyncAudioBanksPendingLoadData.AddUnique(data);
    this->LoadAudioCriticalSection.Unlock();

    UAkAudioBank::LoadAsync(data->Bank, &HandleAudioBankLoaded, data);
}




void UDBDGameInstance::SoundBankLoaded(ULoadAsyncBankData* data)
{
    this->LoadAudioCriticalSection.Lock();
    this->_asyncAudioBanksPendingLoadData.Remove(data);
    this->LoadAudioCriticalSection.Unlock();

    UAkAudioBank* loadedBank = data->Bank;
    if (IsValid(loadedBank))
    {
        this->_audioBanks.AddUnique(loadedBank);
    }
}




void UDBDGameInstance::StartContextSystem()
{
    if (this->_contextSystem)
    {
        return;
    }

    this->_contextSystem = NewObject<UGameFlowContextSystem>(GetTransientPackage());
    this->_contextSystem->Start(this);
}




void UDBDGameInstance::StartDesignTunables()
{
    if (this->DesignTunables)
    {
        return;
    }

    UClass* classToSpawn = this->DesignTunableClass;
    this->DesignTunables = NewObject<UDBDDesignTunables>(this, classToSpawn);
}




void UDBDGameInstance::StartGameEventSystem()
{
    if (IsValid(this->GameEventTracker))
    {
        return;
    }

    this->GameEventTracker = NewObject<UGameEventTracker>(this);
}




void UDBDGameInstance::StartGameInstance()
{
    Super::StartGameInstance();

    if (this->WorldContext && this->WorldContext->WorldType != EWorldType::PIE)
    {
        this->StartContextSystem();
        this->GetBloodWebManager()->Init(this, this->DesignTunables);

        TSharedPtr<SWindow> ActiveWindow = FSlateApplication::Get().GetActiveTopLevelWindow();
        if (ActiveWindow.IsValid())
        {
            ActiveWindow->SetRequestDestroyWindowOverride(FRequestDestroyWindowOverride::CreateUObject(this, &UDBDGameInstance::WindowCloseRequested));
        }

        this->InitAnalogCursor();
    }
}




void UDBDGameInstance::StartKeyDisplayInfo()
{
    if (this->KeyDisplayInfo)
    {
        return;
    }

    this->KeyDisplayInfo = NewObject<UDBDKeyDisplayInfo>(GetTransientPackage());
}




void UDBDGameInstance::StartOfferingSequence()
{
    // Log the start of the sequence if verbosity permits (Log level 5+).
    // Disassembly: cmp byte [rel GameFlow], 0x5
    if (GameFlow.Verbosity >= 5)
    {
        UE_LOG(GameFlow, Log, TEXT("UDBDGameInstance::StartOfferingSequence"));
    }

    // Reset global/static spawn counters.
    // Disassembly: mov dword [rel ATile::CurrentlySpawned], 0
    ATile::CurrentlySpawned = 0;

    // Clear the global Interactable spawn count array.
    // Disassembly: ResizeTo(..., 0)
    AInteractable::InteractableSpawnCount.Empty();

    // Clear the result effects map.
    // The large block of assembly (140277c71 - 140277cc3) manually iterating and setting -1 
    // represents the inlined implementation of TMap/TSet::Empty() or Reset(), specifically clearing the hash table.
    this->_resultEffects01.Empty();

    // Setup spawn parameters.
    // Disassembly: call FActorSpawnParameters::FActorSpawnParameters
    FActorSpawnParameters SpawnParams;

    // Spawn the Offering Sequence Manager actor.
    // Disassembly: call AOfferingSequenceManager::GetPrivateStaticClass -> call UWorld::SpawnActor
    AOfferingSequenceManager* SequenceManager = this->GetWorld()->SpawnActor<AOfferingSequenceManager>(
        AOfferingSequenceManager::StaticClass(),
        SpawnParams
    );

    // Store a weak pointer to the spawned manager.
    // Disassembly: call FWeakObjectPtr::operator=
    this->OfferingSequence = SequenceManager;

    // Check if the spawn was successful.
    // Disassembly: call FWeakObjectPtr::IsValid
    if (this->OfferingSequence.IsValid())
    {
        // If not in a simulation flow, initialize the offering handler with the world.
        // Disassembly: cmp byte [rsi+0x3e8], 0x0
        if (!this->_simulationFlow)
        {
            // Disassembly: call UDBDGameInstance::GetOfferingHandler -> call UOfferingHandler::InitOffering
            this->GetOfferingHandler()->InitOffering(this->GetWorld());
        }

        // Initialize the sequence manager.
        // Disassembly: call AOfferingSequenceManager::InitSequence
        // Arguments: Manager (this->OfferingSequence.Get()), GameInstance (this), OfferingHandler
        this->OfferingSequence.Get()->InitSequence(this, this->GetOfferingHandler());
    }
}




void UDBDGameInstance::StartPersistenData()
{
    if (this->_persistentData)
    {
        return;
    }

    this->_persistentData = NewObject<UDBDPersistentData>(GetTransientPackage());
}




void UDBDGameInstance::StartPlayerDataFacade()
{
    if (this->_playerDataFacade)
    {
        return;
    }

    this->_playerDataFacade = NewObject<UPlayerDataStorageFacade>(GetTransientPackage());
    this->_playerDataFacade->Init(this);
}




void UDBDGameInstance::StartRegionFinder()
{
    if (this->RegionFinder)
    {
        return;
    }

    UClass* classToSpawn = this->RegionClass;
    this->RegionFinder = NewObject<URegionFinder>(this, classToSpawn);
}




AActor* UDBDGameInstance::TransitionToLighting(FName mapTheme, float interpolationTime)
{
    // Retrieve the current level lighting from the Lighting Helper.
    // Disassembly: call UDBDGameInstance::GetLightingHelper -> mov rsi, qword [rax+0x28]
    ABaseSky* currentLighting = this->GetLightingHelper()->_levelLighting;

    // Get the World context.
    // Disassembly: call qword [rax+0x108] (virtual GetWorld)
    UWorld* world = this->GetWorld();

    // Spawn the target lighting actor based on the map theme, without applying exposure changes yet.
    // Disassembly: call ULightingHelper::SpawnLightingWithoutExposureChanges
    ABaseSky* targetLighting = this->GetLightingHelper()->SpawnLightingWithoutExposureChanges(world, mapTheme);

    // Get the lighting interpolator from the helper.
    // Disassembly: call ULightingHelper::GetLightInterpolator
    ULightingInterpolator* interpolator = this->GetLightingHelper()->GetLightInterpolator();

    // Initialize the interpolation process.
    // Disassembly: call ULightingInterpolator::Init
    // Arguments: Interpolator (rcx), Source (rdx), Target (r8), Time (xmm3)
    interpolator->Init(currentLighting, targetLighting, interpolationTime);

    // Return the original (current) lighting actor, possibly as the context for the transition start.
    return currentLighting;
}




void UDBDGameInstance::TravelToSplashScreen(uint32_t transitionId)
{
    if (transitionId - 0x29 > 1 && transitionId - 0x2c > 2)
    {
        return;
    }

    if (this->_travelingToSplash != false)
    {
        if (GameFlow.Verbosity >= 3)
        {
            UE_LOG(GameFlow, Warning, TEXT("UDBDGameInstance::TravelToSplashScreen: Already traveling to splash screen ( ignoring this attempt to travel"));
        }
        return;
    }

    if (this->_showingNetworkError != false)
    {
        if (GameFlow.Verbosity >= 3)
        {
            UE_LOG(GameFlow, Warning, TEXT("UDBDGameInstance::TravelToSplashScreen: cannot travel since we're displaying a network error"));
        }
        return;
    }

    UOnlineSystemHandler* OnlineSystemHandler = this->GetOnlineSystemHandler();
    if (OnlineSystemHandler && OnlineSystemHandler->IsQuickmatchInProgress())
    {
        OnlineSystemHandler->CancelMatchmaking();
    }

    UGameFlowContextSystem* ContextSystem = this->_contextSystem;
    this->_travelingToSplash = true;

    {
        std::shared_ptr<CTX::ContextGroup> OverlayContextGroup = ContextSystem->m_OverlayContextGroup;
        OverlayContextGroup->RequestContextEnd();
    }

    {
        std::shared_ptr<CTX::ContextGroup> SystemPromptsContextGroup = ContextSystem->m_SystemPromptsContextGroup;
        SystemPromptsContextGroup->RequestContextEnd();
    }

    {
        std::shared_ptr<CTX::ContextGroup> GameFlowContextGroup = ContextSystem->m_GameFlowContextGroup;
        GameFlowContextGroup->RequestTransition(4, transitionId, 1);
    }
}




void UDBDGameInstance::UnregisterSoundEventListener(FDelegateHandle handle)
{
    SoundEventSystem* soundEventSystem = this->_soundEventSystem;
    if (soundEventSystem)
    {
        soundEventSystem->UnregisterSoundEventListener(handle);
    }
}




void UDBDGameInstance::UpdateCampersStatus(const TMap<FString, uint8>& statuses)
{
    this->_cachePlayerStatus = statuses;
}




void UDBDGameInstance::UpdatePlayerIds()
{
    UWorld* World = this->GetWorld();
    AGameState* GameState = World->GameState;

    TArray<APlayerState*> sortedPlayerArray = GameState->PlayerArray;
    sortedPlayerArray.Sort(APlayerStateStartTimeSorter());

    if (this->PlayerIds.Num() > 0)
    {
        for (int32 i = 0; i < this->PlayerIds.Num(); ++i)
        {
            int32 CurrentId = this->PlayerIds[i];
            bool bIdFoundInSortedList = false;

            for (APlayerState* PlayerState : sortedPlayerArray)
            {
                if (PlayerState->PlayerId == CurrentId)
                {
                    bIdFoundInSortedList = true;
                    break;
                }
            }

            if (bIdFoundInSortedList == false)
            {
                this->PlayerIds[i] = 0;
            }
        }
    }

    if (sortedPlayerArray.Num() > 0)
    {
        for (APlayerState* PlayerState : sortedPlayerArray)
        {
            int32 NewPlayerId = PlayerState->PlayerId;
            bool bAlreadyExists = false;

            for (int32 ExistingId : this->PlayerIds)
            {
                if (ExistingId == NewPlayerId)
                {
                    bAlreadyExists = true;
                    break;
                }
            }

            if (bAlreadyExists == false)
            {
                if (this->PlayerIds.Num() > 0)
                {
                    for (int32 j = 0; j < this->PlayerIds.Num(); ++j)
                    {
                        if (this->PlayerIds[j] == 0)
                        {
                            this->PlayerIds[j] = NewPlayerId;
                            break;
                        }
                    }
                }
            }
        }
    }
}




void UDBDGameInstance::WindowCloseRequested(const TSharedRef<SWindow>& window)
{
    if (this->_onCloseRequested.IsBound())
    {
        if (this->_onCloseRequested.Execute())
        {
            return;
        }
    }

    FSlateApplication::Get().CloseAllWindowsImmediately();
}