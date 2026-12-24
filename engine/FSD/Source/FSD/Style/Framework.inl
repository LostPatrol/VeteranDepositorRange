// Hub actors and interface packages come from the optional installed framework.
constexpr TCHAR HubClassPath[] = TEXT("/Game/ModHub/Mod_ModHub.Mod_ModHub_C");
constexpr TCHAR RegistrarPath[] = TEXT("/Game/VeteranDepositorRange/BP_VdrHub.BP_VdrHub_C");
constexpr TCHAR HubClassField[] = TEXT("VdrOptionalHubClass");
constexpr TCHAR HubPollEvent[] = TEXT("FindVdrHub");

// Resolves the editor interface by the exact path provided by the live Mod Hub.
UClass* HubInterface(const TCHAR* Name)
{
    const auto Path = FString::Printf(TEXT("/Game/_ModHub/%s.%s_C"), Name, Name);
    auto* Interface = LoadClass<UInterface>(nullptr, *Path);
    checkf(Interface, TEXT("Missing Mod Hub editor interface %s"), *Path);
    return Interface;
}

// Retrieves the result of a Mod Hub interface graph implemented by this asset.
UK2Node_FunctionResult* HubResult(UBlueprint* Blueprint, const TCHAR* Name)
{
    for (const auto& Interface : Blueprint->ImplementedInterfaces)
    {
        for (auto* Graph : Interface.Graphs)
        {
            if (Graph->GetFName() != FName(Name)) { continue; }
            TArray<UK2Node_FunctionResult*> Results;
            Graph->GetNodesOfClass(Results);
            if (Results.Num()) { return Results[0]; }
        }
    }
    checkf(false, TEXT("Missing Hub result %s"), Name);
    return nullptr;
}

// Sets a text default through the K2 schema.
void TextDefault(UEdGraphNode* Node, const TCHAR* Name, const TCHAR* Text)
{
    GetDefault<UEdGraphSchema_K2>()->TrySetDefaultText(*Pin(Node, Name), FText::FromString(Text));
}

// Uses the game's current language when opening or refreshing the page.
UEdGraphPin* Chinese(UEdGraph* Graph)
{
    auto* Language = Call(Graph, UKismetInternationalizationLibrary::StaticClass(), TEXT("GetCurrentLanguage"));
    auto* Prefix = Call(Graph, UKismetStringLibrary::StaticClass(), TEXT("StartsWith"));
    Wire(Pin(Language, TEXT("ReturnValue")), Prefix, TEXT("SourceString"));
    Pin(Prefix, TEXT("InPrefix"))->DefaultValue = TEXT("zh");
    return Pin(Prefix, TEXT("ReturnValue"));
}

// Updates a widget label in either English or Simplified Chinese.
UEdGraphPin* SetLabel(UEdGraph* Graph, UEdGraphPin* Exec, const TCHAR* Widget, UEdGraphPin* IsChinese,
    const TCHAR* English, const TCHAR* Simplified)
{
    auto* Choose = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("SelectString"));
    Pin(Choose, TEXT("A"))->DefaultValue = Simplified;
    Pin(Choose, TEXT("B"))->DefaultValue = English;
    Wire(IsChinese, Choose, TEXT("bPickA"));
    auto* ToText = Call(Graph, UKismetTextLibrary::StaticClass(), TEXT("Conv_StringToText"));
    Wire(Pin(Choose, TEXT("ReturnValue")), ToText, TEXT("InString"));
    auto* Set = Call(Graph, UTextBlock::StaticClass(), TEXT("SetText"), Exec);
    Wire(Read(Graph, Widget), Set, TEXT("self"));
    Wire(Pin(ToText, TEXT("ReturnValue")), Set, TEXT("InText"));
    return Pin(Set, TEXT("then"));
}

// Creates an editable widget member with legible text over the Hub background.
UTextBlock* Label(UWidgetTree* Tree, const TCHAR* Name, const TCHAR* Text, int32 Size)
{
    auto* Item = Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(), Name);
    Item->bIsVariable = true;
    Item->SetText(FText::FromString(Text));
    auto Font = Item->Font;
    Font.Size = Size;
    Item->SetFont(Font);
    Item->SetAutoWrapText(true);
    Item->SetColorAndOpacity(FSlateColor(FLinearColor(0.94f, 0.92f, 1.0f)));
    return Item;
}

// Schedules a reflected no-argument function on a world-owned object.
UEdGraphPin* Schedule(UEdGraph* Graph, UEdGraphPin* Exec, UEdGraphPin* Target, const TCHAR* Name, const TCHAR* Seconds, bool Loop = false)
{
    auto* Timer = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("K2_SetTimer"), Exec);
    Wire(Target, Timer, TEXT("Object"));
    Pin(Timer, TEXT("FunctionName"))->DefaultValue = Name;
    Pin(Timer, TEXT("Time"))->DefaultValue = Seconds;
    Pin(Timer, TEXT("bLooping"))->DefaultValue = Loop ? TEXT("true") : TEXT("false");
    return Pin(Timer, TEXT("then"));
}

// Stops a timer started by function name on the corresponding object.
UEdGraphPin* ClearSchedule(UEdGraph* Graph, UEdGraphPin* Exec, UEdGraphPin* Target, const TCHAR* Name)
{
    auto* Clear = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("K2_ClearTimer"), Exec);
    Wire(Target, Clear, TEXT("Object"));
    Pin(Clear, TEXT("FunctionName"))->DefaultValue = Name;
    return Pin(Clear, TEXT("then"));
}
