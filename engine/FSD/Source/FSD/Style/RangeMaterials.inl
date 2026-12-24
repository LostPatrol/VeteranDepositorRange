// The world uses one collection per world. The UI previews drafts independently.
UMaterialParameterCollection* Palette;
template<class T> T* NewStyleAsset(const TCHAR* Name)
{
    auto* Obj=NewObject<T>(CreatePackage(*(FString(Mount)+Name)),Name,RF_Public|RF_Standalone);
    FAssetRegistryModule::AssetCreated(Obj);
    return Obj;
}
template<class T> T* Expr(UMaterial* Mat)
{
    auto* E=NewObject<T>(Mat);
    Mat->Expressions.Add(E);
    return E;
}
void MakeStyleMaterial()
{
    auto* M=NewStyleAsset<UMaterial>(TEXT("M_Boundary"));
    M->MaterialDomain=MD_Surface;
    M->SetShadingModel(MSM_Unlit);
    M->BlendMode=BLEND_Translucent;
    M->Opacity.Constant=1.f;
    M->TwoSided=true;
    M->bDisableDepthTest=true;
    auto* Shader=Expr<UMaterialExpressionCustom>(M);
    Shader->Inputs.Reset();
    auto Input=[&](FName Name, UMaterialExpression* E){
        FCustomInput Arg;
        Arg.InputName=Name;
        Arg.Input.Expression=E;
        Shader->Inputs.Add(Arg);
    };
    for(const auto& P:Palette->ScalarParameters)
    {
        {
            auto* S=Expr<UMaterialExpressionCollectionParameter>(M);
            S->Collection=Palette;
            S->ParameterName=P.ParameterName;
            S->ParameterId=P.Id;
            Input(P.ParameterName,S);
        }
    }
    {
        auto* Depth=NewObject<UMaterialExpression>(M,FindObjectChecked<UClass>(nullptr,TEXT("/Script/Engine.MaterialExpressionSceneDepth")));
        M->Expressions.Add(Depth);
        Input(TEXT("FloorZ"),Depth);
        Input(TEXT("ShellZ"),Expr<UMaterialExpressionPixelDepth>(M));
        Input(TEXT("RayDir"),Expr<UMaterialExpressionCameraVectorWS>(M));
        Input(TEXT("ShellNormal"),Expr<UMaterialExpressionPixelNormalWS>(M));
        // Project view depth onto the surface normal. Clamp at grazing angles.
        Shader->Code=TEXT("float dist=abs(FloorZ-ShellZ)*max(0.10,abs(dot(RayDir,ShellNormal)));\n");
    }
    Shader->Code+=TEXT(
        "float3 ink=pow(saturate(float3(Red,Green,Blue)/255.0),2.2);\n"
        "float rim=max(0.0,dist-WidthCm*0.5);\n"
        "float aa=clamp(fwidth(dist)*0.6,0.25,3.0);\n"
        "float core=1.0-smoothstep(WidthCm*0.5-aa,WidthCm*0.5+aa,dist);\n"
        "float halo=GlowCm>0.0 ? pow(saturate(1.0-rim/max(GlowCm,0.01)),Falloff)*Power*0.01 : 0.0;\n"
        "float a=saturate(core+halo*(1.0-core))*Opacity*0.01;\n"
        "float3 col=ink*(1.0+halo);\n");
    Shader->OutputType=CMOT_Float4;
    {
        Shader->Code+=TEXT("return float4(col,a);");
        auto Mask=[&](bool RGB){
            auto* C=Expr<UMaterialExpressionComponentMask>(M);
            C->Input.Expression=Shader;
            C->R=C->G=C->B=RGB;
            C->A=!RGB;
            return C;
        };
        M->EmissiveColor.Expression=Mask(true);
        M->Opacity.Expression=Mask(false);
    }
    M->PostEditChange();
    Save(M);
}
// A single antialiased opaque disc shared by all preview samples.
void BuildDisc()
{
    constexpr int32 N=320;
    TArray<FColor> Pixels;
    for(int32 Y=0;Y<N;++Y) for(int32 X=0;X<N;++X)
    {
        const float R=FVector2D(X+.5f-N/2,Y+.5f-N/2).Size();
        Pixels.Emplace(255,255,255,uint8(255*FMath::Clamp(N/2-.5f-R,0.f,1.f)));
    }
    auto* T=NewStyleAsset<UTexture2D>(TEXT("T_PreviewDisc"));
    T->Source.Init(N,N,1,1,TSF_BGRA8,reinterpret_cast<const uint8*>(Pixels.GetData()));
    T->CompressionSettings=TC_EditorIcon;
    T->LODGroup=TEXTUREGROUP_UI;
    T->MipGenSettings=TMGS_NoMipmaps;
    T->NeverStream=true;
    T->PostEditChange();
    Save(T);
}
constexpr int32 Steps=12;
FString RingName(int32 Index){ return FString::Printf(TEXT("Band_%d"),Index); }

void BuildRangeMaterials()
{
    Palette=NewStyleAsset<UMaterialParameterCollection>(TEXT("MPC_Range"));
    for(const auto& Group:Sections) for(const auto& F:Group.Fields)
    {
        FCollectionScalarParameter P;
        P.ParameterName=F.Id;
        P.Id=FGuid::NewGuid();
        P.DefaultValue=FCString::Atof(F.Initial);
        Palette->ScalarParameters.Add(P);
    }
    Palette->PostEditChange();
    Save(Palette);
    MakeStyleMaterial();
    BuildDisc();
}
UEdGraphPin* ApplyRange(UEdGraph* G,UEdGraphPin* At,UClass* Model,UEdGraphPin* Source)
{
    for(const auto& Group:Sections) for(const auto& F:Group.Fields)
    {
        auto* Set=Call(G,UKismetMaterialLibrary::StaticClass(),TEXT("SetScalarParameterValue"),At);
        Pin(Set,TEXT("Collection"))->DefaultObject=Palette;
        Pin(Set,TEXT("ParameterName"))->DefaultValue=F.Id;
        Wire(Read(G,F.Id,Model,Source),Set,TEXT("ParameterValue"));
        At=Pin(Set,TEXT("then"));
    }
    return At;
}
