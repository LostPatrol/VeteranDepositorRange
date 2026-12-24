// Locates an expected K2 pin by its reflected name.
UEdGraphPin* Pin(UEdGraphNode* Node, const TCHAR* Name)
{
    auto* Found = Node->FindPin(Name);
    checkf(Found, TEXT("Missing pin %s in %s"), Name, *Node->GetName());
    return Found;
}

// Connects pins using the engine's normal graph type checks.
void Wire(UEdGraphPin* From, UEdGraphPin* To)
{
    checkf(GetDefault<UEdGraphSchema_K2>()->TryCreateConnection(From, To), TEXT("Cannot connect %s to %s"),
        *From->PinName.ToString(), *To->PinName.ToString());
}

// Connects an output to one named input.
void Wire(UEdGraphPin* From, UEdGraphNode* To, const TCHAR* Name) { Wire(From, Pin(To, Name)); }

// Adds an authoring node and places it in the editor graph.
template<class T> T* Node(UEdGraph* Graph)
{
    auto* Item = NewObject<T>(Graph);
    Graph->AddNode(Item, false, false);
    Item->CreateNewGuid();
    Item->NodePosX = (Graph->Nodes.Num() % 6) * 340;
    Item->NodePosY = (Graph->Nodes.Num() / 6) * 230;
    return Item;
}

// Adds a call to a reflected engine or generated function.
UK2Node_CallFunction* Call(UEdGraph* Graph, UClass* Class, const TCHAR* Name, UEdGraphPin* Exec = nullptr)
{
    const auto* Function = Class->FindFunctionByName(Name);
    checkf(Function, TEXT("Missing function %s.%s"), *Class->GetName(), Name);
    auto* Item = Node<UK2Node_CallFunction>(Graph);
    Item->SetFromFunction(Function);
    Item->AllocateDefaultPins();
    if (Exec) { Wire(Exec, Item, TEXT("execute")); }
    return Item;
}

// Makes the standard Blueprint object, integer, or struct pin type.
FEdGraphPinType Type(FName Category, UObject* Subtype = nullptr)
{
    FEdGraphPinType Result;
    Result.PinCategory = Category;
    Result.PinSubCategoryObject = Subtype;
    return Result;
}

// Creates a Blueprint from an engine class for this package's own mount.
UBlueprint* MakeBlueprint(UClass* Parent, const TCHAR* Name, EBlueprintType Kind = BPTYPE_Normal)
{
    const auto Path = FString(Mount) + Name;
    auto* Package = CreatePackage(*Path);
    return FKismetEditorUtilities::CreateBlueprint(Parent, Package, Name, Kind, UBlueprint::StaticClass(),
        UBlueprintGeneratedClass::StaticClass(), TEXT("KitAuthor"));
}

// Saves the generated asset in the existing engine project's content tree.
void Save(UObject* Object)
{
    auto* Package = Object->GetOutermost();
    Package->MarkPackageDirty();
    const auto Path = FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension());
    check(UPackage::SavePackage(Package, Object, RF_Public | RF_Standalone, *Path));
}



// Compiles a graph before exposing its generated class to callers.
UClass* Compile(UBlueprint* Blueprint)
{
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    FKismetEditorUtilities::CompileBlueprint(Blueprint);
    checkf(Blueprint->Status != BS_Error && Blueprint->GeneratedClass, TEXT("Compile failed for %s"), *Blueprint->GetName());
    return Blueprint->GeneratedClass;
}

// Adds one typed member with a cookable default value.
void Member(UBlueprint* Blueprint, const TCHAR* Name, const FEdGraphPinType& PinType, const TCHAR* Default = TEXT(""))
{
    if (FBlueprintEditorUtils::FindNewVariableIndex(Blueprint, Name) == INDEX_NONE)
    {
        check(FBlueprintEditorUtils::AddMemberVariable(Blueprint, Name, PinType, Default));
    }
}

// Starts an independently callable Blueprint function graph.
UK2Node_FunctionEntry* Function(UBlueprint* Blueprint, const TCHAR* Name)
{
    auto* Graph = FBlueprintEditorUtils::CreateNewGraph(Blueprint, Name, UEdGraph::StaticClass(), UEdGraphSchema_K2::StaticClass());
    FBlueprintEditorUtils::AddFunctionGraph(Blueprint, Graph, true, static_cast<UClass*>(nullptr));
    TArray<UK2Node_FunctionEntry*> Entries;
    Graph->GetNodesOfClass(Entries);
    check(Entries.Num() == 1);
    return Entries[0];
}

// Creates a reflected event override on a Blueprint graph.
UK2Node_Event* Event(UEdGraph* Graph, UClass* Owner, const TCHAR* Name)
{
    auto* Item = Node<UK2Node_Event>(Graph);
    Item->EventReference.SetExternalMember(Name, Owner);
    Item->bOverrideFunction = true;
    Item->AllocateDefaultPins();
    return Item;
}

// Runs a locally spawned actor's normal startup event.
UK2Node_Event* BeginPlay(UEdGraph* Graph) { return Event(Graph, AActor::StaticClass(), TEXT("ReceiveBeginPlay")); }

// Returns the Blueprint's current actor, widget, or object.
UEdGraphPin* Self(UEdGraph* Graph)
{
    auto* Item = Node<UK2Node_Self>(Graph);
    Item->AllocateDefaultPins();
    return Pin(Item, TEXT("self"));
}

// Uses a typed cast without adding an execution branch.
UEdGraphPin* Cast(UEdGraph* Graph, UEdGraphPin* Object, UClass* Class)
{
    auto* Item = Node<UK2Node_DynamicCast>(Graph);
    Item->TargetType = Class;
    Item->SetPurity(true);
    Item->AllocateDefaultPins();
    Wire(Object, Item->GetCastSourcePin());
    return Item->GetCastResultPin();
}

// Reads a local member or a field on a typed target.
UEdGraphPin* Read(UEdGraph* Graph, const TCHAR* Name, UClass* Class = nullptr, UEdGraphPin* Target = nullptr)
{
    auto* Item = Node<UK2Node_VariableGet>(Graph);
    if (Class) { Item->VariableReference.SetExternalMember(Name, Class); }
    else { Item->VariableReference.SetSelfMember(Name); }
    Item->AllocateDefaultPins();
    if (Target) { Wire(Target, Item, TEXT("self")); }
    return Pin(Item, Name);
}

// Writes one local or external Blueprint field.
UEdGraphPin* Write(UEdGraph* Graph, UEdGraphPin* Exec, const TCHAR* Name, UEdGraphPin* Value,
    UClass* Class = nullptr, UEdGraphPin* Target = nullptr)
{
    auto* Item = Node<UK2Node_VariableSet>(Graph);
    if (Class) { Item->VariableReference.SetExternalMember(Name, Class); }
    else { Item->VariableReference.SetSelfMember(Name); }
    Item->AllocateDefaultPins();
    Wire(Exec, Item, TEXT("execute"));
    Wire(Value, Item, Name);
    if (Target) { Wire(Target, Item, TEXT("self")); }
    return Pin(Item, TEXT("then"));
}

// Branches on a completed pure expression.
UK2Node_IfThenElse* Branch(UEdGraph* Graph, UEdGraphPin* Exec, UEdGraphPin* Condition)
{
    auto* Item = Node<UK2Node_IfThenElse>(Graph);
    Item->AllocateDefaultPins();
    Wire(Exec, Item, TEXT("execute"));
    Wire(Condition, Item, TEXT("Condition"));
    return Item;
}

// Tests a World-owned actor or local SaveGame object.
UEdGraphPin* Valid(UEdGraph* Graph, UEdGraphPin* Object)
{
    auto* Item = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("IsValid"));
    Wire(Object, Item, TEXT("Object"));
    return Pin(Item, TEXT("ReturnValue"));
}

// Compare a discrete setting with a constant.
UEdGraphPin* ComparePreset(UEdGraph* Graph, UEdGraphPin* Preset, const TCHAR* Comparator, int32 Index)
{
    auto* Equal = Call(Graph, UKismetMathLibrary::StaticClass(), Comparator);
    Wire(Preset, Equal, TEXT("A"));
    Pin(Equal, TEXT("B"))->DefaultValue = FString::FromInt(Index);
    return Pin(Equal, TEXT("ReturnValue"));
}

// Connects the outgoing value of the local-world settings resolver.
void SettingsResult(UK2Node_FunctionResult* Item, UEdGraphPin* Exec, UEdGraphPin* Value)
{
    Wire(Exec, Item, TEXT("execute"));
    Wire(Value, Item, TEXT("Settings"));
}

// Caches the preference on a nonreplicated actor in the local world.
void BuildFindSettings(UBlueprint* Library, UClass* SettingsClass)
{
    auto* Entry = Function(Library, TEXT("FindSettings"));
    auto* Graph = Entry->GetGraph();
    auto* Context = Entry->CreateUserDefinedPin(TEXT("Context"), Type(UEdGraphSchema_K2::PC_Object, UObject::StaticClass()), EGPD_Output);
    auto* Find = Call(Graph, UGameplayStatics::StaticClass(), TEXT("GetActorOfClass"), Pin(Entry, TEXT("then")));
    Wire(Context, Find, TEXT("WorldContextObject"));
    Pin(Find, TEXT("ActorClass"))->DefaultObject = SettingsClass;
    auto* Existing = Cast(Graph, Pin(Find, TEXT("ReturnValue")), SettingsClass);
    auto* HasActor = Branch(Graph, Pin(Find, TEXT("then")), Valid(Graph, Existing));
    auto* Result = FBlueprintEditorUtils::FindOrCreateFunctionResultNode(Entry);
    Result->CreateUserDefinedPin(TEXT("Settings"), Type(UEdGraphSchema_K2::PC_Object, SettingsClass), EGPD_Input);
    SettingsResult(Result, Pin(HasActor, TEXT("then")), Existing);

    auto* Spawn = Call(Graph, UGameplayStatics::StaticClass(), TEXT("BeginDeferredActorSpawnFromClass"), Pin(HasActor, TEXT("else")));
    Wire(Context, Spawn, TEXT("WorldContextObject"));
    Pin(Spawn, TEXT("ActorClass"))->DefaultObject = SettingsClass;
    Pin(Spawn, TEXT("CollisionHandlingOverride"))->DefaultValue = TEXT("AlwaysSpawn");
    auto* Transform = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("MakeTransform"));
    Wire(Pin(Transform, TEXT("ReturnValue")), Spawn, TEXT("SpawnTransform"));
    auto* Finish = Call(Graph, UGameplayStatics::StaticClass(), TEXT("FinishSpawningActor"), Pin(Spawn, TEXT("then")));
    Wire(Pin(Spawn, TEXT("ReturnValue")), Finish, TEXT("Actor"));
    Wire(Pin(Transform, TEXT("ReturnValue")), Finish, TEXT("SpawnTransform"));
    auto* SpawnResult = Node<UK2Node_FunctionResult>(Graph);
    SpawnResult->FunctionReference = Result->FunctionReference;
    SpawnResult->AllocateDefaultPins();
    if (!SpawnResult->FindPin(TEXT("Settings")))
    {
        SpawnResult->CreateUserDefinedPin(TEXT("Settings"), Type(UEdGraphSchema_K2::PC_Object, SettingsClass), EGPD_Input);
    }
    SettingsResult(SpawnResult, Pin(Finish, TEXT("then")), Cast(Graph, Pin(Finish, TEXT("ReturnValue")), SettingsClass));
}
