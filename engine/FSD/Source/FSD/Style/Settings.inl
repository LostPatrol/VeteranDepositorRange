// Save fields use stable IDs. Localized labels and row order never enter the save.
void AddFields(UBlueprint* BP)
{
    for (const auto& Group : Sections) for (const auto& F : Group.Fields)
    {
        checkf(!BP->ParentClass->FindPropertyByName(F.Id), TEXT("Inherited field %s"), F.Id);
        auto T = Type(UEdGraphSchema_K2::PC_Boolean);
        FString Initial = F.Initial;
        switch (F.Kind)
        {
        case EField::toggle: break;
        case EField::number: T = Type(UEdGraphSchema_K2::PC_Float); break;
        case EField::text: T = Type(UEdGraphSchema_K2::PC_String); break;
        case EField::key:
            T = Type(UEdGraphSchema_K2::PC_Struct, FInputChord::StaticStruct());
            checkf(FKey(FName(F.Initial)).IsValid(), TEXT("Invalid key %s"), F.Initial);
            Initial = FString::Printf(TEXT("(Key=%s)"), F.Initial);
            break;
        }
        Member(BP,F.Id,T,*Initial);
    }
}

// Enforce the same bounds on a restored save and an edited draft.
UEdGraphPin* Bounded(UEdGraph* G, const FKitField& F, UEdGraphPin* Value)
{
    if (F.Kind == EField::number)
    {
        auto* Clamp = Call(G,UKismetMathLibrary::StaticClass(),TEXT("FClamp"));
        Wire(Value,Clamp,TEXT("Value"));
        Pin(Clamp,TEXT("Min"))->DefaultValue = FString::SanitizeFloat(F.Min);
        Pin(Clamp,TEXT("Max"))->DefaultValue = FString::SanitizeFloat(F.Max);
        return Pin(Clamp,TEXT("ReturnValue"));
    }
    if (F.Kind == EField::text)
    {
        auto* Limit = Call(G,UKismetStringLibrary::StaticClass(),TEXT("Left"));
        Wire(Value,Limit,TEXT("SourceString"));
        Pin(Limit,TEXT("Count"))->DefaultValue = FString::FromInt(F.Limit);
        return Pin(Limit,TEXT("ReturnValue"));
    }
    return Value;
}

UClass* SettingsActor(UClass* SaveClass)
{
    auto* BP = MakeBlueprint(AActor::StaticClass(), Assets[5]);
    AddFields(BP);
    Member(BP,TEXT("KitRevision"),Type(UEdGraphSchema_K2::PC_Int),TEXT("0"));
    for (const auto& M : Metrics)
    {
        checkf(!BP->ParentClass->FindPropertyByName(M.Id),TEXT("Inherited field %s"),M.Id);
        Member(BP,M.Id,Type(UEdGraphSchema_K2::PC_Int),TEXT("0"));
    }
    if (SaveClass)
    {
        auto* G = BP->UbergraphPages[0];
        auto* Exists = Call(G,UGameplayStatics::StaticClass(),TEXT("DoesSaveGameExist"),Pin(BeginPlay(G),TEXT("then")));
        Pin(Exists,TEXT("SlotName"))->DefaultValue = SaveSlot;
        auto* Found = Branch(G,Pin(Exists,TEXT("then")),Pin(Exists,TEXT("ReturnValue")));
        auto* Load = Call(G,UGameplayStatics::StaticClass(),TEXT("LoadGameFromSlot"),Pin(Found,TEXT("then")));
        Pin(Load,TEXT("SlotName"))->DefaultValue = SaveSlot;
        auto* Data = Cast(G,Pin(Load,TEXT("ReturnValue")),SaveClass);
        auto* Ready = Branch(G,Pin(Load,TEXT("then")),Valid(G,Data));
        auto* At = Pin(Ready,TEXT("then"));
        for (const auto& Group : Sections) for (const auto& F : Group.Fields)
            At = Write(G,At,F.Id,Bounded(G,F,Read(G,F.Id,SaveClass,Data)));
        ApplyRange(G,At,nullptr,nullptr);
    }
    auto* Class = Compile(BP);
    Save(BP);
    return Class;
}
