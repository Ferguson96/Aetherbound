#include "AetherkinTypes.h"

FString FStoredAetherkin::GetFullName() const
{
	return AetherAffinity::MakeName(Nickname, Affinity, EvolutionStage);
}

namespace AetherAffinity
{
	static bool Beats(EAetherAffinity A, EAetherAffinity B)
	{
		switch (A)
		{
		case EAetherAffinity::Water:	return B == EAetherAffinity::Fire;
		case EAetherAffinity::Fire:		return B == EAetherAffinity::Air;
		case EAetherAffinity::Air:		return B == EAetherAffinity::Earth;
		case EAetherAffinity::Earth:	return B == EAetherAffinity::Water;
		case EAetherAffinity::Shadow:	return B == EAetherAffinity::Light;
		case EAetherAffinity::Light:	return B == EAetherAffinity::Shadow;
		default:						return false;
		}
	}

	float GetDamageMultiplier(EAetherAffinity Attacker, EAetherAffinity Defender)
	{
		if (Beats(Attacker, Defender))
		{
			return 1.5f;
		}
		return Beats(Defender, Attacker) ? 0.67f : 1.f;
	}

	EHybridResonance GetHybrid(EAetherAffinity A, EAetherAffinity B)
	{
		auto Is = [A, B](EAetherAffinity X, EAetherAffinity Y) { return (A == X && B == Y) || (A == Y && B == X); };

		if (Is(EAetherAffinity::Fire, EAetherAffinity::Water))		return EHybridResonance::Steam;
		if (Is(EAetherAffinity::Fire, EAetherAffinity::Earth))		return EHybridResonance::Magma;
		if (Is(EAetherAffinity::Water, EAetherAffinity::Earth))		return EHybridResonance::Growth;
		if (Is(EAetherAffinity::Water, EAetherAffinity::Air))		return EHybridResonance::Storm;
		if (Is(EAetherAffinity::Shadow, EAetherAffinity::Light))	return EHybridResonance::Twilight;
		return EHybridResonance::None;
	}

	FLinearColor GetColor(EAetherAffinity Affinity)
	{
		switch (Affinity)
		{
		case EAetherAffinity::Fire:		return FLinearColor(1.f, 0.2f, 0.03f);
		case EAetherAffinity::Water:	return FLinearColor(0.05f, 0.35f, 1.f);
		case EAetherAffinity::Earth:	return FLinearColor(0.35f, 0.2f, 0.06f);
		case EAetherAffinity::Air:		return FLinearColor(0.6f, 0.95f, 0.9f);
		case EAetherAffinity::Shadow:	return FLinearColor(0.12f, 0.02f, 0.2f);
		case EAetherAffinity::Light:	return FLinearColor(1.f, 0.9f, 0.4f);
		default:						return FLinearColor(0.5f, 0.5f, 0.5f);
		}
	}

	FString MakeName(const FString& Nickname, EAetherAffinity Affinity, int32 EvolutionStage)
	{
		const TCHAR* Prefix = EvolutionStage >= 2 ? TEXT("Elder ") : EvolutionStage == 1 ? TEXT("Greater ") : TEXT("");
		const FString BaseName = Nickname.IsEmpty() ? FString::Printf(TEXT("%s Aetherkin"), *ToString(Affinity)) : Nickname;
		return FString::Printf(TEXT("%s%s"), Prefix, *BaseName);
	}

	FString ToString(EAetherAffinity Affinity)
	{
		return StaticEnum<EAetherAffinity>()->GetNameStringByValue(static_cast<int64>(Affinity));
	}

	FString ToString(EHybridResonance Hybrid)
	{
		return StaticEnum<EHybridResonance>()->GetNameStringByValue(static_cast<int64>(Hybrid));
	}
}
