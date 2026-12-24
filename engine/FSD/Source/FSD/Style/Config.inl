constexpr TCHAR Mount[] = TEXT("/Game/VeteranDepositorRange/");
constexpr TCHAR SaveSlot[] = TEXT("Mods/VeteranDepositorRange_v1");
constexpr const TCHAR* Assets[] = {TEXT("InitSpacerig"), TEXT("InitCave"), TEXT("BP_VdrHub"), TEXT("WBP_VdrSettings"), TEXT("BPL_VdrRuntime"), TEXT("BP_VdrSettings"), TEXT("SG_VdrSettings")};
constexpr bool HasSave = true;
constexpr TCHAR Tab[] = TEXT("Settings");
constexpr bool Cards = false;
const FLinearColor Accent(1.f, 0.57f, 0.13f);
constexpr FCopy Title = {TEXT("Veteran Depositor Range"), TEXT("存矿老手范围")};
constexpr FCopy Intro = {TEXT("Drag a value or type a number. Apply to save the previewed style."), TEXT("左右拖动数值或直接输入。预览实时更新，点击应用保存。")};
constexpr TCHAR Version[] = TEXT("1.3.0");
const TArray<FSection> Sections = {
    {{TEXT("Boundary"), TEXT("边界线")}, 2, {
        {TEXT("Red"), {TEXT("Red"), TEXT("红")}, EField::number, TEXT("40"), 0, 255, 1, 64},
        {TEXT("Green"), {TEXT("Green"), TEXT("绿")}, EField::number, TEXT("210"), 0, 255, 1, 64},
        {TEXT("Blue"), {TEXT("Blue"), TEXT("蓝")}, EField::number, TEXT("255"), 0, 255, 1, 64},
        {TEXT("WidthCm"), {TEXT("Width (cm)"), TEXT("线宽（厘米）")}, EField::number, TEXT("6"), 1, 50, 1, 64},
    }},
    {{TEXT("Opacity & glow"), TEXT("不透明度与辉光")}, 2, {
        {TEXT("Opacity"), {TEXT("Opacity (%)"), TEXT("不透明度 (%)")}, EField::number, TEXT("85"), 0, 100, 1, 64},
        {TEXT("GlowCm"), {TEXT("Spread (cm)"), TEXT("辉光宽度（厘米）")}, EField::number, TEXT("24"), 0, 120, 1, 64},
        {TEXT("Power"), {TEXT("Intensity (%)"), TEXT("辉光强度 (%)")}, EField::number, TEXT("45"), 0, 200, 1, 64},
        {TEXT("Falloff"), {TEXT("Falloff"), TEXT("衰减")}, EField::number, TEXT("2"), 1, 6, 0.1, 64},
    }},
};
const TArray<FMetric> Metrics = {
};
