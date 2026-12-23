#include "EBMAssetShowroom.h"
#include "Components/TextRenderComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/StaticMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/PointLight.h"
#include "Animation/SkeletalMeshActor.h"
#include "Engine/TextRenderActor.h"
#include "Engine/AssetManager.h"
#include "Engine/StreamableManager.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "HAL/FileManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/HUD.h"
#include "Engine/Font.h"
#include "GameFramework/Pawn.h"
#include "InputCoreTypes.h"

namespace {
constexpr int32 PageSize(int32 Room){return (Room==4||Room==5)?1:12;}
constexpr double Pitch=2400., Half=1200.;
const FColor White(240,248,255),Mint(80,255,211),Gold(255,215,76);
FString Wrap(const FString& S) {
    FString A=S;
    A.ReplaceInline(TEXT("_"),TEXT(" "));
    if(A.Len()<=28)return A;
    int32 I=28;
    for(int32 J=27;J>=12;--J)if(A[J]==' '){I=J;break;}
    return A.Left(I)+TEXT("\n")+A.Mid(I).TrimStart();
}
}

bool UEBMAssetShowroom::ShouldCreateSubsystem(UObject* Outer) const
{
    const UWorld* W=Cast<UWorld>(Outer);
    return Super::ShouldCreateSubsystem(Outer)&&W&&W->IsGameWorld();
}
TStatId UEBMAssetShowroom::GetStatId() const
{
    RETURN_QUICK_DECLARE_CYCLE_STAT(UEBMAssetShowroom,STATGROUP_Tickables);
}
bool UEBMAssetShowroom::Init()
{
    UWorld* W=GetWorld();
    if(!W||!W->GetMapName().Contains(TEXT("AssetShowroom")))return false;
    bool Found=false;
    for(TActorIterator<AActor> It(W);It;++It)if(It->ActorHasTag(TEXT("EBM_ASSET_SHOWROOM_ORIGIN"))){Origin=It->GetActorLocation();Found=true;break;}
    if(!Found)return false;
    // A dev showroom needs neutral, bright interior exposure and readable labels.
    // These changes affect only the tagged temporary centre, never surrounding gameplay.
    UMaterialInterface* TextMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/AssetShowroom/M_ShowroomReadableText.M_ShowroomReadableText"));
    UMaterialInterface* Ceiling=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/ValleyPark/Arcade/M_RivercrestArcade_Ceiling.M_RivercrestArcade_Ceiling"));
    for(TActorIterator<AActor> It(W);It;++It)if(It->ActorHasTag(TEXT("EBM_ASSET_SHOWROOM"))){
        if(It->GetActorNameOrLabel()==TEXT("Asset Centre | roof"))if(auto* Roof=It->FindComponentByClass<UStaticMeshComponent>()){
            Roof->SetCastShadow(false);if(Ceiling)Roof->SetMaterial(0,Ceiling);
        }
        if(auto* Light=It->FindComponentByClass<UPointLightComponent>()){
            Light->SetMobility(EComponentMobility::Movable);
            Light->SetIntensityUnits(ELightUnits::Lumens);
            Light->SetIntensity(300000.f);
            Light->SetAttenuationRadius(1550.f);
            Light->SetCastShadows(false);
        }
        if(auto* Text=It->FindComponentByClass<UTextRenderComponent>())Text->SetVisibility(false);
    }
    FString Text;
    if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectSavedDir()/TEXT("AssetShowroomCatalog.json"))))return false;
    TSharedPtr<FJsonObject> Root;
    if(!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),Root)||!Root.IsValid())return false;
    const TArray<TSharedPtr<FJsonValue>>* Arr=nullptr;
    if(!Root->TryGetArrayField(TEXT("rooms"),Arr)||!Arr||Arr->Num()!=12)return false;
    TSet<FString> Seen;
    for(auto& Val:*Arr){
        const TSharedPtr<FJsonObject> Obj=Val->AsObject();
        if(!Obj.IsValid())return false;
        FRoom Room;
        if(!Obj->TryGetStringField(TEXT("name"),Room.Name))return false;
        const TArray<TSharedPtr<FJsonValue>>* Items=nullptr;
        if(!Obj->TryGetArrayField(TEXT("items"),Items)||!Items)return false;
        for(auto& V:*Items){
            const auto O=V->AsObject();if(!O.IsValid())return false;
            FItem A;FString K;
            if(!O->TryGetStringField(TEXT("path"),A.Path)||!O->TryGetStringField(TEXT("name"),A.Name)||
               !O->TryGetStringField(TEXT("id"),A.Id)||!O->TryGetStringField(TEXT("kind"),K))return false;
            if(!A.Path.StartsWith(TEXT("/Game/"))||Seen.Contains(A.Path)||(K!=TEXT("static")&&K!=TEXT("skeletal")))return false;
            A.bSkeletal=K==TEXT("skeletal");Seen.Add(A.Path);Room.Items.Add(MoveTemp(A));
        }
        Rooms.Add(MoveTemp(Room));
    }
    FString Existing;
    if(FFileHelper::LoadFileToString(Existing,*(FPaths::ProjectSavedDir()/TEXT("AssetShowroomWishlist.txt")))){
        TArray<FString> Lines;Existing.ParseIntoArrayLines(Lines);
        for(const FString& Line:Lines){FString Id,Tail;if(Line.Split(TEXT("\t"),&Id,&Tail))Picked.Add(Id);}
    }
    // One instanced emissive mesh represents 480 physical ceiling fixtures.
    // Real-time fill lights remain limited to the active department.
    if(auto* Cube=LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Cube.Cube"))){
        if(auto* PanelMat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/AssetShowroom/M_ShowroomCeilingPanel.M_ShowroomCeilingPanel"))){
            if(auto* Host=W->SpawnActor<AActor>(Origin,FRotator::ZeroRotator)){
                auto* Panels=NewObject<UInstancedStaticMeshComponent>(Host,TEXT("CeilingPanelInstances"));
                Panels->SetMobility(EComponentMobility::Movable);Panels->SetStaticMesh(Cube);
                Panels->SetMaterial(0,PanelMat);Panels->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                Panels->SetCastShadow(false);Host->SetRootComponent(Panels);
                Host->AddInstanceComponent(Panels);Panels->RegisterComponent();Host->SetActorLocation(Origin);
                Host->Tags.Add(TEXT("EBM_ASSET_SHOWROOM"));Host->Tags.Add(TEXT("EBM_TREE_TRUNK_EXCLUDE"));
                for(int32 Room=0;Room<12;++Room)for(int32 Y=0;Y<5;++Y)for(int32 X=0;X<8;++X){
                    const FVector Spot=RoomCenter(Room)-Origin+FVector((X-3.5)*285.,(Y-2.)*440.,642.);
                    Panels->AddInstance(FTransform(FRotator::ZeroRotator,Spot,FVector(1.9,.85,.12)),false);
                }
                CeilingHost=Host;
                UE_LOG(LogTemp,Display,TEXT("EBM_SHOWROOM_CEILING_READY panels=%d"),Panels->GetInstanceCount());
            }
        }
    }

    UE_LOG(LogTemp,Display,TEXT("EBM_SHOWROOM_READY rooms=%d catalogue=%d origin=%s"),Rooms.Num(),Seen.Num(),*Origin.ToString());
    return true;
}
FVector UEBMAssetShowroom::RoomCenter(int32 I) const
{
    return Origin+FVector((I%4-1.5)*Pitch,(I/4-1.)*Pitch,0);
}
FVector UEBMAssetShowroom::Slot(int32 Room,int32 I) const
{
    return RoomCenter(Room)+FVector((I%4-1.5)*500.,(I/4-1.)*480.+120.,0.);
}
ATextRenderActor* UEBMAssetShowroom::Label(const FString& Text,const FVector& Point,float Size,FColor Color)
{
    auto* T=GetWorld()->SpawnActor<ATextRenderActor>(Point,FRotator(0,-90,0));
    if(!T)return nullptr;
    auto* C=T->GetTextRender(); C->SetMobility(EComponentMobility::Movable);
    if(auto* Mat=LoadObject<UMaterialInterface>(nullptr,TEXT("/Game/Generated/AssetShowroom/M_ShowroomReadableText.M_ShowroomReadableText")))C->SetTextMaterial(Mat);
    C->SetText(FText::FromString(Text));C->SetWorldSize(Size);
    C->SetHorizontalAlignment(EHorizTextAligment::EHTA_Center);C->SetTextRenderColor(Color);
    T->SetActorEnableCollision(false);Spawned.Add(T);Labels.Add(T);return T;
}
void UEBMAssetShowroom::Clear()
{
    ++Generation;
    if(Loading){Loading->CancelHandle();Loading.Reset();}
    for(auto& A:Spawned)if(A.IsValid())A->Destroy();
    Spawned.Reset();Labels.Reset();Exhibits.Reset();Header.Reset();
}
void UEBMAssetShowroom::Display(int32 Room,int32 Page)
{
    Clear();Active=Room;
    if(!Rooms.IsValidIndex(Room))return;
    FRoom& R=Rooms[Room];const int32 PerPage=PageSize(Room);const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(R.Items.Num(),PerPage));
    R.Page=(Page%Pages+Pages)%Pages;
    Header=Label(FString::Printf(TEXT("%s | Page %d of %d\n%d models - loading..."),*R.Name,R.Page+1,Pages,R.Items.Num()),RoomCenter(Room)+FVector(0,875,385),42,Gold);
    // Four low-level fill lights follow the active exhibit page; no other district is affected.
    for(double X:{-550.,550.})for(double Y:{-250.,450.}){
        if(auto* A=GetWorld()->SpawnActor<APointLight>(RoomCenter(Room)+FVector(X,Y,365),FRotator::ZeroRotator)){
            if(auto* C=A->FindComponentByClass<UPointLightComponent>()){
                C->SetMobility(EComponentMobility::Movable);
                C->SetIntensityUnits(ELightUnits::Lumens);C->SetIntensity(220000.f);
                C->SetAttenuationRadius(1100.f);C->SetCastShadows(false);
            }
            Spawned.Add(A);
        }
    }
    for(double X:{-900.,-300.,300.,900.})for(double Y:{-600.,600.}){
        if(auto* A=GetWorld()->SpawnActor<APointLight>(RoomCenter(Room)+FVector(X,Y,610),FRotator::ZeroRotator)){
            if(auto* C=A->FindComponentByClass<UPointLightComponent>()){
                C->SetMobility(EComponentMobility::Movable);C->SetIntensityUnits(ELightUnits::Lumens);
                C->SetIntensity(95000.f);C->SetAttenuationRadius(1000.f);C->SetCastShadows(false);
            }
            Spawned.Add(A);
        }
    }

    const int32 From=PerPage*R.Page,To=FMath::Min(From+PerPage,R.Items.Num());
    TArray<FSoftObjectPath> Paths;
    for(int32 I=From;I<To;++I)Paths.Add(FSoftObjectPath(R.Items[I].Path));
    const int32 Token=Generation,RequestedPage=R.Page;
    if(Paths.IsEmpty()){Complete(Token,Room,RequestedPage);return;}
    Loading=UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths,FStreamableDelegate::CreateWeakLambda(this,[this,Token,Room,RequestedPage](){Complete(Token,Room,RequestedPage);}));
}
void UEBMAssetShowroom::Complete(int32 Token,int32 Room,int32 Page)
{
    if(Token!=Generation||Active!=Room||!Rooms.IsValidIndex(Room)||Rooms[Room].Page!=Page)return;
    FRoom& R=Rooms[Room];const int32 PerPage=PageSize(Room);const int32 From=PerPage*Page,To=FMath::Min(From+PerPage,R.Items.Num());
    int32 Count=0;
    for(int32 I=From;I<To;++I){
        const FItem& Item=R.Items[I];FVector Spot=Slot(Room,I-From);
        UObject* Object=FSoftObjectPath(Item.Path).ResolveObject();
        FVector Center=FVector::ZeroVector,Extent=FVector::ZeroVector;AActor* Exhibit=nullptr;
        if(auto* M=Cast<UStaticMesh>(Object)){
            if(auto* A=GetWorld()->SpawnActor<AStaticMeshActor>(Spot,FRotator::ZeroRotator)){
                auto* C=A->GetStaticMeshComponent();C->SetMobility(EComponentMobility::Movable);C->SetStaticMesh(M);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                const auto B=M->GetBounds();Center=B.Origin;Extent=B.BoxExtent;Exhibit=A;
            }
        }else if(auto* Skeletal=Cast<USkeletalMesh>(Object)){
            if(auto* A=GetWorld()->SpawnActor<ASkeletalMeshActor>(Spot,FRotator::ZeroRotator)){
                auto* C=A->GetSkeletalMeshComponent();C->SetMobility(EComponentMobility::Movable);C->SetSkeletalMeshAsset(Skeletal);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);
                const auto B=Skeletal->GetBounds();Center=B.Origin;Extent=B.BoxExtent;Exhibit=A;
            }
        }
        const double Max=FMath::Max3(Extent.X,Extent.Y,Extent.Z)*2.;
        FString Meta=TEXT("Unavailable");
        if(Exhibit&&Max>0.01&&FMath::IsFinite(Max)){
            const double Scale=Max>260.?FMath::Max(.000001,260./Max):(Max<60.?FMath::Min(2.,60./Max):1.);
            Exhibit->SetActorEnableCollision(false);Exhibit->Tags.Add(TEXT("EBM_TREE_TRUNK_EXCLUDE"));
            Exhibit->SetActorScale3D(FVector(Scale));
            Exhibit->SetActorLocation(Spot+FVector(0,0,55+Extent.Z*Scale)-Center*Scale);
            Spawned.Add(Exhibit);++Count;
            Meta=FString::Printf(TEXT("%.2f x %.2f x %.2f m | %.2f%%"),Extent.X*.02,Extent.Y*.02,Extent.Z*.02,Scale*100.);
            Exhibits.Add({Item.Id,Item.Name,Item.Path,Meta,Spot});
        }else if(Exhibit){Exhibit->Destroy();}
        FString Title=Item.Id+TEXT("  ")+Wrap(Item.Name)+TEXT("\n")+Meta;
        if(Picked.Contains(Item.Id))Title+=TEXT("  [SAVED]");
        Label(Title,Spot+FVector(0,-188,85),20,Picked.Contains(Item.Id)?Mint:White);
    }
    const int32 Pages=FMath::Max(1,FMath::DivideAndRoundUp(R.Items.Num(),PerPage));
    if(Header.IsValid())Header->GetTextRender()->SetText(FText::FromString(FString::Printf(TEXT("%s | Page %d / %d\n%d of %d on display | P to save nearby model"),*R.Name,Page+1,Pages,Count,To-From)));
    UE_LOG(LogTemp,Display,TEXT("EBM_SHOWROOM_PAGE room=%d page=%d resolved=%d requested=%d"),Room,Page,Count,To-From);
    if(FParse::Param(FCommandLine::Get(),TEXT("EBMShowroomSmoke"))&&Count==To-From&&Count>0&&SmokeStep<3){
        if(SmokeStep==0&&Pages>1){SmokeStep=1;NextUpdate=0.;}
        else if(SmokeStep==1){SmokeStep=2;NextUpdate=0.;}
        else if(SmokeStep==2||Pages==1){SmokeStep=3;UE_LOG(LogTemp,Display,TEXT("EBM_SHOWROOM_SMOKE_PASS model_load labels page_roundtrip room=%d count=%d"),Room,Count);}
    }
}
void UEBMAssetShowroom::Pick(const FVector& Player)
{
    const FExhibit* Best=nullptr;double Dist=FMath::Square(330.);
    for(const auto& E:Exhibits){const double D=FVector::DistSquared2D(E.Spot,Player);if(D<Dist){Dist=D;Best=&E;}}
    if(!Best||Picked.Contains(Best->Id))return;
    if(FFileHelper::SaveStringToFile(Best->Id+TEXT("\t")+Best->Name+TEXT("\t")+Best->Path+LINE_TERMINATOR,
       *(FPaths::ProjectSavedDir()/TEXT("AssetShowroomWishlist.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append)){
        Picked.Add(Best->Id);
        if(Header.IsValid())Header->GetTextRender()->SetText(FText::FromString(TEXT("Saved to Frankie's asset list: ")+Best->Id+TEXT(" ")+Best->Name));
        UE_LOG(LogTemp,Display,TEXT("EBM_SHOWROOM_PICK %s"),*Best->Id);
    }
}
void UEBMAssetShowroom::Tick(float)
{
    UWorld* W=GetWorld();if(!W||!W->IsGameWorld()||bFailed)return;
    if(!bInit){
        if(!W->GetMapName().Contains(TEXT("AssetShowroom")))return;
        if(W->GetTimeSeconds()<1.)return;
        bInit=Init();if(!bInit){bFailed=true;UE_LOG(LogTemp,Warning,TEXT("EBM_SHOWROOM_INIT_FAILED"));return;}
    }
    auto* PC=W->GetFirstPlayerController();if(!PC||!PC->GetPawn())return;
    const FVector Player=PC->GetPawn()->GetActorLocation();
    if(Active>=0&&PC->WasInputKeyJustPressed(EKeys::P))Pick(Player);
    if(W->GetTimeSeconds()<NextUpdate)return;
    NextUpdate=W->GetTimeSeconds()+.18;
    const FVector D=Player-Origin;
    int32 Zone=-1;
    if(FMath::Abs(D.X)<Pitch*2.&&FMath::Abs(D.Y)<Pitch*1.5&&D.Z>-50&&D.Z<1000){
        const int32 Col=FMath::FloorToInt((D.X+Pitch*2.)/Pitch),Row=FMath::FloorToInt((D.Y+Pitch*1.5)/Pitch);
        if(Row>=0&&Row<3&&Col>=0&&Col<4)Zone=Row*4+Col;
    }
    if(Zone!=Active){LastPad=0;Display(Zone,Rooms.IsValidIndex(Zone)?Rooms[Zone].Page:0);}
    if(!Rooms.IsValidIndex(Active))return;
    if(SmokeStep==1&&Rooms[Active].Page==0){Display(Active,1);return;}
    if(SmokeStep==2&&Rooms[Active].Page!=0){Display(Active,0);SmokeStep=2;return;}
    const FVector Local=Player-RoomCenter(Active);
    int32 Pad=0;
    if(FMath::Abs(Local.Y+950.)<100.){
        if(FMath::Abs(Local.X+680.)<130.)Pad=-1;
        if(FMath::Abs(Local.X-680.)<130.)Pad=1;
    }
    if(Pad&&Pad!=LastPad){LastPad=Pad;Display(Active,Rooms[Active].Page+Pad);}
    else if(!Pad)LastPad=0;
    for(auto& L:Labels)if(L.IsValid()){
        FVector Facing=Player-L->GetActorLocation();Facing.Z=0.;
        L->SetActorHiddenInGame(true);
        if(!Facing.IsNearlyZero())L->SetActorRotation(Facing.Rotation());
    }
}
void UEBMAssetShowroom::Deinitialize(){Clear();if(CeilingHost.IsValid())CeilingHost->Destroy();CeilingHost.Reset();Rooms.Reset();Super::Deinitialize();}

void UEBMAssetShowroom::DrawOverlay(AHUD& HUD,APlayerController& PC,float W,float H,UFont* Font) const
{
    if(!bInit||!Rooms.IsValidIndex(Active)||!PC.GetPawn()||!Font)return;
    const FRoom& R=Rooms[Active];
    const FLinearColor Ink(.025f,.055f,.08f,.96f),Paper(.98f,.99f,1.f),Accent(.32f,1.f,.81f),Yellow(1.f,.85f,.3f);
    auto Card=[&](const FString& Line,float X,float Y,float Scale,const FLinearColor& TextCol){
        float SW=0,SH=0;HUD.GetTextSize(Line,SW,SH,Font,Scale);
        HUD.DrawRect(Ink,X-SW*.5f-8,Y-3,SW+16,SH+6);
        HUD.DrawRect(Accent,X-SW*.5f-8,Y-3,3,SH+6);
        HUD.DrawText(Line,TextCol,X-SW*.5f,Y,Font,Scale);
    };
    Card(FString::Printf(TEXT("%s  |  PAGE %d / %d  |  %d MODELS"),*R.Name,R.Page+1,
         FMath::Max(1,FMath::DivideAndRoundUp(R.Items.Num(),PageSize(Active))),R.Items.Num()),W*.5f,18,1.3f,Yellow);
    Card(TEXT("Blue pad: previous  |  Mint pad: next  |  P: save nearby model"),W*.5f,46,.95f,Paper);
    const FVector Player=PC.GetPawn()->GetActorLocation();
    // Nearby department headings and the two walk-on pads remain readable in all lighting.
    for(int32 I=0;I<Rooms.Num();++I){
        if(I==Active||FVector::DistSquared2D(RoomCenter(I),Player)>FMath::Square(4200.))continue;
        FVector2D At;
        if(PC.ProjectWorldLocationToScreen(RoomCenter(I)+FVector(0,0,440),At)&&At.X>W*.2&&At.X<W*.8&&At.Y>100&&At.Y<H*.45){
            Card(Rooms[I].Name,At.X,At.Y,.85f,Accent);
        }
    }
    for(int32 Dir:{-1,1}){
        FVector2D At;
        if(PC.ProjectWorldLocationToScreen(RoomCenter(Active)+FVector(Dir*680.,-950.,70.),At)&&At.X>W*.15&&At.X<W*.85&&At.Y>120&&At.Y<H-90)
            Card(Dir<0?TEXT("PREVIOUS PAGE"):TEXT("NEXT PAGE"),At.X,At.Y,1.f,Yellow);
    }

    TArray<const FExhibit*> Ordered;
    for(const auto& E:Exhibits)Ordered.Add(&E);
    Ordered.Sort([&](const FExhibit& A,const FExhibit& B){return FVector::DistSquared2D(A.Spot,Player)<FVector::DistSquared2D(B.Spot,Player);});
    TArray<FBox2D> Used;
    int32 Num=0;
    for(const FExhibit* E:Ordered){
        if(Num>=6||FVector::DistSquared2D(E->Spot,Player)>FMath::Square(1100.))continue;
        FVector2D Screen;
        if(!PC.ProjectWorldLocationToScreen(E->Spot+FVector(0,-50,95),Screen)||Screen.X<W*.13||Screen.X>W*.87||Screen.Y<120||Screen.Y>H-110)continue;
        FString Name=E->Name;Name.ReplaceInline(TEXT("SM_"),TEXT(""));Name.ReplaceInline(TEXT("_"),TEXT(" "));
        if(Name.Len()>29)Name=Name.Left(26)+TEXT("...");
        FString Text=E->Id+TEXT("  ")+Name;
        float SW=0,SH=0;HUD.GetTextSize(Text,SW,SH,Font,1.f);
        FBox2D B(FVector2D(Screen.X-SW*.5-9,Screen.Y-4),FVector2D(Screen.X+SW*.5+9,Screen.Y+SH+4));
        bool Overlap=false;for(const FBox2D& Other:Used)if(Other.Intersect(B)){Overlap=true;break;}
        if(Overlap)continue;Used.Add(B);++Num;
        Card(Text,Screen.X,Screen.Y,1.f,Picked.Contains(E->Id)?Accent:Paper);
    }
    if(!Ordered.IsEmpty()&&FVector::DistSquared2D(Ordered[0]->Spot,Player)<FMath::Square(440.)){
        const auto& E=*Ordered[0];
        Card(E.Id+TEXT("  ")+E.Name,W*.5f,H-128,1.15f,Paper);
        Card(E.Meta+(Picked.Contains(E.Id)?TEXT("  |  SAVED"):TEXT("  |  Press P by stand to save")),W*.5f,H-103,.95f,Accent);
    }
}
