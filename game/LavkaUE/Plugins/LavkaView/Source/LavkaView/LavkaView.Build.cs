using UnrealBuildTool;
public class LavkaView : ModuleRules {
 public LavkaView(ReadOnlyTargetRules Target) : base(Target) {
  PCHUsage = PCHUsageMode.NoPCHs;
  PublicDependencyModuleNames.AddRange(new[] {"Core","CoreUObject","Engine","InputCore","UMG","Slate","SlateCore","EnhancedInput","MediaAssets"});
 }
}
