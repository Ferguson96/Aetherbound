#include "Core/AetherboundGameMode.h"
#include "Core/AetherboundPlayerController.h"
#include "AetherboundCharacter.h"
#include "UI/AetherboundHUD.h"

AAetherboundGameMode::AAetherboundGameMode()
{
	DefaultPawnClass = AAetherboundCharacter::StaticClass();
	PlayerControllerClass = AAetherboundPlayerController::StaticClass();
	HUDClass = AAetherboundHUD::StaticClass();
}
