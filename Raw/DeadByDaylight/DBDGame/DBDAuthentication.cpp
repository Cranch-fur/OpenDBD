bool UDBDAuthentication::AuthenticateRemoteTicket(const FString& authServerTicket, uint64_t steamID, uint32_t ticketLength, ADBDPlayerControllerBase* player)
{
    TSharedRef<IMatchmakingPresenceSubsystem> Matchmaking = IOnlinePresencePlugin::Matchmaking();
    FOnPresenceRemoteAuthDelegate authDelegate = FOnPresenceRemoteAuthDelegate::CreateUObject(this, &UDBDAuthentication::OnPresenceRemoteAuthDelegate);
    TSharedPtr<FPresenceAuthTicket> remoteTicket = Matchmaking->RegisterRemoteAuth(authServerTicket, steamID, authDelegate);

    if (remoteTicket.IsValid() == false)
    {
        if (LogDBDAuthentication.Verbosity >= 3)
        {
            UE_LOG(LogDBDAuthentication, Warning, TEXT("Failed to acquire Steam auth session ticket for local user"));
        }

        this->KickOrDisconnectPlayer(steamID, 0xFFFFFFFF, player);
        return false;
    }

    FAuthenticationInfo remoteInfo;
    remoteInfo.Ticket = remoteTicket;
    remoteInfo.Player = player;
    this->_remoteInfos.Add(remoteInfo);

    TArray<FAnalyticsEventAttribute> analyticsAttributes;
    UBHVRAnalytics::AddAttributes(analyticsAttributes, TEXT("dbd_authentication_result_i"), 0);
    FString steamIDStr = FString::Printf(TEXT("%llu"), steamID);
    UBHVRAnalytics::AddAttributes(analyticsAttributes, TEXT("dbd_authentication_steamid_sz"), steamIDStr);
    UBHVRAnalytics::RecordEvent(TEXT("AuthenticationImmediate"), analyticsAttributes);

    if (this->_gameInstance != nullptr && this->_gameInstance->IsPendingKill() == false)
    {
        UWorld* world = this->_gameInstance->GetWorld();
        if (world != nullptr && world->IsPendingKill() == false)
        {
            if (this->_gameInstance->GetWorld()->IsServer() == false)
            {
                if (player != nullptr && player->IsPendingKill() == false && player->IsActorBeingDestroyed() == false && player->IsPendingKill() == false)
                {
                    FAuthenticationInfo localTicket = this->CreateLocalTicket();
                    player->SendAuthTicket(false, localTicket);
                }
            }
        }
    }

    return true;
}

void UDBDAuthentication::CancelTickets()
{
    TSharedRef<IMatchmakingPresenceSubsystem> Matchmaking = IOnlinePresencePlugin::Matchmaking();
    Matchmaking->CancelAllAuthTickets();
}

FAuthenticationInfo UDBDAuthentication::CreateLocalTicket()
{
    TSharedRef<IMatchmakingPresenceSubsystem> Matchmaking = IOnlinePresencePlugin::Matchmaking();
    FOnPresenceLocalAuthDelegate authDelegate = FOnPresenceLocalAuthDelegate::CreateUObject(this, &UDBDAuthentication::OnPresenceLocalAuthDelegate);
    TSharedPtr<FPresenceAuthTicket> localTicket = Matchmaking->GenerateAuthTicket(authDelegate);

    FAuthenticationInfo result;
    if (localTicket.IsValid() == true)
    {
        FAuthenticationInfo newLocalInfo;
        newLocalInfo.Ticket = localTicket;
        newLocalInfo.Player.Reset();
        this->_localInfos.Add(newLocalInfo);

        result.Ticket = localTicket;
        result.Player.Reset();
    }
    else
    {
        if (LogDBDAuthentication.Verbosity >= 3)
        {
            UE_LOG(LogDBDAuthentication, Warning, TEXT("Failed to acquire Steam auth session ticket for local user"));
        }

        result.Ticket = nullptr;
        result.Player.Reset();
    }

    return result;
}

void UDBDAuthentication::Initialize(UDBDGameInstance* gameInstance)
{
    this->_gameInstance = gameInstance;
}

void UDBDAuthentication::KickOrDisconnectPlayer(uint64_t steamID, uint32_t error, ADBDPlayerControllerBase* player)
{
    if (this->_gameInstance != nullptr && this->_gameInstance->IsPendingKill() == false)
    {
        UWorld* world = this->_gameInstance->GetWorld();
        if (world != nullptr && world->IsPendingKill() == false)
        {
            if (this->_gameInstance->GetWorld()->IsServer() == false)
            {
                if (LogDBDAuthentication.Verbosity >= 6)
                {
                    UE_LOG(LogDBDAuthentication, Verbose, TEXT("Disconnecting from server due to non-conforming player %llu"), steamID);
                }

                if (this->_gameInstance != nullptr && this->_gameInstance->IsPendingKill() == false)
                {
                    FString additionalInfo = TEXT("");
                    this->_gameInstance->RegisterDisconnectError(EDisconnectErrors::SteamAuthFailure, error, additionalInfo, true);
                }
            }
            else
            {
                if (LogDBDAuthentication.Verbosity >= 6)
                {
                    UE_LOG(LogDBDAuthentication, Verbose, TEXT("Kicking player out of lobby due to non-conforming player %llu"), steamID);
                }

                AGameMode* authGameMode = this->_gameInstance->GetWorld()->AuthorityGameMode;
                if (authGameMode != nullptr && authGameMode->IsPendingKill() == false && authGameMode->IsActorBeingDestroyed() == false && authGameMode->IsPendingKill() == false)
                {
                    AGameSession* gameSession = this->_gameInstance->GetWorld()->AuthorityGameMode->GameSession;
                    if (gameSession != nullptr && gameSession->IsPendingKill() == false && gameSession->IsActorBeingDestroyed() == false && gameSession->IsPendingKill() == false)
                    {
                        if (player != nullptr && player->IsPendingKill() == false && player->IsActorBeingDestroyed() == false && player->IsPendingKill() == false)
                        {
                            FString kickReasonStr = TEXT("SteamAuthFailureKickedFromServer.");
                            FText kickReasonText = FText::FromString(kickReasonStr);
                            FString additionalInfo = TEXT("");
                            this->_gameInstance->GetWorld()->AuthorityGameMode->GameSession->KickPlayer(player, static_cast<uint32>(EDisconnectErrors::SteamAuthFailureKickedFromServer), error, additionalInfo);
                        }
                    }
                }
            }
        }
    }
}

void UDBDAuthentication::OnPresenceLocalAuthDelegate(bool IsValid, TSharedPtr<FPresenceAuthTicket> Ticket, uint32_t ErrorCode)
{
    if (IsValid == false)
    {
        if (ErrorCode == 0)
        {
            if (LogDBDAuthentication.Verbosity >= 6)
            {
                UE_LOG(LogDBDAuthentication, Verbose, TEXT("Disconnecting local user: %u"), 0);
            }
        }
        else
        {
            if (LogDBDAuthentication.Verbosity >= 3)
            {
                UE_LOG(LogDBDAuthentication, Warning, TEXT("Error for local user: %u"), ErrorCode);
            }
        }

        if (this->_localInfos.Num() > 0)
        {
            for (int32 i = 0; i < this->_localInfos.Num(); i++)
            {
                if (this->_localInfos[i].Ticket.Get() == Ticket.Get())
                {
                    this->_localInfos.RemoveAt(i);
                    break;
                }
            }
        }
    }
    else
    {
        if (LogDBDAuthentication.Verbosity >= 6)
        {
            UE_LOG(LogDBDAuthentication, Verbose, TEXT("Confirming local user"));
        }
    }
}

void UDBDAuthentication::OnPresenceRemoteAuthDelegate(bool IsValid, TSharedPtr<FPresenceAuthTicket> Ticket, uint32_t ErrorCode)
{
    if (IsValid == false)
    {
        if (ErrorCode != 0)
        {
            if (Ticket.IsValid() == true && LogDBDAuthentication.Verbosity >= 3)
            {
                UE_LOG(LogDBDAuthentication, Warning, TEXT("Error for remote user %llu: %u"), Ticket->UserId, ErrorCode);
            }
        }
        else
        {
            if (LogDBDAuthentication.Verbosity >= 6)
            {
                UE_LOG(LogDBDAuthentication, Verbose, TEXT("Disconnecting local user %llu: %u"), Ticket->UserId, 0);
            }
        }

        if (this->_remoteInfos.Num() > 0)
        {
            for (int32 i = 0; i < this->_remoteInfos.Num(); i++)
            {
                if (this->_remoteInfos[i].Ticket.Get() == Ticket.Get())
                {
                    if (ErrorCode != 0)
                    {
                        ADBDPlayerControllerBase* player = this->_remoteInfos[i].Player.Get();
                        this->KickOrDisconnectPlayer(Ticket->UserId, ErrorCode, player);
                    }

                    this->_remoteInfos.RemoveAt(i);
                    break;
                }
            }
        }
    }
    else
    {
        if (LogDBDAuthentication.Verbosity >= 6)
        {
            UE_LOG(LogDBDAuthentication, Verbose, TEXT("Confirming remote user %llu"), Ticket->UserId);
        }
    }
}
