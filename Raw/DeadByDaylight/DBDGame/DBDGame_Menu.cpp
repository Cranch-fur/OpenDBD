TSubclassOf<AGameSession> ADBDGame_Menu::GetGameSessionClass() const
{
    // .text:0000000140257366 lea this, aScriptDeadbyda ; "/Script/DeadByDaylight"
    // .text:0000000140257370 call ?GetPrivateStaticClass@ADBDGameSession...
    // The disassembly calls the internal private static class getter. 
    // In standard C++, this is accessed via the static member function StaticClass().
    return ADBDGameSession::StaticClass();
}




void ADBDGame_Menu::PostInitializeComponents()
{
    Super::PostInitializeComponents();

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == false)
    {
        return;
    }

    if (IsValid(DBDGameInstance->GetOnlineSystemHandler()) == true)
    {
        DBDGameInstance->GetOnlineSystemHandler()->EndSessionOnReturnToMenu();
    }

    if (IsValid(DBDGameInstance->_persistentData) == true)
    {
        DBDGameInstance->_persistentData->ClearNonLocalPlayerPersistentData();
    }
}




void ADBDGame_Menu::PostLogin(APlayerController* NewPlayer)
{
    // .text:000000014026E350 call ?PostLogin@AGameMode@@UEAAXPEAVAPlayerController@@@Z
    // Call the parent class implementation first to ensure standard engine logic runs.
    Super::PostLogin(NewPlayer);

    // .text:000000014026E358 call ?SetMatineeIntro@ADBDGame_Menu@@AEAAXXZ
    // Execute the internal function to handle the Matinee Intro logic.
    this->SetMatineeIntro();

    // .text:000000014026E36D jmp ?UpdatePlayerData@ADBDGame_Menu@@AEAAXPEAVAPlayerController@@@Z
    // Execute the internal function to update player data.
    // The disassembly uses a JMP (Tail Call Optimization) here because it is the last instruction.
    this->UpdatePlayerData(NewPlayer);
}




void ADBDGame_Menu::PostSeamlessTravel()
{
    Super::PostSeamlessTravel();
    this->SetMatineeIntro();

    for (FConstPlayerControllerIterator Iterator = this->GetWorld()->GetPlayerControllerIterator(); Iterator; ++Iterator)
    {
        APlayerController* PlayerController = Iterator->Get();
        this->UpdatePlayerData(PlayerController);
    }
}




void ADBDGame_Menu::SetMatineeIntro()
{
    TArray<AActor*> MatineeActors;
    UGameplayStatics::GetAllActorsOfClass(this->GetWorld(), AMatineeActor::StaticClass(), MatineeActors);

    for (AActor* Actor : MatineeActors)
    {
        AMatineeActor* MatineeActor = Cast<AMatineeActor>(Actor);
        if (IsValid(MatineeActor) == true && MatineeActor->IsActorBeingDestroyed() == false && IsValid(MatineeActor) == true)
        {
            if (MatineeActor->ActorHasTag(FName("OfflineLobbyFade")))
            {
                this->_matineeFadeActor = MatineeActor;
            }
            else if (MatineeActor->ActorHasTag(FName("OfflineLobbyIntro")))
            {
                this->_matineeIntroActor = MatineeActor;
            }
            else if (MatineeActor->ActorHasTag(FName("OfflineLobbyLoop")))
            {
                this->_matineeLoopActor = MatineeActor;
            }
        }
    }
}




void ADBDGame_Menu::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (IsValid(this->_matineeFadeActor) == false || this->_matineeFadeActor->IsActorBeingDestroyed() == true || IsValid(this->_matineeFadeActor) == false)
    {
        return;
    }

    if (IsValid(this->_matineeIntroActor) == false || this->_matineeIntroActor->IsActorBeingDestroyed() == true || IsValid(this->_matineeIntroActor) == false)
    {
        return;
    }

    if (this->_gameIntroSteps == EGameIntroSteps::Idling && this->_matineeFadeActor->bIsPlaying == true)
    {
        this->_gameIntroSteps = EGameIntroSteps::PlayingIntro;
        this->_matineeIntroActor->Play();
    }
    else if (this->_gameIntroSteps == EGameIntroSteps::PlayingIntro && this->_matineeIntroActor->bIsPlaying == false)
    {
        this->_gameIntroSteps = EGameIntroSteps::LoopingCamView;
        this->_matineeLoopActor->Play();
    }
}




void ADBDGame_Menu::UpdatePlayerData(APlayerController* PlayerController)
{
    if (IsValid(this->GetGameInstance()) == false)
    {
        return;
    }

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (IsValid(DBDGameInstance) == false)
    {
        return;
    }

    if (IsValid(PlayerController) == false || PlayerController->IsActorBeingDestroyed() == true || IsValid(PlayerController) == false)
    {
        return;
    }

    if (IsValid(PlayerController->PlayerState) == false || PlayerController->PlayerState->IsActorBeingDestroyed() == true || IsValid(PlayerController->PlayerState) == false)
    {
        return;
    }

    ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(PlayerController->PlayerState);
    if (IsValid(DBDPlayerState) == false || DBDPlayerState->IsActorBeingDestroyed() == true || IsValid(DBDPlayerState) == false || PlayerController->IsLocalController() == false)
    {
        return;
    }

    UDBDPersistentData* PersistentData = DBDGameInstance->_persistentData;
    PersistentData->_localPlayerPersistentData.ResetPreviousValues();
    UDBDPersistentData::CopyData(&PersistentData->_localPlayerPersistentData, DBDPlayerState, true);

    if (IsValid(PlayerController) == true && PlayerController->IsActorBeingDestroyed() == false && IsValid(PlayerController) == true && PlayerController->IsPlayerController() == true && PlayerController->IsLocalController() == true)
    {
        DBDGameInstance->_playerDataFacade->ConditionalReloadProfile(true);
    }
}