"""Scoped ordinary-menu left drag fix; use only on an isolated UE donor."""
from pathlib import Path
import sys
p=Path(sys.argv[1]).resolve()
def apply(rel,pairs):
 f=p/rel;t=f.read_text(encoding="utf-8-sig")
 for old,new in pairs:
  if t.count(old)!=1: raise ValueError(f"Expected one anchor in {rel}: {old[:80]}")
  t=t.replace(old,new)
 f.write_text(t,encoding="utf-8")
apply("Source/ElasticBandManV2/EBMWorld.cpp",[
 ('for(const FKey& Axis : {EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,EKeys::Gamepad_RightX,EKeys::Gamepad_RightY})\n        InputComponent->BindAxisKey(Axis).bConsumeInput=false;',
  'for(const FKey& Axis : {EKeys::Gamepad_LeftX,EKeys::Gamepad_LeftY,EKeys::Gamepad_RightX,EKeys::Gamepad_RightY})\n        InputComponent->BindAxisKey(Axis).bConsumeInput=false;\n    if(FParse::Param(FCommandLine::Get(),TEXT("EBMStartMenu")))\n        for(const FKey& Axis : {EKeys::MouseX,EKeys::MouseY}) InputComponent->BindAxisKey(Axis).bConsumeInput=false;'),
 ('if(FParse::Param(FCommandLine::Get(),TEXT("EBMRailShowcase"))&&Mouse&&!bLeftHeld&&!WasMouse)RoofMouseDown();',
  'if((FParse::Param(FCommandLine::Get(),TEXT("EBMRailShowcase"))||FParse::Param(FCommandLine::Get(),TEXT("EBMStartMenu")))&&Mouse&&!bLeftHeld&&!WasMouse)RoofMouseDown();')
])
apply("Source/ElasticBandManV2/EBMRoofPilot.cpp",[
 ('const bool bShowcase=FParse::Param(FCommandLine::Get(),TEXT("EBMRailShowcase"));','const bool bShowcase=FParse::Param(FCommandLine::Get(),TEXT("EBMRailShowcase"))||FParse::Param(FCommandLine::Get(),TEXT("EBMStartMenu"));')
])
apply("Config/DefaultInput.ini",[
 ('DefaultViewportMouseCaptureMode=CaptureDuringRightMouseDown','DefaultViewportMouseCaptureMode=CaptureDuringMouseDown')
])
print("Ordinary menu viewport capture / raw axes / left drag fallback applied.")
