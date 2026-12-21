#pragma once
#include "CoreMinimal.h"

// Presentation only. The session commits the result once at ignition.
struct FVTAthanorMotion {
 int32 Heat=0;
 float Elapsed=0;
 bool FreeProbe=false;
 float Duration()const{return 1.72f*Heat;}
 float Tail()const{return FMath::Clamp((Elapsed-Duration())/.66f,0.f,1.f);}
 float Progress()const{return Heat?FMath::Min(Elapsed/Duration(),1.f):0.f;}
 float Spin()const{
  const float Phase=Progress()*2.f*PI;
  return Progress()>=1.f?0.f:Phase-FMath::Sin(Phase);
 }
 float Open()const{return FMath::Clamp((Elapsed-Duration()-.66f)/.21f,0.f,1.f);}
 float Return()const{return FMath::SmoothStep(0.f,.48f,Elapsed-Duration()-.87f);}
 float Reveal()const{return Heat?FMath::Clamp((Elapsed-Duration()-1.35f)/.25f,0.f,1.f):1.f;}
 bool Busy()const{return Heat&&Reveal()<1.f;}
 bool OnWheel()const{return Busy()&&Return()<1.f;}
 FVector2f Rotate(FVector2f P)const{
  const float A=Spin();
  return {P.X*FMath::Cos(A)-P.Y*FMath::Sin(A),P.X*FMath::Sin(A)+P.Y*FMath::Cos(A)};
 }
};
