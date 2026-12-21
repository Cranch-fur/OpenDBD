ADBDGame_Lobby::ADBDGame_Lobby(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	this->_onSessionDestroyedHandle.Reset();
	this->_timerValue = -1.0f;
	this->_forceStarted = false;
	this->_playerConfigurationReady = false;
	this->_checkReadyToTravel = false;
	this->_mustInitgamePresetData = true;
	this->PlayerControllerClass = ADBDPlayerController_Menu::StaticClass();
	this->PlayerStateClass = ADBDPlayerState_Lobby::StaticClass();
}

void ADBDGame_Lobby::AddInactivePlayer(APlayerState* PlayerState, APlayerController* PC)
{
	UWorld* world = this->GetWorld();
	AGameState* game_state = world->GetGameState();

	if (IsValid(game_state))
	{
		game_state->RemovePlayerState(PlayerState);
	}

	PlayerState->Destroy(false, true);
}

void ADBDGame_Lobby::AuthenticateNewPlayer(ADBDPlayerControllerBase* NewPlayer)
{
	if (IsValid(NewPlayer))
	{
		bool local_controller = NewPlayer->IsLocalController();

		if (local_controller == false)
			this->SendServerAuthTicketToClient(NewPlayer);
	}
}

void ADBDGame_Lobby::BeginDestroy()
{
	TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = IOnlinePresencePlugin::Get().Matchmaking();
	MatchmakingSubsystem->ClearOnDestroySessionCompleteDelegate_Handle(this->_onSessionDestroyedHandle);
	this->_onSessionDestroyedHandle.Reset();
	Super::BeginDestroy();
}

void ADBDGame_Lobby::CheckPlayerConfiguration(bool playerConfigurationReady)
{
	if (this->_playerConfigurationReady && playerConfigurationReady == false)
	{
		this->_timerValue = 60.9000015f;
	}
	else if (this->_playerConfigurationReady == false && playerConfigurationReady)
	{
		this->OnPlayerReadyUp(nullptr);
	}

	this->_playerConfigurationReady = playerConfigurationReady;
}

void ADBDGame_Lobby::CheckReadyToTravel()
{
	UWorld* World = this->GetWorld();

	bool bAllPlayersReady = true;

	for (FConstPlayerControllerIterator Iterator = World->GetPlayerControllerIterator(); Iterator; ++Iterator)
	{
		APlayerController* PC = Iterator->Get();

		if (IsValid(PC) == false)
		{
			bAllPlayersReady = false;
			break;
		}

		ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PC->PlayerState);

		if (IsValid(DBDPlayerState) == false)
		{
			bAllPlayersReady = false;
			break;
		}

		bool bIsReady = DBDPlayerState->IsReadyToTravel;

		if (!bIsReady)
		{
			bAllPlayersReady = false;
			break;
		}
	}

	if (bAllPlayersReady)
	{
		this->StartTravel();
	}
}

void ADBDGame_Lobby::CloseLobby()
{
	UGameInstance* GameInstance = this->GetGameInstance();

	if (IsValid(GameInstance) == false)
	{
		return;
	}

	UClass* RequiredClass = UDBDGameInstance::StaticClass();
	if (GameInstance->IsA(RequiredClass) == false)
	{
		return;
	}

	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);
	if (IsValid(DBDGameInstance) == false)
	{
		return;
	}

	UGameFlowContextSystem* InternalManager = DBDGameInstance->_contextSystem;
	if (IsValid(InternalManager) == false)
	{
		return;
	}

	UOnlineSystemHandler* IntermediateLayer = InternalManager->m_OnlineSystemHandler;
	if (IsValid(IntermediateLayer) == false)
	{
		return;
	}

	UDBDServerInstance* ServerInstance = IntermediateLayer->_serverInstance;

	if (IsValid(ServerInstance) == false)
	{
		return;
	}

	FString EmptySettings = FString();

	ServerInstance->UpdateHostSettings(EmptySettings);
}

void ADBDGame_Lobby::DBD_ForceStartMatch()
{
	float _timerValue = this->_timerValue;
	this->_forceStarted = true;

	if (_timerValue == -1.f || (_timerValue <= 5.9000001f) == false)
		this->_timerValue = 5.9000001f;
}

void ADBDGame_Lobby::GameStarted()
{
	UGameInstance* GameInstance = this->GetGameInstance();

	if (IsValid(GameInstance) == false)
	{
		return;
	}

	UClass* RequiredClass = UDBDGameInstance::StaticClass();
	if (GameInstance->IsA(RequiredClass) == false)
	{
		return;
	}

	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(GameInstance);
	if (IsValid(DBDGameInstance) == false)
	{
		return;
	}

	UGameFlowContextSystem* InternalManager = DBDGameInstance->_contextSystem;
	if (IsValid(InternalManager) == false)
	{
		return;
	}

	UOnlineSystemHandler* IntermediateLayer = InternalManager->m_OnlineSystemHandler;
	if (IsValid(IntermediateLayer) == false)
	{
		return;
	}

	UDBDServerInstance* ServerInstance = IntermediateLayer->_serverInstance;

	if (IsValid(ServerInstance) == false)
	{
		return;
	}

	FString EmptySettings = FString();

	ServerInstance->UpdateHostSettings(EmptySettings);
}

FString ADBDGame_Lobby::InitNewPlayer(APlayerController* NewPlayerController, const FUniqueNetIdRepl& UniqueId, const FString& Options, const FString& Portal)
{
	ADBDPlayerState* PlayerState = Cast<ADBDPlayerState>(NewPlayerController->PlayerState);

	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (PlayerState == nullptr)
	{
		return;
	}

	if (DBDGameInstance == nullptr)
	{
		return;
	}

	int32 MirrorLevel = 0;
	FString MirrorOptionValue = UGameplayStatics::ParseOption(Options, TEXT("Mirror"));
	if (MirrorOptionValue.IsEmpty() == false)
	{
		MirrorLevel = FCString::Atoi(*MirrorOptionValue);
		if (MirrorLevel < 0)
		{
			MirrorLevel = 0;
		}
	}

	PlayerState->SelectedCamperIndex = MirrorLevel;

	int32 BadgeId = 0x10000000;
	FString BadgeOptionValue = UGameplayStatics::ParseOption(Options, TEXT("Badge"));
	if (BadgeOptionValue.IsEmpty() == false)
	{
		BadgeId = FCString::Atoi(*BadgeOptionValue);
	}

	PlayerState->SelectedSlasherIndex = BadgeId;

	int32 RoleIndex = FCString::Atoi(*UGameplayStatics::ParseOption(Options, TEXT("Role")));

	EPlayerRole GameRole = (EPlayerRole)RoleIndex;

	PlayerState->SetGameRole(GameRole);

	if (GameRole == VE_Camper)
	{
		FString EquipOption = UGameplayStatics::ParseOption(Options, TEXT("Equip"));
		FName ItemId = NAME_None;

		if (EquipOption.IsEmpty() == false)
		{
			ItemId = FName(*EquipOption);
		}

		PlayerState->CamperData.EquipedItemId = ItemId;
	}
	else if (GameRole == VE_Slasher)
	{
		FString EquipOption = UGameplayStatics::ParseOption(Options, TEXT("Equip"));
		FName PowerId = NAME_None;

		if (EquipOption.IsEmpty() == false)
		{
			PowerId = FName(*EquipOption);
		}

		PlayerState->SlasherData.EquipedPowerId = PowerId;
	}

	FString PerksString = UGameplayStatics::ParseOption(Options, TEXT("Perks"));

	TArray<FString> ParsedPerks;

	PerksString.ParseIntoArray(ParsedPerks, TEXT(";"), true);

	TArray<FName>* TargetPerksArray = nullptr;

	if (GameRole == VE_Camper)
	{
		TargetPerksArray = &PlayerState->CamperData.EquipedItemAddonIds;
	}
	else if (GameRole == VE_Slasher)
	{
		TargetPerksArray = &PlayerState->SlasherData.EquipedPowerAddonIds;
	}

	if (TargetPerksArray != nullptr)
	{
		TargetPerksArray->Empty();

		for (int32 i = 0; i < ParsedPerks.Num(); i++)
		{
			FString PerkStr = ParsedPerks[i];
			if (PerkStr.Len() > 0)
			{
				if (PerkStr == TEXT("None"))
				{
					TargetPerksArray->Add(NAME_None);
				}
				else
				{
					TargetPerksArray->Add(FName(*PerkStr));
				}
			}
		}
	}

	FString CustomizationOption1 = UGameplayStatics::ParseOption(Options, TEXT("Option_1"));
	if (CustomizationOption1.IsEmpty() == false)
	{
		PlayerState->PlayerData.EquipedFavorId = FName(*CustomizationOption1);
	}

	PlayerState->SlasherData.SlasherSkulls = UGameplayStatics::GetIntOption(Options, TEXT("IntOption1"), 0);
	PlayerState->CamperData.CamperSkulls = UGameplayStatics::GetIntOption(Options, TEXT("IntOption2"), 0);

	PlayerState->PlayerData.CustomizationMesh.Empty();

	FString AddonsString = UGameplayStatics::ParseOption(Options, TEXT("Addons"));
	TArray<FString> ParsedAddons;
	AddonsString.ParseIntoArray(ParsedAddons, TEXT(";"), true);

	for (int32 i = 0; i < ParsedAddons.Num(); i++)
	{
		FString AddonStr = ParsedAddons[i];
		if (AddonStr.Len() > 1)
		{
			PlayerState->PlayerData.CustomizationMesh.Add(FName(*AddonStr));
		}
		else
		{
			PlayerState->PlayerData.CustomizationMesh.Add(NAME_None);
		}
	}

	PlayerState->PlayerData.EquipedPerkLevels.Empty();

	FString FavorsString = UGameplayStatics::ParseOption(Options, TEXT("Favors"));
	TArray<FString> ParsedFavors;
	FavorsString.ParseIntoArray(ParsedFavors, TEXT(";"), true);

	for (int32 i = 0; i < ParsedFavors.Num(); i++)
	{
		FString FavorStr = ParsedFavors[i];

		int32 FavorId = FCString::Atoi(*FavorStr);
		PlayerState->PlayerData.EquipedPerkLevels.Add(FavorId);
	}

	if (DBDGameInstance != nullptr)
	{
		UDBDPersistentData* UnknownStruct = DBDGameInstance->_persistentData;
		if (UnknownStruct != nullptr && UnknownStruct->_gamePersistentData.SessionInfos.GameType == PartyMode)
		{
		}
	}

	FString LastOptionStr = UGameplayStatics::ParseOption(Options, TEXT("LastOption"));
	if (LastOptionStr.IsEmpty() == false)
	{
		PlayerState->MirrorsId = LastOptionStr;
	}

	const float TimerResetValue = 60.9f;
	const float TimerUnset = -1.0f;

	if (this->_timerValue != TimerUnset)
	{
	}

	AGameState* CurrentGameState = this->GameState;
	if (CurrentGameState != nullptr)
	{
		if (this->_timerValue == TimerUnset && CurrentGameState->PlayerArray.Num() < 5)
		{
			this->_timerValue = TimerResetValue;
		}
	}

	Super::InitNewPlayer(NewPlayerController, UniqueId, Options, Portal);
}

bool ADBDGame_Lobby::IsInPartyMode() const
{
	bool bResult = false;

	TFunction<void(const UDBDPersistentData*)> CheckPartyModeCallback =
		[&bResult](const class UDBDPersistentData* PersistentData)
		{
			uint8_t GameType = PersistentData->SessionInfos.GameType;

			bResult = (GameType == PartyMode);
		};

	WorldExt::CallIfPersistentDataIsValid(this, CheckPartyModeCallback);

	return bResult;
}

bool ADBDGame_Lobby::IsInSurvivorGroupsMode() const
{
	bool bResult = false;

	TFunction<void __cdecl(UDBDPersistentData const*)> CheckPartyModeCallback =
		[&bResult](const class UDBDPersistentData* PersistentData)
		{
			uint8_t GameType = PersistentData->SessionInfos.GameType;

			bResult = (GameType == SurvivorGroup);
		};

	WorldExt::CallIfPersistentDataIsValid(this, CheckPartyModeCallback);

	return bResult;
}

APlayerController* ADBDGame_Lobby::Login(UPlayer* NewPlayer, ENetRole RemoteRole, const FString& Portal, const FString& Options, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (DBDGameInstance != nullptr)
	{
		if (this->IsInPartyMode())
		{
			if (this->_timerValue >= 0.0f && this->_timerValue <= 5.9f)
			{
				ErrorMessage = TEXT("LobbyTimerError");
				return nullptr;
			}
		}
	}

	APlayerController* NewPlayerController = Super::Login(NewPlayer, RemoteRole, Portal, Options, UniqueId, ErrorMessage);

	if (NewPlayerController != nullptr)
	{
		if (IsValid(NewPlayerController))
		{
			NewPlayerController->ClientSetHUD(this->HUDClass);
		}
	}

	this->OnPlayerReadyUp(nullptr);

	return NewPlayerController;
}

void ADBDGame_Lobby::Logout(AController* Exiting)
{
	Super::Logout(Exiting);

	AGameState* CurrentGameState = this->GameState;

	if (CurrentGameState != nullptr && CurrentGameState->PlayerArray.Num() < 5)
	{
		ADBDGameState* DBDGameState = Cast<ADBDGameState>(CurrentGameState);

		if (DBDGameState != nullptr && IsValid(DBDGameState))
		{
			DBDGameState->PlayersReadyToStart = 0;

			DBDGameState->SecondsLeftInLobby = -1;
		}

		this->_timerValue = -1.0f;
	}

	this->OnPlayerReadyUp(Exiting);
}

void ADBDGame_Lobby::OnPlayerReadyUp(AController* PC)
{
	bool bIsTimerStoppedOrLong = (this->_timerValue == -1.0f || this->_timerValue > 5.9000001f);

	if (this->IsInPartyMode())
	{
		AGameState* CurrentGameState = this->GameState;
		if (CurrentGameState != nullptr && CurrentGameState->PlayerArray.Num() < 5)
		{
			if (bIsTimerStoppedOrLong)
			{
				goto StopTimerLabel;
			}
			return;
		}
	}
	else if (this->IsInSurvivorGroupsMode())
	{
		if (!bIsTimerStoppedOrLong && this->_timerValue > 0.0f)
		{
			return;
		}
	}
	else
	{
		AGameState* CurrentGameState = this->GameState;

		if (CurrentGameState != nullptr && CurrentGameState->IsA(ADBDGameState::StaticClass()))
		{
			int32 SurvivorCount = 0;
			int32 KillerCount = 0;
			int32 SpectatorCount = 0;

			ADBDGameState::GetPlayerRoleCounts(CurrentGameState, &SurvivorCount, &KillerCount, &SpectatorCount);

			int32 TotalPlayers = SurvivorCount + KillerCount;

			bool bCompositionValid = false;

			if (TotalPlayers >= 2)
			{
				if (bIsTimerStoppedOrLong)
				{
					if (TotalPlayers <= 5 && SurvivorCount > 0 && KillerCount == 1)
					{
						bCompositionValid = true;
					}
				}
				else
				{
					bCompositionValid = true;
				}
			}

			if (!bCompositionValid)
			{
				if (bIsTimerStoppedOrLong)
				{
					goto StopTimerLabel;
				}
				return;
			}
		}
		else
		{
			return;
		}
	}

	AGameState* CheckGameState = this->GameState;
	if (CheckGameState == nullptr)
	{
		return;
	}

	for (int32 i = 0; i < CheckGameState->PlayerArray.Num(); i++)
	{
		APlayerState* PS = CheckGameState->PlayerArray[i];

		ADBDPlayerState* DBDPS = Cast<ADBDPlayerState>(PS);

		if (DBDPS != nullptr)
		{
			bool bIsReady = DBDPS->IsPlayerReady != 0;
			EPlayerRole GameRole = DBDPS->GameRole;

			if (!bIsReady && GameRole != VE_Observer)
			{
				if (PC == nullptr)
				{
					goto StopTimerLabel;
				}

				if (DBDPS != PC->PlayerState)
				{
					goto StopTimerLabel;
				}
			}
		}
	}

	this->_timerValue = 5.9000001f;
	return;

StopTimerLabel:

	if (this->IsInPartyMode() || this->IsInSurvivorGroupsMode())
	{
		this->_timerValue = -1.0f;
	}
}

void ADBDGame_Lobby::OnSessionDestroyed(FName SessionName, bool bWasSuccessful)
{
	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (DBDGameInstance == nullptr)
	{
		return;
	}

	if (!IsValid(DBDGameInstance))
	{
		return;
	}

	UGameFlowContextSystem* ManagerObject = DBDGameInstance->_contextSystem;

	if (ManagerObject != nullptr)
	{
		if (IsValid(ManagerObject))
		{
			UOnlineSystemHandler* SubObject = ManagerObject->m_OnlineSystemHandler;

			if (SubObject != nullptr)
			{
				UDBDServerInstance* TargetObject = SubObject->_serverInstance;

				if (TargetObject != nullptr)
				{
					if (IsValid(TargetObject))
					{
						UDBDPersistentData* StateStruct = DBDGameInstance->_persistentData;

						if (StateStruct != nullptr && StateStruct->_gamePersistentData.SessionInfos.GameType == Online)
						{
							UE_LOG(GameFlow, Log, TEXT("Registering Steam Auth or EAC Error (Error Type: %i; Error Code: %i)"), 10, 0);

							DBDGameInstance->SetIsDisconnected(true);

							DBDGameInstance->DisconnectError = MirrorsUnscheduledSessionDestruction;

							DBDGameInstance->LastAuthOrEACErrorCode = 0;

							DBDGameInstance->AuthOrEACErrorAdditionalInfo = FString();
						}
					}
				}
			}
		}
	}
}

void ADBDGame_Lobby::PostInitializeComponents()
{
	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (DBDGameInstance != nullptr)
	{
		if (IsValid(DBDGameInstance) == true)
		{
			DBDGameInstance->SetNetworkConnectionCheckingEnabled(true, false);
		}
	}

	TSharedRef<IMatchmakingPresenceSubsystem> MatchmakingSubsystem = IOnlinePresencePlugin::Matchmaking();

	if (this->_onSessionDestroyedHandle.IsValid() == true)
	{
		MatchmakingSubsystem->ClearOnDestroySessionCompleteDelegate_Handle(this->_onSessionDestroyedHandle);
		this->_onSessionDestroyedHandle.Reset();
	}

	FOnSessionDestroyedDelegate SessionDestroyedDelegate;
	SessionDestroyedDelegate.BindUObject(this, &ADBDGame_Lobby::OnSessionDestroyed);

	this->_onSessionDestroyedHandle = MatchmakingSubsystem->AddOnDestroySessionCompleteDelegate_Handle(SessionDestroyedDelegate);

	Super::PostInitializeComponents();
}

void ADBDGame_Lobby::PostLogin(APlayerController* NewPlayer)
{
	Super::PostLogin(NewPlayer);

	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (IsValid(DBDGameInstance) == true)
	{
		IOnlinePresencePlugin* OnlinePresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>("OnlinePresence");

		if (OnlinePresenceModule->IsConnected() == true)
		{
			ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(NewPlayer->PlayerState);

			if (IsValid(DBDPlayerState) == true && (DBDPlayerState->bActorIsBeingDestroyed) == false)
			{
				FPlayerPersistentData LocalPlayerData;

				UDBDPersistentData::CopyData(DBDPlayerState, &LocalPlayerData, true);

				bool bHasPersistentData = DBDGameInstance->_persistentData->GetPlayerPersistentData(DBDPlayerState->UniqueId);

				ADBDPlayerControllerBase* DBDController = Cast<ADBDPlayerControllerBase>(NewPlayer);

				this->AuthenticateNewPlayer(DBDController);

				if (DBDGameInstance->_persistentData->_gamePersistentData.SessionInfos.GameType != SurvivorGroup)
				{
					UDBDEasyAntiCheat* EasyAntiCheat = DBDGameInstance->_eac;

					if (IsValid(EasyAntiCheat) == true)
					{
						if ((DBDController->bIsPlayerController) && DBDController->IsLocalController() == true)
						{
							EasyAntiCheat->CreateServer();
						}

						FString AccountIdStr = DBDPlayerState->UniqueId->ToString();

						FString OwnerGuid = DBDPlayerState->UniqueId->ToString();

						EasyAntiCheat->Authority_RegisterClient(DBDController, DBDPlayerState->UniqueId, OwnerGuid);

						DBDController->Client_ValidateServer();
					}
				}

				if (bHasPersistentData == true && (DBDController->bIsPlayerController))
				{
					if (DBDController->IsLocalController() == true)
					{
						LocalPlayerData.PreviousSlasherSkulls = LocalPlayerData.SlasherSkulls;
						LocalPlayerData.PreviousCamperSkulls = LocalPlayerData.CamperSkulls;

						int32 MaxExperience = 2147483647;
						UDBDDesignTunables* DesignTunables = DBDGameInstance->DesignTunables;

						if (IsValid(DesignTunables) == true)
						{
							MaxExperience = DesignTunables->MaxExperience;
						}

						if (LocalPlayerData.PreviousExperience < MaxExperience)
						{
							LocalPlayerData.PreviousExperience = MaxExperience;
						}

						UDBDPersistentData::CopyData(&LocalPlayerData, DBDPlayerState, true);
					}
				}

				_persistentData->SetPlayerPersistentData(DBDPlayerState->UniqueId, &LocalPlayerData);

				if ((DBDController->bIsPlayerController) && DBDController->IsLocalController() == true)
				{
					DBDGameInstance->_playerDataFacade->LoadFullProfile();

					DBDController->Local_LoadProfileStats();
					DBDController->ResetPreGameCachedValues();
				}
				else
				{
					DBDController->Client_RequestPlayerProfile();
				}
			}
		}
	}
}

void ADBDGame_Lobby::PostSeamlessTravel()
{
	Super::PostSeamlessTravel();

	ADBDGameState* DBDGameState = Cast<ADBDGameState>(this->GameState);

	if (IsValid(DBDGameState) == true)
	{
		if ((DBDGameState->bActorIsBeingDestroyed) == false)
		{
			DBDGameState->Server_UpdateGameRole();
		}
	}

	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (IsValid(DBDGameInstance) == true)
	{
		UObject* Manager_0x3B8 = DBDGameInstance->_persistentData;

		if (IsValid(Manager_0x3B8) == true)
		{
			UObject* Member_0x3B0 = DBDGameInstance->_contextSystem;

			if (IsValid(Member_0x3B0) == true)
			{
				UOnlineSystemHandler* IntermediateObj = Member_0x3B0->m_OnlineSystemHandler;
				UDBDServerInstance* DBDServerInstance = IntermediateObj->_serverInstance;

				if (IsValid(DBDServerInstance) == true)
				{
					EGameType Status = Manager_0x3B8->_gamePersistentData.SessionInfos.GameType;
					FString GameType;

					if (Status == PartyMode || Status == SurvivorGroup)
					{
						GameType = FString(TEXT(" data_143584f88"));
					}
					else
					{
						GameType = FString(TEXT(" data_143584f78"));
					}

					DBDServerInstance->UpdateHostSettings(GameType);
				}
			}
		}
	}
}

void ADBDGame_Lobby::PreLogin(const FString& Options, const FString& Address, const FUniqueNetIdRepl& UniqueId, FString& ErrorMessage)
{
	Super::PreLogin(Options, Address, UniqueId, ErrorMessage);

	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (IsValid(DBDGameInstance) == true)
	{
		if (this->IsInPartyMode() == true)
		{
			if (this->_timerValue >= 0.0f && this->_timerValue <= 5.9000001f)
			{
				ErrorMessage = FText::ToString( LocalizedString_LobbyStarting);
			}

			ULocalPlayer* LocalPlayer = DBDGameInstance->GetLocalPlayer();

			if (IsValid(LocalPlayer) == true)
			{
				UDBDPersistentData* Manager_0x3B8 = DBDGameInstance->_persistentData;

				if (Manager_0x3B8 != nullptr)
				{
					bool bCheckFriends = Manager_0x3B8->_gamePersistentData.GamePresetData._privateMatch;

					if (bCheckFriends != false)
					{
						if (DBDOnlineUtils::IsLocalPlayerFriendWith(LocalPlayer->ControllerId, UniqueId.UniqueNetId) == false)
						{
							ErrorMessage = FText::ToString( LocalizedString_FriendsOnly);
						}
					}
				}
			}
		}
	}
}

void ADBDGame_Lobby::ReadyPlayersUp() const
{
	for (FConstPlayerControllerIterator It = this->GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		TWeakObjectPtr<APlayerController> PlayerControllerWeakPtr = *It;

		APlayerController* PlayerController = PlayerControllerWeakPtr.Get();

		if (IsValid(PlayerController) == true)
		{
			ADBDPlayerController_Menu* DBDMenuController = Cast<ADBDPlayerController_Menu>(PlayerController);

			if (IsValid(DBDMenuController) == true)
			{
				DBDMenuController->SetPlayerReady(true);
			}
		}
	}
}

void ADBDGame_Lobby::ResetStartTimer()
{
	ADBDGameState* DBDGameState = Cast<ADBDGameState>(this->GameState);

	this->_timerValue = -1.0f;

	if (IsValid(DBDGameState) == true)
	{
		int32 TimerValueAsInt = (int32)this->_timerValue;

		DBDGameState->SecondsLeftInLobby = TimerValueAsInt;
	}
}

void ADBDGame_Lobby::SendServerAuthTicketToClient(ADBDPlayerControllerBase* NewPlayer)
{
	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (IsValid(DBDGameInstance) == true)
	{
		UDBDAuthentication* Authentication = DBDGameInstance->GetAuthentication();

		if (IsValid(Authentication) == true)
		{
			FAuthenticationInfo AuthTicket = Authentication->CreateLocalTicket();

			NewPlayer->SendAuthTicket(AuthTicket, true);
		}
	}
}

void ADBDGame_Lobby::StartPlay()
{
	Super::StartPlay();

	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (IsValid(DBDGameInstance) == true)
	{
		UGameFlowContextSystem* Member_0x3B0 = DBDGameInstance->_contextSystem;

		if (IsValid(Member_0x3B0) == true)
		{
			UOnlineSystemHandler* IntermediateObj = Member_0x3B0->m_OnlineSystemHandler;

			if (IsValid(IntermediateObj) == true)
			{
				UDBDServerInstance* DBDServerInstance = IntermediateObj->_serverInstance;

				if (IsValid(DBDServerInstance) == true)
				{
					FString GameType(TEXT(" data_143584f88"));

					DBDServerInstance->UpdateHostSettings(GameType);
				}
			}
		}
	}
}

void ADBDGame_Lobby::StartTravel()
{
	for (FConstPlayerControllerIterator It = this->GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		TWeakObjectPtr<APlayerController> PlayerControllerWeakPtr = *It;
		APlayerController* PlayerController = PlayerControllerWeakPtr.Get();

		if (IsValid(PlayerController) == true)
		{
			if ((PlayerController->bActorIsBeingDestroyed) == false)
			{
				ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerController->PlayerState);

				if (IsValid(DBDPlayerState) == true)
				{
					if (DBDPlayerState->IsReadyToTravel == false)
					{
						this->_checkReadyToTravel = true;
						return;
					}
				}
				else
				{
					this->_checkReadyToTravel = true;
					return;
				}
			}
			else
			{
				this->_checkReadyToTravel = true;
				return;
			}
		}
		else
		{
			this->_checkReadyToTravel = true;
			return;
		}
	}

	this->_checkReadyToTravel = false;

	UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

	if (IsValid(DBDGameInstance) == true)
	{
		AGameState* GameState = this->GameState;

		if (IsValid(GameState) == true)
		{
			int32 KillerCount = 0;
			int32 SurvivorCount = 0;
			int32 SpectatorCount = 0;

			for (APlayerState* PlayerState : GameState->PlayerArray)
			{
				if (IsValid(PlayerState) == true)
				{
					ADBDPlayerState* DBDState = Cast<ADBDPlayerState>(PlayerState);
					if (DBDState)
					{
						EPlayerRole Role = DBDState->GameRole;

						if (Role == VE_Slasher)
						{
							KillerCount++;
						}
						else if (Role == VE_Camper)
						{
							SurvivorCount++;
						}
						else if (Role == VE_Observer)
						{
							SpectatorCount++;
						}
					}
				}
			}

			UDBDPersistentData* PersistentManager = DBDGameInstance->_persistentData;
			if (PersistentManager)
			{
				PersistentManager->_gamePersistentData.PlayerCount = SurvivorCount + KillerCount;
				PersistentManager->_gamePersistentData.SpectatorCount = SpectatorCount;
			}

			if (UE_LOG_ACTIVE(GameFlow, VeryVerbose))
			{
				UE_LOG(LogDBD, Log, TEXT("Number of players (survivors + killers) = %d"), SurvivorCount + KillerCount);
				UE_LOG(LogDBD, Log, TEXT("Number of spectators = %d"), SpectatorCount);
			}

			UGameFlowContextSystem* Obj3B0 = DBDGameInstance->_contextSystem;
			if (Obj3B0)
			{
				UOnlineSystemHandler* Obj90 = Obj3B0->m_OnlineSystemHandler;
				if (Obj90)
				{
					UDBDServerInstance* ServerInstance = Obj90->_serverInstance;
					if (IsValid(ServerInstance) == true)
					{
						FString HostSettingsString(TEXT(" data_143584f98"));
						ServerInstance->UpdateHostSettings(HostSettingsString);
					}
				}
			}

			if (this->GameSession)
			{
				this->GameSession->UpdateSessionJoinability(this->GameSession->SessionName, nullptr, false, false, false);
			}
		}
	}
}

void ADBDGame_Lobby::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (this->_checkReadyToTravel != false)
	{
		this->CheckReadyToTravel();
	}

	IOnlinePresencePlugin* OnlinePresenceModule = FModuleManager::LoadModuleChecked<IOnlinePresencePlugin>("OnlinePresence");

	if (OnlinePresenceModule->IsConnected() == false)
	{
		UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

		if (IsValid(DBDGameInstance) == true)
		{
			DBDGameInstance->TravelToSplashScreen(0x29);
		}
		return;
	}

	ADBDGameState* DBDGameState = Cast<ADBDGameState>(this->GameState);

	if (IsValid(DBDGameState) == true)
	{
		if (this->_mustInitgamePresetData != false)
		{
			this->_mustInitgamePresetData = false;

			UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
			if (IsValid(DBDGameInstance) == true)
			{
				UDBDPersistentData* PersistentDataManager = DBDGameInstance->_persistentData;

				if (PersistentDataManager != nullptr)
				{
					EGameType bFlag0x60 = PersistentDataManager->_gamePersistentData.LastSessionInfos.GameType;

					if (bFlag0x60 == PartyMode && DBDGameInstance->ShouldResetPlayerData() == false)
					{
						void* DataPtr = PersistentDataManager->_gamePersistentData.GamePresetData;
						DBDGameState->Authority_BroadcastMatchChanges(DataPtr);
					}
					else
					{
						DBDGameState->InitGamePresetData();
					}
				}
			}
		}

		uint8 ConfigByte = DBDGameState->_playerDistributionReady;
		this->CheckPlayerConfiguration(ConfigByte);

		const float TimerThreshold = 5.9000001f;

		if (this->_forceStarted == false && this->_timerValue > TimerThreshold)
		{
			if (this->IsInPartyMode() == false)
			{
				if (DBDGameState->PlayerArray.Num() < 5)
				{
					this->_timerValue = -1.0f;
				}
			}
			else
			{
				if (this->IsInSurvivorGroupsMode() == false)
				{
					if (DBDGameState->PlayerArray.Num() < 2)
					{
						this->_timerValue = -1.0f;
					}
				}
				else
				{
					if (this->IsInSurvivorGroupsMode() == true || this->_playerConfigurationReady == true)
					{
						if (this->IsInPartyMode() == true && this->_timerValue <= TimerThreshold)
						{
							this->_timerValue = -1.0f;
						}
					}
					else
					{
						this->_timerValue = -1.0f;
					}
				}
			}
		}

		if (this->_timerValue > 0.0f)
		{
			float PreviousTimer = this->_timerValue;
			this->_timerValue -= DeltaSeconds;

			if (PreviousTimer > TimerThreshold && this->_timerValue < TimerThreshold)
			{
				this->ReadyPlayersUp();
			}

			if (this->_timerValue <= 0.0f)
			{
				this->_timerValue = 0.0f;
			}
		}

		uint8 bTimerReady = (this->_timerValue == 0.0f) ? 1 : 0;

		if (DBDGameState->PlayersReadyToStart != bTimerReady)
		{
			DBDGameState->PlayersReadyToStart = bTimerReady;
		}

		DBDGameState->SecondsLeftInLobby = (int32)this->_timerValue;
	}
}
