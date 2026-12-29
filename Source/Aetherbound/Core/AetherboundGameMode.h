#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "AetherboundGameMode.generated.h"

/** Default game mode. Make a Blueprint child to swap in a Blueprint character (with mesh/animation). */
UCLASS()
class AETHERBOUND_API AAetherboundGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AAetherboundGameMode();
};
