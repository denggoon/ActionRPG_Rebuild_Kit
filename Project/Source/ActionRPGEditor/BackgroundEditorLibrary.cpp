#include "BackgroundEditorLibrary.h"

#include "Editor.h"
#include "EditorBuildUtils.h"
#include "Engine/Level.h"
#include "Engine/World.h"
#include "Engine/Texture.h"

FString UBackgroundEditorLibrary::GetTextureLightingGuid(FString const& texturePath)
{
	TObjectPtr<UTexture> const texture = LoadObject<UTexture>(nullptr, *texturePath);
	return IsValid(texture) ? texture->GetLightingGuid().ToString() : FString();
}

bool UBackgroundEditorLibrary::RegenerateTextureLightingGuid(FString const& texturePath)
{
	// 편입 사본의 중복 식별자를 분리할 때 엔진 콘텐츠는 수정하지 않는다.
	if (!texturePath.StartsWith(TEXT("/Game/")))
	{
		return false;
	}
	TObjectPtr<UTexture> const texture = LoadObject<UTexture>(nullptr, *texturePath);
	if (!IsValid(texture))
	{
		return false;
	}
	texture->Modify();
	texture->SetLightingGuid();
	texture->MarkPackageDirty();
	return true;
}

bool UBackgroundEditorLibrary::RebuildCurrentLevelTextureStreaming()
{
	TObjectPtr<UWorld> const world = GEditor->GetEditorWorldContext().World();
	return IsValid(world) && FEditorBuildUtils::EditorBuildTextureStreaming(world);
}

int32 UBackgroundEditorLibrary::GetCurrentLevelTextureStreamingEntryCount(FString const& texturePath)
{
	TObjectPtr<UWorld> const world = GEditor->GetEditorWorldContext().World();
	TObjectPtr<ULevel> const level = IsValid(world) ? world->PersistentLevel : nullptr;
	if (!IsValid(level))
	{
		return -1;
	}
	auto const name = FName(texturePath);
	auto count = 0;
	for (auto const& entry : level->StreamingTextures)
	{
		if (entry == name)
		{
			++count;
		}
	}
	return count;
}

int32 UBackgroundEditorLibrary::ExcludeCurrentLevelTextureFromStreaming(FString const& texturePath)
{
	TObjectPtr<UWorld> const world = GEditor->GetEditorWorldContext().World();
	return IsValid(world) ? ExcludeWorldTextureFromStreaming(*world, texturePath) : -1;
}

int32 UBackgroundEditorLibrary::ExcludeWorldTextureFromStreaming(UWorld& world, FString const& texturePath)
{
	TObjectPtr<ULevel> const level = world.PersistentLevel;
	if (!IsValid(level) || level->StreamingTextures.Num() != level->StreamingTextureGuids.Num())
	{
		return -1;
	}

	auto const name = FName(texturePath);
	auto count = 0;
	for (auto& entry : level->StreamingTextures)
	{
		if (entry == name)
		{
			level->Modify();
			// 다른 텍스처의 인덱스를 바꾸지 않고 작은 기본 텍스처의 항목만 제외한다.
			entry = NAME_None;
			++count;
		}
	}
	if (count > 0)
	{
		UE_LOG(LogTemp, Display, TEXT("배경 기본 텍스처 스트리밍 제외: %s, %d개"), *texturePath, count);
	}
	return count;
}
