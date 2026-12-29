#include "Core/AetherboundPlayerController.h"
#include "Debug/AetherboundCheatManager.h"

AAetherboundPlayerController::AAetherboundPlayerController()
{
	// Debug console commands (Ab*). Cheat managers are only created in non-shipping builds.
	CheatClass = UAetherboundCheatManager::StaticClass();
}
