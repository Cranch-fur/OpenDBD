void __fastcall FDBDAnalogCursor::FDBDAnalogCursor(FDBDAnalogCursor* this)
{
	FAnalogCursor::FAnalogCursor(this);
	this->IsUsingGamePad = 0;
	this->IsSticky = 0;
	this->__vftable = (FDBDAnalogCursor_vtbl*)&FDBDAnalogCursor::vftable;
	this->_cursorDefaultSpeed = 1800.0f;
	this->_cursorStickySpeed = 950.0f;
	this->_cursorStickIgnore = 2.0f;
	this->_lastKeyEvent.ModifierKeys = FModifierKeysState();
	this->_lastKeyEvent.__vftable = (FKeyEvent_vtbl*)&FKeyEvent::vftable;
	this->_lastKeyEvent.UserIndex = 0;
	this->_lastKeyEvent.bIsRepeat = 0;
	this->_lastKeyEvent.EventPath = 0;
	this->_lastKeyEvent.Key.KeyName.CompositeComparisonValue = 0;
	this->_lastKeyEvent.Key.KeyDetails.Object = 0;
	this->_lastKeyEvent.Key.KeyDetails.SharedReferenceCount.ReferenceController = 0;
	*(_QWORD*)&this->_lastKeyEvent.CharacterCode = 0;
	*(_WORD*)&this->_isLockedOnVertical = 0;
	this->_currentUserIndex = -1;
}