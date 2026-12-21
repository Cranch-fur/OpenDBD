void ADBDParadiseGameMode::HandleMatchHasStarted()
{
    Super::HandleMatchHasStarted();

    UGameInstance* GenericGameInstance = this->GetGameInstance();
    if (GenericGameInstance == nullptr)
    {
        return;
    }

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GenericGameInstance);
    if (DBDGameInstance == nullptr)
    {
        return;
    }

    if (IsValid(DBDGameInstance) == false)
    {
        return;
    }

    if (DBDGameInstance->Paradise.IsValid() == false)
    {
        return;
    }

    ADBDPlayerState* LocalPlayerState = DBDGameInstance->GetLocalPlayerState();
    if (LocalPlayerState != nullptr)
    {
        if (IsValid(LocalPlayerState) == true && LocalPlayerState->IsActorBeingDestroyed() == false && IsValid(LocalPlayerState) == true)
        {
            ADBDPlayerState* ValidLocalPlayerState = DBDGameInstance->GetLocalPlayerState();
            ValidLocalPlayerState->AuthoritySetInParadise(true);
        }
    }

    FName ParadiseName = FName("Paradise");
    DBDGameInstance->ResetLighting(ParadiseName);

    ALevelParadise* LevelData = DBDGameInstance->Paradise.Get();
    ALevelParadise::ReloadFromData(LevelData);
}

FString ADBDParadiseGameMode::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(NewPlayerController->PlayerState);
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(NewPlayerController->GetGameInstance());

    if (IsValid(DBDPlayerState) == true && DBDPlayerState->IsActorBeingDestroyed() == false && IsValid(DBDPlayerState) == true && IsValid(DBDGameInstance) == true)
    {
        EPlayerRole Role = EPlayerRole::VE_Camper;
        FString RoleString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::ROLE);
        if (RoleString.Len() > 0)
        {
            Role = (EPlayerRole)FCString::Atoi(*RoleString);
        }

        FString SurvivorIndexString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::SURVIVOR_INDEX);
        int32 SelectedCamperIndex = 0;
        if (SurvivorIndexString.Len() > 0)
        {
            SelectedCamperIndex = FCString::Atoi(*SurvivorIndexString);
        }
        if (SelectedCamperIndex < 0)
        {
            SelectedCamperIndex = 0;
        }
        DBDPlayerState->SelectedCamperIndex = SelectedCamperIndex;

        FString KillerIndexString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::KILLER_INDEX);
        int32 SelectedSlasherIndex = 0x10000000;
        if (KillerIndexString.Len() > 0)
        {
            SelectedSlasherIndex = FCString::Atoi(*KillerIndexString);
        }
        if (SelectedSlasherIndex < 0)
        {
            SelectedSlasherIndex = 0x10000000;
        }
        DBDPlayerState->SelectedSlasherIndex = SelectedSlasherIndex;

        DBDPlayerState->SetGameRole(Role, false);

        if (Role == EPlayerRole::VE_Camper)
        {
            FString EquipedItemString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::EQUIPED_ITEM);
            FName EquipedItem = FName("_EMPTY_");
            if (EquipedItemString.Len() > 0)
            {
                EquipedItem = FName(*EquipedItemString);
            }
            DBDPlayerState->CamperData.EquipedItemId = EquipedItem;
        }

        FString CharacterLevelString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::CHARACTER_LEVEL);
        int32 CharacterLevel = 1;
        if (CharacterLevelString.Len() > 0)
        {
            CharacterLevel = FCString::Atoi(*CharacterLevelString);
        }
        DBDPlayerState->PlayerData.CharacterLevel = CharacterLevel;

        FString PrestigeLevelString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::PRESTIGE_LEVEL);
        int32 PrestigeLevel = 0;
        if (PrestigeLevelString.Len() > 0)
        {
            PrestigeLevel = FCString::Atoi(*PrestigeLevelString);
        }
        DBDPlayerState->PlayerData.PrestigeLevel = PrestigeLevel;

        FString EquipedFavorString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::EQUIPED_FAVOR);
        FName EquipedFavor = FName("_EMPTY_");
        if (EquipedFavorString.Len() > 0)
        {
            EquipedFavor = FName(*EquipedFavorString);
        }
        DBDPlayerState->PlayerData.EquipedFavorId = EquipedFavor;

        DBDPlayerState->SlasherData.SlasherSkulls = UGameplayStatics::GetIntOption(Options, LoginOptionsKeys::SLASHER_SKULLS, 0);
        DBDPlayerState->CamperData.CamperSkulls = UGameplayStatics::GetIntOption(Options, LoginOptionsKeys::CAMPER_SKULLS, 0);

        FString CustomizationPartsString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::CUSTOMIZATION_PARTS);
        FString LeftS;
        FString RightS = CustomizationPartsString;
        while (RightS.Split(TEXT(";"), &LeftS, &RightS))
        {
            if (LeftS.Len() > 0)
            {
                DBDPlayerState->PlayerData.CustomizationMesh.Add(FName(*LeftS));
            }
        }
        if (RightS.Len() > 0)
        {
            DBDPlayerState->PlayerData.CustomizationMesh.Add(FName(*RightS));
        }

        FString EquipedPerksString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::EQUIPED_PERKS);
        LeftS = TEXT("");
        RightS = EquipedPerksString;
        while (RightS.Split(TEXT(";"), &LeftS, &RightS))
        {
            FName PerkName = FName("_EMPTY_");
            if (LeftS.Len() > 0)
            {
                PerkName = FName(*LeftS);
            }
            DBDPlayerState->PlayerData.EquipedPerkIds.Add(PerkName);
        }
        if (RightS.Len() > 0)
        {
            DBDPlayerState->PlayerData.EquipedPerkIds.Add(FName(*RightS));
        }

        DBDPlayerState->PlayerData.EquipedPerkLevels.Empty();

        FString EquipedPerkLevelsString = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::EQUIPED_PERK_LEVELS);
        LeftS = TEXT("");
        RightS = EquipedPerkLevelsString;
        while (RightS.Split(TEXT(";"), &LeftS, &RightS))
        {
            int32 PerkLevel = 0;
            if (LeftS.Len() > 0)
            {
                PerkLevel = FCString::Atoi(*LeftS);
            }
            DBDPlayerState->PlayerData.EquipedPerkLevels.Add(PerkLevel);
        }
        if (RightS.Len() > 0)
        {
            DBDPlayerState->PlayerData.EquipedPerkLevels.Add(FCString::Atoi(*RightS));
        }

        if (DBDGameInstance->HasServerLeftMatch != 0)
        {
            FCachedPlayerScoreData* ScoreCache = UDBDPersistentData::GetPlayerScoreCache(DBDGameInstance->_persistentData, UniqueId);
            if (ScoreCache != nullptr)
            {
                FPlayerstateDataCache DataCache = ScoreCache->PlayerstateDataCache;
                ADBDPlayerState::CopyDataFromCache(DBDPlayerState, DataCache);
            }
        }

        DBDPlayerState->SteamId = UGameplayStatics::ParseOption(Options, LoginOptionsKeys::STEAM_ID);
    }

    return Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
}
