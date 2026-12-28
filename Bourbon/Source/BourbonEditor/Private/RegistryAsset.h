#pragma once

#include "AssetToolsModule.h"
#include "Modules/ModuleManager.h"
#include "UObject/UObjectGlobals.h"

namespace BourbonEditorRegistry
{
	inline constexpr const TCHAR* Directory = TEXT("/Game/Data/DataAssets/Registries");

	template <typename AssetType>
	AssetType* Load(const TCHAR* AssetName)
	{
		const FString AssetPath = FString::Printf(TEXT("%s/%s.%s"), Directory, AssetName, AssetName);

		return LoadObject<AssetType>(nullptr, *AssetPath, nullptr, LOAD_NoWarn);
	}

	template <typename AssetType>
	AssetType* Create(const TCHAR* AssetName)
	{
		IAssetTools& AssetTools = FModuleManager::LoadModuleChecked<FAssetToolsModule>("AssetTools").Get();

		return Cast<AssetType>(AssetTools.CreateAsset(AssetName, Directory, AssetType::StaticClass(), nullptr));
	}
}
