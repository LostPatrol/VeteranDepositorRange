// Preserves the loader registry entries owned by this Pak.
bool WriteRegistry(const FString& Input, const FString& Output)
{
    TUniquePtr<FArchive> Source(IFileManager::Get().CreateFileReader(*Input));
    FAssetRegistryState Registry;
    if (!Source || !Registry.Load(*Source)) { return false; }
    TSet<FName> Packages;
    for (const auto* Name : Assets) Packages.Add(FName(*(FString(Mount) + Name)));
    for (const auto* Name : {TEXT("BP_DepositorRange"), TEXT("M_Boundary"), TEXT("T_PreviewDisc"), TEXT("MPC_Range")})
        Packages.Add(FName(*(FString(Mount)+Name)));
    FAssetRegistrySerializationOptions Options;
    Options.bSerializeAssetRegistry = true;
    Options.bSerializePackageData = true;
    Registry.PruneAssetData(Packages, {}, Options);
    TArray<FAssetData> Entries;
    Registry.GetAllAssets({},Entries);
    TSet<FName> Seen;
    for (const auto& Entry : Entries)
    {
        if (!Packages.Contains(Entry.PackageName)) return false;
        Seen.Add(Entry.PackageName);
    }
    UE_LOG(LogTemp,Display,TEXT("KIT_REGISTRY %d packages, %d assets"),Seen.Num(),Entries.Num());
    TUniquePtr<FArchive> Destination(IFileManager::Get().CreateFileWriter(*Output));
    return Destination && Seen.Num() == Packages.Num() && Registry.Save(*Destination, Options);
}
