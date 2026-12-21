// starts at line 20
void USlasherStateMachine::InitializeComponent()
{
    // Call the parent component's initialization method
    Super::InitializeComponent();

    // The extensive memory allocation and SharedPointerInternals reference controller setup
    // found in the disassembly represents the expanded standard Unreal Engine macro MakeShareable.

    // Create the intro state and set it as the default state
    TSharedPtr<BaseState> stateIntro = MakeShareable(new PlayerStateIntro(PlayerStates::INTRO, this));
    this->AddAndSetAsDefaultState(stateIntro);

    // Create and add the navigation state
    TSharedPtr<BaseState> stateNavigation = MakeShareable(new SlasherStateNavigation(PlayerStates::NAVIGATION, this));
    this->AddState(stateNavigation);

    // Create and add the interaction state
    TSharedPtr<BaseState> stateInteraction = MakeShareable(new PlayerStateInteraction(this));
    this->AddState(stateInteraction);

    // Create and add the swap interaction state
    TSharedPtr<BaseState> stateSwapInteraction = MakeShareable(new PlayerStateSwapInteraction(PlayerStates::SWAPINTERACTION, this));
    this->AddState(stateSwapInteraction);

    // Create and add the attack slash state
    TSharedPtr<BaseState> stateAttackSlash = MakeShareable(new PlayerStateAttackSlash(this));
    this->AddState(stateAttackSlash);

    // Create and add the attack pounce state
    TSharedPtr<BaseState> stateAttackPounce = MakeShareable(new PlayerStateAttackPounce(this));
    this->AddState(stateAttackPounce);

    // Create and add the attack chainsaw state
    TSharedPtr<BaseState> stateAttackChainsaw = MakeShareable(new PlayerStateAttackChainsaw(this));
    this->AddState(stateAttackChainsaw);

    // Create and add the attack lunge state
    TSharedPtr<BaseState> stateAttackLunge = MakeShareable(new PlayerStateAttackLunge(this));
    this->AddState(stateAttackLunge);

    // Create and add the attack blink state
    TSharedPtr<BaseState> stateAttackBlink = MakeShareable(new PlayerStateAttackBlink(this));
    this->AddState(stateAttackBlink);

    // Create and add the interrupting state
    TSharedPtr<BaseState> stateInterrupting = MakeShareable(new PlayerStateInterrupting(this));
    this->AddState(stateInterrupting);

    // Create and add the blink state
    TSharedPtr<BaseState> stateBlink = MakeShareable(new PlayerStateBlink(PlayerStates::BLINK, this));
    this->AddState(stateBlink);

    // Create and add the blink window state
    TSharedPtr<BaseState> stateBlinkWindow = MakeShareable(new PlayerStateBlinkChainWindow(PlayerStates::BLINKWINDOW, this));
    this->AddState(stateBlinkWindow);

    // Create and add the blink cooldown state
    TSharedPtr<BaseState> stateBlinkCooldown = MakeShareable(new PlayerStateBlinkCooldown(PlayerStates::BLINKCOOLDOWN, this));
    this->AddState(stateBlinkCooldown);
}
