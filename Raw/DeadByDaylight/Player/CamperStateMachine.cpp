void UCamperStateMachine::InitializeComponent()
{
    Super::InitializeComponent();

    TSharedPtr<BaseState> stateIntro = MakeShareable(new PlayerStateIntro(this));
    this->AddAndSetAsDefaultState(stateIntro);

    TSharedPtr<BaseState> stateNavigation = MakeShareable(new CamperStateNavigation(this));
    this->AddState(stateNavigation);

    TSharedPtr<BaseState> stateInteraction = MakeShareable(new PlayerStateInteraction(this));
    this->AddState(stateInteraction);

    TSharedPtr<BaseState> stateSwapInteraction = MakeShareable(new PlayerStateSwapInteraction(this));
    this->AddState(stateSwapInteraction);

    TSharedPtr<BaseState> stateGuidedAction = MakeShareable(new CamperStateGuidedAction(this));
    this->AddState(stateGuidedAction);

    TSharedPtr<BaseState> stateDead = MakeShareable(new CamperStateDead(this));
    this->AddState(stateDead);

    TSharedPtr<BaseState> stateEscaped = MakeShareable(new CamperStateEscaped(this));
    this->AddState(stateEscaped);

    TSharedPtr<BaseState> stateImmobilized = MakeShareable(new CamperStateImmobilized(this));
    this->AddState(stateImmobilized);

    TSharedPtr<BaseState> statePulledFromCloset = MakeShareable(new CamperStatePulledFromCloset(this));
    this->AddState(statePulledFromCloset);

    TSharedPtr<BaseState> stateInterrupting = MakeShareable(new PlayerStateInterrupting(this));
    this->AddState(stateInterrupting);
}
