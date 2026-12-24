// Exercise compiled K2 and render the actual widget in the isolated editor project.
UClass* OwnedClass(const TCHAR* Name)
{
    return LoadObject<UClass>(nullptr,*FString::Printf(TEXT("%s%s.%s_C"),Mount,Name,Name));
}

#if !KIT_PRESETS
// Unsaved consumer in the isolated editor. Exercise the generated graph, not a C++ duplicate.
bool TestRevisionGate(AActor* Initial)
{
    auto* Model = Initial->GetClass();
    auto* BP = MakeBlueprint(AActor::StaticClass(),TEXT("BP_KitRevisionTest"));
    Member(BP,TEXT("Applications"),Type(UEdGraphSchema_K2::PC_Int),TEXT("0"));
    FKitRevisionGate Gate(BP,Model,TEXT("Last"));
    auto* Entry = Function(BP,TEXT("ApplySnapshot"));
    auto* G = Entry->GetGraph();
    auto* Source = Entry->CreateUserDefinedPin(TEXT("Source"),Type(UEdGraphSchema_K2::PC_Object,Model),EGPD_Output);
    auto* Fresh = Gate.Enter(G,Pin(Entry,TEXT("then")),Source);
    auto* Inc = Call(G,UKismetMathLibrary::StaticClass(),TEXT("Add_IntInt"));
    Wire(Read(G,TEXT("Applications")),Inc,TEXT("A"));
    Pin(Inc,TEXT("B"))->DefaultValue=TEXT("1");
    Write(G,Fresh,TEXT("Applications"),Pin(Inc,TEXT("ReturnValue")));
    auto* Reset = Function(BP,TEXT("ResetSnapshot"));
    Gate.Reset(Reset->GetGraph(),Pin(Reset,TEXT("then")));

    auto* Consumer = Initial->GetWorld()->SpawnActor<AActor>(Compile(BP));
    auto* Other = Initial->GetWorld()->SpawnActor<AActor>(Model);
    auto* Count = FindFieldChecked<FIntProperty>(Consumer->GetClass(),TEXT("Applications"));
    auto* Rev = FindFieldChecked<FIntProperty>(Model,TEXT("KitRevision"));
    auto Apply = [&](AActor* Value, int32 Expected)
    {
        Consumer->ProcessEvent(Consumer->FindFunctionChecked(TEXT("ApplySnapshot")),&Value);
        return Count->GetPropertyValue_InContainer(Consumer)==Expected;
    };
    bool OK = Apply(nullptr,0) && Apply(Initial,1) && Apply(Initial,1);
    Rev->SetPropertyValue_InContainer(Other,Rev->GetPropertyValue_InContainer(Initial));
    OK &= Apply(Other,2);
    Rev->SetPropertyValue_InContainer(Other,Rev->GetPropertyValue_InContainer(Other)+1);
    OK &= Apply(Other,3) && Apply(nullptr,3) && Apply(Other,3);
    Consumer->ProcessEvent(Consumer->FindFunctionChecked(TEXT("ResetSnapshot")),nullptr);
    OK &= Apply(Other,4);
    Consumer->Destroy();
    Other->Destroy();
    UE_LOG(LogTemp,Display,TEXT("KIT_REVISION_GATE %d"),int32(OK));
    return OK;
}

// The test switch is only used in a fresh editor project. Never replace an existing slot.
bool TestDraft(UUserWidget* View,AActor* Model)
{
    if (UGameplayStatics::DoesSaveGameExist(SaveSlot,0)) return false;
    for (const auto& Group : Sections) for (const auto& F : Group.Fields)
    {
        auto* W=View->GetWidgetFromName(*F.Widget());
        if (F.Kind==EField::toggle)
        {
            auto* Box=CastChecked<UCheckBox>(W);
            Box->SetIsChecked(!Box->IsChecked());
            Box->OnCheckStateChanged.Broadcast(Box->IsChecked());
            auto* State=CastChecked<UTextBlock>(View->GetWidgetFromName(*(FString(TEXT("State_"))+F.Id)));
            if (State->GetText().ToString()!=(Box->IsChecked()?TEXT("ON"):TEXT("OFF"))) return false;
        }
        if (F.Kind==EField::number) CastChecked<USpinBox>(W)->SetValue(F.Max);
        if (F.Kind==EField::text) CastChecked<UEditableTextBox>(W)->SetText(FText::FromString(FString::ChrN(F.Limit+2,'X')));
        if (F.Kind==EField::key) CastChecked<UInputKeySelector>(W)->SetSelectedKey(FInputChord(EKeys::F9));
    }
    if (UGameplayStatics::DoesSaveGameExist(SaveSlot,0)) return false;
    CastChecked<UButton>(View->GetWidgetFromName(TEXT("ApplyButton")))->OnClicked.Broadcast();
    auto* Disk=UGameplayStatics::LoadGameFromSlot(SaveSlot,0);
    if (!Disk || FindFieldChecked<FIntProperty>(Model->GetClass(),TEXT("KitRevision"))->GetPropertyValue_InContainer(Model)!=1) return false;
    for (const auto& Group : Sections) for (const auto& F : Group.Fields)
    {
        auto* A=FindFieldChecked<FProperty>(Model->GetClass(),F.Id);
        auto* B=FindFieldChecked<FProperty>(Disk->GetClass(),F.Id);
        if (!A->Identical(A->ContainerPtrToValuePtr<void>(Model),B->ContainerPtrToValuePtr<void>(Disk))) return false;
        if (F.Kind==EField::toggle && CastFieldChecked<FBoolProperty>(B)->GetPropertyValue_InContainer(Disk)==FCString::ToBool(F.Initial)) return false;
        if (F.Kind==EField::number && !FMath::IsNearlyEqual(CastFieldChecked<FFloatProperty>(B)->GetPropertyValue_InContainer(Disk),float(F.Max))) return false;
        if (F.Kind==EField::text && CastFieldChecked<FStrProperty>(B)->GetPropertyValue_InContainer(Disk).Len()!=F.Limit) return false;
        if (F.Kind==EField::key && B->ContainerPtrToValuePtr<FInputChord>(Disk)->Key!=EKeys::F9) return false;
    }
    UE_LOG(LogTemp,Display,TEXT("KIT_DRAFT verified controls, apply, save and reload"));
    return true;
}
#endif

int32 Preview(const FString& Directory)
{
    if (!FApp::CanEverRender()) return 2;
    if (!FSlateApplication::IsInitialized())
    {
        FSlateApplication::Create();
        auto& Module = FModuleManager::LoadModuleChecked<ISlateRHIRendererModule>("SlateRHIRenderer");
        if (!FSlateApplication::Get().InitializeRenderer(Module.CreateSlateRHIRenderer(),true)) return 3;
    }
    FEditorScriptExecutionGuard Guard;
#if !KIT_PRESETS
    // K2 compilation can collect transient objects. Finish before constructing any preview widgets.
    if (HasSave && FParse::Param(FCommandLine::Get(),TEXT("TestDraft")))
    {
        auto* Initial = GEditor->GetEditorWorldContext().World()->SpawnActor<AActor>(OwnedClass(Assets[5]));
        if (!Initial) return 6;
        const bool Passed = TestRevisionGate(Initial);
        Initial->Destroy();
        if (!Passed) return 7;
    }
#endif
    auto* Class = OwnedClass(Assets[3]);
    if (!Class) return 4;
    auto* Renderer = new FWidgetRenderer(true);
    bool OK = true;
    for (const TCHAR* Culture : {TEXT("en"),TEXT("zh-CN")})
    {
        FInternationalization::Get().SetCurrentLanguage(Culture);
        auto* View = NewObject<UUserWidget>(GetTransientPackage(),Class);
        if (!View->Initialize()) { OK=false; break; }
        // Taking the root directly skips Construct, discovery and any language timer.
        auto Widget = View->WidgetTree->RootWidget->TakeWidget();
#if KIT_PRESETS
        View->ProcessEvent(View->FindFunctionChecked(TEXT("RefreshPresetCopy")),nullptr);
        for(int32 Index=0; Index<=IntegratedPreset; ++Index)
        {
            View->ProcessEvent(View->FindFunctionChecked(TEXT("ShowPreset")),&Index);
            auto* Bar = CastChecked<UProgressBar>(View->GetWidgetFromName(TrackField));
            if (!FMath::IsNearlyEqual(Bar->Percent,float(Index)/IntegratedPreset)) OK=false;
        }
        int32 Initial=DefaultPreset;
        View->ProcessEvent(View->FindFunctionChecked(TEXT("ShowPreset")),&Initial);
#else
        auto* ModelClass = OwnedClass(Assets[5]);
        auto* Model = GEditor->GetEditorWorldContext().World()->SpawnActor<AActor>(ModelClass);
        FindFieldChecked<FObjectProperty>(Class,TEXT("KitModel"))->SetObjectPropertyValue_InContainer(View,Model);
        View->ProcessEvent(View->FindFunctionChecked(TEXT("RefreshPanel")),nullptr);
        for (const auto& M : Metrics)
        {
            auto* Bar=CastChecked<UProgressBar>(View->GetWidgetFromName(*(FString(TEXT("Bar_"))+M.Id)));
            OK &= Bar->Percent==0;
        }
        int32 Expected=0;
        for (const auto& M : Metrics) Expected+=M.Sample;
        for (const auto& M : Metrics)
            FindFieldChecked<FIntProperty>(ModelClass,M.Id)->SetPropertyValue_InContainer(Model,M.Sample);
        View->ProcessEvent(View->FindFunctionChecked(TEXT("RefreshPanel")),nullptr);
        for(const auto& M : Metrics)
        {
            auto* Bar=CastChecked<UProgressBar>(View->GetWidgetFromName(*(FString(TEXT("Bar_"))+M.Id)));
            OK &= FMath::IsNearlyEqual(Bar->Percent,M.Sample/float(FMath::Max(1,Expected)));
            OK &= FindFieldChecked<FIntProperty>(Class,TEXT("KitTotal"))->GetPropertyValue_InContainer(View)==Expected;
        }
        for(const auto& Group : Sections) for(const auto& F : Group.Fields)
        {
            auto* W = View->GetWidgetFromName(*F.Widget());
            if (F.Kind==EField::toggle)
            {
                const bool Initial=FCString::ToBool(F.Initial);
                OK &= CastChecked<UCheckBox>(W)->IsChecked()==Initial;
                const auto WidgetId=FString(TEXT("State_"))+F.Id;
                auto* State=CastChecked<UTextBlock>(View->GetWidgetFromName(*WidgetId));
                OK &= State->GetText().ToString()==(FString(Culture)==TEXT("en")?
                    (Initial?TEXT("ON"):TEXT("OFF")):(Initial?TEXT("开启"):TEXT("关闭")));
            }
            if (F.Kind==EField::number) OK &= FMath::IsNearlyEqual(CastChecked<USpinBox>(W)->GetValue(),FCString::Atof(F.Initial));
            if (F.Kind==EField::key) OK &= CastChecked<UInputKeySelector>(W)->SelectedKey.Key==FKey(FName(F.Initial));
            if (F.Kind==EField::text) OK &= CastChecked<UEditableTextBox>(W)->GetText().ToString()==F.Initial;
        }
#endif
        const bool Zh = FString(Culture).StartsWith(TEXT("zh"));
        const auto Actual = CastChecked<UTextBlock>(View->GetWidgetFromName(TEXT("Title")))->GetText().ToString();
#if KIT_PRESETS
        OK &= Actual==(Zh?ChineseTitle:EnglishTitle);
#else
        OK &= Actual==(Zh?Title.Zh:Title.En);
#endif
        for (const int32 Width : {1080,810})
        {
            const int32 Height = Width==1080 ? 550 : 413;
            const FVector2D Size(Width,Height);
            auto* Target = FWidgetRenderer::CreateTargetFor(Size,TF_Bilinear,false);
            if (!Target) { OK=false; break; }
            Target->ClearColor = FLinearColor(.016f,.015f,.012f,1);
            for (int32 Pass=0;Pass<3;++Pass) Renderer->DrawWidget(Target,Widget,Size,0);
            FlushRenderingCommands();
            TArray<FColor> Pixels;
            FReadSurfaceDataFlags Flags;
            Flags.SetLinearToGamma(false);
            if (!Target->GameThread_GetRenderTargetResource()->ReadPixels(Pixels,Flags)) { OK=false; break; }
            int32 Visible=0;
            for(auto& Pixel : Pixels) { Pixel.A=255; if(Pixel.R>175) ++Visible; }
            OK &= Visible>250;
            TArray<uint8> Bytes;
            FImageUtils::CompressImageArray(Width,Height,Pixels,Bytes);
            const auto Path=Directory / FString::Printf(TEXT("%s-%d.png"),Culture,Width);
            OK &= FFileHelper::SaveArrayToFile(Bytes,*Path);
            Target->ReleaseResource();
            FlushRenderingCommands();
            UE_LOG(LogTemp,Display,TEXT("KIT_PREVIEW %s %s %d"),*Path,*Actual,int32(OK));
        }
#if !KIT_PRESETS
        if (HasSave && !Zh && FParse::Param(FCommandLine::Get(),TEXT("TestDraft")))
            OK &= TestDraft(View,Model);
        Model->Destroy();
#endif
    }
    BeginCleanup(Renderer);
    FlushRenderingCommands();
    return OK?0:5;
}
