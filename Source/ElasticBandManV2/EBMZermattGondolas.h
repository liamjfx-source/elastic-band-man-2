#pragma once
class UWorld;
class AEBMController;
class AActor;
namespace EBMZermatt {
bool InstallGondolas(UWorld& World);
AActor* GondolaPrompt(AEBMController& PC);
bool UseGondola(AEBMController& PC);
void BeginGondolaSmoke(UWorld& W);
void BeginGondolaConnectionSmoke(UWorld& W);
void PreviewGondolaPhotos(UWorld& W);
bool TickGondola(AEBMController& PC,float DeltaSeconds);
}
