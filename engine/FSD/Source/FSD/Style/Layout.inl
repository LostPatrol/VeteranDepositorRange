void DrawInput(const FKitCanvas& C,const FKitField& F,float X,float Y,float W)
{
    const FName Name(*F.Widget());
    const auto LabelId=FString(TEXT("Caption_"))+F.Id;
    auto* Tree=C.Tree;
    C.Paint(X,Y,W,50,Panel);
    if (F.Kind==EField::toggle)
    {
        auto* Box=Tree->ConstructWidget<UCheckBox>(UCheckBox::StaticClass(),Name);
        Box->bIsVariable=true;
        Box->SetIsChecked(FCString::ToBool(F.Initial));
        const float H=Cards?56.f:50.f;
        auto Active=Accent*.115f;
        Active.A=1;
        const auto Hover=FLinearColor::LerpUsingHSV(Panel,Accent,.16f);
        Box->WidgetStyle.SetCheckBoxType(ESlateCheckBoxType::ToggleButton)
            .SetUncheckedImage(FSlateColorBrush(Panel)).SetUncheckedHoveredImage(FSlateColorBrush(Line))
            .SetUncheckedPressedImage(FSlateColorBrush(InputFill)).SetCheckedImage(FSlateColorBrush(Active))
            .SetCheckedHoveredImage(FSlateColorBrush(Hover)).SetCheckedPressedImage(FSlateColorBrush(InputFill));
        Box->WidgetStyle.Padding=FMargin(0);
        Box->HorizontalAlignment=HAlign_Fill;
        auto* Area=Tree->ConstructWidget<USizeBox>();
        Area->SetHeightOverride(H);
        Box->SetContent(Area);
        C.Place(Box,X,Y,W,H);
        C.Text(*LabelId,F.Label.En,X+18,Y,W-98,H,16,Ink);
        C.Text(*(FString(TEXT("State_"))+F.Id),TEXT(""),X+W-74,Y,56,H,15,Accent,HAlign_Right);
        return;
    }
    const float Width=F.Kind==EField::text ? W*.49f : 126.f;
    C.Text(*LabelId,F.Label.En,X+15,Y,W-Width-38,50,15,Ink);
    UWidget* Control=nullptr;
    if (F.Kind==EField::number)
    {
        auto* N=Tree->ConstructWidget<USpinBox>(USpinBox::StaticClass(),Name);
        N->SetMinValue(F.Min); N->SetMaxValue(F.Max);
        N->SetMinSliderValue(F.Min); N->SetMaxSliderValue(F.Max);
        N->SetDelta(F.Step);
        N->SetValue(FCString::Atof(F.Initial));
        N->Font.Size=15;
        N->SetMinFractionalDigits(0);
        N->SetMaxFractionalDigits(1);
        N->WidgetStyle.ArrowsImage=FSlateNoResource();
        N->WidgetStyle.BackgroundBrush=FSlateColorBrush(InputFill);
        N->WidgetStyle.ActiveFillBrush=FSlateColorBrush(Accent*.32f);
        N->WidgetStyle.InactiveFillBrush=FSlateColorBrush(InputFill);
        N->SetForegroundColor(FSlateColor(Ink));
        Control=N;
    }
    else if (F.Kind==EField::key)
    {
        auto* K=Tree->ConstructWidget<UInputKeySelector>(UInputKeySelector::StaticClass(),Name);
        K->TextStyle.Font.Size=15;
        K->WidgetStyle.SetNormal(FSlateColorBrush(InputFill)).SetHovered(FSlateColorBrush(Line));
        K->TextStyle.ColorAndOpacity=Ink;
        K->bAllowModifierKeys=false;
        K->bAllowGamepadKeys=true;
        Control=K;
    }
    else
    {
        auto* Edit=Tree->ConstructWidget<UEditableTextBox>(UEditableTextBox::StaticClass(),Name);
        auto& Style=Edit->WidgetStyle;
        Style.Font.Size=14;
        Style.ForegroundColor=Ink;
        Style.BackgroundImageNormal=FSlateColorBrush(InputFill);
        Style.BackgroundImageHovered=FSlateColorBrush(Line);
        Style.BackgroundImageFocused=FSlateColorBrush(Line);
        Style.Padding=FMargin(8,5);
        Control=Edit;
    }
    Control->bIsVariable=true;
    C.Place(Control,X+W-Width-10,Y+8,Width,34);
}

// Row order belongs to the page definition. Values and shares come from the world model.
float DrawMetrics(const FKitCanvas& C)
{
    const float H=FMath::Max(142.f,Metrics.Num()*44.f+16);
    C.Paint(0,8,236,142,Panel);
    C.Paint(0,8,4,142,Accent);
    C.Text(TEXT("TotalLabel"),TEXT("TOTAL"),22,23,196,28,15,Muted);
    C.Text(TEXT("TotalValue"),TEXT("0"),20,48,196,84,46,Ink);
    int32 Index=0;
    for (const auto& M : Metrics)
    {
        const float Y=8+Index*44;
        C.Text(*(FString(TEXT("Caption_"))+M.Id),M.Label.En,264,Y,260,42,15,Ink);
        C.Text(*(FString(TEXT("Value_"))+M.Id),TEXT("0"),896,Y,104,42,17,Ink,HAlign_Right);
        auto* Bar=C.Tree->ConstructWidget<UProgressBar>(UProgressBar::StaticClass(),*(FString(TEXT("Bar_"))+M.Id));
        Bar->bIsVariable=true;
        Bar->WidgetStyle.SetBackgroundImage(FSlateColorBrush(InputFill));
        Bar->WidgetStyle.SetFillImage(FSlateColorBrush(FLinearColor::White));
        Bar->SetFillColorAndOpacity(Accent);
        Bar->BorderPadding=FVector2D::ZeroVector;
        Bar->SetVisibility(ESlateVisibility::HitTestInvisible);
        C.Place(Bar,540,Y+16,252,10);
        C.Text(*(FString(TEXT("Share_"))+M.Id),TEXT("0%"),800,Y,87,42,15,Muted,HAlign_Right);
        ++Index;
    }
    return H+14;
}

void Layout(UWidgetTree* Tree)
{
    const auto Page=Artboard(Tree,Accent,Title.En,Version);
    Page.Text(TEXT("Intro"),Intro.En,30,58,1016,30,15,Muted);
    Page.Paint(30,98,1020,1,Line);
    auto* Scroll=Tree->ConstructWidget<UScrollBox>();
    Scroll->WidgetStyle.SetTopShadowBrush(FSlateNoResource()).SetBottomShadowBrush(FSlateNoResource());
    Scroll->WidgetBarStyle.VerticalTopSlotImage=FSlateNoResource();
    Scroll->WidgetBarStyle.VerticalBottomSlotImage=FSlateNoResource();
    Scroll->WidgetBarStyle.NormalThumbImage=FSlateColorBrush(Line);
    Scroll->SetScrollbarThickness(FVector2D(5,5));
    Page.Place(Scroll,30,104,700,366);
    Page.Paint(742,115,308,336,FLinearColor(.012f,.019f,.027f,1.f));
    auto* Disc=LoadObject<UTexture2D>(nullptr,TEXT("/Game/VeteranDepositorRange/T_PreviewDisc.T_PreviewDisc"));
    check(Disc);
    for(int32 I=0;I<=2*Steps+1;++I)
    {
        auto* Sample=Tree->ConstructWidget<UImage>(UImage::StaticClass(),*RingName(I));
        Sample->bIsVariable=true;
        Sample->SetBrushFromTexture(Disc);
        Sample->SetVisibility(ESlateVisibility::HitTestInvisible);
        Page.Place(Sample,746,133,300,300);
    }
    auto* Content=Tree->ConstructWidget<USizeBox>();
    Scroll->AddChild(Content);
    const FKitCanvas Body{Tree,Tree->ConstructWidget<UCanvasPanel>()};
    Content->SetContent(Body.Canvas);
    float Y=Metrics.Num()?DrawMetrics(Body):0;
    int32 GroupIndex=0;
    for (const auto& Group : Sections)
    {
        Body.Text(*FString::Printf(TEXT("Section%d"),GroupIndex),Group.Heading.En,0,Y,660,44,17,Accent);
        Y+=44;
        const float W=(690.f/Group.Columns)-10;
        const float Pitch=Cards?64.f:58.f;
        int32 Index=0;
        for(const auto& F : Group.Fields)
        {
            DrawInput(Body,F,(Index%Group.Columns)*(W+10),Y+(Index/Group.Columns)*Pitch,W);
            ++Index;
        }
        Y+=Pitch*((Index+Group.Columns-1)/Group.Columns)+6;
        ++GroupIndex;
    }
    Content->SetHeightOverride(Y);
    if (HasSave)
    {
        Page.Paint(30,478,1020,1,Line);
        Page.Text(TEXT("Status"),TEXT(""),30,490,770,43,15,Muted);
        auto* Apply=Tree->ConstructWidget<UButton>(UButton::StaticClass(),TEXT("ApplyButton"));
        Apply->bIsVariable=true;
        Apply->WidgetStyle.SetNormal(FSlateColorBrush(Accent)).SetHovered(FSlateColorBrush(Accent*.83f))
            .SetPressed(FSlateColorBrush(Accent*.68f));
        Apply->SetContent(Page.Caption(TEXT("ApplyText"),TEXT("Apply and save"),16,Coal));
        Page.Place(Apply,832,491,218,44);
    }
}
