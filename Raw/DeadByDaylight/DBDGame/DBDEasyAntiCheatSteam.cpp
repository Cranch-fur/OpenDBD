void UDBDEasyAntiCheat::Authority_HandleMessageFromClient(class ADBDPlayerControllerBase* player, const TArray<unsigned char, FDefaultAllocator>& message, const uint32 messageLength)
{
    if (this->_server)
    {
        if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
        {
            UE_LOG(LogDBDEasyAntiCheat, VeryVerbose, TEXT("Authority_HandleMessageFromClient: length %d"), messageLength);
        }

        uint64 ClientID = this->GetClientIDFromPlayer(player);

        if (ClientID != 0)
        {
            if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
            {
                UE_LOG(LogDBDEasyAntiCheat, VeryVerbose, TEXT("Authority_HandleMessageFromClient: pushing to server for client id %d"), ClientID);
            }

            uint8 LocalMessageBuffer[256];

            if (messageLength != 0)
            {
                const uint8* SourceData = message.GetData();

                for (uint32 Index = 0; Index < messageLength; Index = Index + 1)
                {
                    LocalMessageBuffer[Index] = SourceData[Index];
                }
            }

            this->_server->PushNetworkMessage(ClientID, LocalMessageBuffer, messageLength);
        }
    }
}

void UDBDEasyAntiCheat::Authority_RegisterClient(class ADBDPlayerControllerBase* player, FString szPlayerGUID, FString szOwnerGUID, FString szPlayerName)
{
    if (this->_server)
    {
        FTCHARToUTF8 ConvertedPlayerName(*szPlayerName);
        FTCHARToUTF8 ConvertedOwnerGUID(*szOwnerGUID);
        FTCHARToUTF8 ConvertedPlayerGUID(*szPlayerGUID);

        this->_server->RegisterClient(player, ConvertedPlayerGUID.Get(), "0.0.0.0", ConvertedOwnerGUID.Get(), ConvertedPlayerName.Get(), 0);

        if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
        {
            UE_LOG(LogDBDEasyAntiCheat, VeryVerbose, TEXT("Authority_RegisterClient: ID: %d"), player);
        }

        FWeakObjectPtr WeakPlayerPtr;
        WeakPlayerPtr = player;

        FEACClientTracker NewClientEntry;
        NewClientEntry.Player = player;
        NewClientEntry.WeakPlayer = WeakPlayerPtr;

        this->ConnectedClients.Add(NewClientEntry);
    }
}

void UDBDEasyAntiCheat::Authority_UnregisterClient(class ADBDPlayerControllerBase* player)
{
    if (player == nullptr)
    {
        return;
    }

    if (IsValid(player) == false)
    {
        return;
    }

    if (this->_server == nullptr)
    {
        return;
    }

    if (this->_clientInfos.Num() <= 0)
    {
        return;
    }

    for (int32 Index = 0; Index < this->_clientInfos.Num(); Index = Index + 1)
    {
        if (this->_clientInfos[Index].WeakPlayer.Get() == player)
        {
            if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
            {
                UE_LOG(LogDBDEasyAntiCheat, VeryVerbose, TEXT("Authority_UnregisterClient: ID: %p"), this->_clientInfos[Index].Player);
            }

            this->_server->UnregisterClient(this->_clientInfos[Index].Player);

            this->_clientInfos.RemoveAt(Index);

            return;
        }
    }
}

void UDBDEasyAntiCheat::CreateClient()
{
    this->_hEACClientLibrary = LoadLibraryA(EASYANTICHEAT_CLIENT_PLUGIN);

    if (this->_hEACClientLibrary == nullptr)
    {
        UE_LOG(LogDBDEasyAntiCheat, Error, TEXT("failed to create game client, could not find dll"));
        return;
    }

    void* CreateGameClientPtr = GetProcAddress((HMODULE)this->_hEACClientLibrary, "CreateGameClient");

    if (CreateGameClientPtr == nullptr)
    {
        UE_LOG(LogDBDEasyAntiCheat, Error, TEXT("failed to create game client, could not find function"));
        return;
    }

    typedef easyanticheat::client::hydra::IGameClient* (*CreateGameClientFunc)(const char*);
    CreateGameClientFunc CreateGameClient = (CreateGameClientFunc)CreateGameClientPtr;

    this->_client = CreateGameClient("GameClientInterfaceV009");

    if (this->_client)
    {
        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("client created"));

        this->_client->Initialize(InternalVTableHelperCtorCaller<AAIController>, UDBDEasyAntiCheat::Impl::OnInitFinished, this);

        UDBDGameInstance* gameInstance = this->_gameInstance;

        if (gameInstance && IsValid(gameInstance))
        {
            FTimerManager& TimerManager = gameInstance->GetTimerManager();

            TimerManager.SetTimer(this->_clientAuthorizationTimerHandle, this, &UDBDEasyAntiCheat::TickClientAuthorization, 0.1f, true);
        }
    }
    else
    {
        UE_LOG(LogDBDEasyAntiCheat, Error, TEXT("failed to create game client, null pointer returned"));

        this->OnInitComplete.Broadcast(false);
    }
}

void UDBDEasyAntiCheat::CreateServer()
{
    this->_hEACServerLibrary = LoadLibraryA(EASYANTICHEAT_SERVER_PLUGIN);

    if (this->_hEACServerLibrary == nullptr)
    {
        UE_LOG(LogDBDEasyAntiCheat, Error, TEXT("Failed to create game server, could not find dll"));
        return;
    }

    void* CreateGameServerPtr = GetProcAddress((HMODULE)this->_hEACServerLibrary, "CreateGameServer");

    if (CreateGameServerPtr == nullptr)
    {
        UE_LOG(LogDBDEasyAntiCheat, Error, TEXT("Failed to create game server, could not find function"));
        return;
    }

    typedef easyanticheat::server::hydra::IGameServer* (*CreateGameServerFunc)(const char*);
    CreateGameServerFunc CreateGameServer = (CreateGameServerFunc)CreateGameServerPtr;

    this->_server = CreateGameServer("GameServerInterfaceV009");

    if (this->_server)
    {
        this->_server->SetLogCallback(UDBDEasyAntiCheat::Impl::OnEACLogMessage, 3);

        this->_server->Initialize(60, "DBD EAC Server");

        this->_server->SetServerHostGameClient(this->_client);

        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("server created. Passed client %x"), this->_client);

        UDBDGameInstance* GameInstance = this->_gameInstance;

        if (GameInstance && IsValid(GameInstance))
        {
            UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("setting timer"));

            FTimerManager& TimerManager = GameInstance->GetTimerManager();

            TimerManager.SetTimer(this->_serverAuthorizationTimerHandle, this, &UDBDEasyAntiCheat::TickServerAuthorization, 0.1f, true);
        }
    }
    else
    {
        UE_LOG(LogDBDEasyAntiCheat, Error, TEXT("Failed to create game server, null pointer returned"));
    }
}

void UDBDEasyAntiCheat::DestroyClient()
{
    if (this->_hEACClientLibrary == nullptr)
    {
        return;
    }

    if (this->_client)
    {
        UDBDGameInstance* GameInstance = this->_gameInstance;

        if (GameInstance && IsValid(GameInstance))
        {
            FTimerManager& TimerManager = GameInstance->GetTimerManager();

            TimerManager.ClearTimer(this->_clientAuthorizationTimerHandle);
        }

        this->_client->Destroy();

        this->_client = nullptr;

        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("client destroyed"));
    }

    FreeLibrary((HMODULE)this->_hEACClientLibrary);

    this->_hEACClientLibrary = nullptr;
}

void UDBDEasyAntiCheat::DestroyServer()
{
    if (this->_hEACServerLibrary == nullptr)
    {
        return;
    }

    if (this->_server)
    {
        UDBDGameInstance* GameInstance = this->_gameInstance;

        if (GameInstance && IsValid(GameInstance))
        {
            FTimerManager& TimerManager = GameInstance->GetTimerManager();

            TimerManager.ClearTimer(this->_serverAuthorizationTimerHandle);
        }

        this->_server->Destroy();

        this->_server = nullptr;

        if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
        {
            UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("server destroyed"));
        }
    }

    FreeLibrary((HMODULE)this->_hEACServerLibrary);

    this->_hEACServerLibrary = nullptr;
}

void UDBDEasyAntiCheat::DestroySession()
{
    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
    {
        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("DestroySession"));
    }

    if (this->_server)
    {
        if (this->_clientInfos.Num() > 0)
        {
            for (int32 i = 0; i < this->_clientInfos.Num(); i++)
            {
                this->_server->UnregisterClient(this->_clientInfos[i]);
            }
        }

        this->_clientInfos.Empty();
    }

    this->DestroyServer();
}

uint64_t UDBDEasyAntiCheat::GetClientIDFromPlayer(ADBDPlayerControllerBase* player)
{
    for (int32 i = 0; i < this->_clientInfos.Num(); i++)
    {
        if (this->_clientInfos[i].Player.Get() == player)
        {
            if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
            {
                UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("GetClientIDFromPlayer: %p"), this->_clientInfos[i].ClientId);
            }

            return this->_clientInfos[i].ClientId;
        }
    }

    return 0;
}

ADBDPlayerControllerBase* UDBDEasyAntiCheat::GetPlayerFromClientID(uint64 clientObject)
{
    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
    {
        UE_LOG(LogDBDEasyAntiCheat, Verbose, TEXT("GetPlayerFromClientID: %p"), clientObject);
    }

    for (int32 i = 0; i < this->_clientInfos.Num(); ++i)
    {
        if (this->_clientInfos[i].ClientId == clientObject)
        {
            return (ADBDPlayerControllerBase*)this->_clientInfos[i].Player.Get();
        }
    }

    return nullptr;
}

FString UDBDEasyAntiCheat::Impl::GetLogLevelString(easyanticheat::server::LogLevel Level)
{
    if ((int32)Level == 1)
    {
        return TEXT("Error");
    }

    if ((int32)Level == 2)
    {
        return TEXT("Warning");
    }

    if ((int32)Level == 3)
    {
        return TEXT("Info");
    }

    if ((int32)Level == 4)
    {
        return TEXT("Debug");
    }

    return TEXT("<invalid>");
}

bool UDBDEasyAntiCheat::Impl::OnClientIntegrityViolationFunc(easyanticheat::client::ClientIntegrityViolationType violationType, const char* violationCause, const char* message, void* callbackParameter)
{
    UDBDEasyAntiCheat* Self = static_cast<UDBDEasyAntiCheat*>(callbackParameter);

    return Self->OnClientIntegrityViolation(violationType, violationCause, message);
}

void UDBDEasyAntiCheat::Impl::OnEACLogMessage(easyanticheat::server::LogLevel Level, const char* Message)
{
    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
    {
        const TCHAR* LogMessage = Message ? UTF8_TO_TCHAR(Message) : nullptr;

        FString LogLevelStr = UDBDEasyAntiCheat::Impl::GetLogLevelString(Level);

        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("OnEACLogMessage, %s: %s"), *LogLevelStr, LogMessage);
    }
}

void UDBDEasyAntiCheat::Impl::OnInitFinished(easyanticheat::client::EACAsyncResult Result, const char* szMessage, void* CallbackParameter)
{
    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
    {
        const TCHAR* LogMessage = szMessage ? UTF8_TO_TCHAR(szMessage) : nullptr;
        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("OnInitFinished %d: %s"), (int32)Result, LogMessage);
    }

    FString Message = szMessage ? FString(UTF8_TO_TCHAR(szMessage)) : FString();

    FString EventName = TEXT("Init");

    UDBDEasyAntiCheat::LogAnalyticsEvent(EventName, (int32)Result, Message);

    UDBDEasyAntiCheat* Self = static_cast<UDBDEasyAntiCheat*>(CallbackParameter);

    if (Self)
    {
        bool bSuccess = (Result == easyanticheat::client::EACAsyncResult::InitSuccess);

        Self->OnInitComplete.Broadcast(bSuccess);
    }
}

bool UDBDEasyAntiCheat::Impl::OnValidateServerFunc(easyanticheat::client::ServerHostValidationResult Result, const char* szMessage, void* CallbackParameter)
{
    UDBDEasyAntiCheat* Self = static_cast<UDBDEasyAntiCheat*>(CallbackParameter);

    return Self->OnValidateServer(Result, szMessage);
}

void UDBDEasyAntiCheat::LogAnalyticsEvent(const FString& EventName, int32 Result, const FString& Message)
{
    TArray<FAnalyticsEventAttribute> Attributes;

    UBHVRAnalytics::AddAttributes(Attributes, FString(TEXT("validation_result_i")), Result);

    UBHVRAnalytics::AddAttributes(Attributes, FString(TEXT("message_sz")), Message);

    FString FullEventName = FString::Printf(TEXT("Anti-Cheat %s"), *EventName);

    UBHVRAnalytics::RecordEvent(FullEventName, Attributes);
}

bool UDBDEasyAntiCheat::OnClientIntegrityViolation(easyanticheat::client::ClientIntegrityViolationType violationType, const char* violationCause, const char* message)
{
    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
    {
        const TCHAR* ViolationCauseStr = violationCause ? UTF8_TO_TCHAR(violationCause) : nullptr;
        const TCHAR* MessageStr = message ? UTF8_TO_TCHAR(message) : nullptr;

        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("[%s] Type: %i, ViolationCause: %s, Message: %s"),
            TEXT("UDBDEasyAntiCheat::OnClientIntegrityViolation"),
            (int32)violationType,
            ViolationCauseStr,
            MessageStr);
    }

    TArray<FAnalyticsEventAttribute> Attributes;
    UBHVRAnalytics::AddAttributes(Attributes, FString(TEXT("violation_cause_sz")), FString(violationCause ? UTF8_TO_TCHAR(violationCause) : TEXT("")));

    UBHVRAnalytics::AddAttributes(Attributes, FString(TEXT("message_sz")), FString(message ? UTF8_TO_TCHAR(message) : TEXT("")));

    FString EventName = FString::Printf(TEXT("Anti-Cheat %s"), TEXT("ClientIntegrityViolation"));

    UBHVRAnalytics::RecordEvent(EventName, Attributes);

    UDBDGameInstance* GameInstance = this->_gameInstance;

    if (GameInstance && IsValid(GameInstance))
    {
        if (violationType == easyanticheat::client::ClientIntegrityViolationType::CorruptedNetworkMessageFlow)
        {
            FString MsgFString = message ? UTF8_TO_TCHAR(message) : TEXT("");

            if (UE_LOG_ACTIVE(GameFlow, VeryVerbose))
            {
                UE_LOG(GameFlow, Log, TEXT("Registering Steam Auth or EAC Error (Error Type: %i; Error Code: %i)"), 3, 12);
            }

            GameInstance->SetIsDisconnected(true);

            GameInstance->DisconnectError = (EDisconnectError)3;

            GameInstance->LastAuthOrEACErrorCode = 12;

            GameInstance->AuthOrEACErrorAdditionalInfo = MsgFString.GetCharArray();
        }
        else if (violationType != easyanticheat::client::ClientIntegrityViolationType::None)
        {
            FString MsgFString = message ? UTF8_TO_TCHAR(message) : TEXT("");

            if (UE_LOG_ACTIVE(GameFlow, VeryVerbose))
            {
                UE_LOG(GameFlow, Log, TEXT("Registering Steam Auth or EAC Error (Error Type: %i; Error Code: %i)"), 6, (int32)violationType);
            }

            GameInstance->SetIsDisconnected(true);

            GameInstance->DisconnectError = (EDisconnectError)6;

            GameInstance->LastAuthOrEACErrorCode = (int32)violationType;

            GameInstance->AuthOrEACErrorAdditionalInfo = MsgFString.GetCharArray();

            GameInstance->HandleDisconnectError();
        }
    }

    return true;
}

bool UDBDEasyAntiCheat::OnValidateServer(easyanticheat::client::ServerHostValidationResult Result, const char* Message)
{
    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
    {
        const TCHAR* MsgPtr = Message ? UTF8_TO_TCHAR(Message) : nullptr;

        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("OnValidateServer: result = %d: %s"), (int32)Result, MsgPtr);
    }

    FString MsgString = Message ? FString(UTF8_TO_TCHAR(Message)) : FString();

    FString EventName = TEXT("ValidateServer");

    UDBDEasyAntiCheat::LogAnalyticsEvent(EventName, (int32)Result, MsgString);

    UDBDGameInstance* GameInstance = this->_gameInstance;

    if (GameInstance && IsValid(GameInstance))
    {
        if (Result != easyanticheat::client::ServerHostValidationResult::ServerHostValidationResultSuccess)
        {
            if (UE_LOG_ACTIVE(GameFlow, VeryVerbose))
            {
                UE_LOG(GameFlow, Log, TEXT("Registering Steam Auth or EAC Error (Error Type: %i; Error Code: %i)"), 3, (int32)Result);
            }

            GameInstance->SetIsDisconnected(true);

            GameInstance->DisconnectError = EDisconnectErrors::EACServerValidationFailure;

            GameInstance->LastAuthOrEACErrorCode = (int32)Result;

            GameInstance->AuthOrEACErrorAdditionalInfo = MsgString.GetCharArray();
        }
    }

    return true;
}

void UDBDEasyAntiCheat::Slave_Connected()
{
    if (this->_client)
    {
        this->_client->ConnectionReset();

        this->_client->ValidateServerHost(15000, nullptr, nullptr);
    }

    this->_connectedToServer = true;

    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
    {
        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("slave connected"));
    }
}

void UDBDEasyAntiCheat::Slave_Disconnected()
{
    if (this->_client)
    {
        this->_client->ConnectionReset();
    }

    this->_connectedToServer = false;

    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
    {
        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("slave disconnected"));
    }
}

void UDBDEasyAntiCheat::Slave_HandleMessageFromServer(const TArray<uint8>& message, uint32 messageLength)
{
    if (this->_client)
    {
        if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
        {
            UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("Slave_HandleMessageFromServer: length %d"), messageLength);
        }

        uint8 szMessage[256];

        if (messageLength > 0)
        {
            const uint8* Data = message.GetData();

            for (uint32 i = 0; i < messageLength; i++)
            {
                szMessage[i] = Data[i];
            }
        }

        this->_client->PushNetworkMessage(szMessage, messageLength);
    }
}

void UDBDEasyAntiCheat::TickClientAuthorization()
{
    if (this->_client == nullptr)
    {
        return;
    }

    if (this->_connectedToServer)
    {
        void* MessageBuffer = nullptr;
        uint32 MessageLength = 0;

        while (this->_client->PopNetworkMessage(&MessageBuffer, &MessageLength))
        {
            UDBDGameInstance* GameInstance = this->_gameInstance;

            if (GameInstance && IsValid(GameInstance))
            {
                ADBDPlayerControllerBase* LocalPlayer = UDBDGameInstance::GetLocalDBDPlayerController(GameInstance);

                if (LocalPlayer && IsValid(LocalPlayer))
                {
                    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
                    {
                        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("TickClientAuthorization: sending message to server. length %d"), MessageLength);
                    }

                    TArray<uint8> MessageArray;

                    if (MessageLength > 0 && MessageBuffer)
                    {
                        MessageArray.Append((uint8*)MessageBuffer, MessageLength);
                    }

                    LocalPlayer->Server_EACMessageFromClient(MessageArray, MessageLength);
                }
            }
        }

        this->_client->PollStatus(UDBDEasyAntiCheat::Impl::OnClientIntegrityViolationFunc, UDBDEasyAntiCheat::Impl::OnValidateServerFunc, this);
    }
    else
    {
        this->_client->PollStatus(UDBDEasyAntiCheat::Impl::OnClientIntegrityViolationFunc, nullptr, this);
    }
}

void UDBDEasyAntiCheat::TickServerAuthorization()
{
    if (this->_server == nullptr)
    {
        return;
    }

    easyanticheat::server::hydra::ClientUpdate* ClientUpdate = nullptr;

    while (this->_server->GetNextClientUpdate(&ClientUpdate))
    {
        if (ClientUpdate->Status != easyanticheat::server::ClientStatus::ClientAuthenticatedLocal
         && ClientUpdate->Status != easyanticheat::server::ClientStatus::ClientAuthenticatedRemote)
        {
            for (int32 i = 0; i < this->_clientInfos.Num(); ++i)
            {
                if (this->_clientInfos[i].ClientId == ClientUpdate->ClientObject)
                {
                    if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
                    {
                        UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("TickServerAuthorization: Kicking client id: %p"), (void*)this->_clientInfos[i].ClientId);
                    }

                    this->_clientInfos.RemoveAt(i);

                    break;
                }
            }
        }
    }

    void* MessageBuffer = nullptr;
    uint32 MessageLength = 0;
    uint64 ClientHandle = 0;

    while ((ClientHandle = this->_server->PopNetworkMessage(&MessageBuffer, &MessageLength)) != 0)
    {
        ADBDPlayerControllerBase* Player = UDBDEasyAntiCheat::GetPlayerFromClientID(ClientHandle);

        if (Player && IsValid(Player))
        {
            if (UE_LOG_ACTIVE(LogDBDEasyAntiCheat, VeryVerbose))
            {
                UE_LOG(LogDBDEasyAntiCheat, Log, TEXT("TickServerAuthorization: sending message to client %p, length %d"), (void*)ClientHandle, MessageLength);
            }

            TArray<uint8> MessageArray;

            if (MessageLength > 0 && MessageBuffer)
            {
                MessageArray.Append((uint8*)MessageBuffer, MessageLength);
            }

            Player->Client_EACMessageFromServer(MessageArray, MessageLength);
        }
    }
}
