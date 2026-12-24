using UnrealBuildTool;
public class LavkaView : ModuleRules {
 public LavkaView(ReadOnlyTargetRules Target) : base(Target) {
  if(Target.Platform==UnrealTargetPlatform.Mac)
   AddEngineThirdPartyPrivateStaticDependencies(Target,"LibVpx");
  PCHUsage = PCHUsageMode.NoPCHs;
  PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","UMG","Slate","SlateCore","EnhancedInput","MediaAssets","RHI"});
 }
}
