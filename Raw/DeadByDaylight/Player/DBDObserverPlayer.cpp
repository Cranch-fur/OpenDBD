ADBDObserverPlayer::ADBDObserverPlayer(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer.SetDefaultSubobjectClass<UCharacterMovementComponent>(ACharacter::CharacterMovementComponentName))
    , kLoadingTime(2.0f)
{
    this->_playerData = this->CreateDefaultSubobject<UDBDPlayerData>(TEXT("PlayerData"));
    this->_loadingTimer.Reset(this->kLoadingTime);
}

void ADBDObserverPlayer::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (this->_loadingTimer.IsDone() == true)
    {
        return;
    }

    if (this->GetWorld()->HasBegunPlay() == false)
    {
        return;
    }

    if (this->Controller == nullptr)
    {
        return;
    }

    if (IsValid(this->Controller) == false || this->Controller->IsActorBeingDestroyed() == true || IsValid(this->Controller) == false)
    {
        return;
    }

    AGameState* GameState = this->GetWorld()->GameState;
    if (GameState == nullptr)
    {
        return;
    }

    if (IsValid(GameState) == false || GameState->IsActorBeingDestroyed() == true || IsValid(GameState) == false)
    {
        return;
    }

    if (this->GetWorld()->GameState->MatchState != MatchState::InProgress)
    {
        return;
    }

    this->_loadingTimer.Update(DeltaSeconds);

    if (this->_loadingTimer.IsDone() == true)
    {
        this->Server_PlayerReady();
    }
}

void ADBDObserverPlayer::Server_PlayerReady_Implementation()
{
    this->_playerData->_gameLevelLoaded = true;
}

bool ADBDObserverPlayer::Server_PlayerReady_Validate()
{
    return true;
}
