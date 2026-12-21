UCamperMovementComponent::UCamperMovementComponent(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    this->bCanWalkOffLedges = true;
}

float UCamperMovementComponent::GetMaxSpeed() const
{
    ACamperPlayer* camperPlayer = SafeCast<ACamperPlayer>(this->CharacterOwner);
    if (camperPlayer == nullptr)
    {
        return 0.0f;
    }

    float baseMaxSpeed;
    if (camperPlayer->IsCrawling() == true)
    {
        if (camperPlayer->IsRunning() == true)
        {
            baseMaxSpeed = this->MaxRunSpeedInjured;
        }
        else
        {
            baseMaxSpeed = this->MaxWalkSpeedInjured;
        }
    }
    else if (camperPlayer->IsCrouching() == true)
    {
        baseMaxSpeed = this->MaxWalkSpeedCrouched;
    }
    else
    {
        if (camperPlayer->IsRunning() == true)
        {
            baseMaxSpeed = this->MaxRunSpeed;
        }
        else
        {
            baseMaxSpeed = this->MaxWalkSpeed;
        }
    }

    float currentMaxSpeed = baseMaxSpeed * camperPlayer->GetPerkManager()->GetMultiplicativeModifierValueWithCompoundNegative(EGameplayModifierType::VE_IncreaseAllMovementSpeed, EGameplayModifierSource::VE_All);

    if (camperPlayer->GetIsInteracting() == true)
    {
        currentMaxSpeed = currentMaxSpeed * camperPlayer->_interactingMaxSpeedPercent;
    }

    if (camperPlayer->IsCrouching() == true && camperPlayer->IsHealthy() == true)
    {
        float crouchModifier = camperPlayer->GetPerkManager()->GetPerkModifier(EGameplayModifierType::VE_IncreaseCrouchSpeed, EGameplayModifierSource::VE_All);
        currentMaxSpeed = currentMaxSpeed * (1.0f + crouchModifier);
    }

    float additiveModifier = camperPlayer->GetPerkManager()->GetPerkModifier(EGameplayModifierType::VE_ModifyMovementSpeedAdditive, EGameplayModifierSource::VE_All);
    currentMaxSpeed = currentMaxSpeed + additiveModifier;

    if (camperPlayer->_dropStaggerTimer.GetTimeLeft() > KINDA_SMALL_NUMBER)
    {
        if (IsValid(camperPlayer->DropStaggerMaxSpeed) == true)
        {
            float percentTimeElapsed = camperPlayer->_dropStaggerTimer.GetPercentTimeElapsed();
            float curveValue = camperPlayer->DropStaggerMaxSpeed->GetFloatValue(percentTimeElapsed);
            currentMaxSpeed = currentMaxSpeed * curveValue;
        }
    }

    if (this->_hitSpeedBoostTimer.IsDone() == false)
    {
        if (IsValid(this->OnHitMaxSpeedCurve) == true)
        {
            float percentTimeElapsed = this->_hitSpeedBoostTimer.GetPercentTimeElapsed();
            float curveValue = this->OnHitMaxSpeedCurve->FloatCurve.Eval(percentTimeElapsed, 0.0f);
            currentMaxSpeed = currentMaxSpeed * curveValue;
        }
    }

    if (this->_sprintSpeedBoostDurationTimer.IsDone() == false)
    {
        if (IsValid(this->OnSprintMaxSpeedCurve) == true)
        {
            float percentTimeElapsed = this->_sprintSpeedBoostDurationTimer.GetPercentTimeElapsed();
            float curveValue = this->OnSprintMaxSpeedCurve->FloatCurve.Eval(percentTimeElapsed, 0.0f);
            currentMaxSpeed = currentMaxSpeed * curveValue;
        }
    }

    if (this->_movementModifierActor != nullptr)
    {
        if (IsValid(this->_movementModifierActor) == true && this->_movementModifierActor->IsActorBeingDestroyed() == false && IsValid(this->_movementModifierActor) == true)
        {
            currentMaxSpeed = currentMaxSpeed * this->_movementModifierActor->MaxSpeedMultiplier;
        }
    }

    return currentMaxSpeed;
}

float UCamperMovementComponent::GetMaxAcceleration() const
{
    float maxAcceleration = Super::GetMaxAcceleration();

    if (this->CharacterOwner != nullptr)
    {
        ACamperPlayer* camperPlayer = Cast<ACamperPlayer>(this->CharacterOwner);
        if (camperPlayer != nullptr)
        {
            if (IsValid(camperPlayer) == true && camperPlayer->IsActorBeingDestroyed() == false && IsValid(camperPlayer) == true && camperPlayer->IsValidImpl() == true)
            {
                if (camperPlayer->IsDashing() == true)
                {
                    maxAcceleration = maxAcceleration * this->MaxDashAcceleration;
                }
            }
        }
    }

    return maxAcceleration;
}
