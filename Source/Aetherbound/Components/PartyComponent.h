#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Creatures/AetherkinBase.h"
#include "PartyComponent.generated.h"

UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UPartyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPartyComponent();

	UFUNCTION(BlueprintCallable)
	bool AddAetherkin(AAetherkinBase* Aetherkin);

	UFUNCTION(BlueprintCallable)
	bool RemoveAetherkin(AAetherkinBase* Aetherkin);

	UFUNCTION(BlueprintCallable)
	AAetherkinBase* GetAetherkinAt(int32 Index) const;

	UFUNCTION(BlueprintCallable)
	int32 GetPartySize() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party")
	int32 MaxPartySize = 6;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Party")
	TArray<TObjectPtr<AAetherkinBase>> Party;
};