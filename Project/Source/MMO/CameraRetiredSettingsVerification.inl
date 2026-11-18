// 버전 5에서 내보낸 나머지 카메라 값은 폐기 옵션과 분리해 보존한다.
FCameraSettingsPreset::Save(path, initial, error);
FFileHelper::LoadFileToString(json, *path);
FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), root);
if (root.IsValid())
{
	auto const object = root->GetObjectField(TEXT("settings"));
    object->RemoveField(TEXT("OcclusionDisplay"));
    object->RemoveField(TEXT("DragYawLock"));
    object->RemoveField(TEXT("DragPitchLock"));
    object->RemoveField(TEXT("Projection"));
    object->RemoveField(TEXT("OrthoWidth"));
	record(!object->HasField(TEXT("NearGuard")) && !object->HasField(TEXT("NearFade"))
		&& !object->HasField(TEXT("NearMargin")) && !object->HasField(TEXT("NearRelease")),
		TEXT("현재 내보내기에는 폐기한 근접 옵션이 없음"));
	root->SetNumberField(TEXT("version"), 4);
	FJsonSerializer::Serialize(root.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
	FFileHelper::SaveStringToFile(json, *path);
	record(FCameraSettingsPreset::Load(path, loaded, error) && loaded.OrderIndependentCompareEqual(initial),
		TEXT("버전 4 파일의 모든 기존 값 보존"));
	root->SetNumberField(TEXT("version"), 5);
	object->SetNumberField(TEXT("NearGuard"), 1);
	object->SetNumberField(TEXT("NearFade"), 1);
	object->SetNumberField(TEXT("NearMargin"), 27);
	object->SetNumberField(TEXT("NearRelease"), .8);
	FJsonSerializer::Serialize(root.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
	FFileHelper::SaveStringToFile(json, *path);
	record(FCameraSettingsPreset::Load(path, loaded, error) && loaded.OrderIndependentCompareEqual(initial),
		TEXT("버전 5 파일은 근접 옵션만 제외하고 나머지 값 보존"));
	object->SetNumberField(TEXT("NearGuard"), .5);
	FJsonSerializer::Serialize(root.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
	FFileHelper::SaveStringToFile(json, *path);
	record(!FCameraSettingsPreset::Load(path, loaded, error) && loaded.OrderIndependentCompareEqual(initial),
		TEXT("잘못된 이전 선택값은 거부하고 현재 값 보존"));
	object->SetNumberField(TEXT("NearGuard"), 1);
	object->RemoveField(TEXT("NearFade"));
	object->SetNumberField(TEXT("UnknownNearOption"), 1);
	FJsonSerializer::Serialize(root.ToSharedRef(), TJsonWriterFactory<>::Create(&json));
	FFileHelper::SaveStringToFile(json, *path);
	record(!FCameraSettingsPreset::Load(path, loaded, error), TEXT("버전 5도 알려지지 않은 항목은 거부"));
}
else
{
	record(false, TEXT("이전 버전 호환 검사 파일 읽기"));
}
FCameraSettingsPreset::Save(path, initial, error);
