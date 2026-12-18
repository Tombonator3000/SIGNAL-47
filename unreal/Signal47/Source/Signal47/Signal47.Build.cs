using UnrealBuildTool;

public class Signal47 : ModuleRules
{
	public Signal47(ReadOnlyTargetRules Target) : base(Target)
	{
		PCHUsage = PCHUsageMode.UseExplicitOrSharedPCHs;
		PublicDependencyModuleNames.AddRange(new string[] { "Core", "CoreUObject", "Engine", "InputCore", "Json", "Slate", "SlateCore" });
		PrivateDependencyModuleNames.AddRange(new string[] { "Slate", "SlateCore", "RHI", "ApplicationCore", "JsonUtilities", "UMG", "RenderCore", "Sockets", "ImageWrapper", "AudioMixer", "MoviePlayer", "AnimGraphRuntime", "Niagara", "PhysicsCore" }); // D46: the trip camera reads its body setup
		// AUDIO-SIZE-20261119: the long media are Ogg Vorbis, decoded by S47Media with the engine's own libvorbisfile
		AddEngineThirdPartyPrivateStaticDependencies(Target, "UEOgg", "Vorbis", "VorbisFile");
		// Opt-in developer finale capture; ordinary screenshots retain their existing path.
		PrivateDependencyModuleNames.Add("ImageWriteQueue");
		// MEGAPLANTS-20261123: the runtime asset registry finds Tom's Fab plants by name (S47Megaplants), in the game too
		PrivateDependencyModuleNames.Add("AssetRegistry");
		if (Target.bBuildEditor)
		{
			// Verify the cooked triangle surface on a fitted desk cable in the editor.
			PrivateDependencyModuleNames.Add("Chaos");
			// HUM01 pose conversion and read-only cinema material mapping are editor-only.
			PrivateDependencyModuleNames.AddRange(new string[] { "UnrealEd", "TypedElementFramework", "TypedElementRuntime", "MeshDescription", "StaticMeshDescription", "SkeletalMeshDescription", "RawMesh", "AnimationCore", "AssetRegistry" });
		}
		// (Unreal only) where the free models stand, read at run time (S47Props.h)
		RuntimeDependencies.Add("$(ProjectDir)/Config/Props/*.json", StagedFileType.UFS);
		// MODEL-LIFT-20261207: the six modelled objects' placements (S47CalicheLift.h); the line above does not reach a subfolder
		RuntimeDependencies.Add("$(ProjectDir)/Config/Props/caliche_lift/*.json", StagedFileType.UFS);
		// TOWN-REMODEL-20261118: the rebuilt town buildings' contracts (S47TownRemodel.h)
		RuntimeDependencies.Add("$(ProjectDir)/Config/TownRemodel/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Config/TownMap/*.json", StagedFileType.UFS); // PCG-CALICHE-20261123: the town maps and styles (S47TownMap), read only when s47.townmap.Enable is 1
		// ROCK-STRIPS-BAKED-20261125: the rocks' feet at walking height (Tools/routenature/bake_rock_strips.py), read by S47RouteNature where a cooked mesh's vertices cannot be
		RuntimeDependencies.Add("$(ProjectDir)/Config/Walk/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Config/NightShift/*.json", StagedFileType.UFS); // STAFF ROOM: the staff room's readable items (S47MidnightStaffRoom)
		RuntimeDependencies.Add("$(ProjectDir)/Content/Free/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/Ledger/*.jpg", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/RadioArray/Station/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/CalicheStreet/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/MesaDiner/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/TownBuildings/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/CalicheHomes/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/CalicheAccess/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/MotelV2/*.json", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/CalicheStreet/Nature/*.json", StagedFileType.UFS);
		// Freeform's height table (S47Relief), read from disk beside the cooked relief meshes in the same folder.
		RuntimeDependencies.Add("$(ProjectDir)/Content/FreeformTerrain/*.bin", StagedFileType.UFS);
		RuntimeDependencies.Add("$(ProjectDir)/Content/FreeformTerrain/*.json", StagedFileType.UFS);
		// The rhythm of a Freeform night (S47Rhythm), read at run time.
		RuntimeDependencies.Add("$(ProjectDir)/Content/Director/*.json", StagedFileType.UFS);
		// Tom's scripted events (S47ScriptPlayer), one file each.
		RuntimeDependencies.Add("$(ProjectDir)/Content/Director/scripted/*.json", StagedFileType.UFS);
		// D46-20261110: the night's events' own scripts (S47EventScript), one file each.
		RuntimeDependencies.Add("$(ProjectDir)/Content/Director/Events/*.json", StagedFileType.UFS);
		// STORY-ON-FREEFORM-01: the story director's acts (S47StoryDirector), kept apart from Freeform's events.
		RuntimeDependencies.Add("$(ProjectDir)/Content/Director/Story/*.json", StagedFileType.UFS);
		// STORY-ON-FREEFORM-01 (step 4): the story's own scripts (event-script grammar, the story store's lint), never in Director/Events.
		RuntimeDependencies.Add("$(ProjectDir)/Content/Director/Story/beats/*.json", StagedFileType.UFS);
	}
}
