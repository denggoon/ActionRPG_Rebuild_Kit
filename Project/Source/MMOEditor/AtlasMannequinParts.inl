	// 제작 파일의 기준 자세 좌표와 대응하는 뼈를 그대로 사용한다.
	auto const file = FPaths::ProjectDir() / TEXT("Scripts/Characters/MannequinParts")
		/ (FPackageName::GetShortName(path) + TEXT(".meshbin"));
	TArray<uint8> bytes;
	if (!FFileHelper::LoadFileToArray(bytes, *file))
	{
		UE_LOG(LogTemp, Error, TEXT("마네킹 파츠 자료를 열 수 없습니다. %s"), *file);
		return false;
	}
	FMemoryReader reader(bytes);
	uint32 magic{}, partCount{};
	reader << magic << partCount;
	if (magic != 0x314c5441 || partCount == 0 || partCount > 512)
	{
		return false;
	}
	for (uint32 part = 0; part < partCount; ++part)
	{
		FString boneName;
		FLinearColor shade;
		uint32 pointCount{}, faceCount{};
		reader << boneName << shade.R << shade.G << shade.B << pointCount << faceCount;
		shade.A = 1;
		auto const bone = skeleton.FindBoneIndex(FName(boneName));
		auto const needed = 24LL * pointCount + 12LL * faceCount;
		if (reader.IsError() || bone == INDEX_NONE || pointCount < 3 || faceCount == 0 ||
			needed > reader.TotalSize() - reader.Tell())
		{
			UE_LOG(LogTemp, Error, TEXT("마네킹 파츠 형식 또는 뼈 불일치 %s %s"), *file, *boneName);
			return false;
		}
		TArray<FPoint> points;
		points.Reserve(pointCount);
		for (uint32 i = 0; i < pointCount; ++i)
		{
			FVector3f position, normal;
			reader << position << normal;
			points.Add(vertex(FVector(position), FVector(normal), bone, bone, 0.0));
		}
		for (uint32 i = 0; i < faceCount; ++i)
		{
			uint32 a{}, b{}, c{};
			reader << a << b << c;
			if (a >= pointCount || b >= pointCount || c >= pointCount)
			{
				return false;
			}
			triangle(points[a], points[b], points[c], shade);
		}
	}
	if (reader.IsError() || reader.Tell() != reader.TotalSize())
	{
		return false;
	}
