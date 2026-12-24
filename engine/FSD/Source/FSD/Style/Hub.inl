// Registers one cached settings widget with the real Mod Hub interface.
void BuildRegistrar(UClass* PageClass)
{
    constexpr TCHAR PageField[] = TEXT("SettingsPage"); // Retained for this world only.
    auto* Blueprint = MakeBlueprint(AActor::StaticClass(), TEXT("BP_VdrHub"));
    Member(Blueprint, PageField, Type(UEdGraphSchema_K2::PC_Object, PageClass));
    check(FBlueprintEditorUtils::ImplementNewInterface(Blueprint, HubInterface(TEXT("IHubMod"))->GetFName()));
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);
    auto* Meta = HubResult(Blueprint, TEXT("GetModInfo"));
    TextDefault(Meta, TEXT("ModName"), TEXT("Veteran Depositor Range"));
    TextDefault(Meta, TEXT("ModAuthor"), TEXT("LostPatrol"));
    TextDefault(Meta, TEXT("ModVersion"), TEXT("1.3.0"));
    auto* Pages = HubResult(Blueprint, TEXT("GetModPages"));
    auto* Graph = Pages->GetGraph();
    TArray<UK2Node_FunctionEntry*> Entries;
    Graph->GetNodesOfClass(Entries);
    check(Entries.Num() == 1);
    auto* Enter = Pin(Entries[0], TEXT("then"));
    Enter->BreakAllPinLinks();
    auto* Cached = Read(Graph, PageField);
    auto* Exists = Branch(Graph, Enter, Valid(Graph, Cached));
    Wire(Pin(Exists, TEXT("then")), Pages, TEXT("execute"));
    auto* Create = Call(Graph, UWidgetBlueprintLibrary::StaticClass(), TEXT("Create"), Pin(Exists, TEXT("else")));
    Pin(Create, TEXT("WidgetType"))->DefaultObject = PageClass;
    auto* Player = Call(Graph, UGameplayStatics::StaticClass(), TEXT("GetPlayerController"));
    Wire(Pin(Player, TEXT("ReturnValue")), Create, TEXT("OwningPlayer"));
    auto* Stored = Write(Graph, Pin(Create, TEXT("then")), PageField, Cast(Graph, Pin(Create, TEXT("ReturnValue")), PageClass));
    Wire(Stored, Pages, TEXT("execute"));
    auto* Array = Node<UK2Node_MakeArray>(Graph);
    Array->AllocateDefaultPins();
    Wire(Pin(Array, TEXT("Array")), Pages, TEXT("HubPages"));
    Wire(Cached, Array, TEXT("[0]"));
    Compile(Blueprint);
    Save(Blueprint);
}

// Loads a Blueprint class on demand without creating a hard dependency on the Hub.
UEdGraphPin* LoadActorClass(UEdGraph* Graph, UEdGraphPin* Exec, const TCHAR* Path, UEdGraphPin*& Next)
{
    auto* SoftPath = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("MakeSoftClassPath"));
    Pin(SoftPath, TEXT("PathString"))->DefaultValue = Path;
    auto* Reference = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("Conv_SoftClassPathToSoftClassRef"));
    Wire(Pin(SoftPath, TEXT("ReturnValue")), Reference, TEXT("SoftClassPath"));
    auto* Load = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("LoadClassAsset_Blocking"), Exec);
    Wire(Pin(Reference, TEXT("ReturnValue")), Load, TEXT("AssetClass"));
    auto* CastClass = Node<UK2Node_ClassDynamicCast>(Graph);
    CastClass->TargetType = AActor::StaticClass();
    CastClass->SetPurity(true);
    CastClass->AllocateDefaultPins();
    Wire(Pin(Load, TEXT("ReturnValue")), CastClass->GetCastSourcePin());
    Next = Pin(Load, TEXT("then"));
    return CastClass->GetCastResultPin();
}

// Starts on each local game world and waits for the Hub's own initializer.
void BuildInitializers(UClass* Library)
{
    auto* Rig = MakeBlueprint(AActor::StaticClass(), TEXT("InitSpacerig"));
    Member(Rig, HubClassField, Type(UEdGraphSchema_K2::PC_Class, AActor::StaticClass()));
    Compile(Rig);
    auto* Graph = Rig->UbergraphPages[0];
    auto* Owner = Self(Graph);
    UEdGraphPin* AfterLoad = nullptr;
    auto* FindSettings = Call(Graph, Library, TEXT("FindSettings"), Pin(BeginPlay(Graph), TEXT("then")));
    Wire(Owner, FindSettings, TEXT("Context"));
    auto* Class = LoadActorClass(Graph, Pin(FindSettings, TEXT("then")), HubClassPath, AfterLoad);
    auto* ClassValid = Call(Graph, UKismetSystemLibrary::StaticClass(), TEXT("IsValidClass"));
    Wire(Class, ClassValid, TEXT("Class"));
    auto* Available = Branch(Graph, AfterLoad, Pin(ClassValid, TEXT("ReturnValue")));
    auto* SavedClass = Write(Graph, Pin(Available, TEXT("then")), HubClassField, Class);
    Schedule(Graph, SavedClass, Owner, HubPollEvent, TEXT("1.0"), true);

    auto* Poll = Node<UK2Node_CustomEvent>(Graph);
    Poll->CustomFunctionName = HubPollEvent;
    Poll->AllocateDefaultPins();
    auto* Find = Call(Graph, UGameplayStatics::StaticClass(), TEXT("GetActorOfClass"), Pin(Poll, TEXT("then")));
    Wire(Read(Graph, HubClassField), Find, TEXT("ActorClass"));
    auto* Hub = Pin(Find, TEXT("ReturnValue"));
    auto* Found = Branch(Graph, Pin(Find, TEXT("then")), Valid(Graph, Hub));
    auto* Player = Call(Graph, UGameplayStatics::StaticClass(), TEXT("GetPlayerController"));
    auto* LocalPlayer = Branch(Graph, Pin(Found, TEXT("then")), Valid(Graph, Pin(Player, TEXT("ReturnValue"))));
    auto* Clear = ClearSchedule(Graph, Pin(LocalPlayer, TEXT("then")), Owner, HubPollEvent);
    auto* Registrar = LoadActorClass(Graph, Clear, RegistrarPath, AfterLoad);
    auto* Search = Call(Graph, UGameplayStatics::StaticClass(), TEXT("GetActorOfClass"), AfterLoad);
    Wire(Registrar, Search, TEXT("ActorClass"));
    auto* Existing = Branch(Graph, Pin(Search, TEXT("then")), Valid(Graph, Pin(Search, TEXT("ReturnValue"))));
    auto* Spawn = Call(Graph, UGameplayStatics::StaticClass(), TEXT("BeginDeferredActorSpawnFromClass"), Pin(Existing, TEXT("else")));
    Wire(Registrar, Spawn, TEXT("ActorClass"));
    Pin(Spawn, TEXT("CollisionHandlingOverride"))->DefaultValue = TEXT("AlwaysSpawn");
    auto* Transform = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("MakeTransform"));
    Wire(Pin(Transform, TEXT("ReturnValue")), Spawn, TEXT("SpawnTransform"));
    auto* Finish = Call(Graph, UGameplayStatics::StaticClass(), TEXT("FinishSpawningActor"), Pin(Spawn, TEXT("then")));
    Wire(Pin(Spawn, TEXT("ReturnValue")), Finish, TEXT("Actor"));
    Wire(Pin(Transform, TEXT("ReturnValue")), Finish, TEXT("SpawnTransform"));
    auto* Refresh = Schedule(Graph, Pin(Finish, TEXT("then")), Hub, TEXT("SearchForMods"), TEXT("0.05"));
    Schedule(Graph, Refresh, Hub, TEXT("RefreshPages"), TEXT("0.15"));
    auto* RigClass = Compile(Rig);
    Save(Rig);
    /* InitCave is authored by RangeAuthor. */


}

// Generates the world initializers and optional Mod Hub page.
void BuildHub(UClass* Library, UClass* Settings, UClass* SaveClass)
{
    BuildRegistrar(Page(Library, Settings, SaveClass));
    BuildInitializers(Library);
}
