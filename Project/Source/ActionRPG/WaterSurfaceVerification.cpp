#include "WaterInteractionComponent.h"
#include "WaterSurfaceData.h"
#include "TimeOfDayProfile.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Misc/Paths.h"
#include "Misc/FileHelper.h"
#include "HAL/FileManager.h"

bool UWaterInteractionComponent::Verify()
{
#if !UE_BUILD_SHIPPING
    bool passed = true;
    TArray<TSharedPtr<FJsonValue>> checks;
    auto const record = [&](bool const value,FString const& label)
    {
        passed &= value;
        auto const entry = MakeShared<FJsonObject>();
        entry->SetStringField(TEXT("label"),label);
        entry->SetBoolField(TEXT("passed"),value);
        checks.Add(MakeShared<FJsonValueObject>(entry));
    };
    record(IsReady(),TEXT("수면 데이터·효과 풀·재질 로딩"));
    if (!IsReady())
    {
        return false;
    }
    record(_data->_sources.Num()>0 && _data->_triangles.Num()>0,TEXT("실제 레벨의 스플라인 수면 추출"));
    int32 sampled = 0;
    for (int32 index=0;index<_data->_triangles.Num();index+=FMath::Max(1,_data->_triangles.Num()/16))
    {
        auto const& triangle = _data->_triangles[index];
        auto const center = (triangle._a+triangle._b+triangle._c)/3;
        FVector surface;
        FVector normal;
        bool const found = FindSurface(center,surface,normal);
        record(found && FMath::Abs(surface.Z-center.Z)<10 && normal.Z>.5,TEXT("수면 삼각형 중심과 공간 검색 높이 일치"));
        ++sampled;
    }
    FVector outside;
    FVector normal;
    record(!FindSurface(FVector(1.e7,1.e7,0),outside,normal),TEXT("수면 밖 지형을 물로 판정하지 않음"));
    auto const saved = _settings;
    _settings = GetTODDefaults();
    auto const shallow = DepthResponse(0);
    auto const middle = DepthResponse(.3F);
    auto const deep = DepthResponse(1);
    record(shallow.X<middle.X && middle.X<deep.X,TEXT("깊이 증가에 따른 파문 확대 곡선"));
    record(shallow.Y<middle.Y && deep.Y<middle.Y,TEXT("중간 깊이보다 깊은 물에서는 높은 물방울 제한"));
    _settings[TEXT("WaterDepthEnabled")] = 0;
    record(DepthResponse(1).Equals(FVector2D(1,1)),TEXT("깊이 보정 끄기"));
    _settings[TEXT("WaterDepthEnabled")] = 1;
    _settings[TEXT("WaterDepthInfluence")] = 0;
    record(DepthResponse(.3F).Equals(FVector2D(1,1)),TEXT("깊이 영향도 0은 기본 반응 유지"));
    _settings[TEXT("WaterDepthInfluence")] = 1;
    FVector ground;
    record(FindWalkableLocation(ground),TEXT("실제로 걸을 수 있는 얕은 물 지점 검색"));
    if (FindWalkableLocation(ground))
    {
        record(Emit(ground,2,1),TEXT("수면 잔물결과 물방울 생성"));
        record(_rings->GetInstanceCount()==192 && _droplets->GetInstanceCount()==200,TEXT("효과 풀의 인스턴스 수 상한"));
        _settings[TEXT("WaterFootStrength")] = 0;
        record(!Emit(ground,2,1),TEXT("발걸음 강도 0에서 발 효과 제외"));
        _settings[TEXT("WaterFootStrength")] = 1;
        _settings[TEXT("WaterLandingStrength")] = 0;
        record(!Emit(ground,4,1),TEXT("착지 강도 0에서 착지 효과 제외"));
        _settings[TEXT("WaterLandingStrength")] = 1;
        _settings[TEXT("WaterCharacter")] = 0;
        record(!Emit(ground,2,1),TEXT("캐릭터 물 반응 끄기"));
        _settings[TEXT("WaterCharacter")] = 1;
        _settings[TEXT("WaterEnabled")] = 0;
        record(!Emit(ground,0,1) && !Emit(ground,2,1),TEXT("전체 수면 반응 끄기"));
        _settings[TEXT("WaterEnabled")] = 1;
        _settings[TEXT("WaterSplash")] = 0;
        record(!Emit(ground,4,1),TEXT("물튀김 강도 0이면 캐릭터 효과 생성하지 않음"));
    }
    ClearEffects();
    record(GetActiveDroplets()==0,TEXT("효과 해제 시 남은 물방울 정리"));
    _settings = saved;
    auto const report = MakeShared<FJsonObject>();
    report->SetBoolField(TEXT("passed"),passed);
    report->SetArrayField(TEXT("checks"),checks);
    report->SetNumberField(TEXT("sources"),_data->_sources.Num());
    report->SetNumberField(TEXT("triangles"),_data->_triangles.Num());
    report->SetNumberField(TEXT("grid_cells"),_grid.Num());
    auto const directory = FPaths::ProjectSavedDir()/TEXT("WaterVerification");
    IFileManager::Get().MakeDirectory(*directory,true);
    FString json;
    FJsonSerializer::Serialize(report,TJsonWriterFactory<>::Create(&json));
    FFileHelper::SaveStringToFile(json,*(directory/TEXT("surface.json")),FFileHelper::EEncodingOptions::ForceUTF8WithoutBOM);
    return passed;
#else
    return true;
#endif
}
