// Optional, per-consumer latch for completed, actor-owned settings snapshots.
// Use a stable source pin (input parameter or impure lookup result).
struct FKitRevisionGate
{
    UClass* Model;
    FString SourceField, RevisionField;
    FKitRevisionGate(UBlueprint* Consumer, UClass* ModelClass, const TCHAR* Prefix)
        : Model(ModelClass), SourceField(FString(Prefix)+TEXT("Source")),
          RevisionField(FString(Prefix)+TEXT("Revision"))
    {
        check(Model->IsChildOf(AActor::StaticClass()));
        FindFieldChecked<FIntProperty>(Model,TEXT("KitRevision"));
        for (const FString& Field : {SourceField, RevisionField})
        {
            checkf(FBlueprintEditorUtils::FindNewVariableIndex(Consumer,*Field)==INDEX_NONE &&
                   !Consumer->ParentClass->FindPropertyByName(*Field), TEXT("Duplicate gate field %s"),*Field);
        }
        Member(Consumer,*SourceField,Type(UEdGraphSchema_K2::PC_Object,Model));
        Member(Consumer,*RevisionField,Type(UEdGraphSchema_K2::PC_Int),TEXT("0"));
    }

    UEdGraphPin* Enter(UEdGraph* G, UEdGraphPin* Exec, UEdGraphPin* Source) const
    {
        // Keep the dereference downstream of the validity branch. K2 OR is eager.
        auto* Ready = Branch(G,Exec,Valid(G,Source));
        auto* Different = Call(G,UKismetMathLibrary::StaticClass(),TEXT("NotEqual_ObjectObject"));
        Wire(Source,Different,TEXT("A"));
        Wire(Read(G,*SourceField),Different,TEXT("B"));
        auto* Changed = Call(G,UKismetMathLibrary::StaticClass(),TEXT("NotEqual_IntInt"));
        Wire(Read(G,TEXT("KitRevision"),Model,Source),Changed,TEXT("A"));
        Wire(Read(G,*RevisionField),Changed,TEXT("B"));
        auto* Either = Call(G,UKismetMathLibrary::StaticClass(),TEXT("BooleanOR"));
        Wire(Pin(Different,TEXT("ReturnValue")),Either,TEXT("A"));
        Wire(Pin(Changed,TEXT("ReturnValue")),Either,TEXT("B"));
        auto* Fresh = Branch(G,Pin(Ready,TEXT("then")),Pin(Either,TEXT("ReturnValue")));
        // Record before dispatch so a reentrant notification cannot apply twice.
        auto* At = Write(G,Pin(Fresh,TEXT("then")),*SourceField,Source);
        return Write(G,At,*RevisionField,Read(G,TEXT("KitRevision"),Model,Source));
    }

    UEdGraphPin* Reset(UEdGraph* G, UEdGraphPin* Exec) const
    {
        auto* Clear = Node<UK2Node_VariableSet>(G);
        Clear->VariableReference.SetSelfMember(*SourceField);
        Clear->AllocateDefaultPins();
        Wire(Exec,Clear,TEXT("execute"));
        return Pin(Clear,TEXT("then"));
    }
};
