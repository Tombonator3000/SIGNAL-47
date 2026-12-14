#include "S47CalicheHomes.h"
#include "S47StationPhone.h"
#include "S47Web.h"
#include "S47TownLevel.h"
#include "S47Three.h"
#include "S47RoadTerrain.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Engine/LevelStreaming.h"
#include "Engine/TargetPoint.h"
#include "Materials/MaterialInterface.h"
#include "Dom/JsonObject.h"
#include "Misc/CommandLine.h"
#include "Misc/FileHelper.h"
#include "Misc/Parse.h"
#include "Misc/Paths.h"
#include "Misc/SecureHash.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "StaticMeshResources.h"

#include "PhysicsEngine/BodySetup.h"
#include "UObject/StrongObjectPtr.h"

namespace S47HomeSteps
{
static constexpr const TCHAR* Roles[]={TEXT("H01"),TEXT("H02"),TEXT("H03"),TEXT("H04"),TEXT("Rest")};
// Mesh local cm, without the town parent's 8000 metres. No pivot change.
static constexpr double Boxes[4][6]={
    {2310,213575,678.84717,2400,213705,731.41971},
    {2360,215875,751.14818,2450,216005,800.30661},
    {2410,218095,807.10125,2500,218225,881.87494},
    {-1900,224375,1059.73577,-1810,224505,1126.85537}
};
}

// Geometry proof and isolated export require the original editor mesh descriptions.
#if WITH_EDITOR && WITH_EDITORONLY_DATA && PLATFORM_LINUX
#include <sys/stat.h>
#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/StaticMesh.h"
#include "HAL/IConsoleManager.h"
#include "Interface_CollisionDataProviderCore.h"
#include "Materials/MaterialInterface.h"
#include "MeshDescription.h"
#include "Misc/CommandLine.h"
#include "Misc/PackageName.h"
#include "Misc/Parse.h"
#include "StaticMeshAttributes.h"
#include "StaticMeshCompiler.h"
#include "StaticMeshResources.h"
#include "UObject/Package.h"

namespace S47Stoop649
{
using namespace S47HomeSteps;
static int32 Part(const FMeshDescription& D,FTriangleID T)
{
    for(int32 I=0;I<4;++I)
    {
        bool Inside=true;
        for(FVertexID V:D.GetTriangleVertices(T))
        {
            const FVector3f P=D.GetVertexPosition(V);
            for(int32 A=0;A<3;++A)
                Inside &= P[A]>=Boxes[I][A]-.025 && P[A]<=Boxes[I][A+3]+.025;
        }
        if(Inside)return I;
    }
    return 4;
}

// Compare exact oriented corner multisets independent of the IDs compacted by UE.
static TArray<FString> Corners(const FMeshDescription& D,int32 Role)
{
    TArray<FString> Result;
    FStaticMeshConstAttributes A(D);
    const auto UV=A.GetVertexInstanceUVs();
    for(FTriangleID T:D.Triangles().GetElementIDs())
    {
        if(Role>=0 && Part(D,T)!=Role)continue;
        FString Key;
        auto Append=[&Key](const auto& X){Key+=BytesToHex(reinterpret_cast<const uint8*>(&X),int32(sizeof(X)));};
        for(FVertexInstanceID V:D.GetTriangleVertexInstances(T))
        {
            Append(D.GetVertexPosition(D.GetVertexInstanceVertex(V)));
            Append(A.GetVertexInstanceNormals()[V]);
            Append(A.GetVertexInstanceTangents()[V]);
            Append(A.GetVertexInstanceBinormalSigns()[V]);
            Append(A.GetVertexInstanceColors()[V]);
            for(int32 Channel=0;Channel<UV.GetNumChannels();++Channel)Append(UV.Get(V,Channel));
        }
        Result.Add(MoveTemp(Key));
    }
    Result.Sort();
    return Result;
}

// Cooking input, not a claim about a runtime physics trace.
struct FProof
{
    TArray<FString> Physics,Surface,AllUV;
    void Sort(){Physics.Sort();Surface.Sort();AllUV.Sort();}
};
// Keep the short-circuit order. A rejected candidate must identify its first failed check.
#define S47_STOOP_REJECT_IF(Test) do { if(Test)return Fail(TEXT(#Test)); } while(false)
#define S47_STOOP_EXPECT(Actual,ExpectedValue) \
    do { const int64 Measured=int64(Actual),Wanted=int64(ExpectedValue); \
        if(Measured!=Wanted)return Fail(FString::Printf(TEXT("%s actual=%lld expected=%lld"),TEXT(#Actual), \
            static_cast<long long>(Measured),static_cast<long long>(Wanted))); } while(false)
static bool Check(UStaticMesh* M,int32 Count,FProof& Proof,FString& Error,int32 SourceUVs=1)
{
    const auto Fail=[&Error](const FString& Reason)
    {
        Error+=TEXT(": ")+Reason;
        return false;
    };
    S47_STOOP_REJECT_IF(!IsValid(M));
    TArray<UStaticMesh*> Pending{M};
    FStaticMeshCompilingManager::Get().FinishCompilation(Pending);
    S47_STOOP_REJECT_IF(M->IsCompiling());
    S47_STOOP_EXPECT(M->GetNumSourceModels(),1);
    S47_STOOP_EXPECT(M->GetStaticMaterials().Num(),1);
    S47_STOOP_REJECT_IF(!M->GetMaterial(0));
    if(M->GetMaterial(0)->GetPathName()!=TEXT("/Engine/EngineMaterials/DefaultMaterial.DefaultMaterial"))return Fail(FString(TEXT("material path actual="))+M->GetMaterial(0)->GetPathName());
    if(M->GetStaticMaterials()[0].MaterialSlotName!=FName(TEXT("M_Homes_Trim_g1006_slot0")))return Fail(FString(TEXT("material slot actual="))+M->GetStaticMaterials()[0].MaterialSlotName.ToString());
    S47_STOOP_REJECT_IF(!M->GetBodySetup());
    S47_STOOP_REJECT_IF(M->GetBodySetup()->GetOuter()!=M);
    S47_STOOP_EXPECT(M->GetBodySetup()->CollisionTraceFlag,CTF_UseComplexAsSimple);
    S47_STOOP_EXPECT(M->GetBodySetup()->AggGeom.GetElementCount(),0);
    S47_STOOP_REJECT_IF(M->ComplexCollisionMesh.Get());
    S47_STOOP_EXPECT(M->LODForCollision,0);
    S47_STOOP_REJECT_IF(M->GetNaniteSettings().bEnabled);
    S47_STOOP_REJECT_IF(M->IsReductionActive(0));
    S47_STOOP_REJECT_IF(M->IsHiResMeshDescriptionValid());
    S47_STOOP_REJECT_IF(!M->IsMeshDescriptionValid(0));
    const auto& B=M->GetSourceModel(0).BuildSettings;
    S47_STOOP_REJECT_IF(B.BuildScale3D!=FVector::OneVector);
    S47_STOOP_REJECT_IF(B.bRemoveDegenerates);
    S47_STOOP_REJECT_IF(B.bRecomputeNormals);
    S47_STOOP_REJECT_IF(!B.bUseFullPrecisionUVs);
    const auto* D=M->GetMeshDescription(0);
    const auto* Render=M->GetRenderData();
    S47_STOOP_REJECT_IF(!D);
    S47_STOOP_EXPECT(D->Triangles().Num(),Count);
    S47_STOOP_EXPECT(D->Vertices().Num(),3*Count);
    S47_STOOP_EXPECT(D->Polygons().Num(),Count);
    for(FPolygonID Poly:D->Polygons().GetElementIDs())
    {
        const auto Faces=D->GetPolygonTriangles(Poly);
        if(Faces.Num()!=1||!D->IsTriangleValid(Faces[0])||D->GetTrianglePolygon(Faces[0])!=Poly)
            return Fail(TEXT("polygon ownership"));
    }
    S47_STOOP_EXPECT(D->PolygonGroups().Num(),1);
    S47_STOOP_REJECT_IF(!Render);
    S47_STOOP_EXPECT(Render->LODResources.Num(),1);
    const auto& L=Render->LODResources[0];
    S47_STOOP_EXPECT(L.Sections.Num(),1);
    S47_STOOP_EXPECT(L.Sections[0].MaterialIndex,0);
    S47_STOOP_REJECT_IF(!L.Sections[0].bEnableCollision);
    S47_STOOP_EXPECT(L.Sections[0].NumTriangles,uint32(Count));
    S47_STOOP_REJECT_IF(!L.IndexBuffer.GetAllowCPUAccess());
    S47_STOOP_REJECT_IF(!L.VertexBuffers.PositionVertexBuffer.GetAllowCPUAccess());
    S47_STOOP_REJECT_IF(!L.VertexBuffers.PositionVertexBuffer.GetNumVertices());
    const FStaticMeshConstAttributes A(*D);
    S47_STOOP_REJECT_IF(!A.GetVertexInstanceNormals().IsValid());
    S47_STOOP_REJECT_IF(!A.GetVertexInstanceColors().IsValid());
    S47_STOOP_REJECT_IF(!A.GetVertexInstanceTangents().IsValid());
    S47_STOOP_REJECT_IF(!A.GetVertexInstanceBinormalSigns().IsValid());
    S47_STOOP_REJECT_IF(!A.GetVertexInstanceUVs().IsValid());
    S47_STOOP_REJECT_IF(A.GetVertexInstanceUVs().GetNumChannels()<1);
    const auto& Vert=L.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Colors=L.VertexBuffers.ColorVertexBuffer;
    const bool bColors=Colors.GetNumVertices()!=0;
    if(bColors)
    {
        S47_STOOP_EXPECT(Colors.GetNumVertices(),Vert.GetNumVertices());
        S47_STOOP_REJECT_IF(!Colors.GetAllowCPUAccess());
        S47_STOOP_REJECT_IF(!Colors.GetVertexData());
    }
    const auto& Pos=L.VertexBuffers.PositionVertexBuffer;
    S47_STOOP_REJECT_IF(!Vert.GetAllowCPUAccess());
    S47_STOOP_EXPECT(Vert.GetNumVertices(),Pos.GetNumVertices());
    S47_STOOP_REJECT_IF(Vert.GetNumTexCoords()<1);
    S47_STOOP_REJECT_IF(Vert.GetNumTexCoords()>2);
    S47_STOOP_EXPECT(A.GetVertexInstanceUVs().GetNumChannels(),SourceUVs);
    S47_STOOP_REJECT_IF(SourceUVs==2 && B.bGenerateLightmapUVs);
    S47_STOOP_EXPECT(L.IndexBuffer.GetNumIndices(),Count*3);
    S47_STOOP_EXPECT(L.Sections[0].FirstIndex,0);
    const FIndexArrayView Indices=L.IndexBuffer.GetArrayView();
    for(int32 I=0;I<Count*3;I+=3)
    {
        FString Row,Light;
        auto Append=[&Row](const auto& X){Row+=BytesToHex(reinterpret_cast<const uint8*>(&X),int32(sizeof(X)));};
        for(int32 J=0;J<3;++J)
        {
            const uint32 V=Indices[I+J];
            S47_STOOP_REJECT_IF(V>=Vert.GetNumVertices());
            Append(Pos.VertexPosition(V));
            // Both decoded four-component basis vectors, including handedness in Z.W.
            const FVector4f X=Vert.VertexTangentX(V),Z=Vert.VertexTangentZ(V);
            S47_STOOP_REJECT_IF(X.ContainsNaN());
            S47_STOOP_REJECT_IF(Z.ContainsNaN());
            S47_STOOP_REJECT_IF(FMath::Abs(Z.W)!=1.f);
            Append(X);
            Append(Z);
            // A missing vertex color buffer renders white. Compare that value per corner.
            const FColor Color=bColors?Colors.VertexColor(V):FColor::White;
            Append(Color);
            Append(Vert.GetVertexUV(V,0));
            if(Vert.GetNumTexCoords()==2)
            {
                const auto Extra=Vert.GetVertexUV(V,1);
                Light+=BytesToHex(reinterpret_cast<const uint8*>(&Extra),sizeof(Extra));
            }
        }
        Proof.Surface.Add(Row);
        Proof.AllUV.Add(Row+Light);
    }
    FTriMeshCollisionData Collision;
    S47_STOOP_REJECT_IF(!M->GetPhysicsTriMeshData(&Collision,false));
    S47_STOOP_EXPECT(Collision.Indices.Num(),Count);
    S47_STOOP_EXPECT(Collision.MaterialIndices.Num(),Count);
    for(int32 I=0;I<Count;++I)
    {
        S47_STOOP_EXPECT(Collision.MaterialIndices[I],0);
        const FTriIndices& T=Collision.Indices[I];
        FString Row;
        for(int32 V:{T.v0,T.v1,T.v2})
        {
            S47_STOOP_REJECT_IF(!Collision.Vertices.IsValidIndex(V));
            Row+=BytesToHex(reinterpret_cast<const uint8*>(&Collision.Vertices[V]),sizeof(FVector3f));
        }
        Proof.Physics.Add(MoveTemp(Row));
    }
    return true;
}

// Called only after Check(S,106,...) validates CPU data, indices and all corner attributes.
// Render order is not source order. Match whole oriented triangles bijectively, allowing
// cyclic rotation only. Never choose between coincident faces or reuse a lightmap wedge.
static bool CopyLightmap(UStaticMesh* S,FMeshDescription& D,FString& Error)
{
    const auto& L=S->GetRenderData()->LODResources[0];
    const auto& Vert=L.VertexBuffers.StaticMeshVertexBuffer;
    const auto& Pos=L.VertexBuffers.PositionVertexBuffer;
    const FIndexArrayView Indices=L.IndexBuffer.GetArrayView();
    const auto& Settings=S->GetSourceModel(0).BuildSettings;
    FStaticMeshAttributes A(D);
    auto UV=A.GetVertexInstanceUVs();
    Error=TEXT("generated lightmap source");
    if(UV.GetNumChannels()!=1||Vert.GetNumTexCoords()!=2||!Settings.bGenerateLightmapUVs
       ||Settings.SrcLightmapIndex!=0||Settings.DstLightmapIndex!=1
       ||D.Triangles().Num()!=106||D.VertexInstances().Num()!=318||Indices.Num()!=318)return false;
    UV.SetNumChannels(2);
    TSet<int32> Used;
    TSet<FVertexInstanceID> Written;
    for(FTriangleID T:D.Triangles().GetElementIDs())
    {
        const auto Face=D.GetTriangleVertexInstances(T);
        int32 At=INDEX_NONE,Rotation=0;
        for(int32 I=0;I<Indices.Num();I+=3)
        for(int32 R=0;R<3;++R)
        {
            bool Same=true;
            for(int32 J=0;J<3;++J)
            {
                const uint32 V=Indices[I+(J+R)%3];
                if(Pos.VertexPosition(V)!=D.GetVertexPosition(D.GetVertexInstanceVertex(Face[J]))
                   ||Vert.GetVertexUV(V,0)!=UV.Get(Face[J],0)){Same=false;break;}
            }
            if(!Same)continue;
            if(At!=INDEX_NONE){Error=FString::Printf(TEXT("ambiguous UV1 face %d"),T.GetValue());return false;}
            At=I;Rotation=R;
        }
        if(At==INDEX_NONE||Used.Contains(At))
        {
            Error=FString::Printf(TEXT("missing or repeated UV1 face %d"),T.GetValue());return false;
        }
        Used.Add(At);
        for(int32 J=0;J<3;++J)
        {
            const FVector2f Light=Vert.GetVertexUV(Indices[At+(J+Rotation)%3],1);
            if(Light.ContainsNaN()||Written.Contains(Face[J])){Error=TEXT("invalid UV1 corner");return false;}
            UV.Set(Face[J],1,Light);
            Written.Add(Face[J]);
        }
    }
    return Used.Num()==106&&Written.Num()==318;
}

static bool Run(bool Verify,FString& Error)
{
    const auto Fail=[&Error](const FString& Reason)
    {
        Error+=TEXT(": ")+Reason;
        return false;
    };
    Error=TEXT("isolated editor commandlet required");
    const TCHAR* Cmd=FCommandLine::Get();
    FString Tool;
    if(!IsInGameThread() || !IsRunningCommandlet() || !FParse::Value(Cmd,TEXT("run="),Tool) ||
       Tool!=TEXT("pythonscript") || !FParse::Param(Cmd,TEXT("S47StoopQA")) ||
       !FParse::Param(Cmd,TEXT("NullRHI")) || !FParse::Param(Cmd,TEXT("unattended")))return false;
    Error=TEXT("invalid private folder or mode");
    const FString Folder=FPlatformMisc::GetEnvironmentVariable(TEXT("S47_STOOP_DIR"));
    if(FPlatformMisc::GetEnvironmentVariable(TEXT("S47_STOOP_MODE"))!=(Verify?TEXT("verify"):TEXT("split")))return false;
    if(FParse::Param(Cmd,TEXT("S47StoopCookQA")))
    {
        if(!Folder.Equals(TEXT("/Game/CalicheHomes/Steps"),ESearchCase::CaseSensitive))return false;
    }
    else
    {
        const FString Prefix=TEXT("/Game/Developers/S47Stoop_");
        if(!Folder.StartsWith(Prefix,ESearchCase::CaseSensitive)||Folder.Len()!=Prefix.Len()+16)return false;
        for(int32 I=Prefix.Len();I<Folder.Len();++I)
            if(!FChar::IsHexDigit(Folder[I])||FChar::IsUpper(Folder[I]))return false;
    }
    FString Names[5],Paths[5];
    for(int32 I=0;I<5;++I)
    {
        Names[I]=FString(TEXT("SM_g1006_"))+Roles[I];
        Paths[I]=Folder + TEXT("/") + Names[I];
        Error=TEXT("package exists, missing, or already loaded: ")+Paths[I];
        if(FindPackage(nullptr,*Paths[I]))return Fail(TEXT("already loaded"));
        if(FPackageName::DoesPackageExist(Paths[I])!=Verify)return Fail(TEXT("disk state"));
    }
    TStrongObjectPtr<UStaticMesh> Source(FindObject<UStaticMesh>(nullptr,TEXT("/Game/CalicheHomes/Trim/g1006.g1006")));
    UStaticMesh* S=Source.Get();
    FProof OldPhysics,NewPhysics;
    Error=TEXT("source g1006");
    if(!Check(S,106,OldPhysics,Error))return false;
    if(S->GetPackage()->IsDirty())return Fail(TEXT("dirty source"));
    FMeshDescription Original;
    if(!S->CloneMeshDescription(0,Original))return Fail(TEXT("clone"));
    TMap<FVertexID,int32> Owners;
    for(FTriangleID T:Original.Triangles().GetElementIDs())
    {
        const int32 Role=Part(Original,T);
        if(Original.GetPolygonTriangles(Original.GetTrianglePolygon(T)).Num()!=1)return Fail(TEXT("non-triangular polygon"));
        for(FVertexID V:Original.GetTriangleVertices(T))
        {
            if(const int32* Known=Owners.Find(V);Known && *Known!=Role)return Fail(TEXT("shared vertex"));
            Owners.Add(V,Role);
        }
    }
    const int32 Channels=int32(S->GetRenderData()->LODResources[0].VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords());
    FMeshDescription Lit(Original);
    if(Channels==2 && !CopyLightmap(S,Lit,Error))return false;
    TArray<TStrongObjectPtr<UStaticMesh>> Parts;
    for(int32 I=0;I<5;++I)
    {
        const int32 Count=(I==4)?58:12;
        const auto Expected=Corners(Lit,I);
        Error=TEXT("selection ")+Names[I];
        if(Expected.Num()!=Count)return Fail(TEXT("triangle count"));
        UStaticMesh* M=nullptr;
        if(Verify)
        {
            M=LoadObject<UStaticMesh>(nullptr,*(Paths[I]+TEXT(".")+Names[I]));
            Parts.Emplace(M);
        }
        else
        {
            FMeshDescription D(Lit);
            // This particular trim is a triangle soup. Remove whole polygon owners,
            // never leave an empty polygon behind when the clone's index is rebuilt.
            TArray<FPolygonID> Remove;
            for(FPolygonID Poly:D.Polygons().GetElementIDs())
            {
                const auto Faces=D.GetPolygonTriangles(Poly);
                if(Faces.Num()!=1||!D.IsTriangleValid(Faces[0])||D.GetTrianglePolygon(Faces[0])!=Poly)
                    return Fail(TEXT("clone polygon ownership"));
                if(Part(D,Faces[0])!=I)Remove.Add(Poly);
            }
            S47_STOOP_EXPECT(D.Triangles().Num(),106);
            S47_STOOP_EXPECT(D.Polygons().Num(),106);
            S47_STOOP_EXPECT(Remove.Num(),106-Count);
            D.DeletePolygons(Remove);
            S47_STOOP_EXPECT(D.Polygons().Num(),Count);
            S47_STOOP_EXPECT(D.Triangles().Num(),Count);
            FElementIDRemappings Remap;
            D.Compact(Remap);
            if(Corners(D,-1)!=Expected)return Fail(TEXT("compact corners"));
            for(FVertexID V:D.Vertices().GetElementIDs())if(D.IsVertexOrphaned(V))return Fail(TEXT("orphan vertex"));
            if(FindPackage(nullptr,*Paths[I]) || FPackageName::DoesPackageExist(Paths[I]))return Fail(TEXT("package appeared"));
            UPackage* Package=CreatePackage(*Paths[I]);
            if(!Package || Package->IsDirty())return Fail(TEXT("missing or dirty package"));
            M=NewObject<UStaticMesh>(Package,FName(*Names[I]),RF_Public|RF_Standalone);
            Parts.Emplace(M);
            M->SetStaticMaterials(S->GetStaticMaterials());
            M->SetNaniteSettings(S->GetNaniteSettings());
            M->SetRayTracingProxySettings(S->GetRayTracingProxySettings());
            M->bSupportRayTracing=S->bSupportRayTracing;
            M->SetLightMapCoordinateIndex(S->GetLightMapCoordinateIndex());
            M->SetLegacyTangentScaling(S->GetLegacyTangentScaling());
            M->CreateBodySetup();
            if(!M->GetBodySetup()||M->GetBodySetup()->GetOuter()!=M)return Fail(TEXT("new body ownership"));
            M->GetBodySetup()->CopyBodyPropertiesFrom(S->GetBodySetup());
            if(M->GetBodySetup()->CollisionTraceFlag!=S->GetBodySetup()->CollisionTraceFlag)return Fail(TEXT("body trace copy"));
            M->SetNumSourceModels(1);
            M->GetSourceModel(0).BuildSettings=S->GetSourceModel(0).BuildSettings;
            if(Channels==2)M->GetSourceModel(0).BuildSettings.bGenerateLightmapUVs=false;
            M->GetSectionInfoMap().Set(0,0,S->GetSectionInfoMap().Get(0,0));
            M->GetOriginalSectionInfoMap().Set(0,0,S->GetOriginalSectionInfoMap().Get(0,0));
            if(!M->CreateMeshDescription(0,MoveTemp(D)))return Fail(TEXT("create description"));
            M->CommitMeshDescription(0);
            if(!M->GetMeshDescription(0)||Corners(*M->GetMeshDescription(0),-1)!=Expected)return Fail(TEXT("committed corners"));
            TArray<FText> Problems;
            M->Build(true,&Problems);
            if(!Problems.IsEmpty())return Fail(Problems[0].ToString());
        }
        Error=TEXT("output ")+Names[I];
        if(!Check(M,Count,NewPhysics,Error,Channels))return false;
        if(M->GetPathName()!=Paths[I]+TEXT(".")+Names[I])return Fail(FString(TEXT("object path actual="))+M->GetPathName());
        S47_STOOP_REJECT_IF((Verify && M->GetPackage()->IsDirty()));
        S47_STOOP_REJECT_IF(M->GetBodySetup()==S->GetBodySetup());
        S47_STOOP_EXPECT(M->GetRenderData()->LODResources[0].VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords(),S->GetRenderData()->LODResources[0].VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords());
        if(M->GetStaticMaterials()[0].ImportedMaterialSlotName!=S->GetStaticMaterials()[0].ImportedMaterialSlotName)return Fail(FString(TEXT("imported slot actual="))+M->GetStaticMaterials()[0].ImportedMaterialSlotName.ToString());
        S47_STOOP_REJECT_IF(Corners(*M->GetMeshDescription(0),-1)!=Expected);
    }
    OldPhysics.Sort();NewPhysics.Sort();
    Error=TEXT("combined");
    S47_STOOP_REJECT_IF(OldPhysics.Physics!=NewPhysics.Physics);
    S47_STOOP_REJECT_IF(OldPhysics.Surface!=NewPhysics.Surface);
    S47_STOOP_REJECT_IF(S->GetPackage()->IsDirty());
    S47_STOOP_REJECT_IF(Corners(*S->GetMeshDescription(0),-1)!=Corners(Original,-1));
    const auto NumUV=S->GetRenderData()->LODResources[0].VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords();
    const bool bSame=OldPhysics.AllUV==NewPhysics.AllUV;
    UE_LOG(LogTemp,Display,TEXT("ED649 render normalUV0=1 channels=%d allUV=%d"),int32(NumUV),int32(bSame));
    if(!bSame)return Fail(TEXT("render UV1 drift"));
    if(!Verify)for(const auto& Mesh:Parts)FAssetRegistryModule::AssetCreated(Mesh.Get());
    UE_LOG(LogTemp,Display,TEXT("ED649 %s ready parts=12,12,12,12,58 corners=318 collision=106"),Verify?TEXT("verify"):TEXT("split"));
    return true;
}
#undef S47_STOOP_REJECT_IF
#undef S47_STOOP_EXPECT
static void Dispatch(bool Verify)
{
    FString Why;
    if(!Run(Verify,Why)){UE_LOG(LogTemp,Error,TEXT("ED649 rejected: %s"),*Why);}
}
static FAutoConsoleCommand Split(TEXT("s47.qa.SplitStoops"),TEXT("Private commandlet, in memory only."),
    FConsoleCommandDelegate::CreateLambda([]{Dispatch(false);}));
static FAutoConsoleCommand VerifySplit(TEXT("s47.qa.VerifyStoops"),TEXT("Check private pieces after reload."),
    FConsoleCommandDelegate::CreateLambda([]{Dispatch(true);}));
}

// Commandlet-only repair. This never saves. The two private source assets
// share layouts with H05 and H06, whose walking boxes move with the furniture.
namespace S47Cabinet749
{
static const int32 Counts[]={680,616,540};
static bool Cabinet(FName Name)
{
    return Name==TEXT("M_Town_OliveEnamel")||Name==TEXT("M_Town_Paper")||Name==TEXT("M_Town_Metal");
}
static bool Inspect(UStaticMesh* M,int32 H,bool Shift,FString& Signature,FString& Why)
{
    Why=TEXT("source mesh or collision");
    if(!IsValid(M)||M->IsCompiling()||M->GetNumSourceModels()!=3||!M->GetRenderData()
       ||M->GetRenderData()->LODResources.Num()!=3||M->GetStaticMaterials().Num()!=8
       ||!IsValid(M->GetBodySetup())||M->GetBodySetup()->CollisionTraceFlag!=CTF_UseComplexAsSimple
       ||M->GetBodySetup()->AggGeom.GetElementCount()||M->ComplexCollisionMesh.Get()||M->LODForCollision!=0)return false;
    FString Rows;
    for(int32 I=0;I<8;++I)
    {
        const FString Slot=M->GetStaticMaterials()[I].MaterialSlotName.ToString();
        const FString Name=Slot==TEXT("M_Town_Linoleum")?TEXT("M_Town_FloorTile"):Slot;
        if(!IsValid(M->GetMaterial(I))||M->GetMaterial(I)->GetPathName()!=TEXT("/Game/TownBuildings/Materials/")+Name+TEXT(".")+Name)return false;
        Rows+=Slot+TEXT("\n");
    }
    for(int32 L=0;L<3;++L)
    {
        Why=FString::Printf(TEXT("H0%d LOD%d description"),H+1,L);
        auto* D=M->GetMeshDescription(L);
        if(!D||D->Triangles().Num()!=Counts[L]||M->GetNumTriangles(L)!=Counts[L]
           ||M->GetSourceModel(L).BuildSettings.BuildScale3D!=FVector::OneVector)return false;
        FStaticMeshConstAttributes Attr(*D);
        const auto Names=Attr.GetPolygonGroupMaterialSlotNames();
        const auto UV=Attr.GetVertexInstanceUVs();
        if(!Names.IsValid()||!UV.IsValid()||UV.GetNumChannels()<1)return false;
        const int32 Expected=L==2?116:176;
        const double X=H?-310.:-385.,Y=(H?300.:350.)-(Shift?0.:125.);
        const FVector Lo(X-35.,Y-25.,0.),Hi(X+(L==2?38.35:41.2),Y+25.,135.);
        const auto Fits=[&](const FBox& B){return B.IsValid&&B.Min.Equals(Lo,.05)&&B.Max.Equals(Hi,.05);};
        FBox Bounds(ForceInit);
        TSet<FVertexID> Move,Stay;
        TArray<FString> Proof;
        const auto Add=[&](FString& Row,const auto& Data){Row+=BytesToHex(reinterpret_cast<const uint8*>(&Data),int32(sizeof(Data)));};
        int32 N=0;
        for(auto T:D->Triangles().GetElementIDs())
        {
            const FName Name=Names[D->GetTrianglePolygonGroup(T)];
            const bool Owned=Cabinet(Name);
            N+=int32(Owned);
            FString Row=TEXT("source/")+Name.ToString()+TEXT("/");
            for(auto Corner:D->GetTriangleVertexInstances(T))
            {
                const auto Vertex=D->GetVertexInstanceVertex(Corner);
                auto P=D->GetVertexPosition(Vertex);
                if(P.ContainsNaN())return false;
                if(Owned)
                {
                    Move.Add(Vertex);
                    Bounds+=FVector(P);
                    if(Shift)P.Y-=125.f;
                }
                else Stay.Add(Vertex);
                Add(Row,P);
                for(int32 K=0;K<UV.GetNumChannels();++K)Add(Row,UV.Get(Corner,K));
            }
            Proof.Add(MoveTemp(Row));
        }
        Why+=FString::Printf(TEXT(" cabinet %d/%d %s"),N,Expected,*Bounds.ToString());
        if(N!=Expected||!Fits(Bounds))return false;
        for(auto V:Move)if(Stay.Contains(V))return false;
        Why=FString::Printf(TEXT("H0%d LOD%d render"),H+1,L);
        const auto& Lod=M->GetRenderData()->LODResources[L];
        const auto& Pos=Lod.VertexBuffers.PositionVertexBuffer;
        const auto& Tex=Lod.VertexBuffers.StaticMeshVertexBuffer;
        if(!Lod.IndexBuffer.GetAllowCPUAccess()||!Pos.GetAllowCPUAccess()||!Tex.GetAllowCPUAccess()
           ||Tex.GetNumVertices()!=Pos.GetNumVertices()||Tex.GetNumTexCoords()<1)return false;
        const auto Indices=Lod.IndexBuffer.GetArrayView();
        Bounds.Init();N=0;
        int32 Sum=0;
        for(const auto& Section:Lod.Sections)
        {
            if(!Section.bEnableCollision||!M->GetStaticMaterials().IsValidIndex(Section.MaterialIndex)
               ||Section.FirstIndex>uint32(Indices.Num())||Section.NumTriangles>(uint32(Indices.Num())-Section.FirstIndex)/3)return false;
            const auto Name=M->GetStaticMaterials()[Section.MaterialIndex].MaterialSlotName;
            const bool Owned=Cabinet(Name);
            if(Owned)N+=Section.NumTriangles;
            Sum+=Section.NumTriangles;
            for(uint32 T=0;T<Section.NumTriangles;++T)
            {
                FString Corner[3];
                for(uint32 J=0;J<3;++J)
                {
                    uint32 V=Indices[Section.FirstIndex+3*T+J];
                    if(V>=Pos.GetNumVertices())return false;
                    FVector3f P=Pos.VertexPosition(V);
                    if(P.ContainsNaN())return false;
                    if(Owned)
                    {
                        Bounds+=FVector(P);
                        if(Shift)P.Y-=125.f;
                    }
                    Add(Corner[J],P);Add(Corner[J],Tex.GetVertexUV(V,0));
                }
                FString Row=Corner[0]+Corner[1]+Corner[2];
                for(int32 J=1;J<3;++J)
                {
                    const FString Rotated=Corner[J]+Corner[(J+1)%3]+Corner[(J+2)%3];
                    if(Rotated<Row)Row=Rotated;
                }
                Proof.Add(TEXT("render/")+Name.ToString()+TEXT("/")+Row);
            }
        }
        Why+=FString::Printf(TEXT(" cabinet %d/%d %s"),N,Expected,*Bounds.ToString());
        if(Sum!=Counts[L]||N!=Expected||!Fits(Bounds))return false;
        Proof.Sort();
        Rows+=FString::Join(Proof,TEXT("\n"))+TEXT("\n");
        if(Shift)
        {
            M->ModifyMeshDescription(L);
            auto Positions=FStaticMeshAttributes(*D).GetVertexPositions();
            for(auto V:Move)
            {
                FVector3f P=D->GetVertexPosition(V);
                P.Y-=125.f;
                Positions[V]=P;
            }
            M->CommitMeshDescription(L);
        }
    }
    FSHAHash Hash;
    FSHA1::HashBuffer(*Rows,Rows.Len()*sizeof(TCHAR),Hash.Hash);
    Signature=Hash.ToString().ToUpper();
    return true;
}
static bool Run(bool Verify,FString& Why)
{
    const TCHAR* Cmd=FCommandLine::Get();
    const TCHAR* Mode=Verify?TEXT("verify"):TEXT("edit");
    FString Tool;
    Why=TEXT("private commandlet required");
    if(!IsInGameThread()||!IsRunningCommandlet()||!FParse::Value(Cmd,TEXT("run="),Tool)
       ||Tool!=TEXT("pythonscript")||!FParse::Param(Cmd,TEXT("S47CabinetQA"))
       ||!FParse::Param(Cmd,TEXT("unattended"))||!FParse::Param(Cmd,TEXT("NullRHI"))
       ||FPlatformMisc::GetEnvironmentVariable(TEXT("S47_CABINET_MODE"))!=Mode)return false;
    const FString Private=FPlatformMisc::GetEnvironmentVariable(TEXT("S47_CABINET_PRIVATE"));
    if(Private.IsEmpty()||FPaths::IsRelative(Private)||Private.Contains(TEXT("..")))return false;
    TArray<UStaticMesh*> Meshes;
    for(int32 H=0;H<2;++H)
    {
        const FString Name=FString::Printf(TEXT("SM_Access_H0%d_Interior"),H+1);
        const FString Key=TEXT("/Game/CalicheAccess/")+Name;
        const FString File=FPaths::ConvertRelativePathToFull(FPaths::ProjectContentDir()/TEXT("CalicheAccess")/(Name+TEXT(".uasset")));
        const FString Copy=Private/(Name+TEXT(".uasset"));
        struct stat A{},B{};
        if(File==Copy||lstat(TCHAR_TO_UTF8(*File),&A)||lstat(TCHAR_TO_UTF8(*Copy),&B)||!S_ISREG(A.st_mode)
           ||A.st_dev!=B.st_dev||A.st_ino!=B.st_ino||A.st_nlink!=1)return false;
        auto* M=FindObject<UStaticMesh>(nullptr,*(Key+TEXT(".")+Name));
        if(!IsValid(M)||M->GetPackage()->GetName()!=Key||M->GetPackage()->IsDirty())return false;
        Meshes.Add(M);
    }
    FStaticMeshCompilingManager::Get().FinishCompilation(Meshes);
    for(int32 H=0;H<2;++H)
    {
        auto* M=Meshes[H];
        FString Before,After;
        if(!Verify)
        {
            if(!Inspect(M,H,true,Before,Why))return false;
            M->GetBodySetup()->InvalidatePhysicsData();
            TArray<FText> Errors;
            M->Build(true,&Errors);
            FStaticMeshCompilingManager::Get().FinishCompilation(Meshes);
            Why=TEXT("private rebuild");
            if(!Errors.IsEmpty()||!M->GetPackage()->IsDirty())return false;
        }
        if(!Inspect(M,H,false,After,Why))return false;
        Why=TEXT("changed topology, UVs, material or positions");
        if(Verify?M->GetPackage()->IsDirty():Before!=After)return false;
        UE_LOG(LogTemp,Display,TEXT("ED749 H0%d signature=%s"),H+1,*After);
    }
    UE_LOG(LogTemp,Display,TEXT("ED749 %s ready homes=2 lods=6"),Mode);
    return true;
}
static void Dispatch(bool Verify)
{
    FString Why;
    if(!Run(Verify,Why)){UE_LOG(LogTemp,Error,TEXT("ED749 rejected: %s"),*Why);}
}
static FAutoConsoleCommand Edit(TEXT("s47.qa.ShiftCabinets"),TEXT("Private commandlet, in memory only."),
    FConsoleCommandDelegate::CreateLambda([]{Dispatch(false);}));
static FAutoConsoleCommand VerifyCommand(TEXT("s47.qa.VerifyCabinets"),TEXT("Verify private source and render data."),
    FConsoleCommandDelegate::CreateLambda([]{Dispatch(true);}));
}


#endif

// Only a moved group needs these assets. Original maps keep the one-piece trim.
namespace S47HomeSteps
{
static FString Role(int32 I){return FString(TEXT("caliche-homes:stoop:"))+Roles[I];}
static FString Asset(int32 I)
{
    const FString Name=FString(TEXT("SM_g1006_"))+Roles[I];
    return TEXT("/Game/CalicheHomes/Steps/")+Name+TEXT(".")+Name;
}
// Cooked data does not expose MeshDescription or CPU vertices. Validate the
// actual section, complex collision contract, source slot and footprint.
static bool Piece(UStaticMesh* M,UStaticMesh* Cut,int32 I)
{
    if(!IsValid(M)||M->GetPathName()!=Asset(I)||!M->GetRenderData()||M->GetRenderData()->LODResources.Num()!=1
       ||M->GetStaticMaterials().Num()!=1||M->GetMaterial(0)!=Cut->GetMaterial(0)
       ||M->GetStaticMaterials()[0].MaterialSlotName!=Cut->GetStaticMaterials()[0].MaterialSlotName
       ||!IsValid(M->GetBodySetup())||M->GetBodySetup()->GetOuter()!=M
       ||M->GetBodySetup()->CollisionTraceFlag!=CTF_UseComplexAsSimple||M->GetBodySetup()->AggGeom.GetElementCount()!=0)return false;
    const auto& Lod=M->GetRenderData()->LODResources[0];
    if(Lod.Sections.Num()!=1||Lod.Sections[0].MaterialIndex!=0||!Lod.Sections[0].bEnableCollision
       ||Lod.Sections[0].NumTriangles!=(I==4?58u:12u)||Lod.VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords()!=2)return false;
    const auto B=M->GetBoundingBox();
    if(!B.IsValid||B.Min.ContainsNaN()||B.Max.ContainsNaN())return false;
    if(I==4)return Cut->GetBoundingBox().ExpandBy(.1).IsInsideOrOn(B.Min)&&Cut->GetBoundingBox().ExpandBy(.1).IsInsideOrOn(B.Max);
    const double* V=Boxes[I];
    return B.Min.Equals(FVector(V[0],V[1],V[2]),.1)&&B.Max.Equals(FVector(V[3],V[4],V[5]),.1);
}
struct FPrepared
{
    TStrongObjectPtr<UStaticMesh> Rest;
    TStrongObjectPtr<UStaticMeshComponent> Parts[4];
    TWeakObjectPtr<UStaticMeshComponent> Source;
    TWeakObjectPtr<UMaterialInterface> Material;
    FVector2D Slide[4]{};
    bool Prepared=false,Committed=false;
    ~FPrepared()
    {
        if(!Committed)for(auto& C:Parts)if(IsValid(C.Get()))C->DestroyComponent();
    }
};
static bool Original(AS47Web* W,UStaticMeshComponent* C,UMaterialInterface* Material)
{
    const auto* N=W->Node(1455);
    const auto* P=W->Node(1432);
    return N&&P&&N->Comp.Get()==C&&N->Parent==1432&&N->Geo==1006&&N->bVis
      &&N->Mats.Num()==1&&N->Mats[0]==646&&P->Parent==1431&&P->Comp.IsValid()
      &&W->Handle(TEXT("world.town.st"))==1432&&IsValid(C)&&C->IsRegistered()
      &&C->GetOwner()==W&&C->GetAttachParent()==P->Comp.Get()&&C->GetRelativeTransform().Equals(FTransform::Identity,.00001)
      &&C->GetComponentTransform().Equals(FTransform(FQuat::Identity,FVector(800000,0,0)),.00001)
      &&C->GetNumMaterials()==1&&IsValid(Material)&&C->GetMaterial(0)==Material
      &&C->GetCollisionEnabled()==ECollisionEnabled::QueryOnly&&C->GetCollisionResponseToChannel(ECC_Visibility)==ECR_Block
      &&C->GetCollisionResponseToChannel(ECC_GameTraceChannel1)==ECR_Ignore
      &&IsValid(C->GetStaticMesh())&&C->GetStaticMesh()->GetPathName()==TEXT("/Game/TownBuildings/Trim/StaticMeshes/g1006.g1006")
      &&C->GetStaticMesh()->GetNumTriangles(0)==154;
}
static bool Match(UStaticMeshComponent* C,UStaticMeshComponent* Base,int32 I,double Dy)
{
    return IsValid(C)&&C->GetOwner()==Base->GetOwner()&&C->GetAttachParent()==Base->GetAttachParent()
        &&C->ComponentHasTag(FName(*Role(I)))&&IsValid(C->GetStaticMesh())&&C->GetStaticMesh()->GetPathName()==Asset(I)
        &&C->GetNumMaterials()==1&&C->GetMaterial(0)==Base->GetMaterial(0)
        &&C->GetCollisionEnabled()==Base->GetCollisionEnabled()&&C->GetCollisionObjectType()==Base->GetCollisionObjectType()
        &&C->GetCollisionResponseToChannels()==Base->GetCollisionResponseToChannels()
        &&C->GetRelativeTransform().Equals(FTransform(FQuat::Identity,FVector(0,Dy,0)),.00001);
}
static bool Prepare(AS47Web* W,UStaticMeshComponent* C,UStaticMesh* Cut,UMaterialInterface* Mat,
                    const FVector2D (&DeltaCm)[4],FPrepared& Out,FString& Why)
{
    Why=TEXT("original house trim");
    if(!IsValid(W)||!Original(W,C,Mat)||Out.Source.IsValid()||!IsValid(Cut)
       ||Cut->GetPathName()!=TEXT("/Game/CalicheHomes/Trim/g1006.g1006"))return false;
    if(Cut->GetStaticMaterials().Num()!=1||!Cut->GetMaterial(0))return false;
    Out.Source=C;Out.Material=Mat;
#if WITH_EDITOR && WITH_EDITORONLY_DATA && PLATFORM_LINUX
    using namespace S47Stoop649;
    FProof Old,New;
    if(!Check(Cut,106,Old,Why))return false;
    FMeshDescription Lit(*Cut->GetMeshDescription(0));
    if(!CopyLightmap(Cut,Lit,Why))return false;
#endif
    TStrongObjectPtr<UStaticMesh> Meshes[5];
    for(int32 I=0;I<5;++I)
    {
        Why=Asset(I);
        Meshes[I].Reset(LoadObject<UStaticMesh>(nullptr,*Why));
        auto* M=Meshes[I].Get();
#if WITH_EDITOR && WITH_EDITORONLY_DATA && PLATFORM_LINUX
        if(!Check(M,I==4?58:12,New,Why,2)||M->GetPathName()!=Asset(I)||M->GetPackage()->IsDirty()
           ||M->GetStaticMaterials()[0].ImportedMaterialSlotName!=Cut->GetStaticMaterials()[0].ImportedMaterialSlotName
           ||M->GetRenderData()->LODResources[0].VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords()!=
             Cut->GetRenderData()->LODResources[0].VertexBuffers.StaticMeshVertexBuffer.GetNumTexCoords()
           ||Corners(*M->GetMeshDescription(0),-1)!=Corners(Lit,I))return false;
#endif
        if(!Piece(M,Cut,I))return false;
    }
#if WITH_EDITOR && WITH_EDITORONLY_DATA && PLATFORM_LINUX
    Why=TEXT("union");
    Old.Sort();New.Sort();
    if(Old.Physics!=New.Physics||Old.Surface!=New.Surface||
       Old.AllUV!=New.AllUV)return false;
#endif
    for(int32 I=0;I<4;++I)
    {
        Why=Role(I);
        const FVector2D D=DeltaCm[I];
        if(D.ContainsNaN()||D.X!=0.||D.Y< -10.||D.Y>0.)return false;
        for(int32 J=0;J<W->PartCount();++J)if(W->Node(J)->Name==Role(I))return false;
        Out.Slide[I]=D;
        Out.Parts[I].Reset(NewObject<UStaticMeshComponent>(W,NAME_None,RF_Transient));
        auto* P=Out.Parts[I].Get();
        if(!P)return false;
        P->SetupAttachment(C->GetAttachParent());
        P->SetMobility(EComponentMobility::Movable);
        P->SetRelativeLocation(FVector(0,D.Y,0));
        P->SetStaticMesh(Meshes[I].Get());P->SetMaterial(0,Mat);
        P->SetCollisionEnabled(C->GetCollisionEnabled());
        P->SetCollisionObjectType(C->GetCollisionObjectType());
        P->SetCollisionResponseToChannels(C->GetCollisionResponseToChannels());
        P->SetGenerateOverlapEvents(C->GetGenerateOverlapEvents());
        P->SetCanEverAffectNavigation(C->CanEverAffectNavigation());
        P->SetCastShadow(C->CastShadow);P->SetReceivesDecals(C->bReceivesDecals);
        P->SetVisibleInRayTracing(C->bVisibleInRayTracing);P->SetVisibility(C->GetVisibleFlag());
        P->SetHiddenInGame(C->bHiddenInGame);P->ComponentTags.Add(FName(*Role(I)));
        if(P->IsRegistered()||!Match(P,C,I,D.Y))return false;
    }
    Out.Rest.Reset(Meshes[4].Get());Out.Prepared=true;Why.Empty();return true;
}
// No adoption or mesh replacement until all four parts have registered correctly.
// On rejected registration the stack-owned prepared set destroys all four parts.
static bool Commit(AS47Web* W,FPrepared& Steps,FString& Why)
{
    auto* C=Steps.Source.Get();
    auto* Mat=Steps.Material.Get();
    Why=TEXT("source changed before commit");
    if(!IsValid(W)||!Steps.Prepared||Steps.Committed||!Original(W,C,Mat)||!Steps.Rest.Get())return false;
    for(int32 I=0;I<4;++I)
    {
        Why=Role(I);
        auto* P=Steps.Parts[I].Get();
        if(!Match(P,C,I,Steps.Slide[I].Y)||P->IsRegistered())return false;
        P->RegisterComponent();
        if(!P->IsRegistered()||!Match(P,C,I,Steps.Slide[I].Y)
           ||!P->GetComponentLocation().Equals(FVector(800000,Steps.Slide[I].Y,0),.00001))return false;
    }
    Why=TEXT("rest replacement");
    if(!C->SetStaticMesh(Steps.Rest.Get()))return false;
    C->SetMaterial(0,Mat);
    // Parent and all components have been validated; AdoptNode only rejects null or absent parent.
    for(int32 I=0;I<4;++I)W->AdoptNode(Steps.Parts[I].Get(),1432,Role(I));
    Steps.Committed=true;
    Why.Empty();return true;
}
static bool Audit(AS47Web* W,FString& Why)
{
    Why=TEXT("rest identity");
    if(!IsValid(W))return false;
    const auto* N=W->Node(1455);
    const auto* Parent=W->Node(1432);
    auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
    if(!Parent||!Parent->Comp.IsValid()||!IsValid(C)||!C->IsRegistered()||C->GetOwner()!=W
       ||N->Parent!=1432||C->GetAttachParent()!=Parent->Comp.Get()||!N->bVis||!C->GetMaterial(0)
       ||!IsValid(C->GetStaticMesh())||C->GetStaticMesh()->GetPathName()!=Asset(4)
       ||C->GetStaticMesh()->GetNumTriangles(0)!=58||!C->GetComponentTransform().Equals(FTransform(FQuat::Identity,FVector(800000,0,0)),.00001)
       ||C->GetCollisionEnabled()!=ECollisionEnabled::QueryOnly||C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block
       ||C->GetCollisionResponseToChannel(ECC_GameTraceChannel1)!=ECR_Ignore)return false;
    const double BaseY[]={213300.,215650.,218500.,224100.};
    for(int32 I=0;I<4;++I)
    {
        Why=Role(I);
        const FString House=FString::Printf(TEXT("SM_Homes_%s_Shell"),Roles[I]);
        const FString ShellName=TEXT("caliche-homes:")+House;
        const FS47WebNode* Step=nullptr;
        const FS47WebNode* Shell=nullptr;
        for(int32 J=0;J<W->PartCount();++J)
        {
            const auto* Node=W->Node(J);
            if(Node->Name==ShellName){if(Shell)return false;Shell=Node;}
            if(Node->Name==Role(I)){if(Step)return false;Step=Node;}
        }
        auto* A=Shell?Cast<UStaticMeshComponent>(Shell->Comp.Get()):nullptr;
        auto* P=Step?Cast<UStaticMeshComponent>(Step->Comp.Get()):nullptr;
        const FName Key=FS47TownLevel::RemodelKey(TEXT("homes"),House);
        if(!IsValid(A)||!IsValid(P)||!W->TownLevel||A!=W->TownLevel->PeekPart(Key)
           ||!A->IsRegistered()||!P->IsRegistered()||Shell->Parent!=1431||Step->Parent!=1432||!Step->bVis
           ||!IsValid(A->GetStaticMesh())||A->GetStaticMesh()->GetPathName()!=TEXT("/Game/CalicheHomes/")+House+TEXT(".")+House)return false;
        const double Dy=A->GetComponentLocation().Y-BaseY[I];
        if(!FMath::IsFinite(Dy)||Dy< -10.||Dy>0.||!Match(P,C,I,Dy)
           ||P->GetStaticMesh()->GetNumTriangles(0)!=12||P->IsVisible()!=C->IsVisible()||P->bHiddenInGame!=C->bHiddenInGame
           ||!P->GetComponentLocation().Equals(FVector(800000,Dy,0),.00001))return false;
    }
    Why.Empty();return true;
}
}

#include "Components/MaterialBillboardComponent.h"
#include "S47Glow.h"

namespace S47Home721
{
struct FPlan
{
private:
 struct FMove { int32 Id; FVector Before,After; };
 struct FCheck { TWeakObjectPtr<USceneComponent> Component; FVector StartCm,OffsetCm; };
 TWeakObjectPtr<AS47Web> Web;
 TArray<FMove> Moves;
 TArray<FCheck> Checks;
 bool bStaged=false;

 bool At(bool bAfter) const
 {
  const AS47Web* W=Web.Get();
  if(!W)return false;
  for(const auto& M:Moves)
  {
   const auto* N=W->Node(M.Id);
   if(!N||!N->P.Equals(bAfter?M.After:M.Before,1.e-7))return false;
  }
  for(const auto& Test:Checks)
  {
   const auto* C=Test.Component.Get();
   if(!C||!C->IsRegistered()||!C->GetComponentLocation().Equals(bAfter?Test.StartCm+Test.OffsetCm:Test.StartCm,.001))return false;
  }
  return true;
 }
public:
 bool Stage(AS47Web* W,const FVector2D (&DeltaCm)[4])
 {
  bStaged=false;Moves.Reset();Checks.Reset();Web=W;
  if(!IsValid(W))return false;
  bool Any=false;
  for(const FVector2D& D:DeltaCm)
  {
   if(D.ContainsNaN()||D.X!=0.||D.Y< -10.||D.Y>0.)return false;
   Any|=D.Y!=0.;
  }
  if(!Any){bStaged=true;return true;} // Untouched maps have no new dependencies.
  if(W->Handle(TEXT("world.town.group"))!=1431||W->Handle(TEXT("world.town.st"))!=1432)return false;
  for(int32 I:{1431,1432,1564})
  {
   const auto* N=W->Node(I);
   const auto* C=N?N->Comp.Get():nullptr;
   if(!C||!C->IsRegistered()||C->GetOwner()!=W||N->Parent!=(I==1431?-1:1431)
     ||!C->GetComponentTransform().Equals(FTransform(FVector(800000.,0.,0.)),1.e-5)
     ||(I!=1431&&C->GetAttachParent()!=W->Node(1431)->Comp.Get()))return false;
  }
  TSet<USceneComponent*> Seen;
  auto Track=[&](USceneComponent* C,USceneComponent* Parent,const FVector& Offset)->bool
  {
   if(!IsValid(C)||C->GetOwner()!=W||!C->IsRegistered()||C->GetMobility()!=EComponentMobility::Movable
      ||C->GetAttachParent()!=Parent||C->IsUsingAbsoluteLocation()||Seen.Contains(C))return false;
   Seen.Add(C);Checks.Add(FCheck{C,C->GetComponentLocation(),Offset});return true;
  };
  auto Mesh=[&](int32 Id,int32 Geo,int32 Mat)->bool
  {
   const auto* N=W->Node(Id);
   auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
   return C&&C->GetStaticMesh()&&N->Geo==Geo&&N->Mats.Num()==1&&N->Mats[0]==Mat&&W->NodeOf(C)==Id;
  };
  auto Root=[&](int32 H,int32 Id,int32 Parent,const TCHAR* Key,FVector P,int32 Children)->bool
  {
   const auto* N=W->Node(Id);
   const FVector Cm(0.,DeltaCm[H].Y,0.);
   if(!N||N->Parent!=Parent||N->Children.Num()!=Children||(Key&&W->Handle(Key)!=Id)
      ||!N->P.Equals(P,1.e-7)||!Track(N->Comp.Get(),W->Node(Parent)->Comp.Get(),Cm)
      ||!N->Comp->GetRelativeLocation().Equals(S47Three::ToUE(P),.001))return false;
   if(Cm.Y!=0.)Moves.Add(FMove{Id,N->P,N->P+S47Three::ToThree(Cm)});
   return true;
  };
  struct FGroup { int32 H,Id; const TCHAR* Key; FVector P; int32 Geo,Count; };
  const FGroup Groups[]={
   {0,1534,TEXT("world.town.proxies.tv1"),{23.9,8.814197158813476,2131.2},1060,1},
   {1,1546,TEXT("world.town.proxies.smoker"),{24.15,9.06065612792969,2159.4},1066,1},
   {2,1536,TEXT("world.town.proxies.tv2"),{24.9,10.318749809265137,2186.6},1061,1},
   {3,1538,TEXT("world.town.proxies.kitchen"),{-18.9,12.768553733825685,2239.2},1062,1},
   {1,1487,TEXT("world.town.smoker"),{24.15,8.11065612792969,2159.4},1034,5}};
  constexpr int32 FigureMat[]={658,641,656,657,659};
  for(const auto& G:Groups)
  {
   if(!Root(G.H,G.Id,1431,G.Key,G.P,G.Count))return false;
   const auto* N=W->Node(G.Id);
   for(int32 J=0;J<G.Count;++J)
   {
    const int32 Id=G.Id+1+J;
    const auto* Child=W->Node(Id);
    if(!Child||Child->Parent!=G.Id||N->Children[J]!=Id||!Child->Children.IsEmpty()
      ||!Mesh(Id,G.Geo+J,G.Count==1?661:FigureMat[J])
      ||!Track(Child->Comp.Get(),N->Comp.Get(),FVector(0.,DeltaCm[G.H].Y,0.)))return false;
   }
  }
  if(!Root(1,1456,1432,nullptr,FVector::ZeroVector,0)||!Mesh(1456,1007,647))return false;
  const TCHAR* Panels[]={TEXT("world.town.runtime.panels.tv1.116"),TEXT("world.town.runtime.panels.tv2.120"),TEXT("world.town.runtime.panels.warm.124")};
  constexpr int32 Home[]={0,2,3,3,1,1,0,0,2,2};
  for(int32 J=0;J<3;++J)
   if(!Root(Home[J],1594+J,1564,Panels[J],FVector::ZeroVector,0)||!Mesh(1594+J,1105+J,702+J))return false;
  // The ten billboards are relative to their own Points nodes. Keep local points,
  // colours, saved data and the hidden aggregate N1556 untouched.
  const auto* All=W->PointsOf(1556);
  if(!All||All->Num()<44*7)return false;
  for(int32 J=0;J<10;++J)
  {
   const int32 Id=1631+J;
   const FString Key=FString::Printf(TEXT("world.town.runtime.glows[%d]"),34+J);
   if(!Root(Home[J],Id,1564,*Key,FVector::ZeroVector,0))return false;
   const auto* Raw=W->PointsOf(Id);const auto* G=W->Glow(Id);
   if(!Raw||Raw->Num()!=7||!G||G->Node!=Id||G->Num()!=1||G->Bill.Num()!=1)return false;
   for(int32 K=0;K<7;++K)if((*Raw)[K]!=(*All)[(34+J)*7+K])return false;
   auto* B=G->Bill[0].Get();
   if(!Track(B,W->Node(Id)->Comp.Get(),FVector(0.,DeltaCm[Home[J]].Y,0.))
      ||!G->Pos[0].Equals(FVector((*Raw)[0],(*Raw)[1],(*Raw)[2]),.00001)
      ||!B->GetRelativeLocation().Equals(S47Three::ToUE(G->Pos[0]),.001))return false;
  }
  bStaged=Checks.Num()==38&&At(false);
  return bStaged;
 }
 void Restore()
 {
  if(AS47Web* W=Web.Get())for(const auto& M:Moves)W->SetPosition(M.Id,M.Before);
 }
 bool Apply()
 {
  if(!bStaged)return false;
  bStaged=false;
  if(!At(false))return false;
  AS47Web* W=Web.Get();
  for(const auto& M:Moves)W->SetPosition(M.Id,M.After);
  if(At(true))return true;
  for(const auto& M:Moves)W->SetPosition(M.Id,M.Before);
  return false;
 }
};
}

DEFINE_LOG_CATEGORY_STATIC(LogS47CalicheHomes,Log,All);
namespace
{
 // Homes bind before BuildTerrainRoadsSublevels. Validate the County stream
 // here, without forcing it to load. The live contact probe checks both surfaces.
 bool HasGradedLayer(UWorld* Map)
 {
  if(!IsValid(Map))return false;
  const FString Package=TEXT("/Game/Signal47/Maps/Caliche_TerrainRoads");
  if(UWorld::RemovePIEPrefix(Map->GetOutermost()->GetName())==Package)return false;
  bool Found=false;
  for(ULevelStreaming* Candidate:Map->GetStreamingLevels())
  {
   if(!IsValid(Candidate))continue;
   const FString Asset=UWorld::RemovePIEPrefix(Candidate->GetWorldAssetPackageName());
   const FString Source=Candidate->PackageNameToLoad.IsNone()?Asset:UWorld::RemovePIEPrefix(Candidate->PackageNameToLoad.ToString());
   if(Asset!=Package&&Source!=Package)continue;
   if(Found||Asset!=Package||Source!=Package||Candidate->GetIsRequestingUnloadAndRemoval()
      ||!Candidate->LevelTransform.Equals(FTransform::Identity,.0001))return false;
   Found=true;
  }
  return Found;
 }
 using FJ=TSharedPtr<FJsonObject>;
 using FA=TArray<TSharedPtr<FJsonValue>>;
 FJ Obj(const FJ& J,const TCHAR* Key){const FJ* P=nullptr;return J&&J->TryGetObjectField(Key,P)?*P:FJ();}
 const FA* Arr(const FJ& J,const TCHAR* Key){const FA* P=nullptr;return J&&J->TryGetArrayField(Key,P)?P:nullptr;}
 FString Str(const FJ& J,const TCHAR* Key){FString V;if(J)J->TryGetStringField(Key,V);return V;}
 int32 Int(const FJ& J,const TCHAR* Key){double V=-1;if(!J||!J->TryGetNumberField(Key,V)||!FMath::IsFinite(V)||V!=FMath::FloorToDouble(V))return -1;return int32(V);}
 bool Flag(const FJ& J,const TCHAR* Key,bool Expected){bool V=!Expected;return J&&J->TryGetBoolField(Key,V)&&V==Expected;}
 bool Numbers(const FA* A,int32 N,TArray<double>& Out)
 {
  Out.Reset();if(!A||A->Num()!=N)return false;
  for(const auto& V:*A){double X=0;if(!V||!V->TryGetNumber(X)||!FMath::IsFinite(X))return false;Out.Add(X);}return true;
 }
 bool Vector(const FJ& J,const TCHAR* Key,FVector& Out)
 {
  TArray<double> A;if(!Numbers(Arr(J,Key),3,A))return false;Out=FVector(A[0],A[1],A[2]);return true;
 }
 bool EqualInts(const FA* A,const TArray<int32>& Expected)
 {
  TArray<double> Values;if(!Numbers(A,Expected.Num(),Values))return false;
  for(int32 I=0;I<Expected.Num();++I)if(Values[I]!=Expected[I])return false;return true;
 }
 FJ Json(const FString& Relative)
 {
  FString Text;FJ J;if(!FFileHelper::LoadFileToString(Text,*(FPaths::ProjectContentDir()/Relative))||!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(Text),J))return {};return J;
 }
 bool Fingerprint(const FString& Relative,const FString& Expected)
 {
  TArray<uint8> Data;if(Expected.Len()!=40||!FFileHelper::LoadFileToArray(Data,*(FPaths::ProjectContentDir()/Relative)))return false;
  FSHAHash Hash;FSHA1::HashBuffer(Data.GetData(),Data.Num(),Hash.Hash);return Hash.ToString().Equals(Expected,ESearchCase::IgnoreCase);
 }
 int32 Triangles(UStaticMesh* M){return M&&M->GetRenderData()&&M->GetRenderData()->LODResources.Num()?M->GetNumTriangles(0):-1;}
 bool Mesh(UStaticMesh* M,const FJ& R,int32 NumLods,bool bHouse)
 {
  const auto* Counts=Arr(R,TEXT("lod_triangles"));const auto* Materials=Arr(R,TEXT("materials"));const auto* B=Arr(R,TEXT("bounds_local_m"));
  if(!M||!M->GetRenderData()||M->GetRenderData()->LODResources.Num()!=NumLods||!Counts||Counts->Num()!=NumLods||!Materials||Materials->Num()!=M->GetStaticMaterials().Num()||!B||B->Num()!=2)return false;
  const FA *LowArray=nullptr,*HighArray=nullptr;TArray<double> Lo,Hi;
  if(!(*B)[0]->TryGetArray(LowArray)||!(*B)[1]->TryGetArray(HighArray)||!Numbers(LowArray,3,Lo)||!Numbers(HighArray,3,Hi))return false;
  const FVector Low(Lo[0],Lo[1],Lo[2]),High(Hi[0],Hi[1],Hi[2]);
  if(High.X<Low.X||High.Y<Low.Y||High.Z<Low.Z)return false;
  const FVector Center((Low.X+High.X)*50,-(Low.Y+High.Y)*50,(Low.Z+High.Z)*50);
  if(!M->GetBounds().Origin.Equals(Center,.3)||!M->GetBounds().BoxExtent.Equals((High-Low)*50,.3))return false;
  for(int32 L=0;L<NumLods;++L){double Count=0;if(!(*Counts)[L]->TryGetNumber(Count)||Count<=0||M->GetNumTriangles(L)!=Count)return false;}
  const auto* Assets=Arr(R,TEXT("material_assets"));if(bHouse&&(!Assets||Assets->Num()!=Materials->Num()))return false;
  for(int32 I=0;I<Materials->Num();++I)
  {
   FString Name;if(!(*Materials)[I]->TryGetString(Name)||!Name.StartsWith(TEXT("M_Homes_")))return false;
   const auto& Slot=M->GetStaticMaterials()[I];if(Slot.MaterialSlotName.ToString()!=Name||!Slot.MaterialInterface)return false;
   if(bHouse){FString Path;if(!(*Assets)[I]->TryGetString(Path)||Slot.MaterialInterface->GetPathName()!=Path||!Slot.MaterialInterface->GetName().StartsWith(TEXT("MI_Homes_")))return false;}
  }
  return true;
 }
 bool RectEquals(const FS47Rect& R,const double* B){return FMath::Abs(R.MinX-B[0])<1e-6&&FMath::Abs(R.MaxX-B[1])<1e-6&&FMath::Abs(R.MinZ-B[2])<1e-6&&FMath::Abs(R.MaxZ-B[3])<1e-6;}
 bool RectJson(const TSharedPtr<FJsonValue>& V,const double* B)
 {
  const FA* A=nullptr;TArray<double> Values;if(!V||!V->TryGetArray(A)||!Numbers(A,4,Values))return false;
  for(int32 I=0;I<4;++I)if(FMath::Abs(Values[I]-B[I])>1e-6)return false;return true;
 }
 // Validate the complete swept footprint before moving any component:
 // unchanged world Z, pitch/yaw/roll and scale, same translation on all parts.
 // Do not commit until stairs, nearby attachments and terrain also agree.
 struct FHomeWalkMove
 {
  int32 House=INDEX_NONE,Walk=INDEX_NONE,Drive=INDEX_NONE;
  double Old[4]={},At[4]={};
 };
 // Resolve from current geometry, never a stored index. Also used after
 // ClearHiddenDressing, which can remove driving obstacles and shift indices.
 bool FindHomeBlocker(const TArray<FS47Rect>& Walk,const FA& Obstacles,const double* Bounds,
  bool bShell,int32& WalkIndex,int32& DriveIndex)
 {
  WalkIndex=DriveIndex=INDEX_NONE;
  for(int32 J=0;J<Walk.Num();++J)if(RectEquals(Walk[J],Bounds))
  {
   const auto& R=Walk[J];
   // ToRect creates full-height unnamed blockers. A named or height-gated
   // substitute belongs to a different system, even if its footprint matches.
   if(WalkIndex!=INDEX_NONE||!R.bEnabled||!R.Id.IsEmpty()||R.MinY!=-1.e9||R.MaxY!=1.e9)return false;
   WalkIndex=J;
  }
  for(int32 J=0;J<Obstacles.Num();++J)if(RectJson(Obstacles[J],Bounds))
  {
   if(!bShell||DriveIndex!=INDEX_NONE)return false;
   DriveIndex=J;
  }
  return WalkIndex!=INDEX_NONE&&(!bShell||DriveIndex!=INDEX_NONE);
 }
 [[maybe_unused]] bool PlanHomeBlockers(const TArray<FS47Rect>& Walk,FA& NewObstacles,
  const FVector2D (&DeltaCm)[4],TArray<FHomeWalkMove>& Out,FString& Why)
 {
  Why.Reset();
  if(Out.Num()){Why=TEXT("non-empty house plan");return false;}
  // Absolute road metres, in shell/step pairs. Indices change after other patches.
  static constexpr double Source[8][4]={
   {8024,8033,2128,2138},{8023.1,8024,2135.75,2137.05},
   {8024.5,8032,2152,2161},{8023.6,8024.5,2158.75,2160.05},
   {8025,8034,2180,2190},{8024.1,8025,2180.95,2182.25},
   {7972,7981,2236,2246},{7981,7981.9,2243.75,2245.05}
  };
  bool Changed=false;
  for(const auto& D:DeltaCm)
  {
   if(!FMath::IsFinite(D.X)||!FMath::IsFinite(D.Y)||D.SizeSquared()>100.){Why=TEXT("invalid house translation (10 cm limit)");return false;}
   Changed|=D.X!=0.||D.Y!=0.;
  }
  if(!Changed)return true;
  TArray<FHomeWalkMove> Pending;
  for(int32 I=0;I<8;++I)
  {
   FHomeWalkMove M;M.House=I/2;
   const auto& D=DeltaCm[M.House];
   const double* B=Source[I];
   if(!FindHomeBlocker(Walk,NewObstacles,B,I%2==0,M.Walk,M.Drive))
   {Why=FString::Printf(TEXT("H0%d invalid shell/step owners row=%d"),M.House+1,I);return false;}
   if(D.X==0.&&D.Y==0.)continue;
   double Sweep[4];
   for(int32 K=0;K<4;++K)
   {
    M.Old[K]=B[K];M.At[K]=B[K]+(K<2?D.X:D.Y)*.01;
    Sweep[K]=K%2?FMath::Max(B[K],M.At[K]):FMath::Min(B[K],M.At[K]);
   }
   // Own shell and step move rigidly. Different pairs are > 13 m apart.
   auto Conflict=[&](const double* Other)
   {
    if(Other[0]>Other[1]||Other[2]>Other[3])return true;
    auto Span=[&](const double* R,int32 K){return FMath::Min(R[K+1],Other[K+1])-FMath::Max(R[K],Other[K]);};
    const double X=Span(Sweep,0),Z=Span(Sweep,2);
    return X>0.&&Z>0.&&(X>Span(B,0)||Z>Span(B,2));
   };
   for(int32 J=0;J<Walk.Num();++J)
   {
    const auto& R=Walk[J];
    if(!R.bEnabled||J==M.Walk||RectEquals(R,Source[I^1]))continue;
    const double Other[]={R.MinX,R.MaxX,R.MinZ,R.MaxZ};
    // The full-height moving owner intersects every valid active floor.
    if(!FMath::IsFinite(R.MinY)||!FMath::IsFinite(R.MaxY)||R.MinY>R.MaxY||
       !FMath::IsFinite(R.MinX)||!FMath::IsFinite(R.MaxX)||!FMath::IsFinite(R.MinZ)||!FMath::IsFinite(R.MaxZ)||Conflict(Other))
    {Why=FString::Printf(TEXT("H0%d unsafe walking box %d"),M.House+1,J);return false;}
   }
   TArray<double> V;
   for(int32 J=0;J<NewObstacles.Num();++J)
   {
    const auto& Item=NewObstacles[J];const FA* A=nullptr;
    if(!Item||!Item->TryGetArray(A)||!A||(A->Num()!=3&&A->Num()!=4)||!Numbers(A,A->Num(),V))
    {Why=TEXT("invalid road obstacle");return false;}
    for(const auto& N:*A)if(N->Type!=EJson::Number){Why=TEXT("non-numeric road obstacle");return false;}
    if(J==M.Drive||(I%2&&RectJson(Item,Source[I-1])))continue;
    if(V.Num()==4)
    {
     if(!Conflict(V.GetData()))continue;
    }
    else
    {
     // No circles touch the original lots. Reject any swept intrusion.
     const double DX=V[0]-FMath::Clamp(V[0],Sweep[0],Sweep[1]),DZ=V[1]-FMath::Clamp(V[1],Sweep[2],Sweep[3]);
     if(V[2]>0.&&DX*DX+DZ*DZ>=V[2]*V[2])continue;
    }
    Why=FString::Printf(TEXT("H0%d unsafe driving obstacle %d"),M.House+1,J);return false;
   }
   Pending.Add(M);
  }
  // Replace only the private copy's shell entries. Never mutate shared values.
  for(const auto& M:Pending)if(M.Drive!=INDEX_NONE)
  {
   FA Box;for(double N:M.At)Box.Add(MakeShared<FJsonValueNumber>(N));
   NewObstacles[M.Drive]=MakeShared<FJsonValueArray>(Box);
  }
  Out=MoveTemp(Pending);return true;
 }

 // Read a complete group before any Claim changes component state. Y is
 // world centimetres here. Access and WindowLight take Three metres later.
 struct FHomeFrame
 {
  FVector2D DeltaCm[4]{};
  const UStaticMeshComponent* Parts[4][4]{};
 };
 bool HomePoseY(const FVector& Base,const FVector& P,double& Slide,bool First)
 {
  if(Base.ContainsNaN()||P.ContainsNaN()||FMath::Abs(P.X-Base.X)>1.e-6||FMath::Abs(P.Z-Base.Z)>1.e-6)return false;
  const double D=P.Y-Base.Y;
  if(!FMath::IsFinite(D)||D>0.||D< -10.)return false;
  if(First)Slide=D;
  return FMath::IsFinite(Slide)&&FMath::Abs(D-Slide)<=1.e-6;
 }
 [[maybe_unused]] bool ReadHomeFrame(AS47Web* W,const FVector (&Roots)[4],FHomeFrame& Out,FString& Why)
 {
  if(!IsValid(W)||!W->TownLevel){Why=TEXT("missing town layer");return false;}
  FHomeFrame Candidate;
  const ULevel* Level=nullptr;
  TSet<const UStaticMeshComponent*> Seen;
  for(int32 H=0;H<4;++H)
  {
   const FVector Base=S47Three::ToUE(Roots[H]);
   double Slide=0.;
   int32 Slot=0;
   for(const TCHAR* Role:{TEXT("Shell"),TEXT("Roof"),TEXT("Fixtures"),TEXT("Interior")})
   {
    const bool Inside=Slot==3;
    const FString Name=FString::Printf(TEXT("SM_%s_H%02d_%s"),Inside?TEXT("Access"):TEXT("Homes"),H+1,Role);
    const FName Key=FS47TownLevel::RemodelKey(Inside?TEXT("access"):TEXT("homes"),Name);
    const auto* C=W->TownLevel->PeekPart(Key);
    const auto* A=IsValid(C)?C->GetOwner():nullptr;
    const FString Path=(Inside?TEXT("/Game/CalicheAccess/"):TEXT("/Game/CalicheHomes/"))+Name+TEXT(".")+Name;
    auto Reject=[&](const TCHAR* Reason){Why=Name+TEXT(" ")+Reason;return false;};
    if(!IsValid(A)||!IsValid(A->GetLevel())||A->GetWorld()!=W->GetWorld()||(Level&&A->GetLevel()!=Level)
       ||A->GetRootComponent()!=C||C->GetAttachParent()||!C->GetAttachChildren().IsEmpty()
       ||A->Tags.Num()!=1||!A->ActorHasTag(Key)||!C->IsRegistered()||Seen.Contains(C)
       ||!IsValid(C->GetStaticMesh())||C->GetStaticMesh()->GetPathName()!=Path)return Reject(TEXT("owner/asset"));
    const TInlineComponentArray<UMeshComponent*> Models(A);
    if(Models.Num()!=1||Models[0]!=C||!C->GetVisibleFlag()||C->bHiddenInGame
       ||C->BodyInstance.GetCollisionEnabled(false)!=ECollisionEnabled::QueryOnly
       ||C->GetCollisionResponseToChannel(ECC_GameTraceChannel1)!=ECR_Ignore
       ||C->GetCollisionResponseToChannel(ECC_Visibility)!=ECR_Block)return Reject(TEXT("model/query"));
    const FTransform& T=C->GetComponentTransform();
    if(T.ContainsNaN()||!T.GetRotation().Equals(FQuat::Identity,1.e-6)||!T.GetScale3D().Equals(FVector::OneVector,1.e-6)
       ||!HomePoseY(Base,T.GetLocation(),Slide,Slot==0))return Reject(TEXT("inconsistent group transform"));
    Candidate.Parts[H][Slot++]=C;
    Level=A->GetLevel();Seen.Add(C);
   }
   Candidate.DeltaCm[H]=FVector2D(0.,Slide);
  }
  Out=Candidate;
  return true;
 }

 bool HomeGrade(const FVector (&Roots)[4],const FHomeFrame& Frame,FString& Why)
 {
  // Compare the same points on both footprints. Preserve the existing seat
  // and step height, including the shoulder on the west side of the road.
  for(int32 H=0;H<4;++H)
  {
   const double DZ=Frame.DeltaCm[H].Y*.01;
   if(DZ==0.)continue;
   const double HX=H==1?3.75:4.5,HZ=H==1?4.5:5.;
   const double DoorZ=H==1?2.9:H==2?-3.4:3.4;
   const double Face=H==3?HX:-HX;
   auto Test=[&](double LX,double LZ)
   {
    const double X=Roots[H].X-8000.+LX,Z=Roots[H].Z+LZ;
    const double A=S47RoadTerrain::SurfaceY(X,Z),B=S47RoadTerrain::SurfaceY(X,Z+DZ);
    return FMath::IsFinite(A)&&FMath::IsFinite(B)&&FMath::Abs(B-A)<=.01;
   };
   for(double X:{-HX,0.,HX})for(double Z:{-HZ,0.,HZ})
    if(!Test(X,Z)){Why=TEXT("house footprint grade");return false;}
   for(double D:{0.,.45,.9})for(double V:{-.65,0.,.65})
    if(!Test(Face+(H==3?D:-D),DoorZ+V)){Why=TEXT("house threshold grade");return false;}
  }
  return true;
 }

 struct FHomePools
 {
  struct FSource {FVector P;float Width;FLinearColor Color;};
  int32 Set=INDEX_NONE;
  FSource Original[3];
  bool Stage(AS47Web* W)
  {
   Set=W->FloodSet(TEXT("town"));
   const FVector Expected[]={{8023.5,8.814197,2131.2},{8024.5,10.31875,2186.6},{8024.,10.307766,2159.4}};
   for(int32 I=0;I<3;++I)
   {
    FSource& S=Original[I];
    if(!W->FloodPool(Set,14+I,S.P,S.Width,S.Color)||S.P.ContainsNaN()
       ||!S.P.Equals(Expected[I],.00025)||!FMath::IsFinite(S.Width)||!FMath::IsFinite(S.Color.R)||!FMath::IsFinite(S.Color.G)||!FMath::IsFinite(S.Color.B)||!FMath::IsFinite(S.Color.A))return false;
   }
   return true;
  }
  void Apply(AS47Web* W,const FHomeFrame& Frame) const
  {
   constexpr int32 House[]={0,2,1};
   for(int32 I=0;I<3;++I)
   {
    const FSource& S=Original[I];
    const double DY=Frame.DeltaCm[House[I]].Y;
    if(DY!=0.)W->SetFloodPool(Set,14+I,S.P+FVector(0,0,DY*.01),S.Width,S.Color,false);
   }
   W->FlushFlood(Set);
  }
 };

 // The south town marker is a separate live field anchor. Match it in this
 // level before accepting either the new visual origin or the two post boxes.
 bool SouthPose(const UStaticMeshComponent* Sign,const UStaticMesh* Mesh,FVector& At)
 {
  const FTransform T=Sign->GetComponentTransform();
  const auto* Owner=Sign->GetOwner();
  const auto* L=IsValid(Owner)?Owner->GetLevel():nullptr;
  if(!IsValid(L)||!Sign->IsRegistered()||Sign->GetStaticMesh()!=Mesh||T.ContainsNaN()
     ||!T.GetRotation().Equals(FQuat::Identity,1.e-5)||!T.GetScale3D().Equals(FVector::OneVector,1.e-5))return false;
  const FVector End=S47Three::ToThree(T.GetLocation());
  if(End.Equals(At,1.e-6))return true; // Old maps can predate live field anchors.
  const double DX=End.X-At.X;
  if(DX<0.||DX>.250001||FMath::Abs(End.Z-At.Z)>1.e-6)return false;
  for(double X:{7.2,8.6,10.})
  {
   const double Rise=S47RoadTerrain::SurfaceY(X+DX,At.Z)-S47RoadTerrain::SurfaceY(X,At.Z);
   if(!FMath::IsFinite(Rise)||FMath::Abs(End.Y-At.Y-Rise)>.005)return false;
  }
  int32 Found=0;
  for(const AActor* A:L->Actors)
  {
   if(!IsValid(A)||!A->ActorHasTag(TEXT("S47Anchor.town.lure.caliche_edge")))continue;
   if(++Found!=1||A->GetClass()!=ATargetPoint::StaticClass()||A->GetLevel()!=L||A->GetAttachParentActor()
      ||!A->ActorHasTag(TEXT("S47Anchor.Group.roadside"))||A->Tags.Num()!=2||A->IsEditorOnly()
      ||!A->GetRootComponent()||!A->GetRootComponent()->IsRegistered()
      ||!A->GetActorLocation().Equals(T.GetLocation(),.01))return false;
  }
  if(Found!=1)return false;
  At=End;
  return true;
 }
 void Retire(UStaticMeshComponent* C){C->SetVisibility(false,false);C->SetHiddenInGame(true,false);C->SetCastShadow(false);C->SetCollisionEnabled(ECollisionEnabled::NoCollision);}
 struct FExpectedPatch{int32 Geo,Node,Mat,Before,After;};
 constexpr FExpectedPatch ExpectedPatches[]={{999,1448,638,1404,1356},{1000,1449,641,132,108},{1001,1450,642,8,4},{1002,1451,639,332,140},{1003,1452,643,48,0},{1005,1454,645,120,0},{1006,1455,646,154,106},{1013,1462,652,120,0}};
 constexpr int32 ProtectedNodes[]={1436,1437,1438,1439,1440,1441,1442,1443,1444,1445,1446,1447,1534,1535,1536,1537,1538,1539,1546,1547,1551,1552,1553,1554,1563,1594,1595,1596};
}

// Preserve intentional vertical dressing on the original footprint. A horizontal
// edit requires a complete group and matching terrain, steps and gameplay.
bool FS47CalicheHomes::HasPlanEdit(const AS47Web* W,const FString& Id,const FVector& Root)
{
 if(!W||!W->TownLevel)return false;
 const FVector Base=S47Three::ToUE(Root);
 for(const TCHAR* Role:{TEXT("Shell"),TEXT("Roof"),TEXT("Fixtures"),TEXT("Interior")})
 {
  const bool Inside=FCString::Strcmp(Role,TEXT("Interior"))==0;
  const FString Name=FString::Printf(TEXT("SM_%s_%s_%s"),Inside?TEXT("Access"):TEXT("Homes"),*Id,Role);
  const auto* C=W->TownLevel->PeekPart(FS47TownLevel::RemodelKey(Inside?TEXT("access"):TEXT("homes"),Name));
  if(!C)continue;
  const auto& T=C->GetComponentTransform();
  if(T.ContainsNaN()||FVector::Dist2D(T.GetLocation(),Base)>1.e-6||
     !T.GetRotation().Equals(FQuat::Identity,1.e-6)||!T.GetScale3D().Equals(FVector::OneVector,1.e-6))return true;
 }
 return false;
}

TSharedPtr<FS47CalicheHomes> FS47CalicheHomes::Build(AS47Web* W,bool bTownReady)
{
 if(!W||FParse::Param(FCommandLine::Get(),TEXT("S47CalicheHomesOff"))||FParse::Param(FCommandLine::Get(),TEXT("S47PropsOff")))return {};
 auto Reject=[](const FString& Why){UE_LOG(LogS47CalicheHomes,Warning,TEXT("S47: Caliche homes rejected: %s; original homes, signs and road colliders retained"),*Why);};
 if(!bTownReady){Reject(TEXT("complete TB2 predecessor required"));return {};}
 const auto A=Json(TEXT("CalicheHomes/assembly.json"));const auto P=Obj(A,TEXT("parts")),C=Obj(A,TEXT("meshes")),S=Obj(A,TEXT("signs"));
 if(!A){UE_LOG(LogS47CalicheHomes,Display,TEXT("S47: Caliche homes inactive: no verified assembly; original homes and signs retained"));return {};}
 if(Int(A,TEXT("version"))!=1||Str(A,TEXT("source_revision"))!=TEXT("caliche-homes-20261029-v1")||Str(A,TEXT("status"))!=TEXT("STAGED_NATIVE_VERIFIED_RUNTIME_UNVERIFIED")||Int(A,TEXT("required_town_native_parts"))!=28||Int(A,TEXT("removed_house_total"))!=528||Int(A,TEXT("removed_sign_total"))!=76||!P||P->Values.Num()!=12||!C||C->Values.Num()!=8||!S||S->Values.Num()!=2){Reject(TEXT("independent 12/8/2 contract"));return {};}
 if(Str(A,TEXT("manifest_sha256"))!=TEXT("69fcf95db3adf8eff76274f59b03f94e662936a147f1ee7389630c1a8a0925c9")||!Fingerprint(TEXT("WebData/manifest.json"),Str(A,TEXT("manifest_sha1")))||!Fingerprint(TEXT("TownBuildings/town-patches.json"),Str(A,TEXT("town_patches_sha1")))){Reject(TEXT("original scene / composed TB2 fingerprint"));return {};}
 const int32 Parent=W->Handle(TEXT("world.town.group"));const auto* ParentNode=W->Node(Parent);
 if(Parent!=1431||W->Handle(TEXT("world.town.st"))!=1432||!ParentNode||!ParentNode->Comp.IsValid()||!W->WorldThree(Parent).Equals(FVector(8000,0,0),.00001)){Reject(TEXT("town parent"));return {};}
 auto F=MakeShared<FS47CalicheHomes>();F->Web=W;
 struct FReady{FString Name;UStaticMesh* Mesh=nullptr;FVector At;TArray<UMaterialInterface*> Materials;UStaticMeshComponent* Comp=nullptr;};
 struct FCut{int32 Node;UStaticMeshComponent* Comp;UStaticMesh* Mesh;TArray<UMaterialInterface*> Materials;};
 TArray<FReady> Ready;TArray<FCut> Cuts;
 const FVector Roots[]={FVector(8028.5,7.314197063446045,2133),FVector(8028.25,8.003066062927246,2156.5),FVector(8029.5,8.81874942779541,2185),FVector(7976.5,11.268553733825684,2241)};
 for(int32 H=0;H<4;++H)for(const TCHAR* Role:{TEXT("Shell"),TEXT("Roof"),TEXT("Fixtures")})
 {
  const FString Name=FString::Printf(TEXT("SM_Homes_H%02d_%s"),H+1,Role),Path=TEXT("/Game/CalicheHomes/")+Name+TEXT(".")+Name;const auto R=Obj(P,*Name);FVector At;
  auto* M=LoadObject<UStaticMesh>(nullptr,*Path);
  if(!R||Str(R,TEXT("asset"))!=Path||Str(R,TEXT("parent_handle"))!=TEXT("world.town.group")||!Vector(R,TEXT("site_world_three_m"),At)||!At.Equals(Roots[H],.00001)||!Mesh(M,R,3,true)){Reject(Name+TEXT(" native/material/LOD/pivot"));return {};}
  Ready.Add({Name,M,At,{},{}});
 }
 for(const auto& E:ExpectedPatches)
 {
  const FString Name=FString::Printf(TEXT("g%d"),E.Geo);const auto R=Obj(C,*Name);const auto* N=W->Node(E.Node);auto* Comp=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
  if(!R||Int(R,TEXT("node"))!=E.Node||Int(R,TEXT("geo"))!=E.Geo||Int(R,TEXT("parent"))!=1432||Int(R,TEXT("result_tris"))!=E.After||!EqualInts(Arr(R,TEXT("accepted_previous_tris")),{E.Before})||!EqualInts(Arr(R,TEXT("source_material_ids")),{E.Mat})||!N||N->Geo!=E.Geo||N->Parent!=1432||N->Mats!=TArray<int32>{E.Mat}||!Comp||Triangles(Comp->GetStaticMesh())!=E.Before||Comp->GetNumMaterials()!=1||!Comp->GetMaterial(0)){Reject(Name+TEXT(" exact composed predecessor"));return {};}
  if(E.After==0)
  {
   if(!Flag(R,TEXT("hidden"),true)||!Str(R,TEXT("asset")).IsEmpty()||!EqualInts(Arr(R,TEXT("original_material_indices")),{})){Reject(Name+TEXT(" empty trim policy"));return {};}
   F->Retired.Add(E.Node);continue;
  }
  const FString Path=TEXT("/Game/CalicheHomes/Trim/")+Name+TEXT(".")+Name;auto* M=LoadObject<UStaticMesh>(nullptr,*Path);
  const auto* Mats=Arr(R,TEXT("materials"));FString MatName;
  if(!Flag(R,TEXT("hidden"),false)||Str(R,TEXT("asset"))!=Path||!EqualInts(Arr(R,TEXT("original_material_indices")),{0})||!Mats||Mats->Num()!=1||!(*Mats)[0]->TryGetString(MatName)||MatName!=TEXT("M_Homes_Trim_")+Name+TEXT("_slot0")||!Mesh(M,R,1,false)||Triangles(M)!=E.After){Reject(Name+TEXT(" exact trim asset/slot"));return {};}
  Cuts.Add({E.Node,Comp,M,{Comp->GetMaterial(0)}});
 }
 double SouthSlide=0.;
 bool RejectSouth=false,RejectNorth=false;
 for(int32 K=0;K<2;++K)
 {
  const FString Label=K==0?TEXT("North"):TEXT("South"),Name=TEXT("SM_Homes_Sign")+Label,Path=TEXT("/Game/CalicheHomes/")+Name+TEXT(".")+Name;
  const auto R=Obj(S,*Name);auto* M=LoadObject<UStaticMesh>(nullptr,*Path);FVector At;const auto* Ground=Arr(R,TEXT("ground_samples"));const auto* Mats=Arr(R,TEXT("materials"));
  const double X=K==0?-8.6:8.6,Z=K==0?1895.:2315.;
  if(!R||Str(R,TEXT("asset"))!=Path||Str(R,TEXT("parent_handle"))!=TEXT("world.town.group")||!Vector(R,TEXT("site_world_three_m"),At)||FMath::Abs(At.X-(8000+X))>.00001||FMath::Abs(At.Z-Z)>.00001||!EqualInts(Arr(R,TEXT("source_nodes")),{1448,1449,1450})||!EqualInts(Arr(R,TEXT("source_material_ids")),{638,641,642})||!EqualInts(Arr(R,TEXT("original_material_indices")),{0,0,0})||!Ground||Ground->Num()!=3||!Mats||Mats->Num()!=3||!Mesh(M,R,1,false)||Triangles(M)!=38){Reject(Name+TEXT(" source/three-slot/geometry"));return {};}
  for(int32 G=0;G<3;++G)
  {
   const auto Sample=(*Ground)[G]->AsObject();double SX=0,SY=0,SZ=0;const double DX=G==0?0:G==1?-1.4:1.4;
   if(!Sample||!Sample->TryGetNumberField(TEXT("x"),SX)||!Sample->TryGetNumberField(TEXT("y"),SY)||!Sample->TryGetNumberField(TEXT("z"),SZ)||!FMath::IsFinite(SX)||!FMath::IsFinite(SY)||!FMath::IsFinite(SZ)||FMath::Abs(SX-(X+DX))>.00001||FMath::Abs(SZ-Z)>.00001||FMath::Abs(S47RoadTerrain::SurfaceY(SX,SZ)-SY)>.002||(G==0&&FMath::Abs(At.Y-SY)>.00001)){Reject(Name+TEXT(" actual terrain contacts"));return {};}
  }
  TArray<UMaterialInterface*> Source;
  for(int32 Slot=0;Slot<3;++Slot)
  {
   FString NameSlot;const auto* N=W->Node(1448+Slot);auto* Comp=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
   if(!(*Mats)[Slot]->TryGetString(NameSlot)||NameSlot!=TEXT("M_Homes_Sign")+Label+FString::Printf(TEXT("_slot%d"),Slot)||!Comp||Comp->GetNumMaterials()!=1||!Comp->GetMaterial(0)){Reject(Name+TEXT(" original material slot0"));return {};}
   Source.Add(Comp->GetMaterial(0));
  }
  // The upper, baked shoulder covers the old desert surface here. Keep the
  // authored vertical offset only when both post bottoms meet the surveyed
  // shoulder. This never moves the actor or its paired XY collision rectangles.
  if(K==0&&W->TownLevel)
  {
   const auto* Sign=W->TownLevel->PeekPart(FS47TownLevel::RemodelKey(TEXT("homes"),Name));
   if(IsValid(Sign))
   {
    const FTransform Pose=Sign->GetComponentTransform();
    const FVector NorthPoint=Pose.GetLocation();
    const FVector Original=S47Three::ToUE(At);
    if(!NorthPoint.Equals(Original,.001))
    {
     const double West=NorthPoint.Z+.813784-301.8584,East=NorthPoint.Z-.831528-298.8960;
     if(HasGradedLayer(W->GetWorld())&&Sign->GetStaticMesh()==M&&Sign->IsRegistered()&&!Pose.ContainsNaN()
        &&Pose.GetRotation().Equals(FQuat::Identity,1.e-5)&&Pose.GetScale3D().Equals(FVector::OneVector,1.e-5)
        &&FVector::Dist2D(NorthPoint,Original)<.001&&West>=-2.5&&West<=0.&&East>=-2.5&&East<=0.)
     {
      At.Y=NorthPoint.Z*.01;
      UE_LOG(LogS47CalicheHomes,Display,TEXT("S47 north sign authored Z=%.4f cm west=%.4f east=%.4f cm"),NorthPoint.Z,West,East);
     }
     else
     {
      RejectNorth=true;
      UE_LOG(LogS47CalicheHomes,Error,TEXT("S47: invalid north sign placement. Keeping original, restore horizontal position and seat both feet on the upper shoulder"));
     }
    }
   }
  }
  if(K==1&&W->TownLevel)
  {
   const auto* Sign=W->TownLevel->PeekPart(FS47TownLevel::RemodelKey(TEXT("homes"),Name));
   if(IsValid(Sign))
   {
    if(!SouthPose(Sign,M,At))
    {
     UE_LOG(LogS47CalicheHomes,Error,TEXT("S47: invalid south sign pose, using the original sign and paired post locations. Move it with caliche_edge along world X (0..25 cm), retaining ground contact"));
     // The invalid actor stays masked. Keep every other native binding intact.
     RejectSouth=true;
    }
    SouthSlide=At.X-(8000+X);
   }
  }
  Ready.Add({Name,M,At,Source,{}});
 }
 // Kontroller alle beskyttede originaler, også levende paneler og proxyer.
 // Lagre bare identiteter. Story kan lovlig endre synlighet, transform og
 // materialparametere etter denne kildebevarende utskiftingen.
 const auto* Protected=Arr(A,TEXT("protected_nodes"));const auto* Handles=Arr(A,TEXT("protected_handles"));
 if(!Protected||!Handles||Protected->Num()<UE_ARRAY_COUNT(ProtectedNodes)||Handles->Num()!=10){Reject(TEXT("protected identity contract"));return {};}
 TSet<int32> Seen;
 for(const auto& V:*Protected)
 {
  const auto R=V->AsObject();const int32 I=Int(R,TEXT("i"));const auto* N=W->Node(I);
  const auto* Materials=Arr(R,TEXT("mats"));
  if(!N||Seen.Contains(I)||!N->Comp.IsValid()||N->Parent!=Int(R,TEXT("p"))||N->Geo!=Int(R,TEXT("geo"))||(Materials?!EqualInts(Materials,N->Mats):!N->Mats.IsEmpty())){Reject(TEXT("protected node identity"));return {};}
  Seen.Add(I);auto* Comp=Cast<UStaticMeshComponent>(N->Comp.Get());F->Protected.Add({I,N->Parent,N->Geo,N->Mats,N->Comp,Comp?Comp->GetStaticMesh():nullptr});
 }
 for(int32 I:ProtectedNodes)if(!Seen.Contains(I)){Reject(TEXT("protected node missing"));return {};}
 for(const auto& V:*Handles){FString Name;if(!V->TryGetString(Name)||!Seen.Contains(W->Handle(Name))){Reject(TEXT("live proxy/person handle"));return {};}}
 // g1007 er det opprinnelige mørke H02-vinduet, utenfor kuttet på 528 triangler.
 const auto* Glass=W->Node(1456);auto* GlassComp=Glass?Cast<UStaticMeshComponent>(Glass->Comp.Get()):nullptr;
 if(!Glass||Glass->Geo!=1007||Glass->Parent!=1432||Glass->Mats!=TArray<int32>{647}||!GlassComp||Triangles(GlassComp->GetStaticMesh())!=2){Reject(TEXT("retained H02 dark glass"));return {};}
 F->Protected.Add({1456,Glass->Parent,Glass->Geo,Glass->Mats,Glass->Comp,GlassComp->GetStaticMesh()});
 const auto Road=Obj(Obj(W->DriveData(),TEXT("legs")),TEXT("road"));const auto* Obstacles=Arr(Road,TEXT("obstacles"));const auto* MoveRows=Arr(A,TEXT("collider_moves"));
 const auto& Walk=W->CollidersMutable(TEXT("road"));
 if(!Road||!Obstacles||!MoveRows||MoveRows->Num()!=4){Reject(TEXT("paired road/drive collider data"));return {};}
 FA NewObstacles=*Obstacles;TSet<int32> SeenWalk,SeenDrive;
 for(int32 I=0;I<4;++I)
 {
  const auto R=(*MoveRows)[I]->AsObject();TArray<double> Old,At;
  if(!Numbers(Arr(R,TEXT("old")),4,Old)||!Numbers(Arr(R,TEXT("new")),4,At)){Reject(TEXT("collider array"));return {};}
  const double CX=I<2?7990.+(I%2)*2.8:8007.2+(I%2)*2.8,OldZ=I<2?1880:2335,NewZ=I<2?1895:2315;
  const double ExpectedOld[]={CX-.15,CX+.15,OldZ-.15,OldZ+.15},ExpectedNew[]={CX-.15,CX+.15,NewZ-.15,NewZ+.15};
  FMovedCollider Move;int32 WalkMatches=0,DriveMatches=0;
  for(int32 J=0;J<4;++J){if(FMath::Abs(Old[J]-ExpectedOld[J])>1e-6||FMath::Abs(At[J]-ExpectedNew[J])>1e-6){Reject(TEXT("exact sign post bounds"));return {};}Move.Old[J]=Old[J];Move.At[J]=At[J];}
  // Validate the immutable source above, then apply one offset to walking and driving.
  if(I>=2){Move.At[0]+=SouthSlide;Move.At[1]+=SouthSlide;}
  for(int32 J=0;J<Walk.Num();++J)if(RectEquals(Walk[J],Move.Old)&&Walk[J].bEnabled){Move.Walk=J;++WalkMatches;}
  for(int32 J=0;J<Obstacles->Num();++J)if(RectJson((*Obstacles)[J],Move.Old)){Move.Drive=J;++DriveMatches;}
  if(WalkMatches!=1||DriveMatches!=1||SeenWalk.Contains(Move.Walk)||SeenDrive.Contains(Move.Drive)){Reject(TEXT("unique paired post colliders"));return {};}
  SeenWalk.Add(Move.Walk);SeenDrive.Add(Move.Drive);F->Moves.Add(Move);
  FA NewBox;for(double Value:Move.At)NewBox.Add(MakeShared<FJsonValueNumber>(Value));NewObstacles[Move.Drive]=MakeShared<FJsonValueArray>(NewBox);
 }
 S47HomeSteps::FPrepared Steps;
 S47Home721::FPlan Attachments;
 FHomeFrame Frame;
 FHomePools Pools;
 TArray<FHomeWalkMove> HomeMoves;
 FString Failure;
 bool MovedGroup=false;
 for(int32 H=0;H<4;++H)
  MovedGroup|=HasPlanEdit(W,FString::Printf(TEXT("H%02d"),H+1),Roots[H]);
 if(MovedGroup)
 {
  const FCut* Trim=Cuts.FindByPredicate([](const FCut& C){return C.Node==1455;});
  if(!HasGradedLayer(W->GetWorld())||!Trim||Trim->Materials.Num()!=1
     ||!ReadHomeFrame(W,Roots,Frame,Failure)||!HomeGrade(Roots,Frame,Failure)
     ||!PlanHomeBlockers(Walk,NewObstacles,Frame.DeltaCm,HomeMoves,Failure)
     ||!S47HomeSteps::Prepare(W,Trim->Comp,Trim->Mesh,Trim->Materials[0],Frame.DeltaCm,Steps,Failure))
  {
   UE_LOG(LogS47CalicheHomes,Error,TEXT("S47 home placement rejected before activation: %s"),*Failure);
   return {};
  }
  if(!Pools.Stage(W)||!Attachments.Stage(W,Frame.DeltaCm))
  {
   UE_LOG(LogS47CalicheHomes,Error,TEXT("S47 home placement rejected attachments"));
   return {};
  }
  for(int32 H=0;H<4;++H)
  {
   const FVector Offset(0.,0.,Frame.DeltaCm[H].Y*.01);
   if(Offset.IsZero())continue;
   const FString Id=FString::Printf(TEXT("H%02d"),H+1);
   F->Offsets.Add(Id,Offset);
   for(int32 K=0;K<3;++K)
   {
    FReady& Part=Ready[3*H+K];
    if(Part.Mesh!=Frame.Parts[H][K]->GetStaticMesh()
       ||!Part.Name.StartsWith(TEXT("SM_Homes_")+Id+TEXT("_"))||!Part.At.Equals(Roots[H],1.e-7))
    {
     UE_LOG(LogS47CalicheHomes,Error,TEXT("S47 home placement actor order mismatch at %s"),*Id);
     return {};
    }
    Part.At+=Offset;
   }
  }
 }
 // Klargjør uregistrerte komponenter etter samlet asset-/kilde-/kollisjonskontroll.
 // Ingen original tegneflate eller kollisjon endres før alle er klargjort.
 for(auto& R:Ready)
 {
  R.Comp=NewObject<UStaticMeshComponent>(W);if(!R.Comp){for(auto& Q:Ready)if(Q.Comp)Q.Comp->DestroyComponent();Reject(TEXT("component preparation"));return {};}
  R.Comp->SetupAttachment(W->Node(Parent)->Comp.Get());R.Comp->SetMobility(EComponentMobility::Movable);R.Comp->SetStaticMesh(R.Mesh);
  for(int32 Slot=0;Slot<R.Materials.Num();++Slot)R.Comp->SetMaterial(Slot,R.Materials[Slot]);
  R.Comp->SetCollisionEnabled(ECollisionEnabled::QueryOnly);R.Comp->SetCollisionResponseToAllChannels(ECR_Ignore);R.Comp->SetCollisionResponseToChannel(ECC_Visibility,ECR_Block);R.Comp->SetCastShadow(true);R.Comp->SetVisibleInRayTracing(true);
 }
 if(Steps.Prepared)
 {
  const bool Moved=Attachments.Apply();
  if(!Moved||!S47HomeSteps::Commit(W,Steps,Failure))
  {
   if(Moved)Attachments.Restore();
   for(auto& Q:Ready)Q.Comp->DestroyComponent();
   UE_LOG(LogS47CalicheHomes,Error,TEXT("S47 home placement activation rejected: moved=%d %s"),Moved,*Failure);
   return {};
  }
  UE_LOG(LogS47CalicheHomes,Display,TEXT("S47 Caliche home offsets (cm) H01=%.4f H02=%.4f H03=%.4f H04=%.4f"),
    Frame.DeltaCm[0].Y,Frame.DeltaCm[1].Y,Frame.DeltaCm[2].Y,Frame.DeltaCm[3].Y);
  Pools.Apply(W,Frame);
  for(const auto& M:HomeMoves)
  {
   auto& R=W->CollidersMutable(TEXT("road"))[M.Walk];
   R.MinX=M.At[0];R.MaxX=M.At[1];R.MinZ=M.At[2];R.MaxZ=M.At[3];
  }
 }
 // Aktiver ett samlet sett før US47World::Init/EnsureLegs. Kopien av
 // kjørehindringene får dermed de fire stolpene på deres nye plass.
 int32 Bound=0;
 for(auto& R:Ready)
 {
  // Claim only after all checks and staging succeed. H05-H07 reuse assets but belong to CalicheAccess.
  const FName Key=FS47TownLevel::RemodelKey(TEXT("homes"),R.Name);
  const FTransform Plan(FQuat::Identity,S47Three::ToUE(R.At));
  const auto Prop=R.Name.StartsWith(TEXT("SM_Homes_Sign"))?FS47TownLevel::EProp::Sign:FS47TownLevel::EProp::Home;
  const bool Skip=(RejectSouth&&R.Name==TEXT("SM_Homes_SignSouth"))||(RejectNorth&&R.Name==TEXT("SM_Homes_SignNorth"));
  auto* Baked=W->TownLevel&&!Skip?W->TownLevel->Claim(Key,&Plan,R.Mesh,Prop):nullptr;
  if(Baked)
  {
   // Only the unregistered fallback belongs to Web. Keep authored materials and transforms.
   R.Comp->DestroyComponent();R.Comp=Baked;++Bound;
  }
  else
  {
   R.Comp->ComponentTags.AddUnique(Key);
   R.Comp->RegisterComponent();R.Comp->SetWorldLocation(Plan.GetLocation());R.Comp->SetWorldRotation(FRotator::ZeroRotator);
  }
  const int32 I=W->AdoptNode(R.Comp,Parent,TEXT("caliche-homes:")+R.Name);F->Installed.Add({I,Triangles(R.Mesh),R.Comp,R.Mesh});
  if(R.Name.StartsWith(TEXT("SM_Homes_Sign")))++F->SignParts;else ++F->HouseParts;
 }
 UE_LOG(LogS47CalicheHomes,Display,TEXT("S47 Town: Caliche homes bound %d/%d"),Bound,Ready.Num());
 for(const auto& Cut:Cuts)
 {
  if(Steps.Committed&&Cut.Node==1455)
  {
   F->Installed.Add({Cut.Node,58,Cut.Comp,Steps.Rest.Get()});
   ++F->PatchParts;
   continue;
  }
  Cut.Comp->SetStaticMesh(Cut.Mesh);for(int32 I=0;I<Cut.Materials.Num();++I)Cut.Comp->SetMaterial(I,Cut.Materials[I]);
  F->Installed.Add({Cut.Node,Triangles(Cut.Mesh),Cut.Comp,Cut.Mesh});++F->PatchParts;
 }
 for(int32 I:F->Retired)if(const auto* N=W->Node(I))if(auto* Comp=Cast<UStaticMeshComponent>(N->Comp.Get()))Retire(Comp);
 auto& MutableWalk=W->CollidersMutable(TEXT("road"));
 for(const auto& Move:F->Moves){auto& R=MutableWalk[Move.Walk];R.MinX=Move.At[0];R.MaxX=Move.At[1];R.MinZ=Move.At[2];R.MaxZ=Move.At[3];}
 Road->SetArrayField(TEXT("obstacles"),NewObstacles);
 if(!FMath::IsNearlyZero(SouthSlide,1.e-6))
  UE_LOG(LogS47CalicheHomes,Display,TEXT("S47 south sign moved by %.5f m, paired posts x=%.5f / %.5f"),SouthSlide,F->Moves[2].At[0]+.15,F->Moves[3].At[0]+.15);
 F->Update();UE_LOG(LogS47CalicheHomes,Display,TEXT("S47: Caliche homes ready: 4 houses / 12 native parts, 528 house triangles replaced, 4 stoops + H02 glass retained; 2 original signs at z1895/2315, 4 paired road/drive colliders moved"));return F;
}

void FS47CalicheHomes::Update()
{
 if(auto* W=Web.Get())for(int32 I:Retired)if(const auto* N=W->Node(I))if(auto* C=Cast<UStaticMeshComponent>(N->Comp.Get()))Retire(C);
}

bool FS47CalicheHomes::Audit(TArray<FString>& Lines) const
{
 auto* W=Web.Get();bool Ok=W&&HouseParts==12&&SignParts==2&&PatchParts==5&&Installed.Num()==19&&Retired.Num()==3&&Moves.Num()==4;
 if(!Offsets.IsEmpty())
 {
  FString Reason;
  if(!S47HomeSteps::Audit(W,Reason))
  {
   UE_LOG(LogS47CalicheHomes,Error,TEXT("S47 home placement audit rejected: %s"),*Reason);
   Ok=false;
  }
 }
 for(const auto& R:Installed)
 {
  const auto* N=W?W->Node(R.Node):nullptr;auto* C=R.Comp.Get();
  Ok&=N&&C&&N->Comp.Get()==C&&((C->GetStaticMesh()==R.Mesh.Get()&&Triangles(C->GetStaticMesh())==R.Tris)||S47StationPhone::IsVerifiedRemainder(W,C,R.Mesh.Get()));
 }
 for(const auto& R:Protected)
 {
  const auto* N=W?W->Node(R.Node):nullptr;auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;
  Ok&=N&&N->Comp==R.Comp&&N->Parent==R.Parent&&N->Geo==R.Geo&&N->Mats==R.Mats&&(!R.Mesh.IsValid()||(C&&C->GetStaticMesh()==R.Mesh.Get()));
 }
 for(int32 I:Retired){const auto* N=W?W->Node(I):nullptr;auto* C=N?Cast<UStaticMeshComponent>(N->Comp.Get()):nullptr;Ok&=C&&!C->IsVisible()&&C->bHiddenInGame&&C->GetCollisionEnabled()==ECollisionEnabled::NoCollision;}
 if(W)
 {
  const auto& Walk=W->CollidersMutable(TEXT("road"));const auto* Obstacles=Arr(Obj(Obj(W->DriveData(),TEXT("legs")),TEXT("road")),TEXT("obstacles"));
  for(const auto& Move:Moves)Ok&=Walk.IsValidIndex(Move.Walk)&&Walk[Move.Walk].bEnabled&&RectEquals(Walk[Move.Walk],Move.At)&&Obstacles&&Obstacles->IsValidIndex(Move.Drive)&&RectJson((*Obstacles)[Move.Drive],Move.At);
 }
 Lines.Add(FString::Printf(TEXT("Caliche homes %s houses=%d/12 signs=%d/2 trims=%d/5 retired=%d/3 protected=%d paired-posts=%d/4"),Ok?TEXT("PASS"):TEXT("FAIL"),HouseParts,SignParts,PatchParts,Retired.Num(),Protected.Num(),Moves.Num()));return Ok;
}
