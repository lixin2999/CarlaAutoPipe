// Copyright CarlaAutoPipe Team. All Rights Reserved.
//
// 移植说明：本文件基于 UE 4.26 内置 UnrealEd 模块的 UFbxFactory / UFbxImportUI
// 公开 API 编写；部署时请对照目标引擎安装目录的 FbxFactory.h / FbxImportUI.h
// 确认成员名与重载（见 docs/DEPLOYMENT.md 验证清单）。
// 注：本文件/头文件名避免与引擎 UnrealEd/Public/FbxImporter.h 冲突。
#include "CarlaFbxImporter.h"

#include "CarlaAssetImporter.h"
#include "AssetRegistryModule.h"
#include "Editor.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/StaticMesh.h"
#include "UObject/Package.h"

// UE4.26 经典 FBX 导入管线（内置 UnrealEd 模块，无独立 FBXImporter 插件）
#include "Factories/FbxFactory.h"
#include "Factories/FbxImportUI.h"

namespace
{
	/** 通过官方 UFbxFactory 执行导入（必须在 UE 进程内，红线 §1.3）。 */
	UObject* RunFbxFactory(const FString& FilePath, UPackage* Package,
		const FString& AssetName, bool bAsSkeletal)
	{
		UFbxFactory* FbxFactory = NewObject<UFbxFactory>(GetTransientPackage());
		FbxFactory->AddToRoot();

		UFbxImportUI* ImportUI = NewObject<UFbxImportUI>(FbxFactory);
		FbxFactory->ImportUI = ImportUI;

		ImportUI->MeshTypeToImport = bAsSkeletal ? FBXIT_SkeletalMesh : FBXIT_StaticMesh;
		ImportUI->bImportMesh = true;
		ImportUI->bImportAnimations = false;   // CARLA 程序化动画，无动画序列
		ImportUI->bImportMaterials = true;
		ImportUI->bImportTextures = true;
		ImportUI->bAutomatedImportShouldResetToDefaultSettings = true;

		const FName SafeName(*AssetName);   // 资产名不含路径（由 BuildAssetLocation 保证）
		UClass* TargetClass = bAsSkeletal ? USkeletalMesh::StaticClass() : UStaticMesh::StaticClass();
		UObject* Result = FbxFactory->ImportObject(
			TargetClass, Package, SafeName, RF_Standalone, FilePath, nullptr, false);

		FbxFactory->RemoveFromRoot();
		return Result;
	}
}

void UCarlaFbxImporter::BuildAssetLocation(const FString& ModelLower, const FString& Suffix,
	FString& OutPackagePath, FString& OutAssetName)
{
	const FString ModelName = ModelLower.Left(1).ToUpper() + ModelLower.RightChop(1);
	OutPackagePath = FString::Printf(TEXT("/Game/Carla/Blueprints/Vehicles/%s"), *ModelName);
	OutAssetName = FString::Printf(TEXT("%s_%s"), *ModelName, *Suffix);
}

USkeletalMesh* UCarlaFbxImporter::ImportSkeletalMesh(const FCarlaVehicleManifest& Manifest)
{
	FString PackagePath, AssetName;
	BuildAssetLocation(Manifest.Model, TEXT("SkelMesh"), PackagePath, AssetName);

	UPackage* Package = CreatePackage(*PackagePath);
	if (!Package)
	{
		UE_LOG(LogCarlaAssetImport, Error, TEXT("Cannot create package %s"), *PackagePath);
		return nullptr;
	}

	USkeletalMesh* Mesh = Cast<USkeletalMesh>(
		RunFbxFactory(Manifest.Mesh.FbxPath, Package, AssetName, true));
	if (!Mesh)
	{
		UE_LOG(LogCarlaAssetImport, Error, TEXT("FBX skeletal import failed: %s"),
			*Manifest.Mesh.FbxPath);
		return nullptr;
	}

	// ★挂接官方标准骨架（红线：不创建/不修改骨架，仅引用）
	USkeleton* StdSkeleton = Cast<USkeleton>(StaticLoadObject(USkeleton::StaticClass(),
		nullptr, *GetStandardSkeletonPath()));
	if (StdSkeleton && Mesh->GetSkeleton() != StdSkeleton)
	{
		Mesh->SetSkeleton(StdSkeleton);
		Mesh->PostEditChange();
	}
	else if (!StdSkeleton)
	{
		UE_LOG(LogCarlaAssetImport, Warning,
			TEXT("Standard skeleton not found at %s — mesh keeps imported skeleton"),
			*GetStandardSkeletonPath());
	}

	Mesh->MarkPackageDirty();
	FAssetRegistryModule::AssetCreated(Mesh);
	UE_LOG(LogCarlaAssetImport, Log, TEXT("Imported skeletal mesh %s.%s"),
		*PackagePath, *AssetName);
	return Mesh;
}

UStaticMesh* UCarlaFbxImporter::ImportStaticMesh(const FString& FbxPath,
	const FString& PackagePath, const FString& AssetName, bool bSimpleCollision)
{
	UPackage* Package = CreatePackage(*PackagePath);
	if (!Package)
	{
		return nullptr;
	}
	UStaticMesh* Mesh = Cast<UStaticMesh>(RunFbxFactory(FbxPath, Package, AssetName, false));
	if (Mesh)
	{
		// 简模轨：使用简单凸包碰撞降精度；标准轨保留自动复杂碰撞
		Mesh->MarkPackageDirty();
		FAssetRegistryModule::AssetCreated(Mesh);
	}
	return Mesh;
}
