#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "PartyComponent.generated.h"

class AAetherkinBase;

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FOnPartyChanged);

/** The player's bonded Aetherkin (max 6). */
UCLASS(ClassGroup=(Aetherbound), meta=(BlueprintSpawnableComponent))
class AETHERBOUND_API UPartyComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UPartyComponent();

	/** Adds the Aetherkin and sets it to Bonded. Fails if full, null or already in the party. */
	UFUNCTION(BlueprintCallable, Category = "Party")
	bool AddAetherkin(AAetherkinBase* Aetherkin);

	UFUNCTION(BlueprintCallable, Category = "Party")
	bool RemoveAetherkin(AAetherkinBase* Aetherkin);

	UFUNCTION(BlueprintPure, Category = "Party")
	AAetherkinBase* GetAetherkinAt(int32 Index) const;

	UFUNCTION(BlueprintPure, Category = "Party")
	int32 GetPartySize() const;

	UFUNCTION(BlueprintPure, Category = "Party")
	bool IsFull() const;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Party", meta = (ClampMin = "1"))
	int32 MaxPartySize = 6;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Party")
	TArray<TObjectPtr<AAetherkinBase>> Party;

	UPROPERTY(BlueprintAssignable, Category = "Party|Events")
	FOnPartyChanged OnPartyChanged;
};
