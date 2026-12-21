void FDBDAnalogCursor::CenterCursor()
{
    // Retrieve the current GameViewport from the global engine pointer
    UGameViewportClient* GameViewport = GEngine->GameViewport;

    // Verify the GameViewport pointer is valid
    if (IsValid(GameViewport) == true)
    {
        FViewport* Viewport = GameViewport->Viewport;

        // Ensure the underlying FViewport is instantiated
        if (Viewport != nullptr)
        {
            // Get the size of the viewport
            // VTable offset 0x10 corresponds to FViewport::GetSizeXY()
            FIntPoint ViewportSize = Viewport->GetSizeXY();

            // Calculate the exact center of the screen
            int32 CenterX = (int32)(ViewportSize.X * 0.5f);
            int32 CenterY = (int32)(ViewportSize.Y * 0.5f);

            // Set the mouse cursor to the calculated center coordinates
            // VTable offset 0xd8 corresponds to FViewport::SetMouse()
            GEngine->GameViewport->Viewport->SetMouse(CenterX, CenterY);
        }
    }

    // Update the cursor state after centering it
    this->UpdateCursor();
}




bool FDBDAnalogCursor::HandleAnalogInputEvent(FSlateApplication& SlateApp, const FAnalogInputEvent& InAnalogInputEvent)
{
    // Determine if the input originates from a gamepad by checking the KeyCode.
    this->IsUsingGamePad = (InAnalogInputEvent.KeyCode == 0);

    // Update the internal state or position of the cursor
    this->UpdateCursor();

    // Pass the input event down to the base Unreal Engine analog cursor class to retain default behavior
    return FAnalogCursor::HandleAnalogInputEvent(SlateApp, InAnalogInputEvent);
}




bool FDBDAnalogCursor::HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
    // Determine if the input originates from a gamepad by checking the raw KeyCode.
    this->IsUsingGamePad = (InKeyEvent.KeyCode == 0);

    // Refresh the internal state and/or position of the cursor
    this->UpdateCursor();

    // Pass the input event down to the base Unreal Engine analog cursor class to retain standard functionality
    return FAnalogCursor::HandleKeyDownEvent(SlateApp, InKeyEvent);
}




bool FDBDAnalogCursor::HandleKeyUpEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
    // Determine if the input originates from a gamepad by checking the raw KeyCode.
    this->IsUsingGamePad = (InKeyEvent.KeyCode == 0);

    // Refresh the internal state and/or position of the cursor
    this->UpdateCursor();

    // Cache the incoming key event into the internal _lastKeyEvent struct.
    this->_lastKeyEvent = InKeyEvent;

    // Pass the input event down to the base Unreal Engine analog cursor class to retain standard functionality
    return FAnalogCursor::HandleKeyUpEvent(SlateApp, InKeyEvent);
}




bool FDBDAnalogCursor::HandleMouseMoveEvent(FSlateApplication& SlateApp, const FPointerEvent& MouseEvent)
{
    // A mouse movement explicitly indicates the user is relying on a standard mouse, 
    // so we disable the gamepad flag.
    this->IsUsingGamePad = false;

    // Refresh the internal state and/or position of the cursor
    this->UpdateCursor();

    // Pass the input event down to the base Unreal Engine analog cursor class.
    // (Restored the true base class call obscured by linker Identical Code Folding)
    return FAnalogCursor::HandleMouseMoveEvent(SlateApp, MouseEvent);
}




void FDBDAnalogCursor::LockHorizontal(bool isLockedOnHorizontal)
{
    // Update the internal flag indicating whether horizontal movement is locked
    this->_isLockedOnHorizontal = isLockedOnHorizontal;

    // Refresh the internal state and/or position of the cursor to apply the lock
    this->UpdateCursor();
}




void FDBDAnalogCursor::LockVertical(bool isLockedOnVertical)
{
    // Update the internal flag indicating whether vertical movement is locked
    this->_isLockedOnVertical = isLockedOnVertical;

    // Refresh the internal state and/or position of the cursor to apply the lock
    this->UpdateCursor();
}




void FDBDAnalogCursor::MoveCursorBy(int32 moveByX, int32 moveByY)
{
    // Retrieve the GameViewport from the global GEngine pointer
    UGameViewportClient* GameViewport = GEngine->GameViewport;

    // Verify the GameViewport pointer is valid
    if (IsValid(GameViewport) == false)
    {
        return;
    }

    FViewport* Viewport = GameViewport->Viewport;

    // Ensure the underlying FViewport is instantiated
    if (Viewport == nullptr)
    {
        return;
    }

    // Calculate the new X position by adding the requested delta to the current X
    // VTable offset 0xb0 corresponds to FViewport::GetMouseX()
    int32 newMouseX = moveByX + Viewport->GetMouseX();

    // Calculate the new Y position by adding the requested delta to the current Y
    // The compiler redundantly fetches the Viewport from GEngine here
    // VTable offset 0xb8 corresponds to FViewport::GetMouseY()
    int32 newMouseY = moveByY + GEngine->GameViewport->Viewport->GetMouseY();

    // Apply the newly calculated mouse coordinates
    // VTable offset 0xd8 corresponds to FViewport::SetMouse()
    GEngine->GameViewport->Viewport->SetMouse(newMouseX, newMouseY);
}




void FDBDAnalogCursor::SetCursorSpeeds(float defaultSpeed, float stickySpeed)
{
    // Update the internal property for the cursor's standard movement speed
    this->_cursorDefaultSpeed = defaultSpeed;

    // Update the internal property for the cursor's speed when passing over sticky UI elements
    this->_cursorStickySpeed = stickySpeed;
}




void FDBDAnalogCursor::SetCursorStickySpeed(float stickySpeed)
{
    // Update the internal property for the cursor's speed when interacting with sticky UI elements.
    // The decompiler mistakenly labeled 'this' as a PhysX class due to identical memory offsets.
    this->_cursorStickySpeed = stickySpeed;
}




void FDBDAnalogCursor::SetGameInstance(UDBDGameInstance* gameInstance)
{
    // Store the game instance used to access the local player controller and root movie.
    this->_gameInstance = gameInstance;
}




void FDBDAnalogCursor::SetStickines(uint8_t isSticky)
{
    // Assign the incoming stickiness value to the class member variable.
    // Offset 0x49 based on disassembly [rcx+0x49]
    this->IsSticky = isSticky;

    // Trigger the update logic for the cursor to reflect the new state.
    // This is a tailcall in disassembly, represented here as a standard call.
    this->UpdateCursor();
}




void FDBDAnalogCursor::Tick(float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor, 0> Cursor)
{
    // Call the base class Tick implementation.
    // FAnalogCursor is the parent class of FDBDAnalogCursor.
    FAnalogCursor::Tick(DeltaTime, SlateApp, Cursor);

    // Clamp the CurrentOffset.X value between 0.0f and 1.0f.
    // Offset 0x10 based on disassembly [rbx+0x10].
    if (this->CurrentOffset.X < 0.0f)
    {
        this->CurrentOffset.X = 0.0f;
    }

    if (this->CurrentOffset.X > 1.0f)
    {
        this->CurrentOffset.X = 1.0f;
    }

    // Clamp the CurrentOffset.Y value between 0.0f and 1.0f.
    // Offset 0x14 based on disassembly [rbx+0x14].
    if (this->CurrentOffset.Y < 0.0f)
    {
        this->CurrentOffset.Y = 0.0f;
    }

    if (this->CurrentOffset.Y > 1.0f)
    {
        this->CurrentOffset.Y = 1.0f;
    }
}




void FDBDAnalogCursor::UpdateCursor()
{
    // Validate the game instance before proceeding.
    if (IsValid(this->_gameInstance) == false)
    {
        return;
    }

    // Retrieve and validate the local player controller.
    APlayerController* playerController = this->_gameInstance->GetLocalPlayerController();
    if (IsValid(playerController) == false || playerController->IsActorBeingDestroyed() == true || IsValid(playerController) == false)
    {
        return;
    }

    // Retrieve the DeadByDaylight-specific player controller and validate it.
    ADBDPlayerControllerBase* dbdPlayerController = Cast<ADBDPlayerControllerBase>(this->_gameInstance->GetLocalPlayerController());
    if (IsValid(dbdPlayerController) == false || dbdPlayerController->IsActorBeingDestroyed() == true || IsValid(dbdPlayerController) == false)
    {
        return;
    }

    // Default control mode is Mouse/Keyboard (0).
    EControlMode NewControlMode = static_cast<EControlMode>(0);

    if (this->IsUsingGamePad == false)
    {
        // Handling Mouse/Keyboard input.
        this->SetMaxSpeed(this->_cursorDefaultSpeed);

        // 0xF (15) is likely a custom cursor type for DBD or standard 'None/Default'.
        dbdPlayerController->CurrentMouseCursor = 0xF;
    }
    else
    {
        // Handling Gamepad input.
        float StickMagnitude = 0.0f;

        // Calculate magnitude of the analog stick input: sqrt(X^2 + Y^2).
        if (this->IsSticky == true)
        {
            float X = this->AnalogValues[0].X;
            float Y = this->AnalogValues[0].Y;
            StickMagnitude = FMath::Sqrt((X * X) + (Y * Y));
        }

        // If the cursor is "sticky" and input is below the ignore threshold, apply stickiness.
        if (this->IsSticky == true && StickMagnitude < this->_cursorStickIgnore)
        {
            float FinalSpeedX = this->_cursorStickySpeed;
            float FinalSpeedY = this->_cursorStickySpeed;

            // Zero out speed on axes that are currently locked.
            if (this->_isLockedOnVertical == true)
            {
                FinalSpeedY = 0.0f;
            }
            if (this->_isLockedOnHorizontal == true)
            {
                FinalSpeedX = 0.0f;
            }

            this->SetMaxSpeed(FinalSpeedX, FinalSpeedY);

            // Update cursor visual: 9 = Vertical Lock, 10 = Horizontal/Both Lock.
            uint8_t StickyCursorType = 9;
            if (this->_isLockedOnVertical == true || this->_isLockedOnHorizontal == true)
            {
                StickyCursorType = 10;
            }
            dbdPlayerController->CurrentMouseCursor = StickyCursorType;
        }
        else
        {
            // Default gamepad speed when not sticky or moving fast.
            this->SetMaxSpeed(this->_cursorDefaultSpeed);
            dbdPlayerController->CurrentMouseCursor = 8; // 8 = Hand/Grab cursor.
        }

        // Check if we should switch to Gamepad Control Mode (1).
        if (IsValid(this->_gameInstance->GetRootMovie()) == true && IsValid(this->_gameInstance->GetRootMovie()->m_ScreenController) == true)
        {
            NewControlMode = static_cast<EControlMode>(1); // XBOX / Gamepad Mode.
        }
    }

    // Apply the determined Control Mode to the Screen Controller.
    if (IsValid(this->_gameInstance->GetRootMovie()) == true && IsValid(this->_gameInstance->GetRootMovie()->m_ScreenController) == true)
    {
        this->_gameInstance->GetRootMovie()->m_ScreenController->SetActiveViewsControlMode(NewControlMode);
    }
}




void FDBDAnalogCursor::SetCursorStickIgnore(float value)
{
    // Assign the new ignore threshold to the class member variable.
    // Offset 0x54 based on disassembly [rcx+0x54]
    this->_cursorStickIgnore = value;
}




void FDBDAnalogCursor::SetCursorDefaultSpeed(float value)
{
    // Assign the incoming float value to the default speed member variable.
    // Offset 0x4c based on disassembly [rcx+0x4c]
    this->_cursorDefaultSpeed = value;
}