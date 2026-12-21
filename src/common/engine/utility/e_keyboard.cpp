#include "common/engine/utility/e_keyboard.h"

EKeyboard::EKeyboard() : m_bKeyboardHold(false) {}

void EKeyboard::LoadKeyboard() {}

void EKeyboard::UnloadKeyboard() {}

void EKeyboard::UpdateKeyboard() {}

bool EKeyboard::IsKeyboardPresent() { return false; }

int EKeyboard::GetToggles() { return 0; }

int EKeyboard::GetModifiers() { return 0; }

bool EKeyboard::ReadKeyboardEvent(EKeyboardEvent*) { return false; }

void EKeyboard::SetLayout(int) {}
