#include "AmbientNpcVerificationComponent.h"
#include "AmbientNpcActor.h"
#include "MannequinAppearanceSubsystem.h"
#include "TestLevelCharacter.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "EngineUtils.h"
#include "TimerManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Kismet/KismetSystemLibrary.h"
#include "Materials/MaterialInterface.h"
#include "Materials/Material.h"
#include "MaterialShared.h"
#include "Engine/Texture.h"
#include "Engine/SkeletalMesh.h"
#include "Camera/CameraActor.h"
#include "Camera/CameraComponent.h"
#include "GameFramework/PlayerController.h"
#include "Blueprint/WidgetLayoutLibrary.h"
#include "HighResScreenshot.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "RHI.h"

void UAmbientNpcVerificationComponent::Initialize(ATestLevelCharacter& character)
{
	_character = &character;
	character.GetCharacterMovement()->DisableMovement();
	for (TActorIterator<AAmbientNpcActor> actor(GetWorld()); actor; ++actor)
	{
		_npcs.Add(*actor);
		actor->SetActorTickEnabled(false);
		actor->_greetCooldown = 0;
	}
	Record(_npcs.Num() == 12, TEXT("배치된 주민 12명"));
	if (FParse::Param(FCommandLine::Get(), TEXT("CaptureAmbientNpcs")))
	{
		_camera = GetWorld()->SpawnActor<ACameraActor>();
		_camera->GetCameraComponent()->SetFieldOfView(45);
		_camera->GetCameraComponent()->bConstrainAspectRatio = false;
		character.SetActorHiddenInGame(true);
		UWidgetLayoutLibrary::RemoveAllWidgets(this);
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.MotionBlurQuality 0"));
		UKismetSystemLibrary::ExecuteConsoleCommand(this, TEXT("r.Streaming.FullyLoadUsedTextures 1"));
	}
	GetWorld()->GetTimerManager().SetTimer(_timer, this, &UAmbientNpcVerificationComponent::Update, 0.02F, true);
}

void UAmbientNpcVerificationComponent::Record(bool const result, FString const& name)
{
	++_checks;
	_passed &= result;
	UE_LOG(LogTemp, Display, TEXT("주민 검사 %d 대상=%d %s: %s"), _checks, _index, *name, result ? TEXT("통과") : TEXT("실패"));
}

void UAmbientNpcVerificationComponent::Update()
{
	if (!_npcs.IsValidIndex(_index))
	{
		Finish();
		return;
	}
	auto const npc = _npcs[_index];
	auto const captureHair = FParse::Param(FCommandLine::Get(), TEXT("CaptureInnkeeperHair")) && npc->ActorHasTag(TEXT("Innkeeper"));
	TObjectPtr<UAnimInstance> const animation = npc->_mesh->GetAnimInstance();
	auto const time = GetWorld()->GetTimeSeconds() - _start;
	auto const far = npc->GetActorLocation() + FVector(3000, 0, 200);
	auto const near = npc->GetActorLocation() + FVector(250, 0, 200);
	if ((_phase == 2 || _phase == 5) && IsValid(animation))
	{
		_sawGreeting |= animation->IsAnyMontagePlaying();
		_peakGreetingWeight = FMath::Max(_peakGreetingWeight, animation->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")));
	}
	if (_phase == 0)
	{
		Record(npc->_mesh->GetNumMaterials() > 0, TEXT("주민 메시 재질 슬롯 존재"));
		for (int32 slot = 0; slot < npc->_mesh->GetNumMaterials(); ++slot)
		{
			TObjectPtr<UMaterialInterface> const material = npc->_mesh->GetMaterial(slot);
			auto const usable = IsValid(material) && material->GetMaterial() != UMaterial::GetDefaultMaterial(MD_Surface) && material->CheckMaterialUsage_Concurrent(MATUSAGE_SkeletalMesh);
			Record(usable, TEXT("패키지 재질의 골격 메시 사용 설정"));
			if (usable)
			{
				auto const shaderPlatform = GMaxRHIShaderPlatform;
				auto const compiled = material->GetMaterialResource(shaderPlatform) != nullptr && material->GetMaterialResource(shaderPlatform)->IsGameThreadShaderMapComplete();
				Record(compiled, TEXT("패키지 재질 셰이더 포함"));
				TArray<TObjectPtr<UTexture>> textures;
				material->GetUsedTextures(MutableView(textures));
				auto const usesTexture = textures.ContainsByPredicate([](TObjectPtr<UTexture> const texture)
				{
					return IsValid(texture) && texture->GetSurfaceWidth() > 4 && texture->GetSurfaceHeight() > 4;
				});
				if (UMannequinAppearanceSubsystem::IsMannequinOnly())
				{
					TObjectPtr<USkeletalMesh> const mesh = npc->_mesh->GetSkeletalMeshAsset();
					Record(IsValid(mesh) && mesh->GetHasVertexColors() &&
						material->GetPathName().StartsWith(TEXT("/Game/Characters/Mannequins/")), TEXT("패키지 마네킹 재질과 꼭짓점 색 포함"));
				}
				else
				{
					Record(usesTexture, TEXT("패키지 재질의 텍스처 포함"));
				}
			}
		}
		_captureRole = NAME_None;
		_captureResumeTime = 0;
		if (IsValid(_camera))
		{
			for (auto const role : {FName(TEXT("Blacksmith")), FName(TEXT("Guard")), FName(TEXT("Market")), FName(TEXT("Innkeeper")), FName(TEXT("Child"))})
			{
				if (npc->ActorHasTag(role) && !_capturedRoles.Contains(role))
				{
					auto const scale = npc->GetActorScale3D().Z;
					auto const center = captureHair ? npc->_mesh->GetSocketLocation(TEXT("Head")) + FVector(0, 0, 10 * scale) : npc->GetActorLocation() + FVector(0, 0, 105 * scale);
					auto const location = captureHair ? center + npc->GetActorRightVector() * (100 * scale) : center + npc->GetActorRightVector() * (400 * scale) + npc->GetActorForwardVector() * (70 * scale) + FVector(0, 0, 25 * scale);
					_camera->SetActorLocationAndRotation(location, (center - location).Rotation());
					GetWorld()->GetFirstPlayerController()->SetViewTarget(_camera);
					_captureRole = role;
					break;
				}
			}
		}
		Record(IsValid(animation) && npc->_mesh->GetAnimationMode() == EAnimationMode::AnimationBlueprint, TEXT("ABP 실행"));
		if (!IsValid(animation))
		{
			Finish();
			return;
		}
		animation->StopAllMontages(0);
		npc->_greetingCount = 0;
		npc->SetActorTickEnabled(true);
		_character->SetActorLocation(far, false, nullptr, ETeleportType::TeleportPhysics);
		_phase = 1;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 1 && time > (_captureRole.IsNone() ? 0.5F : 4.0F) && GetWorld()->GetTimeSeconds() > _captureResumeTime)
	{
		if (!_captureRole.IsNone())
		{
			FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/NpcMaterials") / (_captureRole.ToString() + TEXT(".png")), false, false);
			_capturedRoles.Add(_captureRole);
			_captureRole = NAME_None;
			// 화면 읽기가 짧은 인사 모션의 재생 구간을 건너뛰지 않게 촬영 후 기다린다.
			_captureResumeTime = GetWorld()->GetTimeSeconds() + 1;
			return;
		}
		if (!npc->_seated)
		{
			for (auto const& side : {FString(TEXT("Left")), FString(TEXT("Right"))})
			{
				auto const shoulder = npc->_mesh->GetSocketLocation(FName(*(side + TEXT("Arm"))));
				auto const elbow = npc->_mesh->GetSocketLocation(FName(*(side + TEXT("ForeArm"))));
				Record((elbow - shoulder).GetSafeNormal().Z < -0.9, TEXT("기본 대기에서 팔을 편하게 내림"));
			}
		}
		_character->SetActorLocation(near, false, nullptr, ETeleportType::TeleportPhysics);
		_sawGreeting = false;
		_peakGreetingWeight = 0;
		_phase = 2;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 2 && time > 0.5F)
	{
		if (npc->_seated)
		{
			Record(npc->_greetings.IsEmpty() && npc->_greetingCount == 0 && !animation->IsAnyMontagePlaying(), TEXT("어린이는 인사 없이 앉기 유지"));
			auto const hip = npc->_mesh->GetSocketLocation(TEXT("Hips"));
			auto const foot = npc->_mesh->GetSocketLocation(TEXT("LeftFoot"));
			auto const knee = npc->_mesh->GetSocketLocation(TEXT("LeftLeg"));
			auto const head = npc->_mesh->GetSocketLocation(TEXT("Head"));
			Record(hip.Z > foot.Z + 30 && knee.Z < hip.Z - 15, TEXT("앉기 포즈에서 허벅지를 아래로 기울임"));
			Record(FVector::Dist2D(hip, head) < 12, TEXT("앉기 포즈의 똑바른 상체"));
			npc->SetActorTickEnabled(false); ++_index; _phase = 0;
			return;
		}
		Record(npc->_greetings.Num() == 2 && npc->_greetingCount == 1 && _sawGreeting, TEXT("근접 시 인사 시작"));
		Record(_peakGreetingWeight > 0.8F, TEXT("인사 모션 실제 출력"));
		_phase = 3;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 3 && time > 3)
	{
		Record(npc->_greetingCount == 1 && !animation->IsAnyMontagePlaying() && animation->GetSlotMontageGlobalWeight(TEXT("DefaultSlot")) < 0.001F, TEXT("대기 복귀 및 근처 정지 시 반복 방지"));
		_character->SetActorLocation(far, false, nullptr, ETeleportType::TeleportPhysics);
		_phase = 4;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 4 && time > 0.5F)
	{
		_character->SetActorLocation(near, false, nullptr, ETeleportType::TeleportPhysics);
		_sawGreeting = false;
		_peakGreetingWeight = 0;
		_phase = 5;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 5 && time > 0.5F)
	{
		Record(npc->_greetingCount == 2 && _sawGreeting, TEXT("이탈 후 재접근 시 인사 재실행"));
		animation->StopAllMontages(0);
		for (auto const& montage : npc->_greetings)
		{
			Record(montage->GetPlayLength() / FMath::Max(montage->RateScale, 0.001F) >= 1.5F, TEXT("인사 모션의 충분한 재생 시간"));
			Record(montage->BlendOut.GetBlendTime() >= 0.5F && FMath::IsNearlyZero(montage->BlendOutTriggerTime), TEXT("인사를 끝까지 재생한 뒤 부드럽게 복귀"));
			Record(animation->Montage_Play(montage) > 0, TEXT("각 인사 몽타주 골격 호환"));
			animation->StopAllMontages(0);
		}
		if (IsValid(_camera))
		{
			for (auto const role : {FName(TEXT("Blacksmith")), FName(TEXT("Guard")), FName(TEXT("Market")), FName(TEXT("Innkeeper"))})
			{
				if (npc->ActorHasTag(role) && !_capturedWaveRoles.Contains(role))
				{
					auto const scale = npc->GetActorScale3D().Z;
					auto const center = captureHair ? npc->_mesh->GetSocketLocation(TEXT("Head")) + FVector(0, 0, 10 * scale) : npc->GetActorLocation() + FVector(0, 0, 110 * scale);
					auto const location = captureHair ? center + npc->GetActorRightVector() * (100 * scale) + npc->GetActorForwardVector() * (50 * scale) : center + npc->GetActorRightVector() * (400 * scale) + npc->GetActorForwardVector() * (70 * scale);
					_camera->SetActorLocationAndRotation(location, (center - location).Rotation());
					_waveCaptureRole = role;
					npc->SetActorTickEnabled(false);
					animation->Montage_Play(npc->_greetings[0]);
					_phase = 6;
					_start = GetWorld()->GetTimeSeconds();
					return;
				}
			}
		}
		npc->SetActorTickEnabled(false); ++_index; _phase = 0;
	}
	else if (_phase == 6 && time > 0.7F)
	{
		// 화면 읽기 중에도 손 인사의 같은 자세를 촬영할 수 있게 잠시 정지한다.
		npc->_mesh->bPauseAnims = true;
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/NpcWaving") / (_waveCaptureRole.ToString() + TEXT(".png")), false, false);
		_phase = 7;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 7 && time > 1.0F)
	{
		npc->_mesh->bPauseAnims = false;
		animation->StopAllMontages(0);
		_capturedWaveRoles.Add(_waveCaptureRole);
		if (captureHair)
		{
			auto const scale = npc->GetActorScale3D().Z;
			auto const center = npc->_mesh->GetSocketLocation(TEXT("Head")) + FVector(0, 0, 10 * scale);
			auto const location = center + npc->GetActorRightVector() * (100 * scale) - npc->GetActorForwardVector() * (50 * scale);
			_camera->SetActorLocationAndRotation(location, (center - location).Rotation());
			animation->Montage_Play(npc->_greetings[1]);
			_phase = 8;
			_start = GetWorld()->GetTimeSeconds();
			return;
		}
		++_index;
		_phase = 0;
	}
	else if (_phase == 8 && time > 0.6F)
	{
		npc->_mesh->bPauseAnims = true;
		FScreenshotRequest::RequestScreenshot(FPaths::ProjectSavedDir() / TEXT("Screenshots/NpcAcknowledging/Innkeeper.png"), false, false);
		_phase = 9;
		_start = GetWorld()->GetTimeSeconds();
	}
	else if (_phase == 9 && time > 1.0F)
	{
		npc->_mesh->bPauseAnims = false;
		animation->StopAllMontages(0);
		++_index;
		_phase = 0;
	}
	if (time > 20)
	{
		Record(false, TEXT("검증 시간 초과"));
		Finish();
	}
}

void UAmbientNpcVerificationComponent::Finish()
{
	GetWorld()->GetTimerManager().ClearTimer(_timer);
	auto const report = FString::Printf(TEXT("{\"passed\":%s,\"checks\":%d,\"npcs\":%d}"), _passed ? TEXT("true") : TEXT("false"), _checks, _npcs.Num());
	FFileHelper::SaveStringToFile(report, *(FPaths::ProjectSavedDir() / TEXT("AmbientNpcsVerification.json")));
	UE_LOG(LogTemp, Display, TEXT("AMBIENT_NPCS_CHECK %s"), _passed ? TEXT("PASS") : TEXT("FAIL"));
	UKismetSystemLibrary::ExecuteConsoleCommand(GetWorld(), TEXT("quit"));
}

