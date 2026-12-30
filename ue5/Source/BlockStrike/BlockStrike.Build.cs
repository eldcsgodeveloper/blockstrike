using UnrealBuildTool;

public class BlockStrike : ModuleRules
{
	public BlockStrike(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Slate", "SlateCore", "NetCore", "HTTP", "Sockets", "EOSShared", "EOSSDK", "SocketSubsystemEOS", "PhysicsCore", "Json", "ApplicationCore", "AssetRegistry", "RenderCore", "RHI", "ImageWrapper", "MediaAssets", "AudioMixer" });
	}
}
