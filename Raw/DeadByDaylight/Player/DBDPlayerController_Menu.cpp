// starts at line 14
ADBDPlayerController_Menu::ADBDPlayerController_Menu(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    this->bAutoManageActiveCameraTarget = false;

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == false)
    {
        return;
    }

    if (DBDGameInstance->AnalogCursor.IsValid() == true && DBDGameInstance->AnalogCursor->IsUsingGamePad == true)
    {
        DBDGameInstance->AnalogCursor->CenterCursor();
    }
}

// starts at line 25
void ADBDPlayerController_Menu::PostInitializeComponents()
{
    Super::PostInitializeComponents();
    this->bShowMouseCursor = true;
}

// starts at line 32
void ADBDPlayerController_Menu::LocalSendCurrentLoadout()
{
    if (this->IsLocalController() == false)
    {
        return;
    }

    ADBDPlayerState_Menu* PlayerStateMenu = Cast<ADBDPlayerState_Menu>(this->PlayerState);
    if (PlayerStateMenu == nullptr)
    {
        return;
    }

    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (GameInstance == nullptr)
    {
        return;
    }

    FUniqueNetIdRepl UniqueNetId = PlayerStateMenu->UniqueId;
    FPlayerPersistentData* PlayerPersistentData = UDBDPersistentData::GetPlayerPersistentData(GameInstance->_persistentData, UniqueNetId);
    FCharacterSavedProfileData* LocalCharacterSavedProfileData = GameInstance->GetLocalCharacterSavedProfileData();

    PlayerPersistentData->ValidateData(true);

    if (PlayerPersistentData == nullptr || LocalCharacterSavedProfileData == nullptr)
    {
        return;
    }

    FPlayerLoadoutData CharacterLoadoutData = LocalCharacterSavedProfileData->CharacterLoadoutData;
    this->Server_SetPlayerLoadout(CharacterLoadoutData);
    PlayerPersistentData->CurrentLoadout = CharacterLoadoutData;
    PlayerPersistentData->StartingLoadout = CharacterLoadoutData;
}

// starts at line 58
void ADBDPlayerController_Menu::Local_SendCharacterData()
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    ADBDPlayerState* PlayerState = Cast<ADBDPlayerState>(this->PlayerState);

    if (IsValid(GameInstance) == true && IsValid(PlayerState) == true && PlayerState->IsActorBeingDestroyed() == false && IsValid(PlayerState) == true)
    {
        FUniqueNetIdRepl UniqueNetId = PlayerState->UniqueId;
        FPlayerPersistentData* PlayerPersistentData = UDBDPersistentData::GetPlayerPersistentData(GameInstance->_persistentData, UniqueNetId);
        FCharacterSavedProfileData* CurrentCharacterData = PlayerPersistentData->GetCurrentCharacterData();

        if (CurrentCharacterData == nullptr)
        {
            return;
        }

        bool bIsSlasher = (PlayerState->GameRole == EPlayerRole::VE_Slasher);
        if (bIsSlasher == true)
        {
            PlayerState->PlayerData.EquipedPerkIds = CurrentCharacterData->CharacterLoadoutData.SlasherPerks;
            PlayerState->PlayerData.EquipedPerkLevels = CurrentCharacterData->CharacterLoadoutData.SlasherPerkLevels;
        }
        else
        {
            PlayerState->PlayerData.EquipedPerkIds = CurrentCharacterData->CharacterLoadoutData.CamperPerks;
            PlayerState->PlayerData.EquipedPerkLevels = CurrentCharacterData->CharacterLoadoutData.CamperPerkLevels;
        }

        FPlayerDataSync PlayerDataSync;
        PlayerDataSync.CustomizationMesh = CurrentCharacterData->CurrentCustomization;
        PlayerDataSync.PlayerData.CharacterLevel = PlayerState->PlayerData.CharacterLevel;
        PlayerDataSync.PlayerData.PrestigeLevel = PlayerState->PlayerData.PrestigeLevel;
        PlayerDataSync.PlayerData.EquipedFavorId = PlayerState->PlayerData.EquipedFavorId;
        PlayerDataSync.PlayerData.EquipedPerkIds = PlayerState->PlayerData.EquipedPerkIds;
        PlayerDataSync.PlayerData.EquipedPerkLevels = PlayerState->PlayerData.EquipedPerkLevels;
        PlayerDataSync.PlayerData.CustomizationMesh = PlayerState->PlayerData.CustomizationMesh;
        PlayerDataSync.PlayerData.IsLeavingMatch = PlayerState->PlayerData.IsLeavingMatch;
        PlayerDataSync.PlayerData._playerGameState = PlayerState->PlayerData._playerGameState;
        PlayerDataSync.EquipedItemId = PlayerState->CamperData.EquipedItemId;

        if (bIsSlasher == true)
        {
            PlayerDataSync.EquipedItemAddonIds = CurrentCharacterData->CharacterLoadoutData.PowerAddOns;
        }
        else
        {
            PlayerDataSync.EquipedItemAddonIds = CurrentCharacterData->CharacterLoadoutData.ItemAddOns;
        }

        int32 CharacterIndex = INDEX_NONE;
        if (PlayerState->GameRole == EPlayerRole::VE_Slasher)
        {
            CharacterIndex = PlayerState->SelectedSlasherIndex;
        }
        else if (PlayerState->GameRole == EPlayerRole::VE_Camper)
        {
            CharacterIndex = PlayerState->SelectedCamperIndex;
            if (CharacterIndex < 0)
            {
                CharacterIndex = INDEX_NONE;
            }
        }

        this->Server_SetCharacterData(CharacterIndex, PlayerDataSync);
    }
}

// starts at line 84
void ADBDPlayerController_Menu::Server_SetPlayerLoadout_Implementation(FPlayerLoadoutData desiredLoadout)
{
    ADBDPlayerState_Menu* PlayerStateMenu = Cast<ADBDPlayerState_Menu>(this->PlayerState);
    if (PlayerStateMenu != nullptr)
    {
        UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (GameInstance != nullptr)
        {
            FUniqueNetIdRepl UniqueNetId = PlayerStateMenu->UniqueId;
            FPlayerPersistentData* PlayerPersistentData = UDBDPersistentData::GetPlayerPersistentData(GameInstance->_persistentData, UniqueNetId);
            if (PlayerPersistentData != nullptr)
            {
                PlayerPersistentData->CurrentLoadout = desiredLoadout;
                PlayerPersistentData->StartingLoadout = desiredLoadout;
            }
        }
    }
}

// starts at line 104
bool ADBDPlayerController_Menu::Server_SetPlayerLoadout_Validate(FPlayerLoadoutData desiredLoadout)
{
    return true;
}

// starts at line 109
void ADBDPlayerController_Menu::TogglePlayerReadyState()
{
    ADBDPlayerState_Lobby* LobbyPlayerState = Cast<ADBDPlayerState_Lobby>(this->PlayerState);
    if (IsValid(LobbyPlayerState) == true && LobbyPlayerState->IsActorBeingDestroyed() == false && IsValid(LobbyPlayerState) == true)
    {
        this->SetPlayerReady(LobbyPlayerState->IsPlayerReady == false);
    }
}

// starts at line 118
void ADBDPlayerController_Menu::SetPlayerReady(bool isReady)
{
    ADBDPlayerState_Lobby* LobbyPlayerState = Cast<ADBDPlayerState_Lobby>(this->PlayerState);
    if (IsValid(LobbyPlayerState) == true && LobbyPlayerState->IsActorBeingDestroyed() == false && IsValid(LobbyPlayerState) == true)
    {
        LobbyPlayerState->IsPlayerReady = isReady;
        LobbyPlayerState->OnRep_DisplayData();
        this->Server_SetPlayerReady(LobbyPlayerState->IsPlayerReady);
    }
}

// starts at line 129
void ADBDPlayerController_Menu::Server_SetPlayerReady_Implementation(bool isReady)
{
    ADBDGame_Lobby* LobbyGameMode = Cast<ADBDGame_Lobby>(this->GetWorld()->GetAuthGameMode());
    if (IsValid(LobbyGameMode) == true && LobbyGameMode->IsActorBeingDestroyed() == false && IsValid(LobbyGameMode) == true)
    {
        APlayerState* PlayerState = this->PlayerState;
        if (PlayerState != nullptr)
        {
            ADBDPlayerState_Menu* MenuPlayerState = Cast<ADBDPlayerState_Menu>(PlayerState);
            if (MenuPlayerState != nullptr)
            {
                MenuPlayerState->IsPlayerReady = isReady;
                MenuPlayerState->OnRep_DisplayData();
            }
        }

        LobbyGameMode->OnPlayerReadyUp(nullptr);
    }
}

// starts at line 144
bool ADBDPlayerController_Menu::Server_SetPlayerReady_Validate(bool isReady)
{
    return true;
}

// starts at line 149
void ADBDPlayerController_Menu::Server_SetReadyToTravel_Implementation()
{
    if (this->GetWorld()->GetAuthGameMode() == nullptr)
    {
        return;
    }

    ADBDPlayerState_Menu* MenuPlayerState = Cast<ADBDPlayerState_Menu>(this->PlayerState);
    if (MenuPlayerState != nullptr)
    {
        MenuPlayerState->IsReadyToTravel = true;
    }

    ADBDGame_Lobby* LobbyGameMode = Cast<ADBDGame_Lobby>(this->GetWorld()->GetAuthGameMode());
    if (LobbyGameMode != nullptr)
    {
        LobbyGameMode->StartTravel();
    }
}

// starts at line 167
bool ADBDPlayerController_Menu::Server_SetReadyToTravel_Validate()
{
    return true;
}

// starts at line 172
void ADBDPlayerController_Menu::Server_SetCharacterData_Implementation(int characterIndex, const FPlayerDataSync& playerDataSync)
{
    ADBDPlayerState_Menu* MenuPlayerState = Cast<ADBDPlayerState_Menu>(this->PlayerState);
    if (IsValid(MenuPlayerState) == true && MenuPlayerState->IsActorBeingDestroyed() == false && IsValid(MenuPlayerState) == true)
    {
        EPlayerRole PlayerRole = EPlayerRole::VE_Observer;
        if (characterIndex != INDEX_NONE)
        {
            if (characterIndex < 0x10000000)
            {
                PlayerRole = EPlayerRole::VE_Camper;
            }
            else
            {
                PlayerRole = EPlayerRole::VE_Slasher;
            }
        }

        MenuPlayerState->Server_SetSelectedCharacterId(PlayerRole, characterIndex, true);
        MenuPlayerState->Server_SetSelectedCharacterCustomization(PlayerRole, characterIndex, playerDataSync.CustomizationMesh, true);
        this->Server_SetCharacterLevel(playerDataSync.PlayerData.CharacterLevel, playerDataSync.PlayerData.PrestigeLevel, false);
        this->Server_SetEquipedPerks(playerDataSync.PlayerData.EquipedPerkIds, playerDataSync.PlayerData.EquipedPerkLevels, false);

        MenuPlayerState->Server_SetEquipment(8, playerDataSync.PlayerData.EquipedFavorId, false);
        MenuPlayerState->Server_SetEquipment(1, playerDataSync.EquipedItemId, true);

        if (playerDataSync.EquipedItemAddonIds.Num() > 0)
        {
            MenuPlayerState->Server_SetEquipment(2, playerDataSync.EquipedItemAddonIds[0], false);
        }

        if (playerDataSync.EquipedItemAddonIds.Num() > 1)
        {
            MenuPlayerState->Server_SetEquipment(3, playerDataSync.EquipedItemAddonIds[1], false);
        }

        UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        ADBDGameState* GameState = this->GetWorld()->GetGameState<ADBDGameState>();
        if (GameInstance->_persistentData->_gamePersistentData.SessionInfos.GameType == EGameType::PartyMode &&
            IsValid(GameState) == true && GameState->IsActorBeingDestroyed() == false && IsValid(GameState) == true)
        {
            this->GetWorld()->GetGameState<ADBDGameState>()->Multicast_UpdateCharacterFromGamePreset(
                MenuPlayerState,
                Cast<UDBDGameInstance>(this->GetGameInstance())->_persistentData->_gamePersistentData.GamePresetData);
        }

        MenuPlayerState->OnRep_DisplayData();
    }
}

// starts at line 210
bool ADBDPlayerController_Menu::Server_SetCharacterData_Validate(int characterIndex, const FPlayerDataSync& playerDataSync)
{
    return true;
}

// starts at line 215
void ADBDPlayerController_Menu::Server_SetCharacterLevel_Implementation(int32 characterLevel, int32 prestigeLevel, bool callOnRep)
{
    ADBDPlayerState_Menu* MenuPlayerState = Cast<ADBDPlayerState_Menu>(this->PlayerState);
    if (IsValid(MenuPlayerState) == true && MenuPlayerState->IsActorBeingDestroyed() == false && IsValid(MenuPlayerState) == true)
    {
        MenuPlayerState->PlayerData.CharacterLevel = characterLevel;
        MenuPlayerState->PlayerData.PrestigeLevel = prestigeLevel;

        if (callOnRep == true)
        {
            MenuPlayerState->OnRep_DisplayData();
        }
    }
}

// starts at line 230
bool ADBDPlayerController_Menu::Server_SetCharacterLevel_Validate(int32 characterLevel, int32 prestigeLevel, bool callOnRep)
{
    return true;
}

// starts at line 235
void ADBDPlayerController_Menu::Server_SetCustomizationMesh_Implementation(FName itemId)
{
    ADBDPlayerState_Menu* MenuPlayerState = Cast<ADBDPlayerState_Menu>(this->PlayerState);
    if (IsValid(MenuPlayerState) == true && MenuPlayerState->IsActorBeingDestroyed() == false && IsValid(MenuPlayerState) == true)
    {
        MenuPlayerState->SetCustomizationMesh(itemId);
        MenuPlayerState->OnRep_DisplayData();

        UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (IsValid(GameInstance) == false)
        {
            return;
        }

        FUniqueNetIdRepl UniqueNetId = MenuPlayerState->UniqueId;
        FPlayerPersistentData* PlayerPersistentData = UDBDPersistentData::GetPlayerPersistentData(GameInstance->_persistentData, UniqueNetId);
        if (PlayerPersistentData != nullptr)
        {
            PlayerPersistentData->SavedData.SharedData.SelectedCharacterCustomization = MenuPlayerState->PlayerData.CustomizationMesh;
        }
    }
}

// starts at line 251
bool ADBDPlayerController_Menu::Server_SetCustomizationMesh_Validate(FName itemId)
{
    return true;
}

// starts at line 256
void ADBDPlayerController_Menu::Server_SetEquipedPerks_Implementation(const TArray<FName>& perkIds, const TArray<int32>& perkLevels, bool callOnRep)
{
    ADBDPlayerState_Menu* MenuPlayerState = Cast<ADBDPlayerState_Menu>(this->PlayerState);
    if (IsValid(MenuPlayerState) == true && MenuPlayerState->IsActorBeingDestroyed() == false && IsValid(MenuPlayerState) == true)
    {
        UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
        if (IsValid(GameInstance) == false)
        {
            return;
        }

        MenuPlayerState->PlayerData.EquipedPerkIds.Empty();
        MenuPlayerState->PlayerData.EquipedPerkIds.Append(perkIds);
        MenuPlayerState->PlayerData.EquipedPerkLevels.Empty();
        MenuPlayerState->PlayerData.EquipedPerkLevels.Append(perkLevels);

        if (callOnRep == true)
        {
            MenuPlayerState->OnRep_DisplayData();
        }

        FUniqueNetIdRepl UniqueNetId = MenuPlayerState->UniqueId;
        FPlayerPersistentData* PlayerPersistentData = UDBDPersistentData::GetPlayerPersistentData(GameInstance->_persistentData, UniqueNetId);
        if (PlayerPersistentData == nullptr)
        {
            return;
        }

        PlayerPersistentData->CurrentLoadout.ClearPerks();

        if (MenuPlayerState->GameRole != EPlayerRole::VE_Camper)
        {
            if (PlayerPersistentData->CurrentLoadout.SlasherPerks.Num() >= perkIds.Num() &&
                PlayerPersistentData->CurrentLoadout.SlasherPerkLevels.Num() >= perkLevels.Num() &&
                perkIds.Num() > 0)
            {
                for (int32 i = 0; i < perkIds.Num(); ++i)
                {
                    PlayerPersistentData->CurrentLoadout.SlasherPerks[i] = perkIds[i];
                    PlayerPersistentData->CurrentLoadout.SlasherPerkLevels[i] = perkLevels[i];
                }
            }
        }
        else
        {
            if (PlayerPersistentData->CurrentLoadout.CamperPerks.Num() >= perkIds.Num() &&
                PlayerPersistentData->CurrentLoadout.CamperPerkLevels.Num() >= perkLevels.Num() &&
                perkIds.Num() > 0)
            {
                for (int32 i = 0; i < perkIds.Num(); ++i)
                {
                    PlayerPersistentData->CurrentLoadout.CamperPerks[i] = perkIds[i];
                    PlayerPersistentData->CurrentLoadout.CamperPerkLevels[i] = perkLevels[i];
                }
            }
        }
    }
}

// starts at line 306
bool ADBDPlayerController_Menu::Server_SetEquipedPerks_Validate(const TArray<FName>& perkIds, const TArray<int32>& perkLevels, bool callOnRep)
{
    if (perkLevels.Num() == perkIds.Num())
    {
        if (perkIds.Num() <= 4)
        {
            return true;
        }
    }

    return false;
}
