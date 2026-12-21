#pragma once

// The session freezes a tier at dusk. Only the presentation needs a file name.
enum class EVTVision { None, Intro, Image, Principle, Operation };
struct FVTVisionRules {
 static constexpr int MaxGrace=15;
 static constexpr int SleepCost=4;
 static constexpr EVTVision AtDusk(int Grace){
  return Grace<0||Grace>=MaxGrace ? EVTVision::None :
         Grace<4 ? EVTVision::Image : Grace<8 ? EVTVision::Principle : EVTVision::Operation;
 }
};
