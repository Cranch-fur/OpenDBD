// starts at line 16
PawnBaseState::PawnBaseState(const FString& name, UStateMachine* stateMachine)
    : DBDBaseState(name, stateMachine)
{ }

APawn* PawnBaseState::GetPawn() const
{
    if (this->_stateMachine.IsValid() == true)
    {
        AActor* owner = this->_stateMachine->GetOwner();
        if (owner != nullptr)
        {
            if (IsValid(owner) == true && owner->IsActorBeingDestroyed() == false && IsValid(owner) == true)
            {
                return SafeCast<APawn>(this->_stateMachine->GetOwner());
            }
        }
    }

    return nullptr;
}

// starts at line 26
bool PawnBaseState::IsLocallyControlled() const
{
    // Retrieve the pawn associated with this state
    APawn* pawn = this->GetPawn();

    // Verify that the pawn pointer is valid
    if (pawn == nullptr)
    {
        // Return false if there is no valid pawn
        return false;
    }

    // Call the virtual function IsLocallyControlled on the pawn
    return pawn->IsLocallyControlled();
}
