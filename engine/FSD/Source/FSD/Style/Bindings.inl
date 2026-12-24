// Generate K2 calls on the page. Controls edit a draft, never a live actor on keystrokes.
UEdGraphPin* ControlValue(UEdGraph* G,const FKitField& F)
{
    auto* Source=Read(G,*F.Widget());
    if (F.Kind==EField::key) return Read(G,TEXT("SelectedKey"),UInputKeySelector::StaticClass(),Source);
    const bool Toggle=F.Kind==EField::toggle;
    const bool Text=F.Kind==EField::text;
    auto* Getter=Call(G,Toggle?UCheckBox::StaticClass():Text?UEditableTextBox::StaticClass():USpinBox::StaticClass(),
        Toggle?TEXT("IsChecked"):Text?TEXT("GetText"):TEXT("GetValue"));
    Wire(Source,Getter,TEXT("self"));
    auto* Value=Pin(Getter,TEXT("ReturnValue"));
    if (Text)
    {
        auto* Convert=Call(G,UKismetTextLibrary::StaticClass(),TEXT("Conv_TextToString"));
        Wire(Value,Convert,TEXT("InText"));
        Value=Pin(Convert,TEXT("ReturnValue"));
    }
    return Bounded(G,F,Value);
}

#include "RangePreview.inl"
UEdGraphPin* Populate(UEdGraph* G,UEdGraphPin* At,const FKitField& F,UEdGraphPin* Value)
{
    const bool Key=F.Kind==EField::key, Toggle=F.Kind==EField::toggle, Text=F.Kind==EField::text;
    if (Text)
    {
        auto* Convert=Call(G,UKismetTextLibrary::StaticClass(),TEXT("Conv_StringToText"));
        Wire(Value,Convert,TEXT("InString"));
        Value=Pin(Convert,TEXT("ReturnValue"));
    }
    auto* Set=Call(G,Key?UInputKeySelector::StaticClass():Toggle?UCheckBox::StaticClass():Text?UEditableTextBox::StaticClass():USpinBox::StaticClass(),
        Key?TEXT("SetSelectedKey"):Toggle?TEXT("SetIsChecked"):Text?TEXT("SetText"):TEXT("SetValue"),At);
    Wire(Read(G,*F.Widget()),Set,TEXT("self"));
    Wire(Value,Set,Key?TEXT("InSelectedKey"):Toggle?TEXT("InIsChecked"):Text?TEXT("InText"):TEXT("NewValue"));
    return Pin(Set,TEXT("then"));
}

UEdGraphPin* DisplayCount(UEdGraph* G,UEdGraphPin* At,const TCHAR* Name,UEdGraphPin* Value)
{
    auto* Format=Call(G,UKismetTextLibrary::StaticClass(),TEXT("Conv_IntToText"));
    Wire(Value,Format,TEXT("Value"));
    auto* Show=Call(G,UTextBlock::StaticClass(),TEXT("SetText"),At);
    Wire(Read(G,Name),Show,TEXT("self"));
    Wire(Pin(Format,TEXT("ReturnValue")),Show,TEXT("InText"));
    return Pin(Show,TEXT("then"));
}

UEdGraphPin* RefreshMetrics(UEdGraph* G,UEdGraphPin* At,UClass* Model,UEdGraphPin* Source,UEdGraphPin* Zh)
{
    // Clamp each input before summing. 32 x 60,000,000 still fits a signed int.
    const auto Amount=[&](const FMetric& M){
        auto* Clamp=Call(G,UKismetMathLibrary::StaticClass(),TEXT("Clamp"));
        Wire(Read(G,M.Id,Model,Source),Clamp,TEXT("Value"));
        Pin(Clamp,TEXT("Max"))->DefaultValue=TEXT("60000000");
        return Pin(Clamp,TEXT("ReturnValue"));
    };
    UEdGraphPin* Sum=nullptr;
    for (const auto& M : Metrics)
    {
        auto* Add=Call(G,UKismetMathLibrary::StaticClass(),TEXT("Add_IntInt"));
        if (Sum) Wire(Sum,Add,TEXT("A"));
        Wire(Amount(M),Add,TEXT("B"));
        Sum=Pin(Add,TEXT("ReturnValue"));
    }
    At=Write(G,At,TEXT("KitTotal"),Sum);
    auto* Total=Read(G,TEXT("KitTotal"));
    At=SetLabel(G,At,TEXT("TotalLabel"),Zh,TEXT("TOTAL"),TEXT("合计"));
    At=DisplayCount(G,At,TEXT("TotalValue"),Total);
    auto* Denom=Call(G,UKismetMathLibrary::StaticClass(),TEXT("FMax"));
    Wire(Total,Denom,TEXT("A"));
    Pin(Denom,TEXT("B"))->DefaultValue=TEXT("1");
    for (const auto& M : Metrics)
    {
        auto* Value=Amount(M);
        At=SetLabel(G,At,*(FString(TEXT("Caption_"))+M.Id),Zh,M.Label.En,M.Label.Zh);
        At=DisplayCount(G,At,*(FString(TEXT("Value_"))+M.Id),Value);
        auto* Share=Call(G,UKismetMathLibrary::StaticClass(),TEXT("Divide_FloatFloat"));
        Wire(Value,Share,TEXT("A"));
        Wire(Pin(Denom,TEXT("ReturnValue")),Share,TEXT("B"));
        auto* Bar=Call(G,UProgressBar::StaticClass(),TEXT("SetPercent"),At);
        Wire(Read(G,*(FString(TEXT("Bar_"))+M.Id)),Bar,TEXT("self"));
        Wire(Pin(Share,TEXT("ReturnValue")),Bar,TEXT("InPercent"));
        auto* Percent=Call(G,UKismetTextLibrary::StaticClass(),TEXT("AsPercent_Float"));
        Wire(Pin(Share,TEXT("ReturnValue")),Percent,TEXT("Value"));
        Pin(Percent,TEXT("MaximumFractionalDigits"))->DefaultValue=TEXT("1");
        auto* Show=Call(G,UTextBlock::StaticClass(),TEXT("SetText"),Pin(Bar,TEXT("then")));
        Wire(Read(G,*(FString(TEXT("Share_"))+M.Id)),Show,TEXT("self"));
        Wire(Pin(Percent,TEXT("ReturnValue")),Show,TEXT("InText"));
        At=Pin(Show,TEXT("then"));
    }
    return At;
}

// Label and tint both distinguish the two states, including in monochrome.
void UpdateToggle(UEdGraph* G,UEdGraphPin* At,const FKitField& F)
{
    auto* State=Branch(G,At,ControlValue(G,F));
    const auto Id=FString(TEXT("State_"))+F.Id;
    SetLabel(G,Pin(State,TEXT("then")),*Id,Chinese(G),TEXT("ON"),TEXT("开启"));
    SetLabel(G,Pin(State,TEXT("else")),*Id,Chinese(G),TEXT("OFF"),TEXT("关闭"));
}

void BuildRefreshPanel(UBlueprint* BP,UClass* Model)
{
    auto* Enter=Function(BP,TEXT("RefreshPanel"));
    auto* G=Enter->GetGraph();
    auto* Source=Read(G,TEXT("KitModel"));
    auto* Ready=Branch(G,Pin(Enter,TEXT("then")),Valid(G,Source));
    auto* Zh=Chinese(G);
    auto* At=SetLabel(G,Pin(Ready,TEXT("then")),TEXT("Title"),Zh,Title.En,Title.Zh);
    At=SetLabel(G,At,TEXT("Intro"),Zh,Intro.En,Intro.Zh);
    if (Metrics.Num()) At=RefreshMetrics(G,At,Model,Source,Zh);
    int32 I=0;
    for (const auto& Group : Sections)
    {
        At=SetLabel(G,At,*FString::Printf(TEXT("Section%d"),I++),Zh,Group.Heading.En,Group.Heading.Zh);
        for (const auto& F : Group.Fields)
        {
            At=SetLabel(G,At,*(FString(TEXT("Caption_"))+F.Id),Zh,F.Label.En,F.Label.Zh);
            At=Populate(G,At,F,Read(G,F.Id,Model,Source));
            if (F.Kind==EField::toggle)
            {
                auto* Sequence=Node<UK2Node_ExecutionSequence>(G);
                Sequence->AllocateDefaultPins();
                Wire(At,Sequence,TEXT("execute"));
                UpdateToggle(G,Pin(Sequence,TEXT("then_0")),F);
                At=Pin(Sequence,TEXT("then_1"));
            }
        }
    }
    At=Pin(Call(G,BP->SkeletonGeneratedClass,TEXT("DrawRangeSample"),At),TEXT("then"));
    if (HasSave)
    {
        At=SetLabel(G,At,TEXT("ApplyText"),Zh,TEXT("Apply and save"),TEXT("应用并保存"));
        SetLabel(G,At,TEXT("Status"),Zh,TEXT("Changes apply when saved."),TEXT("修改后点击右侧按钮生效。"));
    }
}

void BindApply(UEdGraph* G,UClass* PageClass,UClass* Model,UClass* Schema)
{
    auto* Handler=Node<UK2Node_ComponentBoundEvent>(G);
    Handler->InitializeComponentBoundEventParams(FindFieldChecked<FObjectProperty>(PageClass,TEXT("ApplyButton")),
        FindFieldChecked<FMulticastDelegateProperty>(UButton::StaticClass(),TEXT("OnClicked")));
    Handler->AllocateDefaultPins();
    auto* Source=Read(G,TEXT("KitModel"));
    auto* ValidSource=Branch(G,Pin(Handler,TEXT("then")),Valid(G,Source));
    auto* Create=Call(G,UGameplayStatics::StaticClass(),TEXT("CreateSaveGameObject"),Pin(ValidSource,TEXT("then")));
    Pin(Create,TEXT("SaveGameClass"))->DefaultObject=Schema;
    auto* Data=Cast(G,Pin(Create,TEXT("ReturnValue")),Schema);
    auto* At=Pin(Create,TEXT("then"));
    for (const auto& Group : Sections) for (const auto& F : Group.Fields)
        At=Write(G,At,F.Id,ControlValue(G,F),Schema,Data);
    auto* Store=Call(G,UGameplayStatics::StaticClass(),TEXT("SaveGameToSlot"),At);
    Pin(Store,TEXT("SlotName"))->DefaultValue=SaveSlot;
    Wire(Data,Store,TEXT("SaveGameObject"));
    auto* Saved=Branch(G,Pin(Store,TEXT("then")),Pin(Store,TEXT("ReturnValue")));
    SetLabel(G,Pin(Saved,TEXT("else")),TEXT("Status"),Chinese(G),TEXT("Save failed. Retry to apply."),TEXT("保存失败，设置尚未生效，请重试。"));
    At=Pin(Saved,TEXT("then"));
    for (const auto& Group : Sections) for (const auto& F : Group.Fields)
        At=Write(G,At,F.Id,Read(G,F.Id,Schema,Data),Model,Source);
    At=ApplyRange(G,At,Model,Source);
    auto* Add=Call(G,UKismetMathLibrary::StaticClass(),TEXT("Add_IntInt"));
    Wire(Read(G,TEXT("KitRevision"),Model,Source),Add,TEXT("A"));
    Pin(Add,TEXT("B"))->DefaultValue=TEXT("1");
    At=Write(G,At,TEXT("KitRevision"),Pin(Add,TEXT("ReturnValue")),Model,Source);
    At=Pin(Call(G,PageClass,TEXT("RefreshPanel"),At),TEXT("then"));
    SetLabel(G,At,TEXT("Status"),Chinese(G),TEXT("Applied and saved."),TEXT("已应用并保存。"));
}

UClass* Page(UClass* Library,UClass* Model,UClass* Schema)
{
    auto* BP=CastChecked<UWidgetBlueprint>(FKismetEditorUtilities::CreateBlueprint(UUserWidget::StaticClass(),
        CreatePackage(*(FString(Mount)+Assets[3])),Assets[3],BPTYPE_Normal,
        UWidgetBlueprint::StaticClass(),UWidgetBlueprintGeneratedClass::StaticClass()));
    auto* Interface=HubInterface(TEXT("IHubPageWidget"));
    check(FBlueprintEditorUtils::ImplementNewInterface(BP,Interface->GetFName()));
    TextDefault(HubResult(BP,TEXT("GetPageInfo")),TEXT("PageName"),Tab);
    Pin(HubResult(BP,TEXT("GetContainerMode")),TEXT("bStretchToContainer"))->DefaultValue=TEXT("true");
    Member(BP,TEXT("KitModel"),Type(UEdGraphSchema_K2::PC_Object,Model));
    if (Metrics.Num()) Member(BP,TEXT("KitTotal"),Type(UEdGraphSchema_K2::PC_Int));
    Layout(BP->WidgetTree);
    Compile(BP);
    MakeSample(BP);
    Compile(BP);
    BuildRefreshPanel(BP,Model);
    auto* PageClass=Compile(BP);
    auto* G=BP->UbergraphPages[0];
    const auto Open=[&](UClass* Owner,const TCHAR* Name){
        auto* Find=Call(G,Library,TEXT("FindSettings"),Pin(Event(G,Owner,Name),TEXT("then")));
        Wire(Self(G),Find,TEXT("Context"));
        auto* At=Write(G,Pin(Find,TEXT("then")),TEXT("KitModel"),Pin(Find,TEXT("Settings")));
        Call(G,PageClass,TEXT("RefreshPanel"),At);
    };
    Open(UUserWidget::StaticClass(),TEXT("Construct"));
    Open(Interface,TEXT("HubPageOpened"));
    for(const auto& Group : Sections) for(const auto& F : Group.Fields)
    {
        if (F.Kind!=EField::toggle) continue;
        auto* Changed=Node<UK2Node_ComponentBoundEvent>(G);
        Changed->InitializeComponentBoundEventParams(FindFieldChecked<FObjectProperty>(PageClass,*F.Widget()),
            FindFieldChecked<FMulticastDelegateProperty>(UCheckBox::StaticClass(),TEXT("OnCheckStateChanged")));
        Changed->AllocateDefaultPins();
        UpdateToggle(G,Pin(Changed,TEXT("then")),F);
    }
    BindRangePreview(G,PageClass);
    if (Schema) BindApply(G,PageClass,Model,Schema);
    auto* Class=Compile(BP);
    Save(BP);
    return Class;
}
