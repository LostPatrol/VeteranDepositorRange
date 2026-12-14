// Slice equal-radius spheres by the bisector planes of their centers.
using Surface = UProceduralMeshComponent;
using MeshOps = UKismetProceduralMeshLibrary;

void ConfigureSurface(Surface* Mesh)
{
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetCollisionProfileName(TEXT("NoCollision"));
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(false);
    Mesh->bReceivesDecals = false;
    Mesh->SetAbsolute(false, true, false);
}

// Store a single immutable sphere on the controller. Cooked engine meshes do
// not guarantee CPU access to their triangles. Never slice the template itself.
void AddSphereTemplate(UBlueprint* BP)
{
    auto* Template = BP->SimpleConstructionScript->CreateNode(Surface::StaticClass(), TEXT("UnitSphere"));
    auto* Mesh = CastChecked<Surface>(Template->ComponentTemplate);
    ConfigureSurface(Mesh);
    Mesh->SetVisibility(false);
    Mesh->SetHiddenInGame(true);
    FProcMeshSection Section;
    constexpr int32 Rows = 32, Columns = 64;
    for (int32 Row = 0; Row <= Rows; ++Row)
    {
        const float V = float(Row) / Rows;
        const float R = Row == 0 || Row == Rows ? 0.f : FMath::Sin(PI * V);
        for (int32 Col = 0; Col <= Columns; ++Col)
        {
            const float U = float(Col) / Columns;
            const float Angle = Col == Columns ? 0.f : 2.f * PI * U;
            FProcMeshVertex Vertex;
            Vertex.Normal = FVector(R * FMath::Cos(Angle), R * FMath::Sin(Angle), FMath::Cos(PI * V));
            Vertex.Position = 50.f * Vertex.Normal;
            Vertex.UV0 = FVector2D(U, V);
            Vertex.Tangent = FProcMeshTangent(-FMath::Sin(Angle), FMath::Cos(Angle), 0.f);
            Section.SectionLocalBox += Vertex.Position;
            Section.ProcVertexBuffer.Add(Vertex);
            if (Row && Col)
            {
                const uint32 D = Row * (Columns + 1) + Col;
                const uint32 A = D - Columns - 2;
                if (Row > 1) Section.ProcIndexBuffer.Append({A, A + 1, D});
                if (Row < Rows) Section.ProcIndexBuffer.Append({A, D, D - 1});
            }
        }
    }
    Mesh->SetProcMeshSection(0, Section);
    BP->SimpleConstructionScript->AddNode(Template);
}

UEdGraphPin* Member(UEdGraph* Graph, const TCHAR* Name)
{
    auto* Get = Node<UK2Node_VariableGet>(Graph);
    Get->VariableReference.SetSelfMember(Name);
    Get->AllocateDefaultPins();
    return Pin(Get, Name);
}

UK2Node_CallArrayFunction* ArrayCall(UEdGraph* Graph, const TCHAR* Name, UEdGraphPin* Array,
    UEdGraphPin* Exec = nullptr, const TCHAR* Input = TEXT("TargetArray"))
{
    auto* Result = Node<UK2Node_CallArrayFunction>(Graph);
    Result->SetFromFunction(UKismetArrayLibrary::StaticClass()->FindFunctionByName(Name));
    Result->AllocateDefaultPins();
    Wire(Array, Result, Input);
    if (Exec) Wire(Exec, Result, TEXT("execute"));
    return Result;
}

// Rebuild from the pristine section whenever the set of cutting planes changes.
void SliceBoundary(UEdGraph* Graph, UEdGraphPin* Exec, UEdGraphPin* Original, UEdGraphPin* Mesh,
    UEdGraphPin* Transform, UEdGraphPin* Cuts)
{
    auto* Read = Call(Graph, MeshOps::StaticClass(), TEXT("GetSectionFromProceduralMesh"), Exec);
    Wire(Original, Read, TEXT("InProcMesh"));
    auto* Copy = Call(Graph, Surface::StaticClass(), TEXT("CreateMeshSection_LinearColor"), Then(Read), Mesh);
    for (const TCHAR* Key : {TEXT("Vertices"), TEXT("Triangles"), TEXT("Normals"), TEXT("Tangents")})
        Wire(Pin(Read, Key), Copy, Key);
    Wire(Pin(Read, TEXT("UVs")), Copy, TEXT("UV0"));
    auto* Loop = Each(Graph, Then(Copy), Cuts);
    auto* Offset = Pin(Loop, TEXT("Array Element"));
    auto* Mid = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("TransformLocation"));
    Wire(Transform, Mid, TEXT("T"));
    Wire(Math(Graph, TEXT("Multiply_VectorFloat"), Offset, nullptr, TEXT("0.5")), Mid, TEXT("Location"));
    auto* Normal = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("TransformDirection"));
    Wire(Transform, Normal, TEXT("T"));
    Wire(Math(Graph, TEXT("Multiply_VectorFloat"), Offset, nullptr, TEXT("-1")), Normal, TEXT("Direction"));
    auto* Slice = Call(Graph, MeshOps::StaticClass(), TEXT("SliceProceduralMesh"), Pin(Loop, TEXT("LoopBody")));
    Wire(Mesh, Slice, TEXT("InProcMesh"));
    Wire(Out(Mid), Slice, TEXT("PlanePosition"));
    Wire(Out(Normal), Slice, TEXT("PlaneNormal"));
    Pin(Slice, TEXT("CapOption"))->DefaultValue = TEXT("NoCap");
}

void BuildClipFunction(UBlueprint* BP)
{
    FEdGraphPinType Type;
    Type.PinCategory = K2::PC_Struct;
    Type.PinSubCategoryObject = TBaseStructure<FVector>::Get();
    Type.ContainerType = EPinContainerType::Array;
    for (const TCHAR* Key : {TEXT("Cuts"), TEXT("LastCuts")})
        check(FBlueprintEditorUtils::AddMemberVariable(BP, Key, Type));

    auto* Entry = Function(BP, TEXT("ClipBoundary"));
    Type.PinCategory = K2::PC_Object;
    Type.PinSubCategoryObject = AActor::StaticClass();
    auto* Ranges = Entry->CreateUserDefinedPin(TEXT("Ranges"), Type, EGPD_Output);
    Type.ContainerType = EPinContainerType::None;
    Type.PinSubCategoryObject = Surface::StaticClass();
    auto* Original = Entry->CreateUserDefinedPin(TEXT("Original"), Type, EGPD_Output);
    Type.PinCategory = K2::PC_Int;
    Type.PinSubCategoryObject = nullptr;
    auto* Index = Entry->CreateUserDefinedPin(TEXT("Index"), Type, EGPD_Output);
    Compile(BP);
    auto* Graph = Entry->GetGraph();
    auto* Mesh = Member(Graph, TEXT("Clipped"));
    auto* Cuts = Member(Graph, TEXT("Cuts"));
    auto* Transform = Out(Call(Graph, USceneComponent::StaticClass(), TEXT("K2_GetComponentToWorld"), nullptr, Mesh));
    auto* Reset = ArrayCall(Graph, TEXT("Array_Clear"), Cuts, Then(Entry));
    auto* Loop = Each(Graph, Then(Reset), Ranges);
    auto* Peer = Pin(Loop, TEXT("Array Element"));
    auto* Live = Branch(Graph, Pin(Loop, TEXT("LoopBody")), Valid(Graph, Peer));
    auto* Relative = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("InverseTransformLocation"));
    Wire(Transform, Relative, TEXT("T"));
    Wire(Out(Call(Graph, AActor::StaticClass(), TEXT("K2_GetActorLocation"), nullptr, Peer)), Relative, TEXT("Location"));

    // In local space the diameter is always 100 cm. At coincident centers the
    // first entry owns the surface and later entries record a zero offset.
    auto* Distance = Math(Graph, TEXT("VSize"), Out(Relative));
    auto* Near = Branch(Graph, Then(Live), Math(Graph, TEXT("Less_FloatFloat"), Distance, nullptr, TEXT("100")));
    auto* Earlier = Math(Graph, TEXT("Less_IntInt"), Pin(Loop, TEXT("Array Index")), Index);
    auto* Apart = Math(Graph, TEXT("Greater_FloatFloat"), Distance, nullptr, TEXT("0.001"));
    auto* Keep = Branch(Graph, Then(Near), Math(Graph, TEXT("BooleanOR"), Earlier, Apart));
    auto* Add = ArrayCall(Graph, TEXT("Array_Add"), Cuts, Then(Keep));
    auto* Offset = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("SelectVector"));
    Wire(Apart, Offset, TEXT("bPickA"));
    Wire(Out(Relative), Offset, TEXT("A"));
    Wire(Out(Offset), Add, TEXT("NewItem"));

    auto* Equal = ArrayCall(Graph, TEXT("Array_Identical"), Cuts, nullptr, TEXT("ArrayA"));
    Wire(Member(Graph, TEXT("LastCuts")), Equal, TEXT("ArrayB"));
    auto* Same = Branch(Graph, Pin(Loop, TEXT("Completed")), Out(Equal));
    auto* Save = Node<UK2Node_VariableSet>(Graph);
    Save->VariableReference.SetSelfMember(TEXT("LastCuts"));
    Save->AllocateDefaultPins();
    Wire(Pin(Same, TEXT("else")), Save, TEXT("execute"));
    Wire(Cuts, Save, TEXT("LastCuts"));

    auto* Empty = Math(Graph, TEXT("EqualEqual_IntInt"), Out(ArrayCall(Graph, TEXT("Array_Length"), Cuts)), nullptr, TEXT("0"));
    auto* Show = Call(Graph, USceneComponent::StaticClass(), TEXT("SetVisibility"), Then(Save), Member(Graph, TEXT("Boundary")));
    Wire(Empty, Show, TEXT("bNewVisibility"));
    auto* Duplicate = ArrayCall(Graph, TEXT("Array_Contains"), Cuts);
    Wire(Out(Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("MakeVector"))), Duplicate, TEXT("ItemToFind"));
    auto* Skip = Branch(Graph, Then(Show), Math(Graph, TEXT("BooleanOR"), Empty, Out(Duplicate)));
    Call(Graph, Surface::StaticClass(), TEXT("ClearAllMeshSections"), Then(Skip), Mesh);
    SliceBoundary(Graph, Pin(Skip, TEXT("else")), Original, Mesh, Transform, Cuts);
}

// Keep the slow source discovery timer. Only compare the tracked local
// transforms each frame so a moving source never waits for the next scan.
void BuildUnionTick(UEdGraph* Graph, const TArray<UK2Node_Event*>& Events, UClass* RangeClass)
{
    auto* Tick = Events.FindByPredicate([](const UK2Node_Event* Event) {
        return Event->EventReference.GetMemberName() == TEXT("ReceiveTick");
    });
    check(Tick);
    auto* Values = Map(Graph, TEXT("Map_Values"), Then(*Tick));
    auto* Ranges = Pin(Values, TEXT("Values"));
    auto* Loop = Each(Graph, Then(Values), Ranges);
    auto* Cast = Node<UK2Node_DynamicCast>(Graph);
    Cast->TargetType = RangeClass;
    Cast->SetPurity(true);
    Cast->AllocateDefaultPins();
    Wire(Pin(Loop, TEXT("Array Element")), Cast->GetCastSourcePin());
    auto* Live = Branch(Graph, Pin(Loop, TEXT("LoopBody")), Valid(Graph, Cast->GetCastResultPin()));
    auto* Clip = Call(Graph, RangeClass, TEXT("ClipBoundary"), Then(Live), Cast->GetCastResultPin());
    Wire(Ranges, Clip, TEXT("Ranges"));
    Wire(Pin(Loop, TEXT("Array Index")), Clip, TEXT("Index"));
    Wire(Member(Graph, TEXT("UnitSphere")), Clip, TEXT("Original"));
}
