#include "KitAuthorCommandlet.h"

#include "AssetRegistry/AssetRegistryState.h"
#include "Blueprint/WidgetBlueprintGeneratedClass.h"
#include "Blueprint/WidgetBlueprintLibrary.h"
#include "Blueprint/WidgetTree.h"
#include "Brushes/SlateColorBrush.h"
#include "Components/Border.h"
#include "Components/CanvasPanel.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/ScrollBox.h"
#include "Components/SizeBox.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/VerticalBox.h"
#include "Components/VerticalBoxSlot.h"
#include "Engine/Blueprint.h"
#include "Engine/BlueprintGeneratedClass.h"
#include "GameFramework/Actor.h"
#include "GameFramework/SaveGame.h"
#include "K2Node_CallFunction.h"
#include "K2Node_ClassDynamicCast.h"
#include "K2Node_ComponentBoundEvent.h"
#include "K2Node_CustomEvent.h"
#include "K2Node_DynamicCast.h"
#include "K2Node_Event.h"
#include "K2Node_ExecutionSequence.h"
#include "K2Node_FunctionEntry.h"
#include "K2Node_FunctionResult.h"
#include "K2Node_IfThenElse.h"
#include "K2Node_MakeArray.h"
#include "K2Node_MakeStruct.h"
#include "K2Node_Self.h"
#include "K2Node_VariableGet.h"
#include "K2Node_VariableSet.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "Kismet/GameplayStatics.h"
#include "Kismet/KismetInternationalizationLibrary.h"
#include "Kismet/KismetMathLibrary.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Kismet/KismetStringLibrary.h"
#include "Kismet/KismetTextLibrary.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "Modules/ModuleManager.h"
#include "UObject/Package.h"
#include "WidgetBlueprint.h"

#include "RangeMaterials.h"

#include "Components/Button.h"
#include "Components/CheckBox.h"
#include "Components/EditableTextBox.h"
#include "Components/InputKeySelector.h"
#include "Components/ScaleBox.h"
#include "Components/ScaleBoxSlot.h"
#include "Components/SpinBox.h"
#include "Editor.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Framework/Application/SlateApplication.h"
#include "ImageUtils.h"
#include "Interfaces/ISlateRHIRendererModule.h"
#include "Misc/FileHelper.h"
#include "RenderingThread.h"
#include "Slate/WidgetRenderer.h"

namespace
{
#include "Mode.inl"
#include "Types.inl"
extern const TCHAR Mount[];
#include "Graph.inl"
#include "RevisionGate.inl"
#include "Config.inl"
#include "RangeMaterials.inl"
#include "Framework.inl"
#include "Canvas.inl"
#include "Page.inl"
#include "Hub.inl"
#include "Registry.inl"
#include "Preview.inl"
}

int32 UKitAuthorCommandlet::Main(const FString& Params)
{
    FString Input, Output;
    if (FParse::Value(*Params,TEXT("RegistryInput="),Input) && FParse::Value(*Params,TEXT("RegistryOutput="),Output))
        return WriteRegistry(Input,Output) ? 0 : 1;
    if (FParse::Value(*Params,TEXT("PreviewDir="),Output)) return Preview(Output);

    BuildRangeMaterials();
    UClass* SaveClass = nullptr;
    if (HasSave)
    {
        auto* Schema = MakeBlueprint(USaveGame::StaticClass(), Assets[6]);
#if KIT_PRESETS
        Member(Schema, PresetField, Type(UEdGraphSchema_K2::PC_Int), *FString::FromInt(DefaultPreset));
#else
        AddFields(Schema);
#endif
        SaveClass = Compile(Schema);
        Save(Schema);
    }
    auto* Settings = SettingsActor(SaveClass);
    auto* Library = MakeBlueprint(UBlueprintFunctionLibrary::StaticClass(), Assets[4], BPTYPE_FunctionLibrary);
    BuildFindSettings(Library, Settings);
    auto* Helpers = Compile(Library);
    Save(Library);
    BuildHub(Helpers, Settings, SaveClass);
    UE_LOG(LogTemp, Display, TEXT("KIT_ASSETS_GENERATED"));
    return 0;
}
