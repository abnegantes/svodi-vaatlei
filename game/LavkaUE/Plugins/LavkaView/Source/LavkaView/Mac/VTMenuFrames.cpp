#include "../VTMenuFrames.h"
#include "Engine/Texture2D.h"
#include "RHITypes.h"
#include "Async/Async.h"
#include "HAL/PlatformFileManager.h"
THIRD_PARTY_INCLUDES_START
#include <vpx/vpx_decoder.h>
#include <vpx/vp8dx.h>
THIRD_PARTY_INCLUDES_END

namespace {
class FVTLocalLoop final : public FVTMenuFrames {
 TUniquePtr<IFileHandle> File;
 vpx_codec_ctx_t Codec{};
 TArray<uint8> Packet;
 int32 Index=0;
 struct FFrame {
  uint8* Data=nullptr;
  double Position=0;
  ~FFrame(){FMemory::Free(Data);}
 };
 TFuture<TSharedPtr<FFrame>> Pending;
 double Last=0,Debt=0;
 static uint8 Byte(int32 Value){return uint8(FMath::Clamp(Value>>8,0,255));}
 // Convert limited-range BT.709 from the title encoder to Slate BGRA.
 static void Convert(const vpx_image_t& Img,uint8* Out){
  for(int32 Row=0;Row<940;Row++){
   auto* Y=Img.planes[0]+Row*Img.stride[0];
   auto* U=Img.planes[1]+(Row/2)*Img.stride[1];
   auto* V=Img.planes[2]+(Row/2)*Img.stride[2];
   for(int32 X=0;X<1672;X++){
    const int32 L=298*(Y[X]-16)+128,A=U[X/2]-128,B=V[X/2]-128;
    *Out++=Byte(L+541*A);
    *Out++=Byte(L-55*A-136*B);
    *Out++=Byte(L+459*B);
    *Out++=255;
   }
  }
 }
public:
 ~FVTLocalLoop(){if(Pending.IsValid())Pending.Wait();if(Codec.iface)vpx_codec_destroy(&Codec);}
 bool Open(const FString& Path){
  File.Reset(FPlatformFileManager::Get().GetPlatformFile().OpenRead(*Path));
  uint8 Header[32];
  if(!File||!File->Read(Header,32)||FMemory::Memcmp(Header,"DKIF",4)||FMemory::Memcmp(Header+8,"VP90",4))return false;
  vpx_codec_dec_cfg_t Config{2,1672,940};
  return vpx_codec_dec_init(&Codec,vpx_codec_vp9_dx(),&Config,0)==VPX_CODEC_OK;
 }
 TSharedPtr<FFrame> Decode(int32 Count){
  while(Count-->0){
   if(File->Tell()==File->Size()){
    if(!File->Seek(32))return nullptr;
    Index=0;
   }
   uint32 Header[3];
   if(!File->Read(reinterpret_cast<uint8*>(Header),12)||!Header[0]||Header[0]>8388608)return nullptr;
   Packet.SetNumUninitialized(Header[0],EAllowShrinking::No);
   if(!File->Read(Packet.GetData(),Packet.Num())||
      vpx_codec_decode(&Codec,Packet.GetData(),Packet.Num(),nullptr,0)!=VPX_CODEC_OK)return nullptr;
   vpx_codec_iter_t Iter=nullptr;
   auto* Img=vpx_codec_get_frame(&Codec,&Iter);
   if(!Img||Img->fmt!=VPX_IMG_FMT_I420||Img->d_w!=1672||Img->d_h!=940)return nullptr;
   const double Time=Index++/30.;
   if(Count>0)continue;
   auto Frame=MakeShared<FFrame>();
   Frame->Position=Time;
   Frame->Data=static_cast<uint8*>(FMemory::Malloc(1672*940*4));
   Convert(*Img,Frame->Data);
   return Frame;
  }
  return nullptr;
 }
 bool Next(UTexture2D* Target,double Now,double& Position) override {
  // One frame in flight. Never wait for the media decoder on a UI tick.
  Debt=FMath::Min(3.,Debt+(Last?FMath::Clamp((Now-Last)*30.,0.,3.):1.));
  Last=Now;
  bool Updated=false;
  if(Pending.IsValid()){
   if(!Pending.IsReady())return false;
   auto Frame=Pending.Get();
   Pending=TFuture<TSharedPtr<FFrame>>();
   if(Frame){
    static const FUpdateTextureRegion2D Region(0,0,0,0,1672,940);
    Position=Frame->Position;
    Target->UpdateTextureRegions(0,1,&Region,1672*4,4,Frame->Data,
      [](uint8* Ptr,const FUpdateTextureRegion2D*){FMemory::Free(Ptr);});
    Frame->Data=nullptr;
    Updated=true;
   }
  }
  const int32 Count=FMath::FloorToInt(Debt);
  if(Count>0){
   Debt-=Count;
   Pending=Async(EAsyncExecution::ThreadPool,[this,Count]{return Decode(Count);});
  }
  return Updated;
 }
};
}
TSharedPtr<FVTMenuFrames> FVTMenuFrames::Create(const FString& Path){
 auto Loop=MakeShared<FVTLocalLoop>();
 if(Loop->Open(Path))return Loop;
 return nullptr;
}
