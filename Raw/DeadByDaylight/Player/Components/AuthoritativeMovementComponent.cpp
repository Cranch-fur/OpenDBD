// starts at line 41
UAuthoritativeMovementComponent::UAuthoritativeMovementComponent(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer) // Call to the base class constructor UActorComponent
{
    // Enable component ticking and start with tick enabled.
    // In UE4's FTickFunction, these bits map to bCanEverTick (2) and bStartWithTickEnabled (4).
    this->PrimaryComponentTick.bCanEverTick = true;
    this->PrimaryComponentTick.bStartWithTickEnabled = true;

    // Initialize boolean flags to false.
    this->_enabled = false;
    this->_registeredToOverlap = false;
}

// starts at line 47
void UAuthoritativeMovementComponent::BeginDestroy()
{
    this->UnregisterFromOverlap();
    this->UnregisterFromPawnDetectorOverlap();

    Super::BeginDestroy();
}

// starts at line 54
void UAuthoritativeMovementComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    if (this->_enabled == false)
    {
        return;
    }

    int32 offset = 0;

    // CVarEnableAnyAuthoritativeMovement check
    static IConsoleVariable* CVarEnableAnyAuthoritativeMovement = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.EnableAnyAuthoritativeMovement"));
    if (CVarEnableAnyAuthoritativeMovement->GetInt() == 0)
    {
        return;
    }

    this->PrintAuthoritativeMovementEnabled();

    // Remove invalid players based on the predicate
    this->_playersToPush.RemoveAll([](ADBDPlayer* Player)
    {
        if (IsValid(Player) == false || Player->IsActorBeingDestroyed() == true || Player->IsValidImpl() == false)
        {
            return true;
        }

        return false;
    });

    TArray<ADBDPlayer*> overlappingPlayersCopy = this->_playersToPush;

    const TArray<AActor*>* MoveIgnoreActors = this->GetMoveIgnoreActors();
    this->PrintIgnores(MoveIgnoreActors, offset);

    ADBDPlayer* OwnerPrivate = Cast<ADBDPlayer>(this->GetOwner());

    if (OwnerPrivate->CanAuthoritativePush() == false)
    {
        return;
    }

    for (int32 i = 0; i < overlappingPlayersCopy.Num(); i++)
    {
        ADBDPlayer* currentOverlappingPlayer = overlappingPlayersCopy[i];

        if (IsValid(currentOverlappingPlayer) == false || currentOverlappingPlayer->IsActorBeingDestroyed() == true || currentOverlappingPlayer->IsValidImpl() == false)
        {
            continue;
        }

        if (currentOverlappingPlayer->CanBeAuthoritativePushed() == true)
        {
            bool bShouldIgnore = false;

            if (MoveIgnoreActors != nullptr)
            {
                if (MoveIgnoreActors->Contains(currentOverlappingPlayer) == true)
                {
                    bShouldIgnore = true;
                }
            }

            if (bShouldIgnore == false)
            {
                if (this->_stopIgnorePlayerOnEndOverlap.Contains(currentOverlappingPlayer) == false)
                {
                    this->PrintMove(currentOverlappingPlayer, offset);
                    this->MoveOverlappingPlayer(DeltaTime, currentOverlappingPlayer);
                }
            }
        }
    }
}

// starts at line 99
void UAuthoritativeMovementComponent::MoveOverlappingPlayer(float deltaTime, ADBDPlayer* otherPlayer)
{
    if (this->HasAuthority() == false)
    {
        return;
    }

    UCapsuleComponent* capsule = this->GetCapsule();
    if (IsValid(capsule) == false)
    {
        return;
    }

    if (IsValid(otherPlayer) == false || otherPlayer->IsActorBeingDestroyed() == true || otherPlayer->IsValidImpl() == false)
    {
        return;
    }

    UCapsuleComponent* otherCapsule = otherPlayer->GetCapsuleComponent();
    if (IsValid(otherCapsule) == false)
    {
        return;
    }

    // GetActorLocation() handles a null RootComponent by returning FVector::ZeroVector.
    ADBDPlayer* character = this->GetCharacter();
    FVector thisTranslation = character->GetActorLocation();
    FVector otherTranslation = otherPlayer->GetActorLocation();

    FVector direction = otherTranslation - thisTranslation;
    direction.Z = 0.0f;

    float thisRadius = capsule->GetScaledCapsuleRadius();
    float otherRadius = otherCapsule->GetScaledCapsuleRadius();

    float distanceSquared = direction.SizeSquared2D();
    float distance = FMath::Sqrt(distanceSquared);

    float overlapAmount = (thisRadius + otherRadius) - distance;

    if (overlapAmount > 0.0001f)
    {
        FVector forceDirection = FVector::ZeroVector;

        if (distanceSquared >= 0.00000001f)
        {
            forceDirection = direction.GetSafeNormal2D();
        }

        UPawnMovementComponent* movementComponent = otherPlayer->GetMovementComponent();
        if (IsValid(movementComponent) == true)
        {
            if (movementComponent->IsA(UCharacterMovementComponent::StaticClass()) == true)
            {
                UCharacterMovementComponent* characterMovement = Cast<UCharacterMovementComponent>(movementComponent);

                static IConsoleVariable* CVarAuthoritativeMovementForceFactor = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.AuthoritativeMovementForce"));
                float maxForce = CVarAuthoritativeMovementForceFactor->GetFloat();

                static IConsoleVariable* CVarAuthoritativeMovementForceFactorMin = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.AuthoritativeMovementForceMin"));
                float minForce = CVarAuthoritativeMovementForceFactorMin->GetFloat();

                float overlapRatio = overlapAmount / (otherRadius + thisRadius);
                float forceMagnitude = (overlapRatio * (maxForce - minForce)) + minForce;

                FVector appliedForce = forceDirection * forceMagnitude;

                characterMovement->AddForce(appliedForce);
            }
        }
    }
}

// starts at line 125
void UAuthoritativeMovementComponent::SetEnabled(bool value)
{
    if (this->_enabled == value)
    {
        return;
    }

    this->_enabled = value;

    if (value == true)
    {
        if (this->_registeredToOverlap == false)
        {
            this->RegisterToOverlap();
        }

        return;
    }

    this->_playersToPush.RemoveAll([](ADBDPlayer* player)
    {
        if (IsValid(player) == false || player->IsActorBeingDestroyed() == true || player->IsValidImpl() == false)
        {
            return true;
        }

        return false;
    });

    if (this->_playersToPush.Num() <= 0)
    {
        return;
    }

    for (int32 i = 0; i < this->_playersToPush.Num(); ++i)
    {
        ADBDPlayer* player = this->_playersToPush[i];

        if (IsValid(player) == true && player->IsActorBeingDestroyed() == false && player->IsValidImpl() == true)
        {
            this->SetIgnorePlayerCollisionUntilEndOverlap(player, true);

            ADBDPlayer* ownerPlayer = Cast<ADBDPlayer>(this->GetOwner());
            if (IsValid(ownerPlayer) == true && ownerPlayer->IsActorBeingDestroyed() == false && ownerPlayer->IsValidImpl() == true)
            {
                UAuthoritativeMovementComponent* otherAuthMoveComp = player->_authoritativeMovementComponent;
                otherAuthMoveComp->SetIgnorePlayerCollisionUntilEndOverlap(ownerPlayer, true);
            }
        }
    }
}

// starts at line 175
void UAuthoritativeMovementComponent::SetIgnorePlayerCollisionUntilEndOverlap(ADBDPlayer* otherPlayer, bool ignore)
{
    ADBDPlayer* ownerPlayer = Cast<ADBDPlayer>(this->GetOwner());

    if (IsValid(ownerPlayer) == false || ownerPlayer->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (ownerPlayer->IsValidImpl() == false)
    {
        return;
    }

    if (otherPlayer == nullptr)
    {
        return;
    }

    if (IsValid(otherPlayer) == false || otherPlayer->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (otherPlayer->IsValidImpl() == false)
    {
        return;
    }

    if (ownerPlayer == otherPlayer)
    {
        return;
    }

    if (ignore == true)
    {
        if (this->_stopIgnorePlayerOnEndOverlap.Contains(otherPlayer) == false)
        {
            this->_stopIgnorePlayerOnEndOverlap.AddUnique(otherPlayer);
            ownerPlayer->AuthoritativeMovementIgnoreActorAdd(otherPlayer);
        }
    }
    else
    {
        if (this->_stopIgnorePlayerOnEndOverlap.Contains(otherPlayer) == true)
        {
            this->_stopIgnorePlayerOnEndOverlap.Remove(otherPlayer);
            ownerPlayer->AuthoritativeMovementIgnoreActorRemove(otherPlayer);
        }
    }
}

// starts at line 193
const TArray<AActor*>* UAuthoritativeMovementComponent::GetMoveIgnoreActors() const
{
    UCapsuleComponent* capsule = this->GetCapsule();

    if (IsValid(capsule) == false)
    {
        return nullptr;
    }

    return &capsule->MoveIgnoreActors;
}

// starts at line 203
void UAuthoritativeMovementComponent::OnOverlapEnter(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool bFromSweep, const FHitResult& SweepResult)
{
    ADBDPlayer* ownerPlayer = Cast<ADBDPlayer>(this->GetOwner());

    if (IsValid(ownerPlayer) == false || ownerPlayer->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (ownerPlayer->IsValidImpl() == false)
    {
        return;
    }

    if (OtherActor == nullptr)
    {
        return;
    }

    ADBDPlayer* otherPlayer = Cast<ADBDPlayer>(OtherActor);
    if (otherPlayer == nullptr)
    {
        return;
    }

    if (IsValid(otherPlayer) == false || otherPlayer->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (otherPlayer->IsValidImpl() == false)
    {
        return;
    }

    if (otherPlayer == ownerPlayer)
    {
        return;
    }

    if (this->_playersToPush.Contains(otherPlayer) == false)
    {
        this->_playersToPush.Add(otherPlayer);
    }
}

// starts at line 217
void UAuthoritativeMovementComponent::OnOverlapExit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    ADBDPlayer* ownerPlayer = Cast<ADBDPlayer>(this->GetOwner());

    if (IsValid(ownerPlayer) == false || ownerPlayer->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (ownerPlayer->IsValidImpl() == false)
    {
        return;
    }

    if (OtherActor == nullptr)
    {
        return;
    }

    ADBDPlayer* otherPlayer = Cast<ADBDPlayer>(OtherActor);
    if (otherPlayer == nullptr)
    {
        return;
    }

    if (IsValid(otherPlayer) == false || otherPlayer->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (otherPlayer->IsValidImpl() == false)
    {
        return;
    }

    if (otherPlayer == ownerPlayer)
    {
        return;
    }

    this->_playersToPush.Remove(otherPlayer);
}

// starts at line ???
void UAuthoritativeMovementComponent::OnPawnDetectorOverlapEnter(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex, bool, const FHitResult&)
{
    // Empty implementation. The native function is not present in the binary/HLIL
    // (the compiler omitted it, and execOnPawnDetectorOverlapEnter does not call it).
    return;
}

// starts at line 235
void UAuthoritativeMovementComponent::OnPawnDetectorOverlapExit(UPrimitiveComponent* HitComponent, AActor* OtherActor, UPrimitiveComponent* OtherComp, int32 OtherBodyIndex)
{
    ADBDPlayer* ownerPlayer = Cast<ADBDPlayer>(this->GetOwner());

    if (IsValid(ownerPlayer) == false || ownerPlayer->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (ownerPlayer->IsValidImpl() == false)
    {
        return;
    }

    if (OtherActor == nullptr)
    {
        return;
    }

    ADBDPlayer* otherPlayer = Cast<ADBDPlayer>(OtherActor);
    if (otherPlayer == nullptr)
    {
        return;
    }

    if (IsValid(otherPlayer) == false || otherPlayer->IsActorBeingDestroyed() == true)
    {
        return;
    }

    if (otherPlayer->IsValidImpl() == false)
    {
        return;
    }

    this->SetIgnorePlayerCollisionUntilEndOverlap(otherPlayer, false);
}

// starts at line 248
void UAuthoritativeMovementComponent::RegisterToOverlap()
{
    UCapsuleComponent* capsule = this->GetCapsule();

    if (IsValid(capsule) == false)
    {
        return;
    }

    if (this->_registeredToOverlap == false)
    {
        capsule->OnComponentBeginOverlap.AddDynamic(this, &UAuthoritativeMovementComponent::OnOverlapEnter);
        capsule->OnComponentEndOverlap.AddDynamic(this, &UAuthoritativeMovementComponent::OnOverlapExit);

        this->_registeredToOverlap = true;
    }
}

// starts at line 261
void UAuthoritativeMovementComponent::UnregisterFromOverlap()
{
    UCapsuleComponent* capsule = this->GetCapsule();

    if (IsValid(capsule) == false)
    {
        return;
    }

    if (this->_registeredToOverlap == true)
    {
        capsule->OnComponentBeginOverlap.RemoveDynamic(this, &UAuthoritativeMovementComponent::OnOverlapEnter);
        capsule->OnComponentEndOverlap.RemoveDynamic(this, &UAuthoritativeMovementComponent::OnOverlapExit);

        this->_registeredToOverlap = false;
    }
}

// starts at line 271
void UAuthoritativeMovementComponent::SetPawnDetector(UCapsuleComponent* pawnDetector)
{
    this->_pawnDetector = pawnDetector;
    this->RegisterToPawnDetectorOverlap();
}

// starts at line 277
void UAuthoritativeMovementComponent::RegisterToPawnDetectorOverlap()
{
    if (IsValid(this->_pawnDetector) == false)
    {
        return;
    }

    this->_pawnDetector->OnComponentBeginOverlap.AddDynamic(this, &UAuthoritativeMovementComponent::OnPawnDetectorOverlapEnter);
    this->_pawnDetector->OnComponentEndOverlap.AddDynamic(this, &UAuthoritativeMovementComponent::OnPawnDetectorOverlapExit);
}

// starts at line 286
void UAuthoritativeMovementComponent::UnregisterFromPawnDetectorOverlap()
{
    if (IsValid(this->_pawnDetector) == false)
    {
        return;
    }

    this->_pawnDetector->OnComponentBeginOverlap.RemoveDynamic(this, &UAuthoritativeMovementComponent::OnPawnDetectorOverlapEnter);
    this->_pawnDetector->OnComponentEndOverlap.RemoveDynamic(this, &UAuthoritativeMovementComponent::OnPawnDetectorOverlapExit);
}

// starts at line 295
bool UAuthoritativeMovementComponent::HasAuthority() const
{
    AActor* ownerActor = this->GetOwner();

    if (IsValid(ownerActor) == true && ownerActor->IsActorBeingDestroyed() == false)
    {
        return ownerActor->Role == ROLE_Authority;
    }

    return false;
}

// starts at line 305
ADBDPlayer* UAuthoritativeMovementComponent::GetCharacter() const
{
    return Cast<ADBDPlayer>(this->GetOwner());
}

// starts at line 310
UCapsuleComponent* UAuthoritativeMovementComponent::GetCapsule() const
{
    ADBDPlayer* ownerPlayer = Cast<ADBDPlayer>(this->GetOwner());

    if (IsValid(ownerPlayer) == false || ownerPlayer->IsActorBeingDestroyed() == true)
    {
        return nullptr;
    }

    if (ownerPlayer->IsValidImpl() == false)
    {
        return nullptr;
    }

    return ownerPlayer->GetCapsuleComponent();
}

// starts at line 326
void UAuthoritativeMovementComponent::PrintAuthoritativeMovementEnabled() const
{
    static IConsoleVariable* CVarDebugAuthoritativeMovement = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.DebugAuthoritativeMovement"));

    if (CVarDebugAuthoritativeMovement->GetInt() != 0)
    {
        FString objectName = this->GetFName().ToString();
        const TCHAR* enabledStateStr = dbd::ToTCHAR(this->_enabled);
        FString debugMessage = FString::Printf(TEXT("[%s] AuthoritativeMovement : [%s]"), *objectName, enabledStateStr);

        if (GEngine != nullptr)
        {
            GEngine->AddOnScreenDebugMessage(this->GetUniqueID(), -1.0f, FColor::White, debugMessage, true, FVector2D::UnitVector);
        }
    }
}

// starts at line 342
void UAuthoritativeMovementComponent::PrintIgnores(const TArray<AActor*>* ignoreActors, int32& offset) const
{
    static IConsoleVariable* CVarDebugAuthoritativeMovement = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.DebugAuthoritativeMovement"));

    if (CVarDebugAuthoritativeMovement->GetInt() != 0 && ignoreActors != nullptr)
    {
        for (int32 i = 0; i < ignoreActors->Num(); ++i)
        {
            AActor* actor = (*ignoreActors)[i];
            TWeakObjectPtr<AActor> weakActor = actor;

            if (weakActor.IsValid() == true)
            {
                offset++;

                FString actorName = weakActor.Get()->GetFName().ToString();
                FString thisName = this->GetFName().ToString();
                FString debugMessage = FString::Printf(TEXT("[%s] ignores [%s]"), *thisName, *actorName);

                if (GEngine != nullptr)
                {
                    uint64 displayKey = this->GetUniqueID() + offset;
                    GEngine->AddOnScreenDebugMessage(displayKey, -1.0f, FColor::White, debugMessage, true, FVector2D::UnitVector);
                }
            }
        }
    }
}

// starts at line 367
void UAuthoritativeMovementComponent::PrintMove(ADBDPlayer* const otherCharacter, int32& inOutOffset) const
{
    static IConsoleVariable* CVarDebugAuthoritativeMovement = IConsoleManager::Get().FindConsoleVariable(TEXT("dbd.DebugAuthoritativeMovement"));

    if (CVarDebugAuthoritativeMovement->GetInt() != 0)
    {
        inOutOffset++;

        FString otherCharacterName = otherCharacter->GetFName().ToString();
        FString thisName = this->GetFName().ToString();
        FString debugMessage = FString::Printf(TEXT("[%s] moves [%s]"), *thisName, *otherCharacterName);

        if (GEngine != nullptr)
        {
            uint64 displayKey = this->GetUniqueID() + inOutOffset;
            GEngine->AddOnScreenDebugMessage(displayKey, -1.0f, FColor::White, debugMessage, true, FVector2D::UnitVector);
        }
    }
}

// starts at line 389
bool UAuthoritativeMovementComponent::IsIgnoringActor(AActor* actor)
{
    if (this->_stopIgnorePlayerOnEndOverlap.Contains(actor) == true)
    {
        return true;
    }

    if (this->_ignorePlayers.Contains(actor) == true)
    {
        return true;
    }

    return false;
}
