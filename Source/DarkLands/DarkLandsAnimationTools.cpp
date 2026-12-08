#include "DarkLandsAnimationTools.h"
#include "DarkLandsReadinessAnimInstance.h"
#if WITH_EDITOR
#include "Animation/AnimBlueprint.h"
#include "Animation/AnimSequence.h"
#include "Animation/Skeleton.h"
#include "Animation/AnimData/IAnimationDataController.h"
#include "AnimPose.h"
#include "AnimGraphNode_Slot.h"
#include "K2Node_VariableGet.h"
#include "AnimGraphNode_LayeredBoneBlend.h"
#include "AnimGraphNode_SaveCachedPose.h"
#include "AnimGraphNode_UseCachedPose.h"
#include "Kismet2/BlueprintEditorUtils.h"
#include "Kismet2/KismetEditorUtilities.h"
#include "AssetToolsModule.h"
#include "EdGraph/EdGraph.h"
#include "EdGraph/EdGraphPin.h"
#include "Misc/PackageName.h"
#endif
FString UDarkLandsAnimationTools::DescribeGraph(UAnimBlueprint* Blueprint)
{
    FString Result;
#if WITH_EDITOR
    if (!Blueprint) return TEXT("No blueprint");
    TArray<UEdGraph*> Graphs; Blueprint->GetAllGraphs(Graphs);
    for (auto* Graph:Graphs)
    {
        Result += Graph->GetName()+TEXT("\n");
        for (UEdGraphNode* Node:Graph->Nodes)
        {
            Result += TEXT("  ")+Node->GetName()+TEXT(" ")+Node->GetClass()->GetName()+TEXT("\n");
            if (auto* Slot=Cast<UAnimGraphNode_Slot>(Node)) Result += TEXT("    SLOT ")+Slot->Node.SlotName.ToString()+TEXT("\n");
            for (auto* Pin:Node->Pins)
                for (auto* Link:Pin->LinkedTo) Result += TEXT("    ")+Pin->PinName.ToString()+TEXT(" -> ")+Link->GetOwningNode()->GetName()+TEXT(".")+Link->PinName.ToString()+TEXT("\n");
        }
    }
#endif
    return Result;
}
bool UDarkLandsAnimationTools::AddGuardLayer(UAnimBlueprint* Blueprint)
{
#if WITH_EDITOR
    if (!Blueprint || !Blueprint->GetPathName().StartsWith(TEXT("/Game/DarkLands/"))) return false;
    TArray<UEdGraph*> Graphs; Blueprint->GetAllGraphs(Graphs);
    UAnimGraphNode_Slot* Main=nullptr;
    for (auto* Graph:Graphs) for (UEdGraphNode* Node:Graph->Nodes)
        if (auto* Slot=Cast<UAnimGraphNode_Slot>(Node))
        { if (Slot->Node.SlotName==TEXT("DarkLandsUpperBody")) return true; if (Slot->Node.SlotName==TEXT("DefaultSlot")) Main=Slot; }
    if (!Main) return false;
    auto* Input=Main->FindPin(TEXT("Source"));
    if (!Input || Input->LinkedTo.Num()!=1) return false;
    auto* Base=Input->LinkedTo[0]; auto* Graph=Main->GetGraph();
    Blueprint->Modify(); Graph->Modify(); Main->Modify();
    Blueprint->TargetSkeleton->RegisterSlotNode(TEXT("DarkLandsUpperBody"));
    Blueprint->TargetSkeleton->SetSlotGroupName(TEXT("DarkLandsUpperBody"),TEXT("DarkLandsDefense"));
    auto* Upper=NewObject<UAnimGraphNode_Slot>(Graph); Graph->AddNode(Upper,false,false); Upper->CreateNewGuid(); Upper->Node.SlotName=TEXT("DarkLandsUpperBody"); Upper->AllocateDefaultPins();
    auto* Layer=NewObject<UAnimGraphNode_LayeredBoneBlend>(Graph); Graph->AddNode(Layer,false,false); Layer->CreateNewGuid();
    Layer->Node.BlendPoses.SetNum(1);Layer->Node.BlendWeights={1.f};Layer->Node.LayerSetup.SetNum(1);
    FBranchFilter Filter; Filter.BoneName=TEXT("spine_01");Filter.BlendDepth=3;
    Layer->Node.LayerSetup[0].BranchFilters.Add(Filter);Layer->Node.bMeshSpaceRotationBlend=true;Layer->AllocateDefaultPins();
    auto Output=[](UEdGraphNode* Node)->UEdGraphPin* {for(auto* P:Node->Pins) if(P->Direction==EGPD_Output) return P;return nullptr;};
    auto* BlendInput=Layer->FindPin(TEXT("BlendPoses_0")); if (!BlendInput) return false;
    auto* Cache=NewObject<UAnimGraphNode_SaveCachedPose>(Graph);Graph->AddNode(Cache,false,false);Cache->CreateNewGuid();Cache->CacheName=TEXT("DarkLandsLocomotion");Cache->AllocateDefaultPins();
    auto UseCache=[&](){auto* Use=NewObject<UAnimGraphNode_UseCachedPose>(Graph);Graph->AddNode(Use,false,false);Use->CreateNewGuid();Use->SaveCachedPoseNode=Cache;Use->AllocateDefaultPins();return Use;};
    auto* UseA=UseCache();auto* UseB=UseCache();
    Input->BreakAllPinLinks();Base->MakeLinkTo(Cache->FindPin(TEXT("Pose")));Output(UseA)->MakeLinkTo(Upper->FindPin(TEXT("Source")));Output(UseB)->MakeLinkTo(Layer->FindPin(TEXT("BasePose")));
    Output(Upper)->MakeLinkTo(BlendInput);Output(Layer)->MakeLinkTo(Input);
    Upper->NodePosX=Main->NodePosX-500; Upper->NodePosY=Main->NodePosY+160;Layer->NodePosX=Main->NodePosX-250;Layer->NodePosY=Main->NodePosY;
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);
    Blueprint->MarkPackageDirty();return Blueprint->Status!=BS_Error;
#else
    return false;
#endif
}
bool UDarkLandsAnimationTools::MoveFootIKBeforeCombat(UAnimBlueprint* Blueprint)
{
#if WITH_EDITOR
    if(!Blueprint || !Blueprint->GetPathName().StartsWith(TEXT("/Game/DarkLands/"))) return false;
    TArray<UEdGraph*> Graphs;Blueprint->GetAllGraphs(Graphs);
    for(auto* Graph:Graphs) for(UEdGraphNode* Node:Graph->Nodes)
    {
        auto* Main=Cast<UAnimGraphNode_Slot>(Node);
        if(!Main || Main->Node.SlotName!=TEXT("DefaultSlot"))continue;
        auto* Source=Main->FindPin(TEXT("Source"));auto* Pose=Main->FindPin(TEXT("Pose"));
        if(!Source || !Pose || Source->LinkedTo.Num()!=1 || Pose->LinkedTo.Num()!=1)return false;
        auto* RigSource=Pose->LinkedTo[0];auto* Rig=RigSource->GetOwningNode();
        if(Rig->GetClass()->GetName()!=TEXT("AnimGraphNode_ControlRig"))return true;
        auto* RigPose=Rig->FindPin(TEXT("Pose"));if(!RigPose || RigPose->LinkedTo.Num()!=1)return false;
        auto* Base=Source->LinkedTo[0];auto* Result=RigPose->LinkedTo[0];
        Blueprint->Modify();Graph->Modify();
        Source->BreakAllPinLinks();Pose->BreakAllPinLinks();RigPose->BreakAllPinLinks();
        Base->MakeLinkTo(RigSource);RigPose->MakeLinkTo(Source);Pose->MakeLinkTo(Result);
        FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);Blueprint->MarkPackageDirty();return Blueprint->Status!=BS_Error;
    }
#endif
    return false;
}
UAnimSequence* UDarkLandsAnimationTools::BakeClip(UAnimSequence* Source,const FString& Destination,float Start,float End,bool bInPlace,float HeightOffset)
{
#if WITH_EDITOR
    if (!Source || !Destination.StartsWith(TEXT("/Game/DarkLands/")) || End<=Start) return nullptr;
    Start=FMath::Clamp(Start,0.f,Source->GetPlayLength());End=FMath::Clamp(End,Start,Source->GetPlayLength());
    auto* Result=Cast<UAnimSequence>(FModuleManager::LoadModuleChecked<FAssetToolsModule>(TEXT("AssetTools")).Get().DuplicateAsset(FPackageName::GetLongPackageAssetName(Destination),FPackageName::GetLongPackagePath(Destination),Source));
    if (!Result) return nullptr;
    const int32 Frames=FMath::Max(1,FMath::RoundToInt((End-Start)*30.f));
    FAnimPoseEvaluationOptions Options;Options.bShouldRetarget=false;
    TArray<FAnimPose> Poses; Poses.SetNum(Frames+1);
    for(int32 I=0;I<=Frames;++I) UAnimPoseExtensions::GetAnimPoseAtTime(Source,FMath::Lerp(Start,End,double(I)/Frames),Options,Poses[I]);
    auto& Controller=Result->GetController();Controller.OpenBracket(FText::FromString(TEXT("Bake combat segment")),false);
    Controller.RemoveAllBoneTracks(false);Controller.SetFrameRate(FFrameRate(30,1),false);Controller.SetNumberOfFrames(FFrameNumber(Frames),false);
    const auto& Ref=Source->GetSkeleton()->GetReferenceSkeleton();
    for(int32 Bone=0;Bone<Ref.GetNum();++Bone)
    {
        const FName Name=Ref.GetBoneName(Bone);TArray<FVector3f> Positions,Scales;TArray<FQuat4f> Rotations;
        for (const auto& Pose:Poses)
        {
            FTransform T=UAnimPoseExtensions::GetBonePose(Pose,Name,EAnimPoseSpaces::Local);
            if (bInPlace && Name==TEXT("root")) T=FTransform::Identity;
            if (bInPlace && Name==TEXT("pelvis"))
            { T=UAnimPoseExtensions::GetBonePose(Pose,Name,EAnimPoseSpaces::World);auto P=T.GetTranslation();P.X=0;P.Y=0;P.Z+=HeightOffset;T.SetTranslation(P); }
            Positions.Add(FVector3f(T.GetTranslation()));Rotations.Add(FQuat4f(T.GetRotation()));Scales.Add(FVector3f(T.GetScale3D()));
        }
        Controller.AddBoneCurve(Name,false);Controller.SetBoneTrackKeys(Name,Positions,Rotations,Scales,false);
    }
    Controller.CloseBracket(false);Result->bEnableRootMotion=false;Result->bForceRootLock=true;Result->RootMotionRootLock=ERootMotionRootLock::Zero;Result->MarkPackageDirty();return Result;
#else
    return nullptr;
#endif
}

UAnimSequence* UDarkLandsAnimationTools::BakeFightingIdle(UAnimSequence* Source,UAnimSequence* HandSource,const FString& Destination)
{
#if WITH_EDITOR
    if (!Source || !HandSource || Source->GetSkeleton()!=HandSource->GetSkeleton()) return nullptr;
    auto* Result = BakeClip(Source,Destination,0.f,Source->GetPlayLength(),true);
    if (!Result) return nullptr;
    FAnimPose Hands;FAnimPoseEvaluationOptions Options;Options.bShouldRetarget=false;
    UAnimPoseExtensions::GetAnimPoseAtTime(HandSource,.25f,Options,Hands);
    auto& Controller=Result->GetController();Controller.OpenBracket(FText::FromString(TEXT("Unarmed fighting fists")),false);
    const auto& Ref=Source->GetSkeleton()->GetReferenceSkeleton();
    const int32 Keys=Result->GetNumberOfSampledKeys();
    for(int32 I=0;I<Ref.GetNum();++I)
    {
        const FName Bone=Ref.GetBoneName(I);const FString Name=Bone.ToString();
        if (!(Name.StartsWith(TEXT("index_")) || Name.StartsWith(TEXT("middle_")) || Name.StartsWith(TEXT("ring_")) || Name.StartsWith(TEXT("pinky_")) || Name.StartsWith(TEXT("thumb_")))) continue;
        const FTransform T=UAnimPoseExtensions::GetBonePose(Hands,Bone,EAnimPoseSpaces::Local);
        TArray<FVector3f> Positions,Scales;TArray<FQuat4f> Rotations;
        Positions.Init(FVector3f(T.GetTranslation()),Keys);Scales.Init(FVector3f(T.GetScale3D()),Keys);Rotations.Init(FQuat4f(T.GetRotation()),Keys);
        Controller.SetBoneTrackKeys(Bone,Positions,Rotations,Scales,false);
    }
    Controller.CloseBracket(false);Result->MarkPackageDirty();return Result;
#else
    return nullptr;
#endif
}


bool UDarkLandsAnimationTools::ConfigureReadinessLocomotion(UAnimBlueprint* Blueprint)
{
#if WITH_EDITOR
    if(!Blueprint || Blueprint->GetPathName()!=TEXT("/Game/DarkLands/Animations/Combat/ABP_DarkLandsCombat.ABP_DarkLandsCombat")) return false;
    Blueprint->Modify();Blueprint->ParentClass=UDarkLandsReadinessAnimInstance::StaticClass();
    FBlueprintEditorUtils::RefreshAllNodes(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);
    TArray<UEdGraph*> Graphs;Blueprint->GetAllGraphs(Graphs);
    for(auto* Graph:Graphs)
    {
        const TArray<TObjectPtr<UEdGraphNode>> Nodes=Graph->Nodes;
        for(UEdGraphNode* Node:Nodes)
        {
            auto* Get=Cast<UK2Node_VariableGet>(Node);
            if(!Get || Get->VariableReference.GetMemberName()!=TEXT("bOrientRotationToMovement"))continue;
            auto* Original=Get->FindPin(TEXT("bOrientRotationToMovement"));if(!Original || Original->LinkedTo.IsEmpty())continue;
            auto* Effective=NewObject<UK2Node_VariableGet>(Graph);Graph->AddNode(Effective,false,false);Effective->CreateNewGuid();
            Effective->VariableReference.SetSelfMember(TEXT("bReadinessOrientToMovement"));Effective->AllocateDefaultPins();
            const auto Links=Original->LinkedTo;Original->BreakAllPinLinks();
            for(auto* Link:Links)Graph->GetSchema()->TryCreateConnection(Effective->FindPin(TEXT("bReadinessOrientToMovement")),Link);
            Effective->NodePosX=Get->NodePosX;Effective->NodePosY=Get->NodePosY+120;
        }
    }
    FBlueprintEditorUtils::MarkBlueprintAsStructurallyModified(Blueprint);FKismetEditorUtilities::CompileBlueprint(Blueprint);Blueprint->MarkPackageDirty();return Blueprint->Status!=BS_Error;
#else
    return false;
#endif
}
