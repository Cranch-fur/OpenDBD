// starts at line 34
UCamperStillnessTrackerComponent::UCamperStillnessTrackerComponent(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    this->_hasTriggered = false;
}

// starts at line 39
void UCamperStillnessTrackerComponent::BeginPlay()
{
    Super::BeginPlay();

    this->InitExposer();

    this->_trackedPlayer->CapsuleComponent->OnComponentBeginOverlap.AddDynamic(this, &UCamperStillnessTrackerComponent::OnOverlapEnter);
    this->_trackedPlayer->CapsuleComponent->OnComponentEndOverlap.AddDynamic(this, &UCamperStillnessTrackerComponent::OnOverlapExit);
}

// starts at line 50
void UCamperStillnessTrackerComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
    if (this->_trackedPlayer.IsValid() == true)
    {
        this->_trackedPlayer->CapsuleComponent->OnComponentBeginOverlap.RemoveDynamic(this, &UCamperStillnessTrackerComponent::OnOverlapEnter);
        this->_trackedPlayer->CapsuleComponent->OnComponentEndOverlap.RemoveDynamic(this, &UCamperStillnessTrackerComponent::OnOverlapExit);
    }

    for (int32 i = 0; i < this->_exposerInstances.Num(); i++)
    {
        this->_exposerInstances[i]->StartExitSequence();
    }

    this->_exposerInstances.Empty();

    Super::EndPlay(EndPlayReason);
}

// starts at line 68
void UCamperStillnessTrackerComponent::InitExposer()
{
    if (IsValid(this->GetWorld()) == true)
    {
        ADBDGameState* GameState = Cast<ADBDGameState>(this->GetWorld()->GameState);
        if (IsValid(GameState) == true && GameState->IsActorBeingDestroyed() == false && IsValid(GameState) == true)
        {
            ASlasherPlayer* Slasher = GameState->Slasher;
            if (IsValid(Slasher) == true && Slasher->IsActorBeingDestroyed() == false && IsValid(Slasher) == true && Slasher->IsValidImpl() == true)
            {
                this->_exposerInstanceToSpawn = Slasher->CamperExposer;
            }
        }
    }
}

// starts at line 99
void UCamperStillnessTrackerComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    float OldStillnessTimer = this->_stillnessTimer;

    Super::TickComponent(DeltaTime, TickType, ThisTickFunction);

    if (this->_trackedPlayer->IsInParadise() == true)
    {
        this->SetComponentTickEnabled(false);
    }

    if (this->ShouldIncreaseCounter() == true)
    {
        if (CVarSpawnExposerEnabled.GetValueOnGameThread() != 0)
        {
            this->CheckShouldSpawnNewExposer(OldStillnessTimer);
        }
    }
    else
    {
        ACamperPlayer* CamperPlayer = Cast<ACamperPlayer>(this->_trackedPlayer.Get());
        if (IsValid(CamperPlayer) == true && CamperPlayer->IsActorBeingDestroyed() == false && IsValid(CamperPlayer) == true && CamperPlayer->IsValidImpl() == true && this->IsBeingActedUpon(CamperPlayer) == true)
        {
            this->_stillnessTimer = 0.0f;
        }

        this->CheckShouldDestroyExposer(OldStillnessTimer);
    }

    for (int32 i = 0; i < this->_exposerInstances.Num(); i++)
    {
        this->_exposerInstances[i]->AggravationLevel = this->_stillnessTimer / this->GetMaxExposerSpawnTime();
    }
}

// starts at line 144
void UCamperStillnessTrackerComponent::SpawnExposer()
{
    if (IsValid(this->_exposerInstanceToSpawn) == false)
    {
        this->InitExposer();
        if (IsValid(this->_exposerInstanceToSpawn) == false)
        {
            UE_LOG(LogDBDGeneral, Warning, TEXT("Trying to spawn a camper exposer of undefined type. Check Slasher BPs for valid CamperExposers."));
        }
        return;
    }

    FActorSpawnParameters SpawnInfo;
    SpawnInfo.ObjectFlags |= RF_Transient;

    if (IsValid(this->_interiorZone) == true)
    {
        USceneComponent* SpawnPoint = nullptr;
        if (this->_exposerInstances.Num() < this->_interiorZone->ExposerSpawnPoints.Num())
        {
            SpawnPoint = this->_interiorZone->ExposerSpawnPoints[this->_exposerInstances.Num()];
        }

        if (IsValid(SpawnPoint) == true)
        {
            ACamperExposerInstance* SpawnedExposer = this->GetWorld()->SpawnActor<ACamperExposerInstance>(
                this->_exposerInstanceToSpawn,
                FVector::ZeroVector,
                FRotator::ZeroRotator,
                SpawnInfo);

            SpawnedExposer->SetIsInterior(true);
            SpawnedExposer->GetRootComponent()->AttachToComponent(SpawnPoint, FAttachmentTransformRules::SnapToTargetIncludingScale, NAME_None);
            SpawnedExposer->StartSpawnSequence();
            this->_exposerInstances.Add(SpawnedExposer);
        }
        else
        {
            UE_LOG(LogDBDGeneral, Warning, TEXT("Failed spawning interior exposer on interior zone: %s"), *this->_interiorZone->GetName());
        }
    }
    else
    {
        UCapsuleComponent* CapsuleComponent = this->_trackedPlayer->CapsuleComponent;
        FVector SpawnLocation = FVector(0.0f, 0.0f, -(CapsuleComponent->GetComponentTransform().GetScale3D().GetAbsMin() * CapsuleComponent->CapsuleHalfHeight));

        ACamperExposerInstance* SpawnedExposer = this->GetWorld()->SpawnActor<ACamperExposerInstance>(
            this->_exposerInstanceToSpawn,
            SpawnLocation,
            FRotator::ZeroRotator,
            SpawnInfo);

        SpawnedExposer->SetIsInterior(false);
        if (IsValid(this->_trackedPlayer->Mesh) == true && IsValid(SpawnedExposer->GetRootComponent()) == true)
        {
            SpawnedExposer->GetRootComponent()->AttachToComponent(this->_trackedPlayer->Mesh, FAttachmentTransformRules::KeepRelativeTransform, NAME_None);
        }
        SpawnedExposer->Tick(0.0f);
        SpawnedExposer->StartSpawnSequence();
        this->_exposerInstances.Add(SpawnedExposer);
    }

    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->_trackedPlayer->GetWorld()->GetGameInstance());
    if (IsValid(DBDGameInstance) == false)
    {
        return;
    }

    int32 ExposerCount = this->_exposerInstances.Num();
    DBDGameInstance->GameEventTracker->FireGameEvent(EDBDScoreTypes::DBDCamperScore_ExposerAdded, static_cast<float>(ExposerCount), this->_trackedPlayer.Get(), this->_trackedPlayer.Get());
}

// starts at line 200
void UCamperStillnessTrackerComponent::CheckShouldSpawnNewExposer(float oldStillness)
{
    int32 SpawnTimesCount = this->ExposerSpawnTimes.Num();
    if (SpawnTimesCount > 0)
    {
        for (int32 i = this->_exposerInstances.Num(); i < SpawnTimesCount; i++)
        {
            float TargetSpawnTime = 0.0f;
            if (this->ExposerSpawnTimes.IsValidIndex(i) == true)
            {
                TargetSpawnTime = this->ExposerSpawnTimes[i] - (this->_hasTriggered == true ? this->ChickenShitModifier : 0.0f);
            }

            if (oldStillness < TargetSpawnTime)
            {
                if (TargetSpawnTime <= this->_stillnessTimer)
                {
                    this->SpawnExposer();

                    if (this->ExposerSpawnTimes.Last() == this->ExposerSpawnTimes[i])
                    {
                        this->_hasTriggered = true;

                        if (IsValid(this->GetWorld()) == true)
                        {
                            this->GetWorld()->GetTimerManager().SetTimer(
                                this->_exposerLoudNoiseTimer,
                                this,
                                &UCamperStillnessTrackerComponent::TickExposerLoudNoise,
                                this->LoudNoiseTime,
                                true,
                                0.0f);
                        }
                    }
                }
                break;
            }
        }
    }
    else
    {
        UE_LOG(LogDBDGeneral, Warning, TEXT("No exposer spawn times loaded."));
    }
}

// starts at line 234
void UCamperStillnessTrackerComponent::CheckShouldDestroyExposer(float oldStillness)
{
    if (this->ExposerDespawnTimes.Num() > 0)
    {
        if (this->_stillnessTimer <= 0.0f && oldStillness > 0.0f)
        {
            for (int32 i = 0; i < this->_exposerInstances.Num(); i++)
            {
                this->_exposerInstances[i]->StartExitSequence();
            }

            this->_exposerInstances.Empty();
        }

        int32 AllowedExposerCount = 0;
        float CurrentDespawnThreshold = 0.0f;

        for (int32 i = 0; i < this->ExposerDespawnTimes.Num(); i++)
        {
            if (i > 0)
            {
                float ActiveModifier = 0.0f;
                if (this->_hasTriggered == true)
                {
                    ActiveModifier = this->ChickenShitModifier;
                }

                CurrentDespawnThreshold = this->ExposerDespawnTimes[i] - ActiveModifier;
            }
            else
            {
                CurrentDespawnThreshold = 0.0f;
            }

            if (this->_stillnessTimer < CurrentDespawnThreshold)
            {
                break;
            }

            AllowedExposerCount = AllowedExposerCount + 1;
        }

        if (oldStillness >= CurrentDespawnThreshold && this->_exposerInstances.Num() > AllowedExposerCount)
        {
            while (this->_exposerInstances.Num() > AllowedExposerCount)
            {
                ACamperExposerInstance* InstanceToDestroy = this->_exposerInstances.Pop();
                InstanceToDestroy->StartExitSequence();
            }
        }
    }
    else
    {
        UE_LOG(LogDBDGeneral, Warning, TEXT("No exposer despawn times loaded."));
    }
}

// starts at line 275
void UCamperStillnessTrackerComponent::RespawnExposersOnInteriorChanged()
{
    for (int32 i = 0; i < this->_exposerInstances.Num(); i++)
    {
        this->_exposerInstances[i]->StartExitSequence();
    }

    this->_exposerInstances.Empty();

    for (int32 i = 0; i < this->ExposerSpawnTimes.Num(); i++)
    {
        float TargetSpawnTime = 0.0f;
        if (this->ExposerSpawnTimes.IsValidIndex(i) == true)
        {
            TargetSpawnTime = this->ExposerSpawnTimes[i] - (this->_hasTriggered == true ? this->ChickenShitModifier : 0.0f);
        }

        if (TargetSpawnTime <= this->_stillnessTimer)
        {
            if (this->ExposerSpawnTimes.Last() != this->ExposerSpawnTimes[i])
            {
                this->SpawnExposer();
            }
        }
    }
}

// starts at line 326
float UCamperStillnessTrackerComponent::GetMaxExposerSpawnTime() const
{
    float MaxSpawnTime = 0.0f;
    if (this->ExposerSpawnTimes.Num() > 0)
    {
        int32 LastIndex = this->ExposerSpawnTimes.Num() - 1;
        MaxSpawnTime = this->ExposerSpawnTimes[LastIndex];
    }

    float Modifier = 0.0f;
    if (this->_hasTriggered == true)
    {
        Modifier = this->ChickenShitModifier;
    }

    return FMath::Max(MaxSpawnTime - Modifier, 0.0f);
}

// starts at line 333
float UCamperStillnessTrackerComponent::GetStillness() const
{
    ACamperPlayer* CamperPlayer = Cast<ACamperPlayer>(this->_trackedPlayer.Get());

    if (IsValid(CamperPlayer) == false || CamperPlayer->IsActorBeingDestroyed() == true || IsValid(CamperPlayer) == false || CamperPlayer->IsValidImpl() == false || this->IsBeingActedUpon(CamperPlayer) == true)
    {
        return 1.0f;
    }

    return Super::GetStillness();
}

// starts at line 344
void UCamperStillnessTrackerComponent::EnterInteriorZone(UExposerInteriorZoneComponent* zone)
{
    if (IsValid(this->_interiorZone) == false && IsValid(zone) == true)
    {
        this->_interiorZone = zone;
        this->RespawnExposersOnInteriorChanged();
    }
}

// starts at line 353
void UCamperStillnessTrackerComponent::ExitInteriorZone(UExposerInteriorZoneComponent* zone)
{
    if (IsValid(this->_interiorZone) == true && IsValid(zone) == true && zone == this->_interiorZone)
    {
        this->_interiorZone = nullptr;
        this->RespawnExposersOnInteriorChanged();
    }
}

// starts at line 362
void UCamperStillnessTrackerComponent::OnOverlapEnter(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    if (OtherComp == nullptr)
    {
        return;
    }

    UExposerInteriorZoneComponent* Zone = Cast<UExposerInteriorZoneComponent>(OtherComp);
    if (Zone == nullptr)
    {
        return;
    }

    if (IsValid(Zone) == false || Zone == this->_interiorZone)
    {
        return;
    }

    if (IsValid(this->_interiorZone) == false && IsValid(Zone) == true)
    {
        this->_interiorZone = Zone;
        this->RespawnExposersOnInteriorChanged();
    }
}

// starts at line 371
void UCamperStillnessTrackerComponent::OnOverlapExit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    if (OtherComp == nullptr)
    {
        return;
    }

    UExposerInteriorZoneComponent* Zone = Cast<UExposerInteriorZoneComponent>(OtherComp);
    if (Zone == nullptr)
    {
        return;
    }

    if (IsValid(Zone) == false)
    {
        return;
    }

    if (IsValid(this->_interiorZone) == true && IsValid(Zone) == true && Zone == this->_interiorZone)
    {
        this->_interiorZone = nullptr;
        this->RespawnExposersOnInteriorChanged();
    }
}

// starts at line 380
void UCamperStillnessTrackerComponent::TickExposerLoudNoise()
{
    UDBDGameInstance* DBDGameInstance = Cast<UDBDGameInstance>(this->_trackedPlayer->GetGameInstance());
    if (IsValid(DBDGameInstance) == false)
    {
        return;
    }

    int32 LastIndex = this->ExposerSpawnTimes.Num() - 1;
    float MaxSpawnTime = 0.0f;
    if (this->ExposerSpawnTimes.IsValidIndex(LastIndex) == true)
    {
        MaxSpawnTime = this->ExposerSpawnTimes[LastIndex] - (this->_hasTriggered == true ? this->ChickenShitModifier : 0.0f);
    }

    if (MaxSpawnTime > this->_stillnessTimer || this->_trackedPlayer->IsInParadise() == true)
    {
        DBDGameInstance->TimerManager->ClearTimer(this->_exposerLoudNoiseTimer);
        return;
    }

    ADBDGameState* GameState = this->GetWorld()->GetGameState<ADBDGameState>();
    if (IsValid(GameState) == true && GameState->IsActorBeingDestroyed() == false && IsValid(GameState) == true)
    {
        ASlasherPlayer* Slasher = GameState->Slasher;
        if (IsValid(Slasher) == true && Slasher->IsActorBeingDestroyed() == false && IsValid(Slasher) == true && Slasher->IsValidImpl() == true)
        {
            if (this->_exposerInstances.Num() > 0)
            {
                ACamperExposerInstance* ExposerInstance = this->_exposerInstances.Last();
                if (IsValid(ExposerInstance) == true && ExposerInstance->IsActorBeingDestroyed() == false && IsValid(ExposerInstance) == true)
                {
                    FVector Location = FVector::ZeroVector;
                    USceneComponent* RootComponent = this->_trackedPlayer->GetRootComponent();
                    if (RootComponent != nullptr)
                    {
                        Location = RootComponent->GetComponentLocation();
                    }

                    DBDGameInstance->FireSoundEvent(
                        this->_exposerInstances.Last(),
                        Location,
                        true,
                        25600.0f,
                        nullptr,
                        false);
                }
            }
        }
    }
}

// starts at line 399
bool UCamperStillnessTrackerComponent::IsBeingActedUpon(ACamperPlayer* camper) const
{
    if ((SafeCast<UDBDCamperData>(camper->_playerData) != nullptr &&
         SafeCast<UDBDCamperData>(camper->_playerData) != nullptr &&
         SafeCast<UDBDCamperData>(camper->_playerData)->GetDamageState() == ECamperDamageState::VE_Dead) ||
        (SafeCast<UDBDCamperData>(camper->_playerData) != nullptr &&
         SafeCast<UDBDCamperData>(camper->_playerData)->CurrentGuidedAction == ECamperGuidedAction::VE_BeingHealed) ||
        (SafeCast<UDBDCamperData>(camper->_playerData) != nullptr &&
         SafeCast<UDBDCamperData>(camper->_playerData)->CurrentGuidedAction == ECamperGuidedAction::VE_BeingCarried) ||
        camper->IsHooked() == true)
    {
        return true;
    }

    return false;
}
