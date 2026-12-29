#include "Core/AetherboundGameMode.h"
#include "Core/AetherboundPlayerController.h"
#include "AetherboundCharacter.h"

AAetherboundGameMode::AAetherboundGameMode()
{
	DefaultPawnClass = AAetherboundCharacter::StaticClass();
	PlayerControllerClass = AAetherboundPlayerController::StaticClass();
}
