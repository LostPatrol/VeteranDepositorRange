// Declare the authoring commandlet and the stock Shipping reflection names.
#pragma once

#include "Commandlets/Commandlet.h"
#include "Components/ActorComponent.h"
#include "Engine/DataAsset.h"
#include "RangeAuthor.generated.h"

UCLASS(BlueprintType)
class UPawnStat : public UDataAsset
{
    GENERATED_BODY()
};

UCLASS(BlueprintType)
class UPawnStatsComponent : public UActorComponent
{
    GENERATED_BODY()
public:
    UFUNCTION(BlueprintPure)
    float GetStatValue(UPawnStat* Stat) const { return 0.f; }
};
UCLASS()
class URangeAuthorCommandlet : public UCommandlet
{
    GENERATED_BODY()

public:
    // Generate the two Blueprints or filter their cooked asset registry.
    int32 Main(const FString& Params) override;
};
