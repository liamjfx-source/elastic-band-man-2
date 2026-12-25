// Add once to the public, transient C++ state of AEBMCharacter, beside RoofHang.
// FVector CoilGripEdge=FVector::ZeroVector, CoilGripOut=FVector::ZeroVector;
//
// At the accepted native contact, immediately beside the existing assignment
// to RoofHang, copy the exact same Edge and Out before entering Hang.
// Use the same receiver as RoofHang (Hero. or Hero-> if needed).
CoilGripEdge=Edge;
CoilGripOut=Out.GetSafeNormal2D();

