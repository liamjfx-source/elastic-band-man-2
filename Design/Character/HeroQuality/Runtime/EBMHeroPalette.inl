// Private successor hero selector. Legacy launch switches preserve existing behavior.
namespace EBMHeroPalette {
constexpr int32 Count=6;
const TCHAR* Names[]={TEXT("Classic"),TEXT("Candy"),TEXT("Ocean"),TEXT("Galaxy"),TEXT("Sunset"),TEXT("Forest")};
const FColor Swatches[Count][3]={
 {FColor(230,42,35),FColor(250,185,35),FColor(25,115,221)},
 {FColor(240,61,153),FColor(151,89,239),FColor(30,210,218)},
 {FColor(25,190,220),FColor(42,225,167),FColor(65,93,235)},
 {FColor(233,65,190),FColor(125,70,225),FColor(33,161,248)},
 {FColor(242,59,31),FColor(242,140,34),FColor(188,62,222)},
 {FColor(243,141,45),FColor(120,211,54),FColor(22,196,169)}};
bool Valid(int32 I){return I>=0&&I<Count;}
const TCHAR* Slot(){return FParse::Param(FCommandLine::Get(),TEXT("EBMHeroSmoke"))?TEXT("EBMV2_HeroPalette_smoke"):TEXT("EBMV2_HeroPalette_local");}
UMaterialInterface* Material(int32 I){
 if(!Valid(I))return nullptr;
 return LoadObject<UMaterialInterface>(nullptr,*FString::Printf(TEXT("/Game/Characters/EBMOption1/M_%s.M_%s"),Names[I],Names[I]));
}
FBox2D Card(int32 I,float W,float H){
 const int32 Columns=W>=720.f?3:2;
 const float Gap=12.f, Width=FMath::Min(W-28.f,660.f), CardW=(Width-Gap*(Columns-1))/Columns;
 const float CardH=FMath::Min(92.f,H*.145f), StartY=H*.30f;
 const float X=(W-Width)*.5f+(I%Columns)*(CardW+Gap),Y=StartY+(I/Columns)*(CardH+Gap);
 return FBox2D(FVector2D(X,Y),FVector2D(X+CardW,Y+CardH));
}
}
bool AEBMCharacter::ApplyHeroPalette(int32 Index,bool bPersist)
{
 if(!bOption1Hero||!EBMHeroPalette::Valid(Index))return false;
 auto* Mat=EBMHeroPalette::Material(Index);
 if(!Mat)return false;
 if(bPersist){
   auto* Data=NewObject<UEBMSaveGame>();
   Data->HeroPaletteIndex=Index;
   if(!UGameplayStatics::SaveGameToSlot(Data,EBMHeroPalette::Slot(),0))return false;
   const auto* Check=Cast<UEBMSaveGame>(UGameplayStatics::LoadGameFromSlot(EBMHeroPalette::Slot(),0));
   if(!Check||Check->HeroPaletteIndex!=Index)return false;
 }
 GetMesh()->SetMaterial(0,Mat);
 HeroPaletteIndex=Index;bHeroPalettePicker=false;
 UE_LOG(LogTemp,Display,TEXT("EBM_HERO_PALETTE selected=%d name=%s persisted=%d"),Index,EBMHeroPalette::Names[Index],bPersist);
 return true;
}
void AEBMCharacter::InitializeHeroPalette()
{
 if(!bOption1Hero)return;
 if(!FParse::Param(FCommandLine::Get(),TEXT("EBMHeroSmoke"))){
   const auto* Saved=Cast<UEBMSaveGame>(UGameplayStatics::LoadGameFromSlot(EBMHeroPalette::Slot(),0));
   if(Saved&&ApplyHeroPalette(Saved->HeroPaletteIndex,false))return;
 }
 HeroPaletteIndex=-1;bHeroPalettePicker=true;
}
bool AEBMController::TickHeroPalette(AEBMCharacter& Hero)
{
 if(!Hero.bHeroPalettePicker)return false;
 // No traversal, building interaction, camera drag or movement during first-run selection.
 bLeftHeld=false;bStreetInteractQueued=false;
 int32 W=0,H=0;GetViewportSize(W,H);
 const int32 Cols=W>=720?3:2;
 if(WasInputKeyJustPressed(EKeys::Gamepad_DPad_Left))HeroPaletteFocus=(HeroPaletteFocus+5)%6;
 if(WasInputKeyJustPressed(EKeys::Gamepad_DPad_Right))HeroPaletteFocus=(HeroPaletteFocus+1)%6;
 if(WasInputKeyJustPressed(EKeys::Gamepad_DPad_Up))HeroPaletteFocus=(HeroPaletteFocus+6-Cols)%6;
 if(WasInputKeyJustPressed(EKeys::Gamepad_DPad_Down))HeroPaletteFocus=(HeroPaletteFocus+Cols)%6;
 int32 Selected=-1;
 const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five,EKeys::Six};
 for(int32 I=0;I<6;++I)if(WasInputKeyJustPressed(Keys[I]))Selected=I;
 if(WasInputKeyJustPressed(EKeys::Gamepad_FaceButton_Bottom)||WasInputKeyJustPressed(EKeys::Enter))Selected=HeroPaletteFocus;
 float X=0,Y=0;bool Touch=false;GetInputTouchState(ETouchIndex::Touch1,X,Y,Touch);
 const bool Mouse=IsInputKeyDown(EKeys::LeftMouseButton);
 const bool Click=(Touch&&!bHeroPaletteTouchDown)||(Mouse&&!WasMouse&&GetMousePosition(X,Y));
 if(Click)for(int32 I=0;I<6;++I)if(EBMHeroPalette::Card(I,W,H).IsInside(FVector2D(X,Y)))Selected=I;
 bHeroPaletteTouchDown=Touch;WasMouse=Mouse;WasSpace=IsInputKeyDown(EKeys::SpaceBar)||IsInputKeyDown(EKeys::Gamepad_FaceButton_Bottom);
 if(Selected>=0&&!Hero.ApplyHeroPalette(Selected,true))Hero.Notify(TEXT("Could not save the colour. Please try again."));
 return true;
}
void AEBMHUD::DrawHeroPalette(const AEBMCharacter& Hero)
{
 const float W=Canvas->ClipX,H=Canvas->ClipY;
 auto* Font=GEngine->GetSmallFont();
 DrawRect(FLinearColor(.012f,.022f,.042f,.93f),0,0,W,H);
 auto Centre=[&](const FString& Text,float Y,float Scale,FLinearColor Color){
   float SX=0,SY=0;GetTextSize(Text,SX,SY,Font,Scale);DrawText(Text,Color,(W-SX)*.5f,Y,Font,Scale);
 };
 Centre(TEXT("CHOOSE YOUR COLOURS"),H*.10f,W<720?1.4f:2.f,FLinearColor::White);
 Centre(TEXT("Same hero. Same powers. Your colours."),H*.19f,1.f,FLinearColor(.63f,.86f,1.f));
 const auto* PC=Cast<AEBMController>(GetOwningPlayerController());
 for(int32 I=0;I<6;++I){
   const FBox2D R=EBMHeroPalette::Card(I,W,H);
   const float X=R.Min.X,Y=R.Min.Y,CW=R.Max.X-X,CH=R.Max.Y-Y;
   const bool Focus=PC&&PC->HeroPaletteFocus==I;
   DrawRect(Focus?FLinearColor(.1f,.65f,.95f):FLinearColor(.20f,.27f,.39f),X-2.f,Y-2.f,CW+4.f,CH+4.f);
   DrawRect(FLinearColor(.045f,.07f,.12f),X,Y,CW,CH);
   DrawText(FString::Printf(TEXT("%d  %s"),I+1,EBMHeroPalette::Names[I]),FLinearColor::White,X+10,Y+8,Font,1.1f);
   const float S=(CW-28.f)/3.f;
   for(int32 C=0;C<3;++C)DrawRect(FLinearColor::FromSRGBColor(EBMHeroPalette::Swatches[I][C]),X+10+C*(S+4),Y+CH*.46f,S,CH*.38f);
 }
 Centre(TEXT("Click, tap, or press 1–6. Controller: D-pad then A."),H*.87f,W<720?.7f:1.f,FLinearColor::White);
 if(Hero.NoticeUntil>GetWorld()->GetTimeSeconds())Centre(Hero.Notice,H*.94f,.85f,FLinearColor::White);
}
void AEBMController::TickOption1Smoke(AEBMCharacter& Hero,float Dt)
{
 if(!FParse::Param(FCommandLine::Get(),TEXT("EBMHeroSmoke"))||HeroSmokePhase>=5)return;
 HeroSmokeElapsed+=Dt;
 if(HeroSmokePhase==0&&HeroSmokeElapsed>=2.f){
  FScreenshotRequest::RequestScreenshot(false,true);
  HeroSmokePhase=1;
 }else if(HeroSmokePhase==1&&HeroSmokeElapsed>=4.f){
  bool Mats=true;for(int32 I=0;I<6;++I)Mats &= EBMHeroPalette::Material(I)!=nullptr;
  const bool Picker=Hero.bHeroPalettePicker;
  const bool Chosen=Hero.ApplyHeroPalette(1,true);
  const auto* Saved=Cast<UEBMSaveGame>(UGameplayStatics::LoadGameFromSlot(EBMHeroPalette::Slot(),0));
  bHeroSmokePalette=Picker&&Mats&&Chosen&&Saved&&Saved->HeroPaletteIndex==1;
  // Return to classic for visual verification, using smoke-only slot.
  Hero.ApplyHeroPalette(0,true);HeroSmokeStart=Hero.GetActorLocation();HeroSmokePhase=2;
 }else if(HeroSmokePhase==2&&HeroSmokeElapsed<7.f){
  Hero.AddMovementInput(Hero.GetActorForwardVector(),1.f);
 }else if(HeroSmokePhase==2){
  const auto* A=Hero.GetMesh()->GetSingleNodeInstance();
  bHeroSmokeMotion=A&&A->GetCurrentAsset()==Hero.WalkClip&&FVector::Dist2D(HeroSmokeStart,Hero.GetActorLocation())>50.;
  FScreenshotRequest::RequestScreenshot(false,true);HeroSmokePhase=3;
 }else if(HeroSmokePhase==3&&HeroSmokeElapsed>=9.f){
  const bool Mesh=Hero.bOption1Hero&&Hero.GetMesh()->GetSkeletalMeshAsset()&&Hero.GetMesh()->GetSkeletalMeshAsset()->GetName()==TEXT("SK_Option1");
  const bool Clips=Hero.WalkClip&&Hero.RunClip&&Hero.WalkClip->GetSkeleton()==Hero.GetMesh()->GetSkeletalMeshAsset()->GetSkeleton()&&Hero.RunClip->GetSkeleton()==Hero.WalkClip->GetSkeleton();
  const bool Passed=Mesh&&Clips&&bHeroSmokeMotion&&bHeroSmokePalette;
  UE_LOG(LogTemp,Display,TEXT("EBM_OPTION1_SMOKE_%s mesh=%d clips=%d palette=%d movement=%d"),Passed?TEXT("PASS"):TEXT("FAIL"),Mesh,Clips,bHeroSmokePalette,bHeroSmokeMotion);
  HeroSmokePhase=5;FPlatformMisc::RequestExitWithStatus(false,Passed?0:7);
 }
}
