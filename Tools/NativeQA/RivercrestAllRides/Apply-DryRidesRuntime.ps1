
param([Parameter(Mandatory=$true)][string]$Project)
$ErrorActionPreference='Stop'
$S=Join-Path $Project 'Source\ElasticBandManV2'
$file='EBMRivercrestDryRides.cpp'
if(Test-Path (Join-Path $S $file)){throw 'Dry ride source already present'}
$results=@{}
function Patch($n,$a,$b) {
 if(!$results.ContainsKey($n)){$results[$n]=[IO.File]::ReadAllText((Join-Path $S $n))}
 $t=$results[$n]
 if(!$t.Contains($a) -or $t.IndexOf($a) -ne $t.LastIndexOf($a)){throw "Missing or ambiguous anchor in $n"}
 $results[$n]=$t.Replace($a,$b)
}
$nl=[Environment]::NewLine
Patch 'EBMWorld.h' ' AActor* RivercrestCoasterPrompt();' (' void CacheRivercrestDryRides();'+$nl+' AActor* RivercrestDryRidePrompt();'+$nl+' bool TryRivercrestDryRide(AActor* Expected=nullptr);'+$nl+' bool TickRivercrestDryRide(AEBMCharacter& Hero,float Dt);'+$nl+' bool RivercrestCoasterRiding() const;'+$nl+' TSharedPtr<struct FRivercrestDryRuntime> RivercrestDry;'+$nl+' AActor* RivercrestCoasterPrompt();')
Patch 'EBMRivercrestSlides.cpp' '    if(TickRivercrestCoaster(Hero,Delta))return true;' ('    if(TickRivercrestCoaster(Hero,Delta)||TickRivercrestDryRide(Hero,Delta))return true;')
Patch 'EBMBuildingInteractions.cpp' '    if(auto* Coaster=RivercrestCoasterPrompt())' ('    if(auto* Dry=RivercrestDryRidePrompt()){Anchor=Dry->GetActorLocation()+FVector(0,0,70);Verb=TEXT("Board ride");if(Target)*Target=Dry;return true;}'+$nl+'    if(auto* Coaster=RivercrestCoasterPrompt())')
Patch 'EBMBuildingInteractions.cpp' '    else if(Target->ActorHasTag(TEXT("EBM_RIVERCREST_COASTER")))TryRivercrestCoaster(Target);' ('    else if(Target->ActorHasTag(TEXT("EBM_RIVERCREST_DRY_RIDE")))TryRivercrestDryRide(Target);'+$nl+'    else if(Target->ActorHasTag(TEXT("EBM_RIVERCREST_COASTER")))TryRivercrestCoaster(Target);')
Patch 'EBMBuildingInteractions.cpp' '    if(TryRivercrestCoaster()||TryRivercrestSlide()' '    if(TryRivercrestDryRide()||TryRivercrestCoaster()||TryRivercrestSlide()'
$coaster='EBMRivercrestCoaster.cpp'
$sCoaster=[IO.File]::ReadAllText((Join-Path $S $coaster))
if(!$sCoaster.Contains('struct FRivercrestCoasterRuntime') -or $sCoaster.Contains('AEBMController::RivercrestCoasterRiding')){throw 'Cannot safely adapt coaster passenger check'}
$results[$coaster]=$sCoaster+$nl+'bool AEBMController::RivercrestCoasterRiding() const { return RivercrestCoaster.IsValid() && RivercrestCoaster->Rider.IsValid(); }'+$nl
Patch 'EBMWorldFall.inl' 'if(GetWorld()->GetOutermost()->GetName().Contains(TEXT("AlpineSkiTradeRivercrestResortArcadeHighRidge"))' 'if((GetWorld()->GetOutermost()->GetName().Contains(TEXT("AlpineSkiTradeRivercrestResortArcadeHighRidge"))||GetWorld()->GetOutermost()->GetName().Contains(TEXT("AlpineSkiTradeRivercrestResortArcadeAllRides")))'
foreach($n in $results.Keys){[IO.File]::WriteAllText((Join-Path $S $n),$results[$n],[Text.UTF8Encoding]::new($false))}
Copy-Item -LiteralPath (Join-Path $PSScriptRoot $file) -Destination (Join-Path $S $file)