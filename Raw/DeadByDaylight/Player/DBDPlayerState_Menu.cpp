ADBDPlayerState_Menu::ADBDPlayerState_Menu(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    this->_dirty = false;
    this->_showPawn = false;
    this->_runningDestroySequence = false;
    this->_spawnedCharacterIndex = -1;
    this->PrimaryActorTick.bCanEverTick = true;
    this->PrimaryActorTick.bStartWithTickEnabled = true;
}

void ADBDPlayerState_Menu::PostInitializeComponents()
{
    Super::PostInitializeComponents();
}

void ADBDPlayerState_Menu::BeginPlay()
{
    Super::BeginPlay();

    FPlayerPersistentData* PlayerPersistentData = this->GetPlayerPersistentData();
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (PlayerPersistentData == nullptr || IsValid(GameInstance) == false)
    {
        return;
    }

    if (this->SelectedCamperIndex < 0)
    {
        int32_t RandomCamperIndex = GameInstance->GetRandomCamperIndex();
        this->SelectedCamperIndex = RandomCamperIndex;
        PlayerPersistentData->SavedData.SharedData.SelectedCamperIndex = RandomCamperIndex;
    }

    if (this->SelectedSlasherIndex < 0)
    {
        int32_t RandomSlasherIndex = GameInstance->GetRandomSlasherIndex();
        this->SelectedSlasherIndex = RandomSlasherIndex;
        PlayerPersistentData->SavedData.SharedData.SelectedSlasherIndex = RandomSlasherIndex;
    }

    if (this->GameRole == EPlayerRole::VE_Slasher)
    {
        if (GameInstance->DesignTunables->GetCharacterDescription(this->SelectedSlasherIndex) == nullptr)
        {
            this->SelectedSlasherIndex = 0x10000000;
        }
    }
    else if (this->GameRole == EPlayerRole::VE_Camper)
    {
        if (GameInstance->DesignTunables->GetCharacterDescription(this->SelectedCamperIndex) == nullptr)
        {
            this->SelectedCamperIndex = 0;
        }
    }

    this->_dirty = true;
}

void ADBDPlayerState_Menu::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (this->_dirty == false)
    {
        return;
    }

    this->_dirty = false;
    this->UpdatePawn();
}

void ADBDPlayerState_Menu::Destroyed()
{
    ALevelScriptActor* LevelScriptActor = this->GetWorld()->GetLevelScriptActor(nullptr);
    ALobbyLevel* LobbyLevel = Cast<ALobbyLevel>(LevelScriptActor);

    if (IsValid(LobbyLevel) == true && LobbyLevel->IsActorBeingDestroyed() == false)
    {
        LobbyLevel->UnregisterPlayerStart(this->_playerSpawn.Get());
        this->_playerSpawn.Reset();
    }

    this->SetShowMenuPawn(false);
    Super::Destroyed();
}

void ADBDPlayerState_Menu::UpdatePawn()
{
    if (this->_pawn.IsValid() == false)
    {
        return;
    }

    int32_t TargetCharacterIndex = -1;

    if (this->GameRole == EPlayerRole::VE_Slasher)
    {
        TargetCharacterIndex = this->SelectedSlasherIndex;
    }
    else if (this->GameRole == EPlayerRole::VE_Camper)
    {
        TargetCharacterIndex = this->SelectedCamperIndex;
    }

    if (this->_spawnedCharacterIndex != TargetCharacterIndex || this->_pawnDestroyHandle.IsValid() == true)
    {
        this->ReplacePawn();
    }

    if (this->_pawnDestroyHandle.IsValid() == false)
    {
        this->TryReplaceCustomizationMesh(true);
        this->TryReplacePawnItem();
    }
}

bool ADBDPlayerState_Menu::Server_SetEquipment_Validate(int32, FName, bool)
{
    return true;
}

void ADBDPlayerState_Menu::SetShowMenuPawn(bool show)
{
    this->_showPawn = show;

    if (show == true)
    {
        this->ReplacePawn();
        return;
    }

    if (this->_pawn.IsValid() == false || this->_runningDestroySequence == true)
    {
        return;
    }

    this->_runningDestroySequence = true;

    if (this->_pawnDestroyHandle.IsValid() == true)
    {
        this->_pawn->OnDestroyedNonDynamic.Remove(this->_pawnDestroyHandle);
    }

    this->_pawnDestroyHandle = this->_pawn->OnDestroyedNonDynamic.AddUObject(this, &ADBDPlayerState_Menu::FreeSpawnPointOnPawnDestroyComplete);
    this->_pawn->BeginDestroySequence();
}

void ADBDPlayerState_Menu::ReplacePawn()
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    if (GameInstance != nullptr)
    {
        GameInstance->GetLocalPlayerState();
    }

    ALevelScriptActor* LevelScriptActor = this->GetWorld()->GetLevelScriptActor(nullptr);
    if (LevelScriptActor != nullptr)
    {
        Cast<ALobbyLevel>(LevelScriptActor);
    }

    if (this->_pawn.IsValid() == false)
    {
        this->SpawnNewPawn();
        return;
    }

    int32_t TargetCharacterIndex = -1;

    if (this->GameRole == EPlayerRole::VE_Slasher)
    {
        TargetCharacterIndex = this->SelectedSlasherIndex;
    }
    else if (this->GameRole == EPlayerRole::VE_Camper)
    {
        TargetCharacterIndex = this->SelectedCamperIndex;
    }

    if (TargetCharacterIndex == this->_spawnedCharacterIndex)
    {
        this->_pawn->RestartInSequence();
        return;
    }

    this->_runningDestroySequence = true;

    if (this->_pawnDestroyHandle.IsValid() == true)
    {
        this->_pawn->OnDestroyedNonDynamic.Remove(this->_pawnDestroyHandle);
    }

    this->_pawnDestroyHandle = this->_pawn->OnDestroyedNonDynamic.AddUObject(this, &ADBDPlayerState_Menu::CheckSpawnOnPawnDestroyComplete);
    this->_pawn->BeginDestroySequence();
}

void ADBDPlayerState_Menu::CheckSpawnOnPawnDestroyComplete()
{
    this->FreeSpawnPointOnPawnDestroyComplete();

    int32_t TargetCharacterIndex = -1;

    if (this->GameRole == EPlayerRole::VE_Slasher)
    {
        TargetCharacterIndex = this->SelectedSlasherIndex;
    }
    else if (this->GameRole == EPlayerRole::VE_Camper)
    {
        TargetCharacterIndex = this->SelectedCamperIndex;
    }

    if (TargetCharacterIndex != -1)
    {
        this->SpawnNewPawn();
    }
}

void ADBDPlayerState_Menu::FreeSpawnPointOnPawnDestroyComplete()
{
    if (this->_pawn.IsValid() == true)
    {
        this->_pawn->Destroy(false, true);
    }

    this->_runningDestroySequence = false;
    this->_pawn.Reset();
    this->_spawnedCharacterIndex = -1;
    this->_pawnDestroyHandle.Reset();

    if (this->_playerSpawn.IsValid() == false)
    {
        return;
    }

    ALevelScriptActor* LevelScriptActor = this->GetWorld()->GetLevelScriptActor(nullptr);
    ALobbyLevel* LobbyLevel = Cast<ALobbyLevel>(LevelScriptActor);

    if (IsValid(LobbyLevel) == true && LobbyLevel->IsActorBeingDestroyed() == false)
    {
        LobbyLevel->UnregisterPlayerStart(this->_playerSpawn.Get());
        this->_playerSpawn.Reset();
    }
}

void ADBDPlayerState_Menu::SpawnNewPawn()
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());
    ALobbyLevel* LobbyLevel = Cast<ALobbyLevel>(this->GetWorld()->GetLevelScriptActor(nullptr));

    if (IsValid(GameInstance) == false || IsValid(LobbyLevel) == false || LobbyLevel->IsActorBeingDestroyed() == true)
    {
        this->_dirty = true;
        return;
    }

    this->ValidateSelectedCharacters();

    int32_t TargetCharacterIndex;

    if (this->GameRole == EPlayerRole::VE_Slasher)
    {
        TargetCharacterIndex = this->SelectedSlasherIndex;
    }
    else
    {
        TargetCharacterIndex = this->SelectedCamperIndex;
    }

    UClass* MenuCharacterClass = GameInstance->GetMenuCharacterSynchronous(TargetCharacterIndex);
    ADBDPlayerState* LocalPlayerState = GameInstance->GetLocalPlayerState();

    if (IsValid(LocalPlayerState) == false || LocalPlayerState->IsActorBeingDestroyed() == true || LocalPlayerState == this)
    {
        this->_playerSpawn = LobbyLevel->GetAndRegisterLocalPlayerStart(this->GameRole);
    }
    else
    {
        if (this->_playerSpawn.IsValid() == false)
        {
            this->_playerSpawn = LobbyLevel->GetAndRegisterUnusedPlayerStart(this->GameRole);
        }
    }

    if (this->_playerSpawn.IsValid() == true)
    {
        FTransform SpawnTransform;
        APlayerStart* PlayerStart = this->_playerSpawn.Get();

        if (PlayerStart->GetRootComponent() != nullptr)
        {
            SpawnTransform = PlayerStart->GetRootComponent()->GetComponentTransform();
        }
        else
        {
            SpawnTransform = FTransform::Identity;
        }

        this->_pawn = this->GetWorld()->SpawnActorDeferred<ADBDMenuPlayer>(
            MenuCharacterClass,
            SpawnTransform,
            this->_playerSpawn.Get(),
            nullptr,
            ESpawnActorCollisionHandlingMethod::AlwaysSpawn
        );

        if (this->_pawn.IsValid() == true)
        {
            this->InitSpawnedPawn();

            FTransform FinalTransform = SpawnTransform;

            if (PlayerStart->GetRootComponent() != nullptr)
            {
                FRotator StartRotation = PlayerStart->GetActorRotation();
                StartRotation.Pitch = 0.0f;
                StartRotation.Roll = 0.0f;

                FinalTransform.SetRotation(StartRotation.Quaternion());
                FinalTransform.SetScale3D(FVector(1.0f, 1.0f, 1.0f));
            }
            else
            {
                FinalTransform.SetRotation(FQuat::Identity);
                FinalTransform.SetScale3D(FVector(1.0f, 1.0f, 1.0f));
            }

            UGameplayStatics::FinishSpawningActor(this->_pawn.Get(), FinalTransform);

            this->TryReplaceCustomizationMesh(false);
            this->TryReplacePawnItem();

            ADBDMenuPlayer* Pawn = this->_pawn.Get();
            if (Pawn != nullptr && Pawn->GetMesh() != nullptr)
            {
                UAnimInstance* AnimInstance = Pawn->GetMesh()->GetAnimInstance();
                if (AnimInstance != nullptr)
                {
                    float RandomDeltaSeconds = (static_cast<float>(FMath::Rand()) * 0.000030518509f) * 10.0f;
                    AnimInstance->UpdateAnimation(RandomDeltaSeconds, false);
                }
            }
        }
        else
        {
            UE_LOG(LogGameFlow, Warning, TEXT("[ADBDPlayerState_Menu::SpawnNewPawn] Invalid pawn spawned: %s"), *MenuCharacterClass->GetName());
        }

        this->_slasherPOVTrackerOffset = LobbyLevel->GetSlasherPOVTrackerOffset(this->_playerSpawn);
    }
    else
    {
        UE_LOG(LogGameFlow, Warning, TEXT("[ADBDPlayerState_Menu::SpawnNewPawn] Trying to spawn menu pawn on invalid player start."));
    }
}

void ADBDPlayerState_Menu::InitSpawnedPawn()
{
    if (this->_pawn.IsValid() == false)
    {
        return;
    }

    FName RoleTag;

    if (this->GameRole == EPlayerRole::VE_Slasher)
    {
        RoleTag = LobbyTags::SLASHER_PAWN;
        this->_spawnedCharacterIndex = this->SelectedSlasherIndex;
    }
    else
    {
        RoleTag = LobbyTags::CAMPER_PAWN;
        this->_spawnedCharacterIndex = this->SelectedCamperIndex;
    }

    ADBDMenuPlayer* Pawn = this->_pawn.Get();
    Pawn->Tags.Add(RoleTag);
    Pawn->SetReplicates(false);
    Pawn->CharacterIndex = this->_spawnedCharacterIndex;
    Pawn->RoleSelected = true;
}

void ADBDPlayerState_Menu::TryReplaceCustomizationMesh(bool isVfxVisible)
{
    if (this->_pawn.IsValid() == true)
    {
        TArray<FName> CustomizationMeshCopy = this->PlayerData.CustomizationMesh;
        this->_pawn->UpdateCustomizationMesh(CustomizationMeshCopy, isVfxVisible);
    }
}

void ADBDPlayerState_Menu::TryReplacePawnItem()
{
    FName ItemToEquip;

    if (this->GameRole == EPlayerRole::VE_Camper)
    {
        ItemToEquip = this->CamperData.EquipedItemId;
    }
    else
    {
        ItemToEquip = this->SlasherData.EquipedPowerId;
    }

    if (this->_pawn.IsValid() == true)
    {
        if (this->_pawn->_equippedItemName != ItemToEquip)
        {
            this->_pawn->EquipItem(ItemToEquip);
        }
    }
}

void ADBDPlayerState_Menu::Server_SetEquipment_Implementation(int32_t slotIndex, FName itemId, bool callOnRep)
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == false)
    {
        return;
    }

    UDBDPersistentData* PersistentData = GameInstance->_persistentData;
    FPlayerPersistentData* PlayerPersistentData = PersistentData->GetPlayerPersistentData(this->UniqueId);

    if (PlayerPersistentData == nullptr)
    {
        return;
    }

    switch (slotIndex)
    {
        case 1:
        {
            if (this->GameRole == EPlayerRole::VE_Camper)
            {
                this->CamperData.EquipedItemId = itemId;
                PlayerPersistentData->CurrentLoadout.Item = itemId;
            }
            else
            {
                this->SlasherData.EquipedPowerId = itemId;
                PlayerPersistentData->CurrentLoadout.Power = itemId;
            }
            break;
        }
        case 2:
        {
            if (this->GameRole == EPlayerRole::VE_Camper)
            {
                if (this->CamperData.EquipedItemAddonIds.Num() > 0)
                {
                    this->CamperData.EquipedItemAddonIds[0] = itemId;
                }
                if (PlayerPersistentData->CurrentLoadout.ItemAddOns.Num() > 0)
                {
                    PlayerPersistentData->CurrentLoadout.ItemAddOns[0] = itemId;
                }
            }
            else
            {
                if (this->SlasherData.EquipedPowerAddonIds.Num() > 0)
                {
                    this->SlasherData.EquipedPowerAddonIds[0] = itemId;
                }
                if (PlayerPersistentData->CurrentLoadout.PowerAddOns.Num() > 0)
                {
                    PlayerPersistentData->CurrentLoadout.PowerAddOns[0] = itemId;
                }
            }
            break;
        }
        case 3:
        {
            if (this->GameRole == EPlayerRole::VE_Camper)
            {
                if (this->CamperData.EquipedItemAddonIds.Num() > 1)
                {
                    this->CamperData.EquipedItemAddonIds[1] = itemId;
                }
                if (PlayerPersistentData->CurrentLoadout.ItemAddOns.Num() > 1)
                {
                    PlayerPersistentData->CurrentLoadout.ItemAddOns[1] = itemId;
                }
            }
            else
            {
                if (this->SlasherData.EquipedPowerAddonIds.Num() > 1)
                {
                    this->SlasherData.EquipedPowerAddonIds[1] = itemId;
                }
                if (PlayerPersistentData->CurrentLoadout.PowerAddOns.Num() > 1)
                {
                    PlayerPersistentData->CurrentLoadout.PowerAddOns[1] = itemId;
                }
            }
            break;
        }
        case 6:
        {
            this->PlayerData.EquipedFavorId = itemId;

            if (this->GameRole == EPlayerRole::VE_Camper)
            {
                PlayerPersistentData->CurrentLoadout.CamperFavor = itemId;
            }
            else
            {
                PlayerPersistentData->CurrentLoadout.SlasherFavor = itemId;
            }
            break;
        }
    }

    if (callOnRep == true)
    {
        this->OnRep_DisplayData();
    }
}

void ADBDPlayerState_Menu::ValidateSelectedCharacters()
{
    UDBDGameInstance* GameInstance = Cast<UDBDGameInstance>(this->GetGameInstance());

    if (IsValid(GameInstance) == false)
    {
        return;
    }

    FPlayerPersistentData* PlayerPersistentData = GameInstance->_persistentData->GetPlayerPersistentData(this->UniqueId);

    if (this->SelectedCamperIndex < 0)
    {
        int32_t RandomCamperIndex = GameInstance->GetRandomCamperIndex();
        this->SelectedCamperIndex = RandomCamperIndex;

        if (PlayerPersistentData != nullptr)
        {
            PlayerPersistentData->SavedData.SharedData.SelectedCamperIndex = RandomCamperIndex;
        }
    }

    if (this->SelectedSlasherIndex < 0)
    {
        int32_t RandomSlasherIndex = GameInstance->GetRandomSlasherIndex();
        this->SelectedSlasherIndex = RandomSlasherIndex;

        if (PlayerPersistentData != nullptr)
        {
            PlayerPersistentData->SavedData.SharedData.SelectedSlasherIndex = RandomSlasherIndex;
        }
    }

    if (this->GameRole == EPlayerRole::VE_Slasher)
    {
        if (GameInstance->DesignTunables->GetCharacterDescription(this->SelectedSlasherIndex) == nullptr)
        {
            this->SelectedSlasherIndex = 0x10000000;
        }
    }

    if (this->GameRole == EPlayerRole::VE_Camper)
    {
        if (GameInstance->DesignTunables->GetCharacterDescription(this->SelectedCamperIndex) == nullptr)
        {
            this->SelectedCamperIndex = 0;
        }
    }
}

void ADBDPlayerState_Menu::OnRep_DisplayData()
{
    this->_playerDataUpdatedDelegate.Broadcast(this);
    this->_dirty = true;
}

FVector ADBDPlayerState_Menu::GetUITrackerLocation(EPlayerRole rolePOV) const
{
    ADBDMenuPlayer* CurrentPawn = this->_pawn.Get();

    if (CurrentPawn != nullptr && CurrentPawn->GetMesh() != nullptr)
    {
        FTransform SocketTransform = CurrentPawn->GetMesh()->GetSocketTransform("UI_Tracker", ERelativeTransformSpace::RTS_World);
        FVector TrackerLocation = SocketTransform.GetLocation();

        if (rolePOV == EPlayerRole::VE_Slasher)
        {
            TrackerLocation += this->_slasherPOVTrackerOffset;
        }

        return TrackerLocation;
    }

    return FVector::ZeroVector;
}
