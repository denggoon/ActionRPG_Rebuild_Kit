	FString json;
	if (!FFileHelper::LoadFileToString(json, *FPaths::ProjectDir().Append(TEXT("Scripts/Characters/SeoyoonMannequinParts.json"))))
	{
		return false;
	}
	TArray<TSharedPtr<FJsonValue>> parts;
	if (!FJsonSerializer::Deserialize(TJsonReaderFactory<>::Create(json), parts) || parts.Num() != 56)
	{
		return false;
	}
	auto const neck = find(TEXT("neck"));
	auto const chest = find(TEXT("spine02"));
	auto const waist = find(TEXT("spine"));
	if (neck == INDEX_NONE || chest == INDEX_NONE || waist == INDEX_NONE)
	{
		return false;
	}
	auto const fromModel = [&](FVector const& point)
	{
		return right * point.X - forward * point.Y + up * point.Z;
	};
	auto const height = FMath::Clamp(extent.Z * 2 / 173.0, .65, 1.25);
	struct FAnchor
	{
		double _height;
		FVector _center;
		int32 _bone;
	};
	TArray<FAnchor> const torso = {
		{92, pivot(pelvis) - up * (5 * height), pelvis},
		{105, pivot(pelvis) + up * (4 * height), pelvis},
		{116, pivot(waist) + up * (6 * height), waist},
		{133, pivot(chest) + up * (3 * height), chest},
		{142, pivot(neck), neck},
		{149, pivot(head), head},
	};
	struct FLimb
	{
		FVector _source;
		FVector _target;
		FVector _axis;
		FQuat _rotation;
		double _lengthScale;
	};
	auto const limb = [&](FVector const& start, FVector const& end, int32 const first, int32 const second)
	{
		auto const sourceDirection = fromModel(end - start);
		auto const targetDirection = pivot(second) - pivot(first);
		return FLimb{start, pivot(first), sourceDirection.GetSafeNormal(),
			FQuat::FindBetweenVectors(sourceDirection, targetDirection), targetDirection.Length() / sourceDirection.Length()};
	};
	auto const placeLimb = [&](FLimb const& fit, FVector const& point)
	{
		auto const offset = fromModel(point - fit._source);
		auto const along = FVector::DotProduct(offset, fit._axis) * fit._axis;
		return fit._target + fit._rotation.RotateVector(along * fit._lengthScale + (offset - along) * height);
	};
	auto const vector = [](TArray<TSharedPtr<FJsonValue>> const& values, int32 const offset = 0)
	{
		return FVector(values[offset]->AsNumber(), values[offset + 1]->AsNumber(), values[offset + 2]->AsNumber());
	};
	for (auto const& part : parts)
	{
		auto const data = part->AsObject();
		auto const label = data->GetStringField(TEXT("name"));
		auto const left = label.StartsWith(TEXT("좌"));
		auto const rightSide = label.StartsWith(TEXT("우"));
		auto const side = rightSide ? FString(TEXT("left")) : FString(TEXT("right"));
		auto const sign = rightSide ? 1.0 : -1.0;
		auto const hair = label.Contains(TEXT("머리")) || label.Contains(TEXT("헤어"));
		auto const lock = label.Contains(TEXT("뒤쪽 머리 다발"));
		auto const robePanel = label.Contains(TEXT("로브"));
		auto const face = label == TEXT("얼굴");
		auto const arm = label.Contains(TEXT("어깨")) || label.Contains(TEXT("위팔")) || label.Contains(TEXT("팔꿈치"));
		auto const forearm = label.Contains(TEXT("아래팔")) || label.Contains(TEXT("손")) || label.Contains(TEXT("엄지"));
		auto const leg = label.Contains(TEXT("허벅지")) || label.Contains(TEXT("무릎")) || label.Contains(TEXT("정강이"));
		auto const boot = label.Contains(TEXT("부츠"));
		auto const armBone = find(side + TEXT("arm"));
		auto const elbowBone = find(side + TEXT("forearm"));
		auto const wristBone = find(side + TEXT("hand"));
		auto const thighBone = find(side + TEXT("upleg"));
		auto const kneeBone = find(side + TEXT("leg"));
		auto const ankleBone = find(side + TEXT("foot"));
		if (FMath::Min(FMath::Min3(armBone, elbowBone, wristBone), FMath::Min3(thighBone, kneeBone, ankleBone)) < 0)
		{
			return false;
		}
		auto const upperFit = limb({sign * 14, .5, 136}, {sign * 20.6, 0, 114}, armBone, elbowBone);
		auto const lowerFit = limb({sign * 20.6, 0, 114}, {sign * 24.7, -1.9, 92.3}, elbowBone, wristBone);
		auto const thighFit = limb({sign * 7.5, .85, 91}, {sign * 10.7, -.8, 55.8}, thighBone, kneeBone);
		auto const shinFit = limb({sign * 10.7, -.8, 55.8}, {sign * 13.3, .5, 14.9}, kneeBone, ankleBone);
		auto const prefix = lock ? FString::Printf(TEXT("hair_%d_"), left ? 0 : rightSide ? 2 : 1)
			: robePanel ? FString::Printf(TEXT("robe_%s_%s_"), rightSide ? TEXT("l") : TEXT("r"),
				label.Contains(TEXT("앞")) ? TEXT("front") : TEXT("back")) : FString{};
		TArray<int32> const extra = {find(prefix + TEXT("00")), find(prefix + TEXT("01")), find(prefix + TEXT("02"))};
		if ((lock || robePanel) && extra.Contains(INDEX_NONE))
		{
			return false;
		}
		auto const map = [&](FVector const& point)
		{
			if (face || hair)
			{
				return pivot(head) + fromModel(point - FVector(0, 0, 148.5)) * height;
			}
			if (robePanel)
			{
				return torso[1]._center + fromModel(point - FVector(0, 0, 105)) * height;
			}
			if (arm) { return placeLimb(upperFit, point); }
			if (forearm) { return placeLimb(lowerFit, point); }
			if (leg) { return placeLimb(label.Contains(TEXT("정강이")) ? shinFit : thighFit, point); }
			if (boot)
			{
				auto const ground = bounds.Origin.Z - extent.Z;
				auto const z = FMath::Lerp(ground, pivot(ankleBone).Z, point.Z / 14.9);
				return FVector(pivot(ankleBone).X, pivot(ankleBone).Y, z)
					+ fromModel({point.X - sign * 13.3, point.Y - .5, 0}) * height;
			}
			auto next = 1;
			while (next < torso.Num() - 1 && torso[next]._height < point.Z)
			{
				++next;
			}
			auto const& a = torso[next - 1];
			auto const& b = torso[next];
			auto const alpha = (point.Z - a._height) / (b._height - a._height);
			return FMath::Lerp(a._center, b._center, alpha) + fromModel({point.X, point.Y, 0}) * height;
		};
		auto const shade = vector(data->GetArrayField(TEXT("color")));
		TArray<FPoint> points;
		for (auto const& value : data->GetArrayField(TEXT("vertices")))
		{
			auto const& row = value->AsArray();
			auto const p = vector(row);
			auto const q = map(p);
			auto const n = vector(row, 3);
			// 골격 비율에 맞춘 표면에서 법선을 다시 구한다.
			auto const t = FVector::CrossProduct(n, FMath::Abs(n.Z) < .9 ? up : FVector::XAxisVector).GetSafeNormal();
			auto const b = FVector::CrossProduct(n, t);
			auto const normal = FVector::CrossProduct(map(p + b * .01) - q, map(p + t * .01) - q).GetSafeNormal(1.e-12, fromModel(n));
			auto first = pelvis;
			auto second = pelvis;
			auto blend = 0.0;
			if (lock || robePanel)
			{
				auto const start = lock ? head : pelvis;
				auto const distance = (lock ? 153.0 - p.Z : 105.0 - p.Z);
				auto const range = lock ? 40.0 : label.Contains(TEXT("앞")) ? 35.0 : 73.0;
				auto const section = FMath::Clamp(distance * 3 / range, 0.0, 3.0);
				auto const index = FMath::Min(2, FMath::FloorToInt(section));
				first = index == 0 ? start : extra[index - 1];
				second = extra[index];
				blend = section - index;
			}
			else if (face || hair) { first = head; }
			else if (arm) { first = label.Contains(TEXT("팔꿈치")) ? elbowBone : armBone; }
			else if (forearm) { first = label.Contains(TEXT("아래팔")) ? elbowBone : wristBone; }
			else if (leg) { first = label.Contains(TEXT("허벅지")) ? thighBone : kneeBone; }
			else if (boot) { first = ankleBone; }
			else if (label.Contains(TEXT("목"))) { first = neck; }
			else if (label == TEXT("흉부 외장")) { first = chest; }
			else if (label == TEXT("허리 코어"))
			{
				first = waist;
				second = p.Z < 116 ? pelvis : chest;
				blend = FMath::Clamp(FMath::Abs(p.Z - 116) / 18, 0.0, 1.0);
			}
			if (blend == 0)
			{
				second = first;
			}
			points.Add(vertex(q, normal, first, second, blend));
		}
		for (auto const& value : data->GetArrayField(TEXT("triangles")))
		{
			auto const& corners = value->AsArray();
			triangle(points[static_cast<int32>(corners[0]->AsNumber())],
				points[static_cast<int32>(corners[1]->AsNumber())], points[static_cast<int32>(corners[2]->AsNumber())],
				FLinearColor(shade.X, shade.Y, shade.Z));
		}
	}
