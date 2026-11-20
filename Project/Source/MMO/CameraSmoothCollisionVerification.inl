// 자동 거리 적분과 실제 충돌을 나누어 프레임 의존성과 안전 예외를 확인한다.
TArray<TSharedPtr<FJsonValue>> motionSamples;
TArray<double> frameResults;
for (int32 const fps : {30,60,120})
{
    FCameraAutomaticDistance filter;
    auto current=1000.0;
    auto maximumStep=0.0;
    for (int32 frame=0;frame<fps;++frame)
    {
        auto const next=filter.Update(1000,650,220,1.0F/fps,30,5);
        maximumStep=FMath::Max(maximumStep,FMath::Abs(next-current));
        if (frame==0)
        {
            record(next>900,FString::Printf(TEXT("%d FPS 첫 프레임에서 10%% 이상 급격히 당기지 않음"),fps));
        }
        current=next;
    }
    record(current>=649.9 && current<670,FString::Printf(TEXT("%d FPS 자동 당김 35%% 한도와 접근 완료"),fps));
    record(maximumStep<80,FString::Printf(TEXT("%d FPS 프레임별 자동 이동량 제한"),fps));
    frameResults.Add(current);
    auto const beforeReturn=current;
    for (int32 frame=0;frame<FMath::RoundToInt(fps*.2);++frame)
    {
        current=filter.Update(1000,1000,220,1.0F/fps,30,5);
    }
    record(FMath::Abs(current-beforeReturn)<5,FString::Printf(TEXT("%d FPS 가림 해제 0.2초 동안 거리 유지"),fps));
    for (int32 frame=0;frame<fps*2;++frame)
    {
        current=filter.Update(1000,1000,220,1.0F/fps,30,5);
    }
    record(current>999,FString::Printf(TEXT("%d FPS 원래 거리로 부드러운 복귀 완료"),fps));
    auto const sample=MakeShared<FJsonObject>();
    sample->SetNumberField(TEXT("fps"),fps);
    sample->SetNumberField(TEXT("maximum_step_cm"),maximumStep);
    sample->SetNumberField(TEXT("returned_distance_cm"),current);
    motionSamples.Add(MakeShared<FJsonValueObject>(sample));
}
record(FMath::Abs(frameResults[0]-frameResults[2])<1,TEXT("30·120 FPS의 자동 당김 결과 일치"));
FCameraAutomaticDistance tinyFilter;
record(tinyFilter.Update(1000,994,220,1,30,5)==1000,TEXT("6cm의 미세한 거리 변화는 무시"));
record(tinyFilter.Update(800,800,220,.016F,30,5)==800,TEXT("장애물 없는 수동 줌 거리 변경은 추가 지연 없음"));
FCameraAutomaticDistance pulseFilter;
double pulseMinimum=1000;
double pulseMaximum=0;
for (int32 frame=0;frame<180;++frame)
{
    auto const current=pulseFilter.Update(1000,(frame/6)%2==0 ? 650 : 1000,220,1.0F/60,30,5);
    if (frame>90)
    {
        pulseMinimum=FMath::Min(pulseMinimum,current);
        pulseMaximum=FMath::Max(pulseMaximum,current);
    }
}
record(pulseMaximum-pulseMinimum<5,TEXT("0.1초마다 바뀌는 가림에서 줌 왕복 억제"));
FCameraAutomaticDistance safetyFilter;
safetyFilter.RebaseAfterSafety(1000,250);
record(safetyFilter.Update(1000,1000,220,.016F,30,5)<300,TEXT("긴급 안전 보정 뒤 원래 거리로 즉시 튀지 않음"));

component->Restore();
component->_fadeEnabled=0;
component->_silhouetteEnabled=1;
component->_silhouetteStrength=.65F;
component->_collisionPolicy=0;
component->_highViewEnabled=0;
component->_avoidEnabled=0;
wall->SetActorLocation(focus+FVector(300,0,60));
wall->SetActorScale3D(FVector(.3,2,3));
auto silhouetteCamera=solve(0);
for (int32 frame=0;frame<60;++frame)
{
    silhouetteCamera=solve(1.0F/60);
}
record(silhouetteCamera.Equals(camera,.5) && component->GetAutomaticPullFraction()==0,TEXT("카메라 위치는 안전하고 캐릭터만 가려지면 실루엣으로 구도 유지"));
component->_silhouetteEnabled=0;
component->ResetCameraState();
auto const smoothStart=solve(0);
record(smoothStart.Equals(camera,.5),TEXT("안전한 위치에서 옵션 초기화만으로 카메라를 급히 당기지 않음"));
auto smoothResult=smoothStart;
for (int32 frame=0;frame<90;++frame)
{
    smoothResult=solve(1.0F/60);
}
record(FVector::Distance(smoothResult,focus)>=FVector::Distance(camera,focus)*.649,TEXT("실제 장애물에서 일반 자동 당김은 35%% 이내"));
record(component->GetCollisionEmergencyCount()==0,TEXT("카메라가 벽에 닿지 않는 일반 가림은 긴급 보정 없음"));
wall->SetActorLocation(focus+FVector(600,180,120));
component->ResetCameraState();
solve(0);
for (int32 frame=1;frame<=3;++frame)
{
    component->ResolveCamera(focus,camera+FVector(0,frame*5,0),1.0F/60,true,true,30,5,60,16.0F/9.0F);
}
record(component->GetPredictionQueryCount()==3 && component->GetAutomaticPullFraction()>0,TEXT("이동·회전 예상 경로에서 실제 접촉 전에 접근 시작"));
record(component->GetCollisionEmergencyCount()==0,TEXT("사전 감지 단계에서 긴급 위치 이동 없음"));
wall->SetActorLocation(focus+FVector(10000,0,0));
// 닫힌 단순 충돌체로 카메라가 이미 내부에 있는 상황을 만든다.
TObjectPtr<UBoxComponent> const safetyBox=NewObject<UBoxComponent>(wall);
safetyBox->SetBoxExtent(FVector(30,200,200));
safetyBox->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
safetyBox->SetCollisionResponseToAllChannels(ECR_Ignore);
safetyBox->SetCollisionResponseToChannel(ECC_Camera,ECR_Block);
safetyBox->RegisterComponent();
safetyBox->SetWorldLocation(camera);
component->ResetCameraState();
auto const emergencyPosition=solve(0,true,true);
record(!emergencyPosition.Equals(camera,1) && component->GetCollisionEmergencyCount()>0,TEXT("이미 카메라가 벽 안에 있으면 긴급 안전 보정 우선"));
safetyBox->DestroyComponent();
record(solve(.016F,false).Equals(camera,.5) && component->GetPredictionQueryCount()==0 && component->GetAutomaticPullFraction()==0,TEXT("OFF에서 자동 보정·사전 감지 모두 중단"));
wall->SetActorLocation(focus+FVector(10000,0,0));
component->Restore();
auto const motionReport=MakeShared<FJsonObject>();
motionReport->SetArrayField(TEXT("frame_rates"),motionSamples);
FString motionJson;
FJsonSerializer::Serialize(motionReport,TJsonWriterFactory<>::Create(&motionJson));
FFileHelper::SaveStringToFile(motionJson,*(FPaths::ProjectSavedDir()/TEXT("CameraSmoothCollisionMetrics.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
