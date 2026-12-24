// Approximate the shader profile with concentric, tinted discs. All distances
// share a scale of 0.45 design units per cm. Only edits and page loads repaint.
void MakeSample(UBlueprint* BP)
{
    auto* Entry=Function(BP,TEXT("DrawRangeSample"));
    auto* G=Entry->GetGraph();
    auto* At=Pin(Entry,TEXT("then"));
    auto* Math=UKismetMathLibrary::StaticClass();
    auto Literal=[&](float X){
        auto* N=Call(G,UKismetSystemLibrary::StaticClass(),TEXT("MakeLiteralFloat"));
        Pin(N,TEXT("Value"))->DefaultValue=FString::SanitizeFloat(X);
        return Pin(N,TEXT("ReturnValue"));
    };
    auto Op=[&](const TCHAR* Fn,UEdGraphPin* A,UEdGraphPin* B){
        auto* N=Call(G,Math,Fn);
        Wire(A,N,TEXT("A")); Wire(B,N,TEXT("B"));
        return Pin(N,TEXT("ReturnValue"));
    };
    auto Mul=[&](UEdGraphPin* A,float K){return Op(TEXT("Multiply_FloatFloat"),A,Literal(K));};
    auto Pow=[&](UEdGraphPin* A,UEdGraphPin* B){
        auto* N=Call(G,Math,TEXT("MultiplyMultiply_FloatFloat"));
        Wire(A,N,TEXT("Base")); Wire(B,N,TEXT("Exp"));
        return Pin(N,TEXT("ReturnValue"));
    };
    TMap<FString,UEdGraphPin*> Data;
    for(const auto& Group:Sections) for(const auto& F:Group.Fields) Data.Add(F.Id,ControlValue(G,F));
    auto* Color=Call(G,Math,TEXT("MakeColor"));
    for(auto* Id:{TEXT("Red"),TEXT("Green"),TEXT("Blue")})
        Wire(Pow(Mul(Data[Id],1.f/255),Literal(2.2f)),Color,*FString(Id).Left(1));
    auto* Opacity=Mul(Data[TEXT("Opacity")],.01f);
    auto* Power=Mul(Data[TEXT("Power")],.01f);
    auto* LineWidth=Mul(Data[TEXT("WidthCm")],.5f);
    auto* Spread=Data[TEXT("GlowCm")];
    for(int32 I=0;I<=2*Steps+1;++I)
    {
        const bool Outer=I<=Steps;
        const bool Core=I==Steps;
        const float T=Outer?float(Steps-I)/Steps:float(I-Steps-1)/Steps;
        auto* W=Read(G,*RingName(I));
        auto* D=Op(TEXT("Add_FloatFloat"),LineWidth,Mul(Spread,T));
        auto* Size=Op(TEXT("Add_FloatFloat"),Literal(.54f),Mul(D,(Outer?1.f:-1.f)*.003f));
        auto* Vec=Call(G,Math,TEXT("MakeVector2D"));
        Wire(Size,Vec,TEXT("X")); Wire(Size,Vec,TEXT("Y"));
        auto* Scale=Call(G,UWidget::StaticClass(),TEXT("SetRenderScale"),At);
        Wire(W,Scale,TEXT("self"));
        Wire(Pin(Vec,TEXT("ReturnValue")),Scale,TEXT("Scale"));
        auto* Glow=Op(TEXT("Multiply_FloatFloat"),Power,Pow(Literal(1.f-T),Data[TEXT("Falloff")]));
        auto* Bright=Op(TEXT("Add_FloatFloat"),Literal(1),Glow);
        auto* Mix=Call(G,Math,TEXT("LinearColorLerp"));
        Pin(Mix,TEXT("A"))->DefaultValue=TEXT("(R=0.012,G=0.019,B=0.027,A=1)");
        Wire(Op(TEXT("Multiply_LinearColorFloat"),Pin(Color,TEXT("ReturnValue")),Bright),Mix,TEXT("B"));
        Wire(Core?Opacity:Op(TEXT("Multiply_FloatFloat"),Opacity,Op(TEXT("FMin"),Glow,Literal(1))),Mix,TEXT("Alpha"));
        auto* Tint=Call(G,UImage::StaticClass(),TEXT("SetColorAndOpacity"),Pin(Scale,TEXT("then")));
        Wire(W,Tint,TEXT("self"));
        Wire(Pin(Mix,TEXT("ReturnValue")),Tint,TEXT("InColorAndOpacity"));
        At=Pin(Tint,TEXT("then"));
    }
}
void BindRangePreview(UEdGraph* G,UClass* PageClass)
{
    for(const auto& Group:Sections) for(const auto& F:Group.Fields)
    {
        auto* Changed=Node<UK2Node_ComponentBoundEvent>(G);
        Changed->InitializeComponentBoundEventParams(FindFieldChecked<FObjectProperty>(PageClass,*F.Widget()),
            FindFieldChecked<FMulticastDelegateProperty>(USpinBox::StaticClass(),TEXT("OnValueChanged")));
        Changed->AllocateDefaultPins();
        Call(G,PageClass,TEXT("DrawRangeSample"),Pin(Changed,TEXT("then")));
    }
}
