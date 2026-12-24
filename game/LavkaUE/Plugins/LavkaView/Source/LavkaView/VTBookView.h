#pragma once
#include "CoreMinimal.h"
class UVTRunSession;
struct FVTBookPart {
 const TCHAR *Id,*Entry,*Chapter,*Title,*Art,*Label,*Text;
};
TArray<FVTBookPart> VTBuildBookView(const UVTRunSession& Session);
