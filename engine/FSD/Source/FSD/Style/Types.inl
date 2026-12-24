// These descriptions are consumed by the editor only.
struct FCopy { const TCHAR* En; const TCHAR* Zh; };
enum class EField { toggle, text, number, key };
struct FKitField
{
    const TCHAR* Id;
    FCopy Label;
    EField Kind;
    const TCHAR* Initial;
    double Min, Max, Step;
    int32 Limit;
    FString Widget() const { return FString(TEXT("Input_")) + Id; }
};
struct FSection { FCopy Heading; int32 Columns; TArray<FKitField> Fields; };
struct FMetric { const TCHAR* Id; FCopy Label; int32 Sample; };
