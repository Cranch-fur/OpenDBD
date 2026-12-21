UClass* ADBDDebugGameMode::GetDefaultPawnClassForController_Implementation(AController* InController)
{
    ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(InController);
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(DBDController) == true && DBDController->IsActorBeingDestroyed() == false && IsValid(DBDController) == true)
    {
        if (IsValid(DBDGameInstance) == true)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(DBDController->PlayerState);
            EPlayerRole PlayerRoleRaw = DBDPlayerState->GameRole;

            if (PlayerRoleRaw != EPlayerRole::VE_Camper)
            {
                if (this->SlasherPawnOverrides.Num() > 0)
                {
                    int32 ArrayNum = this->SlasherPawnOverrides.Num();
                    int32 RandomIndex = 0;
                    float NormalizedRand = (float)std::rand() * (1.0f / (float)RAND_MAX);
                    RandomIndex = (int32)(NormalizedRand * (float)ArrayNum);

                    if (RandomIndex > ArrayNum - 1)
                    {
                        RandomIndex = ArrayNum - 1;
                    }

                    UClass* SlasherClass = this->SlasherPawnOverrides[RandomIndex];
                    if (SlasherClass != nullptr && SlasherClass->IsChildOf(ASlasherPlayer::StaticClass()) == true)
                    {
                        return SlasherClass;
                    }
                    return nullptr;
                }
            }
            else
            {
                if (this->CamperPawnOverrides.Num() > 0)
                {
                    int32 CamperIndex = this->_currentCamperIndex;
                    UClass* CamperClass = this->CamperPawnOverrides[CamperIndex];
                    if (CamperClass != nullptr && CamperClass->IsChildOf(ACamperPlayer::StaticClass()) == true)
                    {
                        return CamperClass;
                    }
                    return nullptr;
                }
            }
        }
    }

    return Super::GetDefaultPawnClassForController_Implementation(InController);
}

APawn* ADBDDebugGameMode::SpawnDefaultPawnFor_Implementation(AController* NewPlayer, AActor* StartSpot)
{
    APawn* ResultPawn = ADBDGameMode::SpawnDefaultPawnFor_Implementation(NewPlayer, StartSpot);

    ADBDPlayerController* DBDController = Cast<ADBDPlayerController>(NewPlayer);
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(DBDController) == true && DBDController->IsActorBeingDestroyed() == false && IsValid(DBDController) == true)
    {
        if (IsValid(DBDGameInstance) == true)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(DBDController->PlayerState);
            if (DBDPlayerState->GameRole == EPlayerRole::VE_Camper)
            {
                if (this->CamperPawnOverrides.Num() > 0)
                {
                    int32 ArrayNum = this->CamperPawnOverrides.Num();
                    int32 NextIndex = this->_currentCamperIndex + 1;
                    this->_currentCamperIndex = NextIndex % ArrayNum;
                }
            }
        }
    }

    return ResultPawn;
}

void ADBDDebugGameMode::StartNewPlayer(APlayerController* NewPlayer)
{
    UDBDGameInstance* DBDGameInstance = nullptr;
    if (this->GetGameInstance() != nullptr)
    {
        DBDGameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    }

    APlayerState* GenericPlayerState = NewPlayer->PlayerState;

    if (DBDGameInstance != nullptr)
    {
        if (GenericPlayerState != nullptr)
        {
            ADBDPlayerState* DBDPlayerState = Cast<ADBDPlayerState>(GenericPlayerState);
            if (DBDPlayerState != nullptr)
            {
                EPlayerRole Role = EPlayerRole::VE_Camper;
                if (this->StartWithSlasher != 0)
                {
                    if (this->GameState->PlayerArray.Num() == 1)
                    {
                        Role = EPlayerRole::VE_Slasher;
                    }
                }
                DBDPlayerState->SetGameRole(Role, 0);
            }
        }
    }

    Super::StartNewPlayer(NewPlayer);
}
