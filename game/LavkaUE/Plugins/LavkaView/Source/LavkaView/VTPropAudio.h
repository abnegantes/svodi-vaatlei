#pragma once
#include "CoreMinimal.h"
#include "VTSound.h"

namespace VTPropAudio {
struct FBinding {const TCHAR* Tag; int32 Lift,ReturnClip; float Pitch;};
inline constexpr FBinding Table[]={
 {TEXT("15_Hourglass"),5,7,1.06f},
 {TEXT("16_Tongs"),4,6,1.08f},
 {TEXT("17_Ladle"),8,12,0.94f},
 {TEXT("18_Spoon"),3,4,1.15f},
 {TEXT("19_Inkpot"),5,7,1.12f},
 {TEXT("20_Lavender"),1,13,1.03f},
 {TEXT("21_Poppy"),13,1,1.08f},
 {TEXT("22_Sage"),9,13,0.95f},
 {TEXT("25_Suitcase"),8,11,0.87f},
 {TEXT("Item_A1_bowl_3096"),8,12,0.96f},
 {TEXT("Item_A1_bowl_3099"),5,7,1.00f},
 {TEXT("Item_A1_bowl_3102"),3,4,1.08f},
 {TEXT("Item_A1_grinder_3105"),8,2,0.95f},
 {TEXT("Item_A1_mortar_3090"),9,11,0.87f},
 {TEXT("Item_A2_balance_2966"),8,6,0.96f},
 {TEXT("Item_A2_weights_3012"),10,12,0.93f},
 {TEXT("Item_B1_coffer_3400"),9,2,0.91f},
 {TEXT("Item_B2_samplesTray_3172"),9,6,1.00f},
 {TEXT("Item_m0_coffer_953"),8,11,0.97f},
 {TEXT("Item_m0_mortar_907"),10,2,0.91f},
 {TEXT("Item_m1_still_978"),9,12,0.86f},
 {TEXT("Item_m2_pelican_1100"),3,7,1.02f},
 {TEXT("Item_m2_retort_1084"),5,4,1.09f},
 {TEXT("Item_s0_coffer_1965"),8,2,1.01f},
 {TEXT("Item_s0_coffer_1976"),9,11,1.06f},
 {TEXT("Item_s1_mineral_2150"),3,4,1.16f},
 {TEXT("Item_s2_mineral_2278"),5,7,0.94f},
 {TEXT("Item_s2_mineral_2302"),4,3,1.10f},
 {TEXT("Item_s2_specimen_2326"),5,7,0.97f},
 {TEXT("Item_s2_specimen_2390"),3,6,1.05f},
 {TEXT("Item_s2_specimen_2454"),5,4,1.11f},
 {TEXT("Item_s4_coffer_2626"),9,2,0.86f},
 {TEXT("Item_top_book_3603"),1,10,0.92f},
};
inline int32 Find(const AActor* Item){
 for(int32 I=0;I<UE_ARRAY_COUNT(Table);++I)
  if(Item->ActorHasTag(FName(Table[I].Tag)))return I;
 return INDEX_NONE;
}
inline void Prop(UObject* Context,int32 Id,bool Returning){
 if(Id<0||Id>=UE_ARRAY_COUNT(Table))return;
 const auto& B=Table[Id];
 const int32 Clip=Returning?B.ReturnClip:B.Lift;
 if(auto* Audio=VTSound(Context))Audio->Cue(EVTSound(int32(EVTSound::Prop01)+Clip-1),B.Pitch,Returning?.53f:.39f);
}
}
