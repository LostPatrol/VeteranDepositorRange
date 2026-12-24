// Author the cooked local Veteran Depositor range indicator.
#include "RangeAuthor.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "AssetRegistry/AssetRegistryState.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/Material.h"
#include "Engine/StaticMesh.h"
#include "Engine/SCS_Node.h"
#include "Engine/SimpleConstructionScript.h"
#include "K2Node_CallFunction.h"
#include "K2Node_CallArrayFunction.h"
#include "K2Node_VariableSet.h"
#include "Kismet/KismetArrayLibrary.h"
#include "KismetProceduralMeshLibrary.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_Event.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_MacroInstance.h"
#include "K2Node_MakeArray.h"
#include "K2Node_Self.h"
#include "K2Node_SpawnActorFromClass.h"
#include "K2Node_VariableGet.h"
#include "Kismet/BlueprintMapLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "KismetCompiler.h"
#include "Misc/PackageName.h"
#include "Modules/ModuleManager.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl, FSD, "FSD");

namespace
{
using K2 = UEdGraphSchema_K2;
using Gameplay = UGameplayStatics;
using System = UKismetSystemLibrary;

// Keep all runtime assets in a unique mount namespace.
constexpr TCHAR InitPath[] = TEXT("/Game/VeteranDepositorRange/InitCave");
constexpr TCHAR RangePath[] = TEXT("/Game/VeteranDepositorRange/BP_DepositorRange");
// Stock references exist only for authoring. Shipping provides the actual packages.
constexpr TCHAR BoundaryMapName[] = TEXT("RangeActors");
constexpr TCHAR RefreshSeconds[] = TEXT("0.25");
TArray<UClass*> SourceClasses;
UPawnStat* DistanceStat;

template<class T> T* Fixture(const TCHAR* Path)
{
    auto* Package = CreatePackage(Path);
    auto* Object = NewObject<T>(Package, FName(*FPackageName::GetLongPackageAssetName(Path)), RF_Public | RF_Standalone);
    FAssetRegistryModule::AssetCreated(Object);
    check(UPackage::SavePackage(Package, Object, RF_Public | RF_Standalone,
        *FPackageName::LongPackageNameToFilename(Path, FPackageName::GetAssetPackageExtension())));
    return Object;
}
#include "RangeGraph.inl"

// Generate an actor-only asset with no dependency on the editor module at runtime.
UBlueprint* Blueprint(const TCHAR* Path)
{
    return FKismetEditorUtilities::CreateBlueprint(AActor::StaticClass(), CreatePackage(Path),
        FName(*FPackageName::GetLongPackageAssetName(Path)), BPTYPE_Normal,
        UBlueprint::StaticClass(), UBlueprintGeneratedClass::StaticClass(), TEXT("VeteranDepositorRange"));
}

// Compile an authored asset and write the source package when complete.
void Compile(UBlueprint* Asset, bool bSave = false)
{
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Asset);
    FCompilerResultsLog Log;
    FKismetEditorUtilities::CompileBlueprint(Asset, EBlueprintCompileOptions::None, &Log);
    checkf(!Log.NumErrors && Asset->Status != BS_Error, TEXT("Could not compile %s"), *Asset->GetPathName());
    if (bSave)
    {
        auto* Package = Asset->GetOutermost();
        FAssetRegistryModule::AssetCreated(Asset);
        Package->MarkPackageDirty();
        check(UPackage::SavePackage(Package, Asset, RF_Public | RF_Standalone,
            *FPackageName::LongPackageNameToFilename(Package->GetName(), FPackageName::GetAssetPackageExtension())));
    }
}

#include "RangeUnion.inl"

// Share the configurable intersection shader and use a collision-free 50 cm radius mesh.
UClass* MakeRange()
{
    // Follow location sources without changing deposit eligibility or interaction.
    for (const TCHAR* Path : {
        TEXT("/Game/GameElements/Donkey/BP_Donkey"),
        TEXT("/Game/LevelElements/Minehead/BP_MineHead"),
        TEXT("/Game/LevelElements/Refinery/BP_Refinery"),
        TEXT("/Game/LevelElements/Droppod/BP_DropPod_Base")})
    {
        auto* Source = Blueprint(Path);
        Compile(Source, true);
        SourceClasses.Add(Source->GeneratedClass);
    }
    DistanceStat = Fixture<UPawnStat>(TEXT("/Game/GameElements/PawnStats/PST_ExpertDepositorDistance"));
    auto* Material = LoadObject<UMaterial>(nullptr, TEXT("/Game/VeteranDepositorRange/M_Boundary.M_Boundary"));
    check(Material);
    auto* Asset = Blueprint(RangePath);
    auto* Construction = Asset->SimpleConstructionScript;
    auto* Sphere = Construction->CreateNode(UStaticMeshComponent::StaticClass(), TEXT("Boundary"));
    auto* Mesh = CastChecked<UStaticMeshComponent>(Sphere->ComponentTemplate);
    Mesh->SetMobility(EComponentMobility::Movable);
    Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Sphere.Sphere")));
    Mesh->SetMaterial(0, Material);
    Mesh->SetCollisionProfileName(TEXT("NoCollision"));
    Mesh->SetGenerateOverlapEvents(false);
    Mesh->SetCanEverAffectNavigation(false);
    Mesh->SetCastShadow(false);
    Mesh->bReceivesDecals = false;
    Construction->AddNode(Sphere);
    auto* Clipped = Construction->CreateNode(UProceduralMeshComponent::StaticClass(), TEXT("Clipped"));
    auto* Child = CastChecked<UProceduralMeshComponent>(Clipped->ComponentTemplate);
    ConfigureSurface(Child);
    Child->SetMaterial(0, Material);
    Sphere->AddChildNode(Clipped);
    BuildClipFunction(Asset);
    Compile(Asset, true);
    return Asset->GeneratedClass;
}
// Remove one local boundary and release its map entry.
void BuildRemove(UK2Node_FunctionEntry* Entry)
{
    auto* Graph = Entry->GetGraph();
    auto* Source = Pin(Entry, TEXT("Source"));
    auto* Range = Pin(Map(Graph, TEXT("Map_Find"), nullptr, Source), TEXT("Value"));
    auto* Exists = Branch(Graph, Then(Entry), Valid(Graph, Range));
    auto* Destroy = Call(Graph, AActor::StaticClass(), TEXT("K2_DestroyActor"), Then(Exists), Range);
    Map(Graph, TEXT("Map_Remove"), Then(Destroy), Source);
    Map(Graph, TEXT("Map_Remove"), Pin(Exists, TEXT("else")), Source);
}

// Stop carrying a boundary as soon as the stock target is no longer eligible.
void Remove(UBlueprint* BP, UEdGraph* Graph, UEdGraphPin* Exec, UEdGraphPin* Source)
{
    auto* Remove = Call(Graph, BP->SkeletonGeneratedClass, TEXT("RemoveBoundary"), Exec, nullptr, true);
    Wire(Source, Remove, TEXT("Source"));
}

// Read local perk range even outside the buff, so the player can see where to move.
void BuildUpdate(UBlueprint* BP, UK2Node_FunctionEntry* Entry, UClass* RangeClass)
{
    auto* Graph = Entry->GetGraph();
    auto* Source = Pin(Entry, TEXT("Source"));
    auto* Pawn = Out(Call(Graph, Gameplay::StaticClass(), TEXT("GetPlayerPawn")));
    auto* Viewer = Branch(Graph, Then(Entry), Valid(Graph, Pawn));
    Remove(BP, Graph, Pin(Viewer, TEXT("else")), Source);
    auto* Get = Call(Graph, AActor::StaticClass(), TEXT("GetComponentByClass"), nullptr, Pawn);
    ClassPin(Pin(Get, TEXT("ComponentClass")), UPawnStatsComponent::StaticClass());
    auto* Stats = Node<UK2Node_DynamicCast>(Graph);
    Stats->TargetType = UPawnStatsComponent::StaticClass();
    Stats->SetPurity(true);
    Stats->AllocateDefaultPins();
    Wire(Out(Get), Stats->GetCastSourcePin());
    auto* Ready = Branch(Graph, Then(Viewer), Valid(Graph, Stats->GetCastResultPin()));
    Remove(BP, Graph, Pin(Ready, TEXT("else")), Source);
    auto* Value = Call(Graph, UPawnStatsComponent::StaticClass(), TEXT("GetStatValue"), nullptr, Stats->GetCastResultPin());
    Pin(Value, TEXT("Stat"))->DefaultObject = DistanceStat;
    auto* Active = Branch(Graph, Then(Ready), Math(Graph, TEXT("Greater_FloatFloat"), Out(Value), nullptr, TEXT("0.0")));
    Remove(BP, Graph, Pin(Active, TEXT("else")), Source);
    auto* Factor = Math(Graph, TEXT("Multiply_FloatFloat"), Out(Value), nullptr, TEXT("2.0"));
    auto* Scale = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("MakeVector"));
    for (auto* Axis : {TEXT("X"), TEXT("Y"), TEXT("Z")}) Wire(Factor, Scale, Axis);
    auto* Existing = Pin(Map(Graph, TEXT("Map_Find"), nullptr, Source), TEXT("Value"));
    auto* Exists = Branch(Graph, Then(Active), Valid(Graph, Existing));
    auto* Resize = Call(Graph, AActor::StaticClass(), TEXT("SetActorScale3D"), Then(Exists), Existing);
    Wire(Out(Scale), Resize, TEXT("NewScale3D"));

    auto* Transform = Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("MakeTransform"));
    Wire(Out(Call(Graph, AActor::StaticClass(), TEXT("K2_GetActorLocation"), nullptr, Source)), Transform, TEXT("Location"));
    Wire(Out(Scale), Transform, TEXT("Scale"));
    auto* Spawn = Node<UK2Node_SpawnActorFromClass>(Graph);
    Spawn->AllocateDefaultPins();
    ClassPin(Spawn->GetClassPin(), RangeClass);
    Wire(Pin(Exists, TEXT("else")), Spawn, TEXT("execute"));
    Wire(Out(Transform), Spawn, TEXT("SpawnTransform"));
    auto* Created = Branch(Graph, Then(Spawn), Valid(Graph, Out(Spawn)));
    auto* Attach = Call(Graph, AActor::StaticClass(), TEXT("K2_AttachToActor"), Then(Created), Out(Spawn));
    Wire(Source, Attach, TEXT("ParentActor"));
    Pin(Attach, TEXT("LocationRule"))->DefaultValue = TEXT("SnapToTarget");
    Pin(Attach, TEXT("ScaleRule"))->DefaultValue = TEXT("KeepWorld");
    Pin(Attach, TEXT("bWeldSimulatedBodies"))->DefaultValue = TEXT("false");
    Map(Graph, TEXT("Map_Add"), Then(Attach), Source, Out(Spawn));
}
// Prune unloaded actors, then update the deposit sources available in this game world.
void BuildRefresh(UBlueprint* BP, UK2Node_FunctionEntry* Entry)
{
    auto* Graph = Entry->GetGraph();
    auto* Keys = Map(Graph, TEXT("Map_Keys"), Then(Entry));
    auto* Sweep = Each(Graph, Then(Keys), Pin(Keys, TEXT("Keys")));
    auto* Key = Pin(Sweep, TEXT("Array Element"));
    auto* KeyExists = Branch(Graph, Pin(Sweep, TEXT("LoopBody")), Valid(Graph, Key));
    Remove(BP, Graph, Pin(KeyExists, TEXT("else")), Key);

    auto* Next = Pin(Sweep, TEXT("Completed"));
    for (auto* SourceClass : SourceClasses)
    {
        auto* Get = Call(Graph, Gameplay::StaticClass(), TEXT("GetAllActorsOfClass"), Next);
        ClassPin(Pin(Get, TEXT("ActorClass")), SourceClass);
        auto* Loop = Each(Graph, Then(Get), Pin(Get, TEXT("OutActors")));
        auto* Update = Call(Graph, BP->SkeletonGeneratedClass, TEXT("UpdateSource"), Pin(Loop, TEXT("LoopBody")), nullptr, true);
        Wire(Pin(Loop, TEXT("Array Element")), Update, TEXT("Source"));
        Next = Pin(Loop, TEXT("Completed"));
    }
}

// The normal mission initializer arms one local scan timer.
void MakeController(UClass* RangeClass)
{
    auto* BP = Blueprint(InitPath);
    AddSphereTemplate(BP);
    FEdGraphPinType MapType;
    MapType.PinCategory = K2::PC_Object;
    MapType.PinSubCategoryObject = AActor::StaticClass();
    MapType.ContainerType = EPinContainerType::Map;
    MapType.PinValueType.TerminalCategory = K2::PC_Object;
    MapType.PinValueType.TerminalSubCategoryObject = AActor::StaticClass();
    check(FBlueprintEditorUtils::AddMemberVariable(BP, BoundaryMapName, MapType));
    auto* RemoveEntry = Function(BP, TEXT("RemoveBoundary"), TEXT("Source"));
    auto* UpdateEntry = Function(BP, TEXT("UpdateSource"), TEXT("Source"));
    auto* RefreshEntry = Function(BP, TEXT("RefreshBoundaries"));
    Compile(BP);
    BuildRemove(RemoveEntry);
    BuildUpdate(BP, UpdateEntry, RangeClass);
    BuildRefresh(BP, RefreshEntry);

    auto* Graph = BP->UbergraphPages[0];
    TArray<UK2Node_Event*> Events;
    Graph->GetNodesOfClass(Events);
    auto** Found = Events.FindByPredicate([](const UK2Node_Event* Event) {
        return Event->EventReference.GetMemberName() == TEXT("ReceiveBeginPlay");
    });
    check(Found);
    auto* Self = Node<UK2Node_Self>(Graph);
    Self->AllocateDefaultPins();
    // Compare transforms after source movement and the discovery timer have run.
    auto* Entry = LoadClass<AActor>(nullptr, TEXT("/Game/VeteranDepositorRange/InitSpacerig.InitSpacerig_C"));
    check(Entry);
    auto* Startup = Node<UK2Node_SpawnActorFromClass>(Graph);
    Startup->AllocateDefaultPins();
    ClassPin(Startup->GetClassPin(), Entry);
    Wire(Then(*Found), Startup, TEXT("execute"));
    Wire(Out(Call(Graph, UKismetMathLibrary::StaticClass(), TEXT("MakeTransform"))), Startup, TEXT("SpawnTransform"));
    auto* Late = Call(Graph, AActor::StaticClass(), TEXT("SetTickGroup"), Then(Startup));
    Pin(Late, TEXT("NewTickGroup"))->DefaultValue = TEXT("TG_PostUpdateWork");
    auto* Timer = Call(Graph, System::StaticClass(), TEXT("K2_SetTimer"), Then(Late));
    Wire(Pin(Self, TEXT("self")), Timer, TEXT("Object"));
    Pin(Timer, TEXT("FunctionName"))->DefaultValue = TEXT("RefreshBoundaries");
    Pin(Timer, TEXT("Time"))->DefaultValue = RefreshSeconds;
    Pin(Timer, TEXT("bLooping"))->DefaultValue = TEXT("true");
    BuildUnionTick(Graph, Events, RangeClass);
    Compile(BP, true);
}

// Ship just the registry entries owned by the two mod Blueprints.
bool WriteRegistry(const FString& InputPath, const FString& OutputPath)
{
    TUniquePtr<FArchive> Input(IFileManager::Get().CreateFileReader(*InputPath));
    FAssetRegistryState State;
    if (!Input || !State.Load(*Input))
    {
        UE_LOG(LogTemp, Error, TEXT("Could not read cooked registry %s"), *InputPath);
        return false;
    }
    const TSet<FName> Packages{FName(InitPath), FName(RangePath)};
    FAssetRegistrySerializationOptions Options;
    Options.bSerializeAssetRegistry = true;
    Options.bSerializePackageData = true;
    State.PruneAssetData(Packages, {}, Options);
    for (const auto Package : Packages)
    {
        if (State.GetAssetsByPackageName(Package).Num()) continue;
        UE_LOG(LogTemp, Error, TEXT("Cooked registry lost %s"), *Package.ToString());
        return false;
    }
    TUniquePtr<FArchive> Output(IFileManager::Get().CreateFileWriter(*OutputPath));
    return Output && State.Save(*Output, Options) && !Output->IsError();
}
}

// Execute only the requested editor authoring or registry operation.
int32 URangeAuthorCommandlet::Main(const FString& Params)
{
    FString Input;
    FString Output;
    if (FParse::Value(*Params, TEXT("RegistryInput="), Input))
    {
        return FParse::Value(*Params, TEXT("RegistryOutput="), Output) && WriteRegistry(Input, Output) ? 0 : 1;
    }
    MakeController(MakeRange());
    UE_LOG(LogTemp, Display, TEXT("VDR_GENERATED"));
    return 0;
}
