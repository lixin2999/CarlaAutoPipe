// Copyright CarlaAutoPipe Team. All Rights Reserved.
#include "VehiclePhysicsBuilder.h"

#include "CarlaAssetImporter.h"
#include "AssetRegistryModule.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/BodySetup.h"
#include "PhysicsEngine/BodyInstance.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "PhysicsEngine/ConvexElem.h"
#include "PhysicsEngine/SphereElem.h"
#include "UObject/Package.h"
#include "UObject/UnrealType.h"

namespace
{
	const TCHAR* WheelBones4[] = { TEXT("FL_Wheel"), TEXT("FR_Wheel"), TEXT("RL_Wheel"), TEXT("RR_Wheel") };
	const TCHAR* WheelBones2[] = { TEXT("FL_Wheel"), TEXT("RL_Wheel") };

	USkeletalBodySetup* NewBodySetup(UPhysicsAsset* Phys, const FName Name)
	{
		USkeletalBodySetup* Body = NewObject<USkeletalBodySetup>(Phys, Name);
		return Body;
	}

	/** 反射获取 BodySetup 上的 FBodyInstance（4.26 属性名可能为 BodyInstance/DefaultInstance）。 */
	FBodyInstance* GetBodyInstance(UBodySetup* Setup)
	{
		const TCHAR* PropNames[] = { TEXT("BodyInstance"), TEXT("DefaultInstance") };
		for (const TCHAR* PropName : PropNames)
		{
			FStructProperty* Prop = CastField<FStructProperty>(
				Setup->GetClass()->FindPropertyByName(PropName));
			if (Prop && Prop->Struct &&
				Prop->Struct->GetName() == TEXT("BodyInstance"))
			{
				return reinterpret_cast<FBodyInstance*>(
					Prop->ContainerPtrToValuePtr<void>(Setup));
			}
		}
		return nullptr;
	}
}

UPhysicsAsset* UCarlaVehiclePhysicsBuilder::Build(USkeletalMesh* Mesh,
	const FCarlaVehicleManifest& Manifest)
{
	if (!Mesh || !Mesh->Skeleton)
	{
		return nullptr;
	}

	const FString ModelName = Manifest.Model.Left(1).ToUpper() + Manifest.Model.RightChop(1);
	const FString PkgPath = FString::Printf(
		TEXT("/Game/Carla/Blueprints/Vehicles/%s"), *ModelName);
	UPackage* Pkg = CreatePackage(*PkgPath);
	const FString AssetName = FString::Printf(TEXT("%s_PhysicsAsset"), *ModelName);

	UPhysicsAsset* Phys = NewObject<UPhysicsAsset>(Pkg, *AssetName, RF_Standalone);
	Phys->SkeletalBodySetups.Empty();   // 清理 UE 自动生成的默认产物（胶囊等）

	const TCHAR* const* WheelBones = (Manifest.Wheels == 2) ? WheelBones2 : WheelBones4;
	const int32 WheelBoneCount = (Manifest.Wheels == 2) ? 2 : 4;
	const FReferenceSkeleton& RefSkeleton = Mesh->RefSkeleton;

	// 2. 车身：SingleConvexHull 单凸包（Manifest.body_type 已锁死枚举）
	{
		const FBoneIndexType BaseIdx =
			(FBoneIndexType)RefSkeleton.FindBoneIndex(FName(TEXT("Vehicle_Base")));
		// ★骨骼索引缺失必须失败：INDEX_NONE 会产生未绑定骨骼的碰撞体，导致
		// “模型可见但无法驾驶/转向失效”，且后续配对校验无法感知。失败前释放
		// RF_Standalone 资产避免常驻内存（V1.4 §4.3 内存安全）。
		if (BaseIdx == INDEX_NONE)
		{
			UE_LOG(LogCarlaAssetImport, Error,
				TEXT("Vehicle_Base bone not found in ref skeleton"));
			Phys->MarkPendingKill();
			return nullptr;
		}
		USkeletalBodySetup* BodySetup = NewBodySetup(Phys, FName(TEXT("BodySetup_Vehicle_Base")));
		BodySetup->BoneName = FName(TEXT("Vehicle_Base"));

		FKConvexElem Convex;
		// 凸包顶点：以网格包围盒八角作为兜底几何（保存时 PhysX cook 会基于
		// 车身网格重算真实 SingleConvexHull；无 cook 环境下包围盒仍可碰撞）。
		const FBox Bounds = Mesh->GetBounds().GetBox();
		Convex.VertexData.Reset();
		for (int32 Corner = 0; Corner < 8; ++Corner)
		{
			Convex.VertexData.Add(FVector(
				(Corner & 1) ? Bounds.Max.X : Bounds.Min.X,
				(Corner & 2) ? Bounds.Max.Y : Bounds.Min.Y,
				(Corner & 4) ? Bounds.Max.Z : Bounds.Min.Z));
		}
		BodySetup->AggGeom.ConvexElems.Add(Convex);
		if (FBodyInstance* BI = GetBodyInstance(BodySetup))
		{
			BI->SetCollisionProfileName(TEXT("PhysicsBody"));
			BI->bSimulatePhysics = false;   // 车身由车辆组件驱动
			BI->bOverrideMass = true;
			BI->MassInKgOverride = Manifest.Physics.MassKg;
		}
		Phys->SkeletalBodySetups.Add(BodySetup);
	}

	// 3. 车轮：Sphere / Kinematic / HitEvents（半径米→厘米）
	const float WheelRadiusCM = Manifest.Physics.ShapeRadiusM * 100.0f;
	for (int32 WheelIdx = 0; WheelIdx < WheelBoneCount; ++WheelIdx)
	{
		const TCHAR* Bone = WheelBones[WheelIdx];
		const FBoneIndexType BoneIdx =
			(FBoneIndexType)RefSkeleton.FindBoneIndex(FName(Bone));
		if (BoneIdx == INDEX_NONE)   // ★同上：车轮骨骼缺失即失败，不静默 INDEX_NONE
		{
			UE_LOG(LogCarlaAssetImport, Error,
				TEXT("Wheel bone not found in ref skeleton: %s"), Bone);
			Phys->MarkPendingKill();
			return nullptr;
		}
		USkeletalBodySetup* WheelBody = NewBodySetup(Phys, FName(*FString::Printf(
			TEXT("BodySetup_%s"), Bone)));
		WheelBody->BoneName = FName(Bone);
		FKSphereElem Sphere;
		Sphere.Radius = WheelRadiusCM;
		WheelBody->AggGeom.SphereElems.Add(Sphere);
		if (FBodyInstance* BI = GetBodyInstance(WheelBody))
		{
			BI->SetCollisionProfileName(TEXT("BlockAll"));
			BI->bSimulatePhysics = false; // Kinematic：由车轮蓝图驱动
		}
		if (FBoolProperty* HitProp = CastField<FBoolProperty>(
			USkeletalBodySetup::StaticClass()->FindPropertyByName(TEXT("bGenerateHitEvents"))))
		{
			HitProp->SetPropertyValue_InContainer(WheelBody, Manifest.Physics.bGenerateHitEvents);
		}
		Phys->SkeletalBodySetups.Add(WheelBody);
	}

	// 4. 约束校验（断言：骨骼与碰撞体一一对应，避免转向失效）
	const TArray<FString> Missing = ValidateBoneCoverage(Phys, Manifest);
	if (Missing.Num() > 0)
	{
		UE_LOG(LogCarlaAssetImport, Error,
			TEXT("Physics assertion failed — bones without collision body: %s"),
			*FString::Join(Missing, TEXT(", ")));
		Phys->MarkPendingKill();   // ★失败路径释放 RF_Standalone 资产，避免进程内常驻
		return nullptr;
	}

	Phys->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(Phys);
	UE_LOG(LogCarlaAssetImport, Log, TEXT("Physics asset built: %s.%s (wheels=%d, r=%.1fcm)"),
		*PkgPath, *AssetName, Manifest.Wheels, WheelRadiusCM);
	return Phys;
}

TArray<FString> UCarlaVehiclePhysicsBuilder::ValidateBoneCoverage(
	const UPhysicsAsset* Phys, const FCarlaVehicleManifest& Manifest)
{
	TArray<FString> Missing;
	auto HasBodyFor = [Phys](const TCHAR* Bone)
	{
		const FName Target(Bone);
		for (const USkeletalBodySetup* Body : Phys->SkeletalBodySetups)
		{
			if (Body && Body->BoneName == Target)
			{
				return true;
			}
		}
		return false;
	};
	if (!HasBodyFor(TEXT("Vehicle_Base")))
	{
		Missing.Add(TEXT("Vehicle_Base"));
	}
	const int32 Count = Manifest.Wheels == 2 ? 2 : 4;
	const TCHAR* const* WheelBones = (Manifest.Wheels == 2) ? WheelBones2 : WheelBones4;
	for (int32 i = 0; i < Count; ++i)
	{
		const FString Bone(WheelBones[i]);
		if (!HasBodyFor(*Bone))
		{
			Missing.Add(Bone);
		}
	}
	return Missing;
}
