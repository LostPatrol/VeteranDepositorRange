// Reusable 1080 x 550 artboard. Only the body scrolls; title and actions stay in view.
FLinearColor RGB(uint8 R,uint8 G,uint8 B) { return FLinearColor::FromSRGBColor(FColor(R,G,B)); }
const auto Coal=RGB(24,24,23), Panel=RGB(39,39,37), Line=RGB(73,70,61);
const auto Ink=RGB(255,249,235), Muted=RGB(202,200,190), InputFill=RGB(58,57,54);
struct FKitCanvas
{
    UWidgetTree* Tree;
    UCanvasPanel* Canvas;
    void Place(UWidget* W,float X,float Y,float Width,float Height) const
    {
        auto* Slot=Canvas->AddChildToCanvas(W);
        Slot->SetPosition({X,Y});
        Slot->SetSize({Width,Height});
    }
    void Paint(float X,float Y,float Width,float Height,FLinearColor Color,float Angle=0) const
    {
        auto* Tile=Tree->ConstructWidget<UBorder>();
        Tile->SetVisibility(ESlateVisibility::HitTestInvisible);
        Tile->SetBrush(FSlateColorBrush(Color));
        Tile->SetRenderTransformAngle(Angle);
        Place(Tile,X,Y,Width,Height);
    }
    UTextBlock* Caption(const TCHAR* Name,const TCHAR* Copy,int32 Size,FLinearColor Tint) const
    {
        auto* T=Tree->ConstructWidget<UTextBlock>(UTextBlock::StaticClass(),Name);
        T->bIsVariable=true;
        T->SetText(FText::FromString(Copy));
        T->SetVisibility(ESlateVisibility::HitTestInvisible);
        T->SetAutoWrapText(false);
        T->SetColorAndOpacity(FSlateColor(Tint));
        auto Font=T->Font;
        Font.Size=Size;
        if (Size<=15) Font.TypefaceFontName=TEXT("Regular");
        T->SetFont(Font);
        return T;
    }
    void Text(const TCHAR* Name,const TCHAR* Copy,float X,float Y,float W,float H,int Size,FLinearColor Tint,
              EHorizontalAlignment Align=HAlign_Left) const
    {
        auto* Fit=Tree->ConstructWidget<UScaleBox>();
        Fit->SetStretch(EStretch::ScaleToFit);
        Fit->SetStretchDirection(EStretchDirection::DownOnly);
        Fit->SetVisibility(ESlateVisibility::HitTestInvisible);
        auto* Slot=CastChecked<UScaleBoxSlot>(Fit->AddChild(Caption(Name,Copy,Size,Tint)));
        Slot->SetVerticalAlignment(VAlign_Center);
        Slot->SetHorizontalAlignment(Align);
        Place(Fit,X,Y,W,H);
    }
};

FKitCanvas Artboard(UWidgetTree* Tree,FLinearColor Tint,const TCHAR* Heading,const TCHAR* BuildNumber)
{
    auto* Scale=Tree->ConstructWidget<UScaleBox>();
    Tree->RootWidget=Scale;
    Scale->SetStretch(EStretch::ScaleToFit);
    auto* Frame=Tree->ConstructWidget<USizeBox>();
    Frame->SetWidthOverride(1080);
    Frame->SetHeightOverride(550);
    auto* Fit=CastChecked<UScaleBoxSlot>(Scale->AddChild(Frame));
    Fit->SetHorizontalAlignment(HAlign_Center);
    Fit->SetVerticalAlignment(VAlign_Center);
    const FKitCanvas Page{Tree,Tree->ConstructWidget<UCanvasPanel>()};
    Frame->SetContent(Page.Canvas);
    Page.Paint(0,0,1080,550,Coal);
    Page.Paint(0,0,1080,4,Tint);
    for(int32 I=0;I<3;++I) Page.Paint(32+I*11,24,6,26,Tint,18);
    Page.Text(TEXT("Title"),Heading,80,11,810,50,24,Ink);
    Page.Text(TEXT("Version"),*(FString(TEXT("v"))+BuildNumber),900,15,145,42,14,Muted,HAlign_Right);
    return Page;
}
