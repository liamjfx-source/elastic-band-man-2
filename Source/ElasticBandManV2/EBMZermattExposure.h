#pragma once
class AEBMController;
class UWorld;
struct FMinimalViewInfo;
namespace EBMZermattExposure { void Tick(AEBMController& PC); void ApplyRail(UWorld* World,FMinimalViewInfo& View,bool Inside); }