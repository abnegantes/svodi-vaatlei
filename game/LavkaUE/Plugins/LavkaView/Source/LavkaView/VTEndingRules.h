#pragma once
#include "VTVisionState.h"

enum class EVTEnding { None, NoAnswer, IncompleteSequence, FirstChapter, Detachment };
constexpr EVTEnding VTResolveEnding(int Cured,int Grace){
 return Grace>=FVTVisionRules::MaxGrace ? EVTEnding::Detachment :
        Cured>=6 ? EVTEnding::FirstChapter :
        Cured>=3 ? EVTEnding::IncompleteSequence : EVTEnding::NoAnswer;
}
