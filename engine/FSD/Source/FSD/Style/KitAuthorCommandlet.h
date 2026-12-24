#pragma once
#include "Commandlets/Commandlet.h"
#include "KitAuthorCommandlet.generated.h"

UCLASS()
class UKitAuthorCommandlet : public UCommandlet
{
    GENERATED_BODY()
public:
    virtual int32 Main(const FString& Params) override;
};
