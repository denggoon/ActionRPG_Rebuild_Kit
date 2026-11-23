#include "Modules/ModuleManager.h"
#include "BackgroundEditorLibrary.h"
#include "Editor.h"
#include "Engine/World.h"
#include "UObject/ObjectSaveContext.h"

class FActionRPGEditorModule final : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
		_preSaveWorldHandle = FEditorDelegates::PreSaveWorldWithContext.AddLambda(
			[](TObjectPtr<UWorld> const world, FObjectPreSaveContext const context)
			{
				if (IsValid(world)
					&& (world->GetOutermost()->GetName() == TEXT("/Game/Levels/MainSet08_MMO")
						|| world->GetOutermost()->GetName() == TEXT("/Game/Levels/MainSet11_MMO")
						|| world->GetOutermost()->GetName() == TEXT("/Game/Levels/MainSet14_MMO")))
				{
					// 엔진 기본 텍스처의 식별자 충돌이 스트리밍 재빌드 후 재발하지 않게 한다.
					UBackgroundEditorLibrary::ExcludeWorldTextureFromStreaming(*world, TEXT("/Engine/EngineResources/Black.Black"));
				}
			});
	}

	virtual void ShutdownModule() override
	{
		FEditorDelegates::PreSaveWorldWithContext.Remove(_preSaveWorldHandle);
	}

private:
	FDelegateHandle _preSaveWorldHandle;
};

IMPLEMENT_MODULE(FActionRPGEditorModule, ActionRPGEditor)
