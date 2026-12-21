// starts at line 48
UDBDCharacterMovementComponent::UDBDCharacterMovementComponent(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    this->ProjectedWallSlidingFactor = 1.0f;
    this->bMaintainHorizontalGroundVelocity = false;
    this->_allowNavigation = false;
    this->_randomInputTime = 0.0f;
    this->_randomInputAmplitude = 0.0f;
    this->RandomInputFrontMultiplier = 0.8f;
    this->RandomInputBackMultiplier = 0.2f;
    this->RandomInputSideMultiplier = 1.0f;
    this->MaxSimulationTimeStep = 0.1f;
}

// starts at line 57
void UDBDCharacterMovementComponent::BeginDestroy()
{
    this->UnregisterFromMovementModifierDetectorOverlap();
    this->_movementModifierDetector = nullptr;
    this->_movementModifierActor = nullptr;
    Super::BeginDestroy();
}

// starts at line 76
void UDBDCharacterMovementComponent::AddInputVector(FVector WorldVector, bool bForce)
{
    if (this->_allowNavigation == true || bForce == true)
    {
        Super::AddInputVector(WorldVector, bForce);
    }
}

// starts at line 84
FVector UDBDCharacterMovementComponent::ComputeSlideVector(const FVector& Delta, float Time, const FVector& Normal, const FHitResult& Hit) const
{
    if (this->bConstrainToPlane != 0)
    {
        return Super::ComputeSlideVector(Delta, Time, Normal, Hit);
    }

    float deltaDotNormal = FVector::DotProduct(Normal, Delta);
    FVector projectedDelta = Delta - (Normal * deltaDotNormal);
    float projectedDeltaSize = projectedDelta.Size();

    if (projectedDeltaSize <= KINDA_SMALL_NUMBER)
    {
        return Super::ComputeSlideVector(Delta, Time, Normal, Hit);
    }

    float deltaSize = Delta.Size();
    float sizeRatio = deltaSize * (1.0f / projectedDeltaSize);
    float timeMultiplier = (((sizeRatio - 1.0f) * this->ProjectedWallSlidingFactor) + 1.0f) * Time;
    FVector projected = projectedDelta * timeMultiplier;

    if (CVarDropStaggerFix.GetValueOnGameThread() != 0 && this->IsFalling() == true)
    {
        if (CVarPreventDropStaggerFixOnWalkableSlope.GetValueOnGameThread() == 0 || this->WalkableFloorZ > Hit.Normal.Z)
        {
            return this->HandleSlopeBoosting(projected, Delta, Time, Normal, Hit);
        }
    }

    return projected;
}

// starts at line 109
void UDBDCharacterMovementComponent::TickComponent(float deltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(deltaTime, TickType, ThisTickFunction);

    if (IsValid(this->CharacterOwner->Controller) == true && this->CharacterOwner->Controller->IsActorBeingDestroyed() == false && IsValid(this->CharacterOwner->Controller) == true)
    {
        if (CVarWiggleImpulse.GetValueOnGameThread() != 0 && this->_randomInputAmplitude > 0.0f)
        {
            this->_randomInputTime = this->_randomInputTime + deltaTime;
            FVector input = this->_perlinNoise.GetValue(this->_randomInputTime);

            float randomInputAmplitudeMultiplier;
            if (input.X <= 0.0f)
            {
                randomInputAmplitudeMultiplier = this->_randomInputAmplitude * this->RandomInputBackMultiplier;
            }
            else
            {
                randomInputAmplitudeMultiplier = this->_randomInputAmplitude * this->RandomInputFrontMultiplier;
            }

            input.X = input.X * randomInputAmplitudeMultiplier;
            input.Y = input.Y * (this->_randomInputAmplitude * this->RandomInputSideMultiplier);

            FRotator controlRotation = this->CharacterOwner->Controller->GetControlRotation();
            FVector worldSpaceInput = controlRotation.RotateVector(input);

            ADBDPlayer* dbdPlayer = Cast<ADBDPlayer>(this->CharacterOwner);
            float movementScale = 1.0f;
            if (dbdPlayer != nullptr && IsValid(dbdPlayer) == true && dbdPlayer->IsActorBeingDestroyed() == false && IsValid(dbdPlayer) == true && dbdPlayer->IsValidImpl() == true)
            {
                float perkModifier = dbdPlayer->GetPerkManager()->GetPerkModifier(EGameplayModifierType::VE_ModifyWiggleIntensity, EGameplayModifierSource::VE_All);
                movementScale = movementScale + perkModifier;
            }

            this->CharacterOwner->AddMovementInput(worldSpaceInput, movementScale, false);
        }
    }

    if (this->_hitSpeedBoostTimer.IsDone() == false)
    {
        this->_hitSpeedBoostTimer.Update(deltaTime);
    }

    if (this->_sprintSpeedBoostDurationTimer.IsDone() == false)
    {
        this->_sprintSpeedBoostDurationTimer.Update(deltaTime);
    }

    if (CVarPrintMovementInfos.GetValueOnGameThread() != 0)
    {
        GEngine->AddOnScreenDebugMessage(1, 0.0f, FColor::Red, FString::Printf(TEXT("MovementMode: %s"), *Enum::ToString(this->MovementMode)));
        GEngine->AddOnScreenDebugMessage(2, 0.0f, FColor::Red, FString::Printf(TEXT("Velocity: %s"), *FString::Printf(TEXT("X=%3.3f Y=%3.3f Z=%3.3f"), this->Velocity.X, this->Velocity.Y, this->Velocity.Z)));
    }
}

// starts at line 159
float UDBDCharacterMovementComponent::GetMaxSpeed() const
{
    float maxSpeed = Super::GetMaxSpeed();

    if (this->CharacterOwner != nullptr)
    {
        ADBDPlayer* dbdPlayer = Cast<ADBDPlayer>(this->CharacterOwner);
        if (dbdPlayer != nullptr)
        {
            if (IsValid(dbdPlayer) == true && dbdPlayer->IsActorBeingDestroyed() == false && IsValid(dbdPlayer) == true && dbdPlayer->IsValidImpl() == true)
            {
                if (dbdPlayer->IsInteracting == true)
                {
                    return maxSpeed * dbdPlayer->_interactingMaxSpeedPercent;
                }
                else if (this->_hitSpeedBoostTimer.IsDone() == false)
                {
                    if (IsValid(this->OnHitMaxSpeedCurve) == true)
                    {
                        float percentTimeElapsed = this->_hitSpeedBoostTimer.GetPercentTimeElapsed();
                        float curveMultiplier = this->OnHitMaxSpeedCurve->FloatCurve.Eval(percentTimeElapsed, 0.0f);
                        return maxSpeed * curveMultiplier;
                    }
                }
            }
        }
    }

    return maxSpeed;
}

// starts at line 180
void UDBDCharacterMovementComponent::OnHit()
{
    UWorld* world = this->WorldPrivate;
    if (world == nullptr)
    {
        world = this->GetWorld_Uncached();
    }

    UDBDGameInstance* dbdGameInstance = Cast<UDBDGameInstance>(world->OwningGameInstance);
    if (IsValid(dbdGameInstance) == true)
    {
        float speedBoostDuration = dbdGameInstance->DesignTunables->GetTunableValue(TunableValues::ON_HIT_SPEED_BOOST_SECONDS, true);
        this->_hitSpeedBoostTimer.Reset(speedBoostDuration);
    }
}

// starts at line 202
bool UDBDCharacterMovementComponent::CanSprint()
{
    if (this->_sprintSpeedBoostDurationTimer.IsDone() == false)
    {
        return false;
    }

    if (this->CharacterOwner != nullptr)
    {
        ACamperPlayer* camperPlayer = Cast<ACamperPlayer>(this->CharacterOwner);
        if (camperPlayer != nullptr && IsValid(camperPlayer) == true && camperPlayer->IsActorBeingDestroyed() == false && IsValid(camperPlayer) == true && camperPlayer->IsValidImpl() == true)
        {
            return camperPlayer->bIsCrouched == false && camperPlayer->IsCrawling() == false && camperPlayer->IsInteracting == false;
        }
    }

    return true;
}

// starts at line 228
bool UDBDCharacterMovementComponent::IsApplyingRandomInput() const
{
    if (CVarWiggleImpulse.GetValueOnGameThread() != 0 && this->_randomInputAmplitude > 0.0f)
    {
        return true;
    }

    return false;
}

// starts at line 237
void UDBDCharacterMovementComponent::OnMovementModeChanged(EMovementMode PreviousMovementMode, uint8 PreviousCustomMode)
{
    Super::OnMovementModeChanged(PreviousMovementMode, PreviousCustomMode);

    if (this->MovementMode == MOVE_Falling)
    {
        if (this->CharacterOwner != nullptr)
        {
            ACamperPlayer* camperPlayer = Cast<ACamperPlayer>(this->CharacterOwner);
            if (camperPlayer != nullptr && IsValid(camperPlayer) == true && camperPlayer->IsActorBeingDestroyed() == false && IsValid(camperPlayer) == true && camperPlayer->IsValidImpl() == true)
            {
                camperPlayer->SetFallFromHeight();
            }
        }
    }
}

// starts at line 251
void UDBDCharacterMovementComponent::SetMovementModifierDetector(UCapsuleComponent* movementModifierDetector)
{
    this->_movementModifierDetector = movementModifierDetector;
    this->RegisterToMovementModifierDetectorOverlap();
}

// starts at line 257
void UDBDCharacterMovementComponent::RegisterToMovementModifierDetectorOverlap()
{
    if (IsValid(this->_movementModifierDetector) == true)
    {
        this->_movementModifierDetector->OnComponentBeginOverlap.AddDynamic(this, &UDBDCharacterMovementComponent::OnMovementModifierDetectorOverlapEnter);
        this->_movementModifierDetector->OnComponentEndOverlap.AddDynamic(this, &UDBDCharacterMovementComponent::OnMovementModifierDetectorOverlapExit);
    }
}

// starts at line 266
void UDBDCharacterMovementComponent::UnregisterFromMovementModifierDetectorOverlap()
{
    if (IsValid(this->_movementModifierDetector) == true)
    {
        this->_movementModifierDetector->OnComponentBeginOverlap.RemoveDynamic(this, &UDBDCharacterMovementComponent::OnMovementModifierDetectorOverlapEnter);
        this->_movementModifierDetector->OnComponentEndOverlap.RemoveDynamic(this, &UDBDCharacterMovementComponent::OnMovementModifierDetectorOverlapExit);
    }
}

// starts at line 276
void UDBDCharacterMovementComponent::OnMovementModifierDetectorOverlapEnter(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    AMovementModifierActor* modifierActor = Cast<AMovementModifierActor>(OtherActor);
    if (IsValid(modifierActor) == true && modifierActor->IsActorBeingDestroyed() == false && IsValid(modifierActor) == true && modifierActor != this->_movementModifierActor)
    {
        this->_movementModifierActor = modifierActor;
    }
}

// starts at line 285
void UDBDCharacterMovementComponent::OnMovementModifierDetectorOverlapExit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    this->_movementModifierActor = nullptr;
}

// starts at line 290
void UDBDCharacterMovementComponent::RefreshMovementModeOnTeleport(UPrimitiveComponent* OldBase, UPrimitiveComponent* NewBase)
{
    if (this->MovementMode != MOVE_Flying)
    {
        Super::RefreshMovementModeOnTeleport(OldBase, NewBase);
    }
}

// starts at line 299
void UDBDCharacterMovementComponent::CalcVelocity(float DeltaTime, float Friction, bool bFluid, float BrakingDeceleration)
{
    if (this->CharacterOwner != nullptr)
    {
        ADBDPlayer* dbdPlayer = Cast<ADBDPlayer>(this->CharacterOwner);
        if (dbdPlayer != nullptr)
        {
            if (IsValid(dbdPlayer) == true && dbdPlayer->IsActorBeingDestroyed() == false && IsValid(dbdPlayer) == true && dbdPlayer->IsValidImpl() == true)
            {
                if (IsValid(dbdPlayer->GetCharacterSnappingComponent()) == true && dbdPlayer->GetCharacterSnappingComponent()->IsSnapping() == true && IsValid(dbdPlayer->GetCharacterSnappingComponent()) == true && dbdPlayer->GetCharacterSnappingComponent()->_snapPosition == true)
                {
                    return;
                }

                Super::CalcVelocity(DeltaTime, Friction, bFluid, BrakingDeceleration);
            }
        }
    }
}
