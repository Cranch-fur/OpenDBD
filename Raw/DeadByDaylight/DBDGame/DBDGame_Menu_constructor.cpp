void __fastcall ADBDGame_Menu::ADBDGame_Menu(ADBDGame_Menu* this, const FObjectInitializer* ObjectInitializer)
{
	AGameMode::AGameMode(this, ObjectInitializer);
	this->StartWithSlasher = 1;
	this->_introCamPlayed = 0;
	this->__vftable = (ADBDGame_Menu_vtbl*)&ADBDGame_Menu::`vftable';
	this->_gameIntroSteps = EGameIntroSteps::Idling;
	this->PlayerControllerClass.Class = ADBDPlayerController_Menu::GetPrivateStaticClass(L"/Script/DeadByDaylight");
	this->PlayerStateClass.Class = ADBDPlayerState_Menu::GetPrivateStaticClass(L"/Script/DeadByDaylight");
}