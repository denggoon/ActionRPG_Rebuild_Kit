#include "TestLevelHUDWidget.h"
#include "RegionMapWidget.h"
#include "Misc/ConfigCacheIni.h"
#include "LocalMapSubsystem.h"
#include "LocalMapData.h"
#include "InputHelpWidget.h"
#include "ScreenshotModeComponent.h"
#include "Engine/Texture2D.h"
#include "Engine/LocalPlayer.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"
#include "Serialization/JsonSerializer.h"
#include "Dom/JsonObject.h"
#include "UnrealClient.h"
#include "Engine/Engine.h"
#include "Engine/GameViewportClient.h"
#include "Slate/SceneViewport.h"
#include "Framework/Application/SlateApplication.h"
#include "Input/HittestGrid.h"
#include "Layout/WidgetPath.h"
#include "Widgets/SWindow.h"
#include "Components/PanelWidget.h"

void UTestLevelHUDWidget::VerifyWorldMap(float const deltaSeconds)
{
#if !UE_BUILD_SHIPPING
    _mapCheckTime+=deltaSeconds;
    if (_mapEnteredStep!=_mapCheckStep)
    {
        _mapEnteredStep=_mapCheckStep;
        if (_mapCheckStep==1)
        {
            GetOwningPlayer()->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,EKeys::M,IE_Pressed,1,false,FPlatformTime::Cycles64()));
        }
        if (_mapCheckStep==6)
        {
            ToggleWorldMap();
        }
    }
    if (_mapCheckTime<(_mapCheckStep==0 ? 6 : 1))
    {
        return;
    }
    _mapCheckTime=0;
    auto const record=[&](bool const passed,FString const& name)
    {
        _mapCheckPassed&=passed;
        auto const entry=MakeShared<FJsonObject>();
        entry->SetStringField(TEXT("label"),name);
        entry->SetBoolField(TEXT("passed"),passed);
        _mapChecks.Add(MakeShared<FJsonValueObject>(entry));
    };
    auto const directory=FPaths::ProjectSavedDir()/TEXT("WorldMapVerification");
    auto const capture=[&](FString const& name)
    {
        IFileManager::Get().MakeDirectory(*directory,true);
        FScreenshotRequest::RequestScreenshot(directory/(name+TEXT(".png")),true,false);
    };
    auto const key=[&](FKey const value,bool const pressed)
    {
        GetOwningPlayer()->InputKey(FInputKeyEventArgs(nullptr,INPUTDEVICEID_NONE,value,pressed ? IE_Pressed : IE_Released,pressed ? 1.0F : 0.0F,false,FPlatformTime::Cycles64()));
    };
    auto const pointer=[&](FVector2D const& local,FVector2D const& previous)
    {
        auto const geometry=_worldMap->GetCachedGeometry();
        return FPointerEvent(0,geometry.LocalToAbsolute(local),geometry.LocalToAbsolute(previous),TSet<FKey>{EKeys::LeftMouseButton},EKeys::LeftMouseButton,0,FModifierKeysState());
    };
    TObjectPtr<ULocalMapSubsystem> const model=GetOwningLocalPlayer()->GetSubsystem<ULocalMapSubsystem>();
    model->Refresh();
    auto const data=model->GetData();
    auto const routeMini=[&](FVector2D const& local,bool const touch)
    {
        auto& app=FSlateApplication::Get();
        auto const widget=_minimap->TakeWidget();
        auto const window=app.FindWidgetWindow(widget);
        auto const position=_minimap->GetCachedGeometry().LocalToAbsolute(local);
        if (!window.IsValid())
        {
            record(false,TEXT("실제 미니맵 창 입력 경로 존재"));
            return;
        }
        // 함수를 직접 호출하지 않고 실제 화면에 등록된 입력 경로를 조회한다.
        auto widgets=window->GetHittestGrid().GetBubblePath(position,0,false);
        FWidgetPath const path(widgets);
        FString diagnostic=FString::Printf(TEXT("포인터=(%.1f,%.1f) 터치=%d 창=%s\n"),position.X,position.Y,touch,*window->GetTitle().ToString());
        TObjectPtr<UWidget> current=_minimap;
        while (IsValid(current))
        {
            diagnostic+=FString::Printf(TEXT("부모 %s 입력표시=%d\n"),*current->GetName(),int32(current->GetVisibility()));
            current=current->GetParent();
        }
        for (auto const& item : widgets)
        {
            diagnostic+=TEXT("입력 경로 ")+item.Widget->GetTypeAsString()+TEXT("\n");
        }
        IFileManager::Get().MakeDirectory(*directory,true);
        FFileHelper::SaveStringToFile(diagnostic,*(directory/TEXT("hit-path.txt")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM,&IFileManager::Get(),FILEWRITE_Append);

        record(path.ContainsWidget(&widget.Get()),touch ? TEXT("터치 위치의 실제 입력 경로가 미니맵 포함") : TEXT("클릭 위치의 실제 입력 경로가 미니맵 포함"));
        auto const down=touch ? FPointerEvent(INPUTDEVICEID_NONE,0,position,position,1.0F,true,false,false,FModifierKeysState(),TOptional<int32>(0)) : FPointerEvent(0,position,position,TSet<FKey>{EKeys::LeftMouseButton},EKeys::LeftMouseButton,0,FModifierKeysState());
        auto const up=touch ? FPointerEvent(INPUTDEVICEID_NONE,0,position,position,0.0F,false,false,false,FModifierKeysState(),TOptional<int32>(0)) : FPointerEvent(0,position,position,TSet<FKey>{},EKeys::LeftMouseButton,0,FModifierKeysState());
        record(down.GetUserIndex()==0 && up.GetUserIndex()==0,TEXT("합성 포인터 이벤트의 로컬 사용자 번호 확인"));
        if (path.IsValid() && down.GetUserIndex()==0 && up.GetUserIndex()==0)
        {
            app.RoutePointerDownEvent(path,down);
            app.RoutePointerUpEvent(path,up);
        }
    };
    if (_mapCheckStep==0)
    {
        record(IsValid(data) && IsValid(data->_texture) && data->_texture->GetSizeX()==2048 && IsValid(data->_minimapMaterial),TEXT("지도 촬영 이미지·좌표·원형 재질 로딩"));
        if (!IsValid(data))
        {
            FPlatformMisc::RequestExitWithStatus(false,1);
            return;
        }
        auto const location=GetOwningPlayerPawn()->GetActorLocation();
        record(FVector::Dist2D(location,data->UVToWorld(data->WorldToUV(location)))<.01,TEXT("실제 PC 월드 좌표와 지도 좌표 왕복 일치"));
        auto const uv=data->WorldToUV(location);
        record(data->WorldToUV(location+FVector(100,0,0)).Y<uv.Y,TEXT("월드 X 북쪽은 지도 위쪽"));
        record(data->WorldToUV(location+FVector(0,100,0)).X>uv.X,TEXT("월드 Y 동쪽은 지도 오른쪽"));
        record(model->GetMarkers().Num()>0,TEXT("실제 주민과 훈련 액터의 표시 지점 수집"));
        _inputHelp->RefreshBindings();
        record(_inputHelp->HasBinding(EKeys::M,TEXT("WorldMap")),TEXT("M 키 Enhanced Input과 도움말 연결"));
        auto const original=model->IsHeadingUp();
        auto const rotation=GetOwningPlayerPawn()->GetActorRotation();
        TObjectPtr<APlayerCameraManager> const camera=GetOwningPlayer()->PlayerCameraManager;
        TObjectPtr<UCharacterMovementComponent> const movement=CastChecked<ACharacter>(GetOwningPlayerPawn())->GetCharacterMovement();
        auto const originalView=camera->GetCameraCacheView();
        auto const originalVelocity=movement->Velocity;
        for (float const yaw : {0.0F,90.0F,180.0F,270.0F,359.0F,0.0F})
        {
            auto view=originalView;
            view.Rotation.Yaw=yaw;
            camera->SetCameraCachePOV(view);
            GetOwningPlayerPawn()->SetActorRotation(FRotator(0,180,0));
            model->SetHeadingUp(true,false);
            _minimap->NativeTick(_minimap->GetCachedGeometry(),0);
            auto const cameraForward=FRotator(0,yaw,0).Vector();
            auto const cameraRight=FRotationMatrix(FRotator(0,yaw,0)).GetUnitAxis(EAxis::Y);
            TArray<FVector> const velocities{-cameraRight*200,cameraRight*200,cameraForward*200,-cameraForward*200};
            TArray<FVector2D> const expected{{-1,0},{1,0},{0,-1},{0,1}};
            for (int32 index=0;index<velocities.Num();++index)
            {
                movement->Velocity=velocities[index];
                record(_minimap->GetPlayerMapDirection().Equals(expected[index],.001),FString::Printf(TEXT("카메라 %.0f도 · 화면 이동 방향 %d와 화살표 일치 · 몸 방향과 독립"),yaw,index));
            }
            movement->Velocity=FVector::ZeroVector;
            auto const angle=FMath::DegreesToRadians(180-yaw);
            record(_minimap->GetPlayerMapDirection().Equals({FMath::Sin(angle),-FMath::Cos(angle)},.001),TEXT("정지 시 화면 기준 캐릭터가 바라보는 방향 표시"));
            auto const northAngle=FMath::DegreesToRadians(yaw);
            record(_minimap->RotateMapOffset({0,-1}).Equals({-FMath::Sin(northAngle),-FMath::Cos(northAngle)},.001),TEXT("카메라 회전과 지도·북쪽 공통 회전 일치"));
            record(_worldMap->RotateMapOffset({0,-1}).Equals(FVector2D(0,-1),.001),TEXT("미니맵 회전 중 월드맵 북쪽 고정"));
            model->SetHeadingUp(false,false);
            _minimap->NativeTick(_minimap->GetCachedGeometry(),0);
            movement->Velocity=cameraRight*200;
            record(_minimap->RotateMapOffset({0,-1}).Equals(FVector2D(0,-1),.001)
                && _minimap->GetPlayerMapDirection().Equals({0,1},.001),TEXT("북쪽 고정 모드 지도·캐릭터 시선 표시 유지"));
        }
        camera->SetCameraCachePOV(originalView);
        movement->Velocity=originalVelocity;
        GetOwningPlayerPawn()->SetActorRotation(rotation);
        auto const miniGeometry=_minimap->GetCachedGeometry();
        record(_minimap->GetVisibility()==ESlateVisibility::Visible,TEXT("미니맵이 자기 자신 포인터 입력 허용"));
        TObjectPtr<UTexture2D> const compass=LoadObject<UTexture2D>(nullptr,TEXT("/Game/UI/Maps/T_MinimapCompass.T_MinimapCompass"));
        record(IsValid(compass) && compass->GetSizeX()>0,TEXT("시안 기반 원형 나침반 UI 텍스처 로드"));
        routeMini(_minimap->GetOrientationButtonCenter(),false);
        bool saved=false;
        GConfig->GetBool(TEXT("LocalMap"),TEXT("HeadingUp"),saved,GGameUserSettingsIni);
        record(model->IsHeadingUp() && saved && !IsWorldMapOpen(),TEXT("나침반 클릭으로 회전 전환·설정 저장·월드맵 열기 분리"));
        routeMini(_minimap->GetMapOrigin()+FVector2D(_minimap->GetMapSize()*.5),false);
        record(IsWorldMapOpen(),TEXT("실제 지도 본체 클릭은 월드맵 열기"));
        if (IsWorldMapOpen())
        {
            ToggleWorldMap();
        }
        model->SetHeadingUp(original);
        GetOwningPlayerPawn()->SetActorRotation(FRotator(0,90,0));
        _minimap->NativeTick(miniGeometry,0);
        capture(TEXT("MinimapLandscape"));
    }
    else if (_mapCheckStep==1)
    {
        key(EKeys::M,false);
        record(IsWorldMapOpen(),TEXT("M 키로 월드맵 열기"));
        model->SetHeadingUp(true,false);
        auto const options=_worldMap->GetOrientationOptionsBounds();
        auto const optionEvent=pointer(options.Min+FVector2D(10,10),options.Min);
        _worldMap->NativeOnTouchStarted(_worldMap->GetCachedGeometry(),optionEvent);
        record(!model->IsHeadingUp(),TEXT("월드맵 선택 버튼 터치로 미니맵 북쪽 고정 공유"));

        record(BlocksCameraInput() && BlocksWorldAttack(),TEXT("지도에서 카메라와 월드 공격 차단"));
        _mapCheckPosition=GetOwningPlayerPawn()->GetActorLocation();
        key(EKeys::W,true);
        _worldMap->ChangeZoom(1.6F);
        auto const p=_worldMap->GetMapOrigin()+FVector2D(_worldMap->GetMapSize()*.6,_worldMap->GetMapSize()*.4);
        auto const event=pointer(p,p);
        _worldMap->NativeOnMouseButtonDown(_worldMap->GetCachedGeometry(),event);
        _worldMap->NativeOnMouseButtonUp(_worldMap->GetCachedGeometry(),event);
        record(model->HasWaypoint() && model->DistanceToWaypoint()>1,TEXT("지도 클릭으로 목적지와 실제 직선 거리 생성"));
        capture(TEXT("WorldMapLandscape"));
    }
    else if (_mapCheckStep==2)
    {
        key(EKeys::W,false);
        record(FVector::Dist2D(_mapCheckPosition,GetOwningPlayerPawn()->GetActorLocation())<1,TEXT("지도 조작 중 키보드 이동 차단"));
        auto const before=_worldMap->GetViewCenter();
        auto const p=_worldMap->GetMapOrigin()+FVector2D(_worldMap->GetMapSize()*.5);
        auto const press=pointer(p,p);
        auto const move=pointer(p+FVector2D(50,25),p);
        _worldMap->NativeOnMouseButtonDown(_worldMap->GetCachedGeometry(),press);
        _worldMap->NativeOnMouseMove(_worldMap->GetCachedGeometry(),move);
        _worldMap->NativeOnMouseButtonUp(_worldMap->GetCachedGeometry(),move);
        record(!_worldMap->GetViewCenter().Equals(before,.001),TEXT("드래그로 지도 이동"));
        _worldMap->ChangeZoom(100);
        record(_worldMap->GetZoom()==8,TEXT("지도 확대 상한"));
        _worldMap->ChangeZoom(.0001F);
        record(_worldMap->GetZoom()==1,TEXT("지도 축소 하한과 전체 범위 복원"));
        _worldMap->CenterOnPlayer();
        record(_worldMap->GetViewCenter().Equals(data->WorldToUV(GetOwningPlayerPawn()->GetActorLocation()),.001),TEXT("내 위치 찾기"));
        HandleMapKey(EKeys::M,true,false);
        record(!IsWorldMapOpen(),TEXT("지도 입력 모드에서 M으로 닫기"));
    }
    else if (_mapCheckStep==3)
    {
        model->SetHeadingUp(true,false);
        GetOwningPlayerPawn()->SetActorRotation(FRotator(0,90,0));
        _minimap->NativeTick(_minimap->GetCachedGeometry(),0);
        auto const cameraYaw=GetOwningPlayer()->PlayerCameraManager->GetCameraRotation().Yaw;
        GetOwningPlayerPawn()->SetActorRotation(FRotator(0,cameraYaw-90,0));
        capture(TEXT("MinimapHeadingLandscape"));
        _mapCheckPosition=GetOwningPlayerPawn()->GetActorLocation();
        key(EKeys::W,true);
    }
    else if (_mapCheckStep==4)
    {
        key(EKeys::W,false);
        record(FVector::Dist2D(_mapCheckPosition,GetOwningPlayerPawn()->GetActorLocation())>5,TEXT("지도 종료 후 클릭 없이 키보드 이동 복귀"));
        ApplyDisplayMode(true,false);
        // 자동 검증 환경은 모니터 정보가 없을 수 있어 렌더링 크기도 지정한다.
        GEngine->GameViewport->GetGameViewport()->SetViewportSize(900,1600);
    }
    else if (_mapCheckStep==5)
    {
        model->SetHeadingUp(false,false);
        routeMini(_minimap->GetOrientationButtonCenter(),true);
        record(model->IsHeadingUp() && !IsWorldMapOpen(),TEXT("세로 실제 터치 경로에서 나침반 전환·월드맵 열기 분리"));
        GetOwningPlayerPawn()->SetActorRotation(FRotator(0,90,0));
        _minimap->NativeTick(_minimap->GetCachedGeometry(),0);
        capture(TEXT("MinimapPortrait"));
    }
    else if (_mapCheckStep==6)
    {
        record(IsWorldMapOpen() && _worldMap->GetCachedGeometry().GetLocalSize().Y>_worldMap->GetCachedGeometry().GetLocalSize().X,TEXT("세로 화면에서 월드맵 배치"));
        capture(TEXT("WorldMapPortrait"));
    }
    else if (_mapCheckStep==7)
    {
        HandleMapKey(EKeys::Escape,true,false);
        record(!IsWorldMapOpen(),TEXT("Esc로 월드맵 닫기"));
        ToggleWorldMap();
        TObjectPtr<UScreenshotModeComponent> const mode=GetOwningPlayerPawn()->FindComponentByClass<UScreenshotModeComponent>();
        mode->SetScreenshotActive(true);
        record(!IsWorldMapOpen() && IsScreenshotModeActive(),TEXT("촬영 모드 진입 시 열린 지도 정리"));
        mode->SetScreenshotActive(false);
        model->SetHeadingUp(false);
        model->ClearWaypoint();
        record(!model->HasWaypoint(),TEXT("목적지 지우기"));
    }
    else if (_mapCheckStep==8)
    {
        auto const result=MakeShared<FJsonObject>();
        result->SetBoolField(TEXT("passed"),_mapCheckPassed);
        result->SetArrayField(TEXT("checks"),_mapChecks);
        result->SetNumberField(TEXT("map_size_cm"),data->_worldSize);
        result->SetNumberField(TEXT("markers"),model->GetMarkers().Num());
        FString json;
        FJsonSerializer::Serialize(result,TJsonWriterFactory<>::Create(&json));
        FFileHelper::SaveStringToFile(json,*(directory/TEXT("results.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
        FPlatformMisc::RequestExitWithStatus(false,_mapCheckPassed ? 0 : 1);
    }
    ++_mapCheckStep;
#endif
}
