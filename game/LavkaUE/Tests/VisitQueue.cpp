#include "VTVisitQueue.h"
#include "VTEndingRules.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <initializer_list>
int main(){
 for(int grace=0;grace<=15;++grace){
  auto expected=grace<=3 ? EVTVision::Image : grace<=7 ? EVTVision::Principle :
                grace<=14 ? EVTVision::Operation : EVTVision::None;
  assert(FVTVisionRules::AtDusk(grace)==expected);
 }
 static_assert(FVTVisionRules::SleepCost==4);
 for(int cures=0;cures<=6;++cures){
  for(int grace=0;grace<15;++grace)
   assert(VTResolveEnding(cures,grace)==(cures<=2?EVTEnding::NoAnswer:cures<=5?EVTEnding::IncompleteSequence:EVTEnding::FirstChapter));
  assert(VTResolveEnding(cures,15)==EVTEnding::Detachment);
 }
 const char* expectedIds[][3]={{"T1","B1","L1"},{"V2","K2","R2"},{"L3","M3","T3"}};
 for(bool returns:{false,true}){
  FVTVisitQueue q;
  for(int d=1;d<=3;d++){
   const int count=(d==3&&!returns)?2:3;
   for(int n=0;n<count;n++){
    assert(q.Current()&&std::strcmp(q.Current()->Id,expectedIds[d-1][n])==0);
    assert(!q.OpenAthanor()&&!q.CloseAthanor(false));
    printf("%d %s %s\n",q.Day,q.Current()->Id,q.Current()->Name);
    assert(q.Day==d && !q.Admit() && !q.Advance(29.99) && q.Advance(.01));
    assert(!q.Remind()&&!q.Advance(9.99)&&q.Advance(.01)&&!q.Remind());
    assert(q.Advance(10)&&q.Remind()&&!q.Advance(600));
    auto* guest=q.Current();
    assert(!q.OpenAthanor());
    assert(q.Admit()&&!q.Rest()&&!q.Advance(100)&&!q.Admit());
    for(int repeat=0;repeat<3;++repeat){
     // Session filters guests. Here we verify the queue transition for patients.
     if(guest->Id[0]!='L'&&guest->Id[0]!='R'){
      assert(q.OpenTreatment()&&q.InTreatment()&&!q.OpenTreatment());
      assert(q.CloseTreatment(FVTVisitQueue::EPhase::Athanor)&&q.Current()==guest);
     }else assert(q.OpenAthanor());
     assert(q.InAthanor()&&!q.OpenAthanor());
     assert(!q.Rest()&&!q.Advance(600)&&!q.Goodbye(returns)&&!q.StepAway()&&!q.Resume());
     assert(q.Current()==guest&&q.CloseAthanor(false)&&!q.CloseAthanor(true));
     assert(q.OpenAthanor()&&q.CloseAthanor(true)&&q.AtCounter()&&!q.OpenAthanor());
     assert(q.Current()==guest&&q.Day==d&&q.Slot==n&&q.Resume());
     assert(q.StepAway()&&q.AtCounter()&&!q.Goodbye(returns)&&!q.Admit());
     assert(!q.Rest()&&!q.Advance(600)&&q.Current()==guest);
     assert(q.Resume()&&!q.Resume()&&q.Current()==guest);
    }
    assert(q.Goodbye(returns)&&!q.Goodbye(returns));
   }
   assert(!q.OpenAthanor());
   assert(!q.Current()&&!q.Advance(3600)&&q.Day==d&&q.Rest());
   if(d<3){
    assert(q.Phase==FVTVisitQueue::EPhase::Offerings&&!q.WakeNextDay()&&!q.Rest());
    assert(q.FinishOfferings()&&!q.FinishOfferings()&&q.Day==d&&!q.Advance(3600));
    assert(q.WakeNextDay()&&!q.WakeNextDay()&&q.Day==d+1);
   }else assert(!q.FinishOfferings()&&!q.WakeNextDay());
  }
  assert(q.Day==3&&!q.Rest()&&!q.Current());
 }
 FVTVisitQueue early;
 assert(early.Advance(30)&&early.Rest()&&early.Day==1&&!early.AtDoor());
 assert(!early.Admit()&&!early.Current()&&!early.Advance(30));
 assert(early.FinishOfferings()&&early.WakeNextDay()&&early.Day==2);
 assert(early.Advance(30)&&early.Admit()&&!early.Advance(10)&&early.Goodbye(false)&&!early.Advance(10));
}
