namespace
{
    void GetStackIDs(TArray<uint16>& OutStackIDs, const TArray<TSharedPtr<BaseState>>& StateStack)
    {
        OutStackIDs.Empty();

        for (const TSharedPtr<BaseState>& StatePtr : StateStack)
        {
            if (StatePtr.Get() != nullptr)
            {
                OutStackIDs.Add(StatePtr->_id);
            }
        }
    }
}

UStateMachine::UStateMachine(const FObjectInitializer& ObjectInitializer)
    : Super(ObjectInitializer)
{
    this->_isDrivingStateMachine = false;
    this->PrimaryComponentTick.bCanEverTick = true;
    this->bReplicates = true;
    this->bWantsInitializeComponent = true;
    this->_initJoinInProgress = false;
    this->_isRunning = false;
    this->_nextStateID = 1;
    this->DebugPrintCurrentStateContinuous = false;
}

void UStateMachine::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
    Super::GetLifetimeReplicatedProps(OutLifetimeProps);
    DOREPLIFETIME(UStateMachine, _netStateIDStackInitial);
}

bool UStateMachine::AddState(TSharedPtr<BaseState> state)
{
    if (state == nullptr)
    {
        UE_LOG(LogSM, Warning, TEXT("%s %s"), *this->GetLogSMPrefix(), TEXT("Cannot pass a nullptr state"));
        return false;
    }

    if (state->_name.IsEmpty())
    {
        UE_LOG(LogSM, Warning, TEXT("%s %s"), *this->GetLogSMPrefix(), TEXT("Cannot add a state with an empty name"));
        return false;
    }

    if (this->StateAlreadyExists(state))
    {
        FString ErrorMessage = FString::Printf(TEXT("State with name %s already exists. Will not add"), *state->_name);
        this->LogSMError(*ErrorMessage);
        return false;
    }

    this->_states.Add(state);
    return true;
}

bool UStateMachine::AddAndSetAsDefaultState(TSharedPtr<BaseState> state)
{
    bool bStateAdded = this->AddState(state);

    if (bStateAdded == true)
    {
        this->_defaultState = state;
        return true;
    }

    return false;
}

bool UStateMachine::StateAlreadyExists(TSharedPtr<BaseState> state) const
{
    if (state == nullptr)
    {
        return false;
    }

    for (const TSharedPtr<BaseState>& ExistingState : this->_states)
    {
        if (ExistingState == nullptr)
        {
            continue;
        }

        if (state->_name.Equals(ExistingState->_name, ESearchCase::IgnoreCase))
        {
            return true;
        }
    }

    return false;
}

TSharedPtr<BaseState> UStateMachine::GetState(const FString& stateName) const
{
    for (const TSharedPtr<BaseState>& ExistingState : this->_states)
    {
        if (ExistingState == nullptr)
        {
            continue;
        }

        if (stateName.Equals(ExistingState->_name, ESearchCase::IgnoreCase))
        {
            return ExistingState;
        }
    }

    return nullptr;
}

TSharedPtr<BaseState> UStateMachine::GetState(uint16 stateID) const
{
    for (const TSharedPtr<BaseState>& ExistingState : this->_states)
    {
        if (ExistingState == nullptr)
        {
            continue;
        }

        if (ExistingState->_id == stateID)
        {
            return ExistingState;
        }
    }

    return nullptr;
}

void UStateMachine::Start()
{
    if (this->_isRunning == true)
    {
        UE_LOG(LogSM, Log, TEXT("state machine already running. Ignoring"));
        return;
    }

    if (this->_defaultState.Get() != nullptr)
    {
        if (this->_isDrivingStateMachine == true)
        {
            this->_currentStateStack.Empty();
            this->PushNewStateStack(this->_defaultState);
        }

        this->_isRunning = true;
    }
    else
    {
        UE_LOG(LogSM, Warning, TEXT("No default state. Cannot run state machine"));
    }
}

void UStateMachine::Stop()
{
    this->_currentStateStack.Empty();
    this->_isRunning = false;
}

void UStateMachine::TickComponent(float deltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
    Super::TickComponent(deltaTime, TickType, ThisTickFunction);

    if (IsValid(this->GetOwner()))
    {
        if (this->_isDrivingStateMachine == true && this->DebugPrintCurrentStateContinuous == true)
        {
            this->DebugPrintCurrentState(deltaTime);
        }

        if (this->_isRunning == true)
        {
            if (this->StateStackShouldChange())
            {
                this->TransitionStates();
            }

            if (this->_currentStateStack.Num() > 0)
            {
                TArray<TSharedPtr<BaseState>> StateStackCopy = this->_currentStateStack;
                this->OnTickStateStack(StateStackCopy, deltaTime);
            }
        }
    }
}

bool UStateMachine::StateStackShouldChange() const
{
    if (this->_isDrivingStateMachine == true)
    {
        return this->FoundTransitionInStateStack();
    }

    bool bIsNetQueueEmpty = this->_netQueue.IsEmpty();
    bool bIsStateStackEmpty = (this->_currentStateStack.Num() == 0);

    if (bIsNetQueueEmpty && bIsStateStackEmpty)
    {
        UE_LOG(LogSM, VeryVerbose, TEXT("%s %s"), *this->GetLogSMPrefix(), TEXT("ReplicaHSMNotInitialized"));
        return false;
    }

    if (bIsNetQueueEmpty == false && bIsStateStackEmpty == true)
    {
        UE_LOG(LogSM, VeryVerbose, TEXT("%s %s"), *this->GetLogSMPrefix(), TEXT("ReplicaHSMJustInitialized"));
        return true;
    }

    if (bIsNetQueueEmpty == false && bIsStateStackEmpty == false)
    {
        this->LogSMVerbose(TEXT("states are changing. Current situation:"));
        this->LogStateStack();
        return true;
    }

    return false;
}

TArray<TSharedPtr<BaseState>> UStateMachine::StackStateAndAllDefaultSubStates(TSharedPtr<BaseState> parentState) const
{
    TArray<TSharedPtr<BaseState>> result;
    result.Add(parentState);

    TSharedPtr<BaseState> CurrentState = parentState;

    while (true)
    {
        TSharedPtr<BaseState> subState = CurrentState->GetDefaultSubState();

        if (subState.Get() == nullptr)
        {
            break;
        }

        result.Add(subState);
        CurrentState = subState;
    }

    return result;
}

void UStateMachine::TransitionStates()
{
    if (this->_isDrivingStateMachine == true)
    {
        this->AuthorityTransitionStates();
    }
    else
    {
        TArray<uint16> newStackIDs;

        while (this->_netQueue.IsEmpty() == false)
        {
            this->_netQueue.Dequeue(newStackIDs);
            this->ReplicaTransitionStates(newStackIDs);
        }
    }
}

void UStateMachine::OnTickStateStack(TArray<TSharedPtr<BaseState>> stateStack, float deltaTime) const
{
    for (const TSharedPtr<BaseState>& State : stateStack)
    {
        if (State.Get() != nullptr)
        {
            State->TickState(this->GetOwner(), deltaTime);
        }
    }
}

void UStateMachine::OnEnterStateStack(TArray<TSharedPtr<BaseState>> stateStack) const
{
    for (const TSharedPtr<BaseState>& State : stateStack)
    {
        if (State.Get() != nullptr)
        {
            State->EnterState(this->GetOwner());
        }
    }
}

bool UStateMachine::FoundTransitionInStateStack() const
{
    for (const TSharedPtr<BaseState>& CurrentState : this->_currentStateStack)
    {
        if (CurrentState.Get() == nullptr)
        {
            continue;
        }

        TSharedPtr<BaseState> DestState = CurrentState->FindTransitionState(this->GetOwner());

        if (DestState.Get() != nullptr)
        {
            UE_LOG(LogSM, VeryVerbose, TEXT("%s, Found transition from state %s to state %s"),
                   *this->GetMachineType(), *CurrentState->_name, *DestState->_name);
            return true;
        }
    }

    return false;
}

void UStateMachine::UpdateReplicatedValues()
{
    TArray<uint16> stackIDs;
    GetStackIDs(stackIDs, this->_currentStateStack);

    if (this->GetOwner()->Role == ROLE_Authority)
    {
        FString stateStackStr = this->GetStateStackIDsString(stackIDs);
        FString logMessage = FString::Printf(TEXT("Multicasting a state change to (%s)"), *stateStackStr);
        UE_LOG(LogSM, VeryVerbose, TEXT("%s %s"), *this->GetLogSMPrefix(), *logMessage);

        this->Multicast_SetStateStack(stackIDs);
    }
    else
    {
        FString stateStackStr = this->GetStateStackIDsString(stackIDs);
        FString logMessage = FString::Printf(TEXT("Sending to server a state change to (%s)"), *stateStackStr);
        UE_LOG(LogSM, VeryVerbose, TEXT("%s %s"), *this->GetLogSMPrefix(), *logMessage);

        this->Server_SetStateStack(stackIDs);
    }

    this->_netStateIDStackInitial = stackIDs;
}

void UStateMachine::ReplicaSetStateStack(const TArray<uint16>& netStateIDStack)
{
    if (netStateIDStack.Num() > 0)
    {
        FString statesString;
        TSharedPtr<BaseState> currentState = this->GetState(netStateIDStack[0]);

        if (currentState.Get() != nullptr)
        {
            statesString = currentState->_name;

            for (int32 i = 1; i < netStateIDStack.Num(); ++i)
            {
                uint16 stateID = netStateIDStack[i];
                TSharedPtr<BaseState> parentState = currentState;

                TSharedPtr<BaseState> foundSubState = nullptr;
                for (const TSharedPtr<BaseState>& subState : parentState->_subStates)
                {
                    if (subState.Get() != nullptr && subState->_id == stateID)
                    {
                        foundSubState = subState;
                        break;
                    }
                }

                currentState = foundSubState;

                if (currentState.Get() != nullptr)
                {
                    statesString += TEXT("->");
                    statesString += currentState->_name;
                }
                else
                {
                    break;
                }
            }
        }

        FString stateStackIDsStr = this->GetStateStackIDsString(netStateIDStack);
        FString logMessage = FString::Printf(TEXT("Got RPC call. State stack change. %s (%s)"), *statesString, *stateStackIDsStr);
        UE_LOG(LogSM, VeryVerbose, TEXT("%s %s"), *this->GetLogSMPrefix(), *logMessage);
    }

    this->_netQueue.Enqueue(netStateIDStack);
}

void UStateMachine::Multicast_SetStateStack_Implementation(const TArray<uint16>& netStateIDStack)
{
    if (this->_isDrivingStateMachine == false)
    {
        this->ReplicaSetStateStack(netStateIDStack);
    }
}

void UStateMachine::Server_SetStateStack_Implementation(const TArray<uint16>& netStateIDStack)
{
    this->Multicast_SetStateStack(netStateIDStack);
}

void UStateMachine::NetIDStackChanged()
{
    if (this->_initJoinInProgress == false)
    {
        this->_initJoinInProgress = true;
        this->_netQueue.Enqueue(this->_netStateIDStackInitial);
    }
}

void UStateMachine::AuthorityTransitionStates()
{
    this->AuthorityPopSubstatesOfTransitioningState();

    TSharedPtr<BaseState> exitingState = this->_currentStateStack.Pop();
    TSharedPtr<BaseState> destinationState = exitingState->FindTransitionState(this->GetOwner());

    exitingState->ExitState(this->GetOwner());

    if (destinationState.Get() != nullptr)
    {
        this->PushNewStateStack(destinationState);
    }
    else
    {
        UE_LOG(LogSM, Warning, TEXT("Internal error. Transitioning to a nullptr state."));
    }
}

void UStateMachine::ReplicaTransitionStates(const TArray<uint16>& newStackIDs)
{
    TArray<uint16> oldStackIDs;
    GetStackIDs(oldStackIDs, this->_currentStateStack);

    FString newStackStr = this->GetStateStackIDsString(newStackIDs);
    FString oldStackStr = this->GetStateStackIDsString(oldStackIDs);
    FString logMessage = FString::Printf(TEXT("Transitioning from (%s) to (%s)"), *oldStackStr, *newStackStr);
    UE_LOG(LogSM, VeryVerbose, TEXT("%s %s"), *this->GetLogSMPrefix(), *logMessage);

    int32 depthToPop = 0;
    if (oldStackIDs.Num() > 0)
    {
        int32 compareDepth = FMath::Min(oldStackIDs.Num(), newStackIDs.Num());
        for (int32 i = 0; i < compareDepth; ++i)
        {
            if (oldStackIDs[i] != newStackIDs[i])
            {
                break;
            }
            depthToPop++;
        }

        this->PopUpToDepth(depthToPop);

        TSharedPtr<BaseState> exitingState = this->_currentStateStack.Pop();
        exitingState->ExitState(this->GetOwner());
    }

    TArray<TSharedPtr<BaseState>> subStack = this->GetStateStack(depthToPop, newStackIDs);
    TArray<TSharedPtr<BaseState>> subStackCopy = subStack;

    this->OnEnterStateStack(subStackCopy);
    this->_currentStateStack.Append(subStack);
}

TArray<TSharedPtr<BaseState>> UStateMachine::GetStateStack(int32 depth, const TArray<uint16>& netStateIDStack) const
{
    TArray<TSharedPtr<BaseState>> result;

    if (depth >= netStateIDStack.Num())
    {
        return result;
    }

    TSharedPtr<BaseState> CurrentState = this->GetState(netStateIDStack[depth]);

    if (CurrentState.Get() != nullptr)
    {
        result.Add(CurrentState);

        for (int32 i = depth + 1; i < netStateIDStack.Num(); ++i)
        {
            uint16 targetSubStateID = netStateIDStack[i];
            TSharedPtr<BaseState> foundSubState = nullptr;

            for (const TSharedPtr<BaseState>& subState : CurrentState->_subStates)
            {
                if (subState.Get() != nullptr && subState->_id == targetSubStateID)
                {
                    foundSubState = subState;
                    break;
                }
            }

            if (foundSubState.Get() != nullptr)
            {
                result.Add(foundSubState);
                CurrentState = foundSubState;
            }
            else
            {
                break;
            }
        }
    }

    return result;
}

void UStateMachine::AuthorityPopSubstatesOfTransitioningState()
{
    int32 depthToPop = this->_currentStateStack.Num();

    for (int32 i = 0; i < this->_currentStateStack.Num(); ++i)
    {
        TSharedPtr<BaseState> currentState = this->_currentStateStack[i];

        if (currentState.Get() == nullptr)
        {
            continue;
        }

        TSharedPtr<BaseState> transitionState = currentState->FindTransitionState(this->GetOwner());

        if (transitionState.Get() != nullptr)
        {
            depthToPop = i;
            break;
        }
    }

    this->PopUpToDepth(depthToPop);
}

void UStateMachine::PushNewStateStack(TSharedPtr<BaseState> state)
{
    TArray<TSharedPtr<BaseState>> subStack = this->StackStateAndAllDefaultSubStates(state);
    TArray<TSharedPtr<BaseState>> subStackCopy = subStack;

    this->OnEnterStateStack(subStackCopy);
    this->_currentStateStack.Append(subStack);
    this->UpdateReplicatedValues();
    this->LogStateStack();
}

void UStateMachine::PopUpToDepth(int32 depthToPop)
{
    while (this->_currentStateStack.Num() > depthToPop + 1)
    {
        int32 IndexToPop = this->_currentStateStack.Num() - 1;
        TSharedPtr<BaseState> PoppedState = this->_currentStateStack[IndexToPop];

        this->_currentStateStack.RemoveAt(IndexToPop, 1, true);

        if (PoppedState.Get() != nullptr)
        {
            FString exitLogMessage = FString::Printf(TEXT("<Exiting state %s>"), *PoppedState->_name);

            if (this->DebugPrintCurrentStateContinuous)
            {
                FString prefix = FString::Printf(TEXT("[%s][%s]"), *this->GetOwner()->GetName(), *this->GetMachineType());
                UE_LOG(LogSM, Verbose, TEXT("%s %s"), *prefix, *exitLogMessage);
            }

            PoppedState->OnExit(this->GetOwner());
        }
    }
}

void UStateMachine::LogStateStack() const
{
    if (UE_LOG_ACTIVE(LogSM, VeryVerbose))
    {
        FString NamesString = this->GetStateStackNamesString(this->_currentStateStack);
        UE_LOG(LogSM, VeryVerbose, TEXT("%s %s"), *this->GetLogSMPrefix(), *NamesString);

        FString IDsString = this->GetStateStackIDsString(this->_currentStateStack);
        UE_LOG(LogSM, VeryVerbose, TEXT("%s %s"), *this->GetLogSMPrefix(), *IDsString);
    }
}

FString UStateMachine::GetStateStackNamesString(const TArray<TSharedPtr<BaseState>>& stateStack) const
{
    FString result = TEXT("States: ");

    for (int32 i = 0; i < stateStack.Num(); ++i)
    {
        const TSharedPtr<BaseState>& state = stateStack[i];

        if (state.Get() != nullptr)
        {
            result += state->_name;
            result += TEXT(", ");
        }
    }

    return result;
}

FString UStateMachine::GetStateStackIDsString(const TArray<TSharedPtr<BaseState>>& stateStack) const
{
    TArray<uint16> ids;

    for (const TSharedPtr<BaseState>& StatePtr : stateStack)
    {
        if (StatePtr.Get() != nullptr)
        {
            ids.Add(StatePtr->_id);
        }
    }

    return this->GetStateStackIDsString(ids);
}

FString UStateMachine::GetStateStackIDsString(const TArray<uint16>& stateStackIDs) const
{
    FString result = TEXT("IDS: ");

    for (int32 i = 0; i < stateStackIDs.Num(); ++i)
    {
        uint16 stateID = stateStackIDs[i];
        result += FString::FromInt(stateID);
        result += TEXT(", ");
    }

    return result;
}

void UStateMachine::SetDrivingStateMachine(bool isDrivingStateMachine)
{
    this->_isDrivingStateMachine = isDrivingStateMachine;
}

FString UStateMachine::GetMachineType() const
{
    const TCHAR* NetworkRole = (this->GetOwner()->Role == ROLE_Authority) ? TEXT("SERVER") : TEXT("CLIENT");
    const TCHAR* LogicRole = (this->_isDrivingStateMachine == true) ? TEXT("MASTER") : TEXT("SLAVE");

    return FString::Printf(TEXT("%s %s"), NetworkRole, LogicRole);
}

void UStateMachine::DebugPrintCurrentState(float time) const
{
    FString StackNames = this->GetStateStackNamesString(this->_currentStateStack);
    FString DebugMessage = FString::Printf(TEXT("Current State stack: %s"), *StackNames);

    if (GEngine != nullptr)
    {
        GEngine->AddOnScreenDebugMessage(-1, time, FColor::Red, DebugMessage);
    }
}

FString UStateMachine::GetLogSMPrefix() const
{
    FString MachineType = this->GetMachineType();
    FString OwnerName = this->GetOwner()->GetName();

    return FString::Printf(TEXT("[%s][%s]"), *OwnerName, *MachineType);
}

void UStateMachine::LogSMError(const TCHAR* message) const
{
    if (UE_LOG_ACTIVE(LogSM, Warning))
    {
        FString Prefix = this->GetLogSMPrefix();
        UE_LOG(LogSM, Warning, TEXT("%s %s"), *Prefix, message);
    }
}

void UStateMachine::LogSMVerbose(const TCHAR* message) const
{
    if (UE_LOG_ACTIVE(LogSM, VeryVerbose))
    {
        FString Prefix = this->GetLogSMPrefix();
        UE_LOG(LogSM, VeryVerbose, TEXT("%s %s"), *Prefix, message);
    }
}

void UStateMachine::LogSMLog(const TCHAR* message) const
{
    if (UE_LOG_ACTIVE(LogSM, Verbose))
    {
        FString Prefix = this->GetLogSMPrefix();
        UE_LOG(LogSM, Verbose, TEXT("%s %s"), *Prefix, message);
    }
}
