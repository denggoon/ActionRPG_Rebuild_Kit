	auto const plum = FLinearColor(.044F,.036F,.048F);
	auto const trim = FLinearColor(.117F,.063F,.085F);
	auto const cloth = FLinearColor(.132F,.071F,.097F);
	auto const hair = FLinearColor(.053F,.027F,.046F);
	auto const skin = FLinearColor(.73F,.60F,.49F);
	auto const dark = FLinearColor(.037F,.033F,.043F);
	auto const armor = FLinearColor(.054F,.045F,.060F);
	auto const spineLow=find(TEXT("spine02"));
	auto const spineMid=find(TEXT("spine01"));
	auto const spineTop=find(TEXT("spine"));
	auto const neck=find(TEXT("neck"));
	if (spineLow==INDEX_NONE || spineMid==INDEX_NONE || spineTop==INDEX_NONE || neck==INDEX_NONE)
	{
		return false;
	}
	auto const hip=pivot(pelvis);
	auto const headBase=pivot(head);
	auto const loc=[&](FVector const& base,double const width,double const depth,double const height)
	{
		return base+right*width+forward*depth+up*height;
	};
	// 가슴판과 허리 단면을 따로 잡아 목이 드러나고 몸통이 자연스럽게 좁아지게 한다.
	loft({{loc(hip,0,-1,-12),.10,.10,pelvis},{loc(hip,0,-1,-8),6.0,5.5,pelvis},
		{loc(hip,0,-1,-3),11.7,7.6,pelvis},{loc(hip,0,-1,1.5),12.4,7.4,pelvis},
		{loc(hip,0,-1.4,6),9.8,6.6,pelvis},{loc(hip,0,-1.5,8),.10,.10,pelvis}},plum,forward,.78);
	loft({{loc(hip,0,-1.2,4),9.8,6.6,pelvis},{loc(hip,0,-1.5,8),9.7,6.5,pelvis},
		{loc(hip,0,-2.8,13),8.6,6.15,spineLow},{loc(hip,0,-4.0,19),9.9,6.85,spineMid},
		{loc(hip,0,-3.9,24),12.6,9.05,spineMid},{loc(hip,0,-4.9,28),13.6,8.48,spineTop},
		{loc(hip,0,-5.8,32),12.6,6.5,spineTop},{loc(hip,0,-6.2,34.7),6.0,4.85,spineTop},
		{loc(hip,0,-6.1,35.5),4.5,4.08,neck}},plum,forward,.83);
	auto const neckBase=pivot(neck);
	loft({{loc(neckBase,0,0,-3),.1,.1,neck},{loc(neckBase,0,0,-1),5.0,4.6,neck},
		{loc(neckBase,0,0,3),4.1,3.9,neck},{loc(neckBase,0,0,7),3.4,3.5,neck},
		{loc(neckBase,0,0,9),.1,.1,head}},dark,forward,.78);
	loft({{loc(headBase,0,3.3,-1),.10,.10,head},{loc(headBase,0,3.3,0),3.0,3.0,head},
		{loc(headBase,0,2.9,4),5.1,5.1,head},{loc(headBase,0,1.5,10),6.9,6.7,head},
		{loc(headBase,0,.1,16),7.6,7.4,head},{loc(headBase,0,-.7,21),5.9,6.0,head},
		{loc(headBase,0,-1,24),.10,.10,head}},skin,forward);
	// 머리카락 선을 두피 표면 자체에 만들어 앞머리가 얼굴 위에서 따로 뜨지 않게 한다.
	constexpr int32 scalpRows=24;
	constexpr int32 scalpSides=72;
	TArray<FPoint> scalp;
	auto const scalpPoint = [&](double const theta,double const ratio)
	{
		auto const fore=FMath::Cos(theta);
		auto const lateral=FMath::Sin(theta);
		auto const fringe=FMath::SmoothStep(-.25,.82,lateral)*FMath::SmoothStep(-.35,.55,fore);
		auto const edge=2.04-1.13*FMath::SmoothStep(-.45,.97,fore)+1.21*fringe;
		auto const phi=FMath::Lerp(.004,edge,ratio);
		auto const radius=FMath::Sin(phi);
		return loc(headBase,8.42*lateral*radius,.45+8.30*fore*radius,13.4+12.6*FMath::Cos(phi));
	};
	for (int32 row=0;row<=scalpRows;++row)
	{
		auto const ratio=static_cast<double>(row)/scalpRows;
		for (int32 column=0;column<scalpSides;++column)
		{
			auto const angle=2*PI*column/scalpSides;
			auto const position=scalpPoint(angle,ratio);
			auto const normal=(position-loc(headBase,0,.45,13.4)).GetSafeNormal();
			scalp.Add(vertex(position,normal,head,head,0));
		}
	}
	for (int32 row=0;row<scalpRows;++row)
	{
		for (int32 column=0;column<scalpSides;++column)
		{
			auto const next=(column+1)%scalpSides;
			triangle(scalp[row*scalpSides+column],scalp[(row+1)*scalpSides+column],scalp[row*scalpSides+next],hair);
			triangle(scalp[row*scalpSides+next],scalp[(row+1)*scalpSides+column],scalp[(row+1)*scalpSides+next],hair);
		}
	}
	for (int32 strand=0; strand<3; ++strand)
	{
		auto const lateral=static_cast<double>(strand-1);
		auto const sweep=11.2+lateral*2.8;
		auto const first=find(FString::Printf(TEXT("hair_%d_00"),strand));
		auto const middle=find(FString::Printf(TEXT("hair_%d_01"),strand));
		auto const last=find(FString::Printf(TEXT("hair_%d_02"),strand));
		if (first==INDEX_NONE || middle==INDEX_NONE || last==INDEX_NONE)
		{
			return false;
		}
		loft({{loc(headBase,lateral*3.2,-4.25,22-lateral*lateral*2),.10,.10,head},
			{loc(headBase,lateral*4.55,-5.80,15),4.25,2.7,head},
			{loc(headBase,lateral*5.6,-6.15,5),4.85,3.05,head},
			{loc(headBase,lateral*6.9+sweep*.32,-9.15,-8),5.25,2.94,first},
			{loc(headBase,lateral*7.6+sweep*.82,-15.8,-21),5.1,2.33,middle},
			{loc(headBase,lateral*8.6+sweep*1.18,-20.0,-32+lateral*2),4.1,1.92,last},
			{loc(headBase,lateral*8.4+sweep*1.20-1.1,-21.3,-40+lateral*3),2.20,.95,last},
			{loc(headBase,lateral*7.3+sweep*.96-2.6,-21.9,-46+lateral*5),.10,.10,last}},hair,forward,.96);
	}
	loft({{loc(hip,0,-1.2,2.8),10.4,7.4,pelvis},{loc(hip,0,-1.2,3.1),11.75,8.15,pelvis},
		{loc(hip,0,-1.6,6.6),11.45,7.65,pelvis},{loc(hip,0,-1.6,6.9),10.1,6.65,pelvis}},trim,forward,.76);
	auto const panel=[&](double const sign,bool const front,FString const& prefix)
	{
		auto const first=find(prefix+TEXT("00"));
		auto const second=find(prefix+TEXT("01"));
		auto const third=find(prefix+TEXT("02"));
		if (first==INDEX_NONE || second==INDEX_NONE || third==INDEX_NONE)
		{
			return;
		}
		auto const depth=front ? 1.0 : -1.0;
		loft({{loc(hip,sign*6.5,depth*4.85,4.8),5.2,.94,pelvis},
			{loc(hip,sign*7.7,depth*6.1,2.1),6.15,1.35,pelvis},
			{loc(hip,sign*10.7,depth*9.4,-12),7.2,1.55,first},
			{loc(hip,sign*(front ? 12.6 : 12.4),depth*(front ? 11.6 : 10.6),front ? -24 : -30),front ? 7.35 : 8.15,1.18,second},
			{loc(hip,sign*(front ? 13.7 : 15.0),depth*(front ? 12.65 : 14.6),front ? -31 : -57),front ? 7.25 : 8.85,.66,front ? second : third},
			{loc(hip,sign*(front ? 13.9 : 16.4),depth*(front ? 12.8 : 15.3),front ? -31.8 : -69),front ? 6.85 : 8.4,.37,front ? second : third}},cloth,forward,.59);
	};
	panel(1,true,TEXT("robe_l_front_"));
	panel(-1,true,TEXT("robe_r_front_"));
	panel(1,false,TEXT("robe_l_back_"));
	panel(-1,false,TEXT("robe_r_back_"));
	for (auto const& side : {FString(TEXT("left")),FString(TEXT("right"))})
	{
		auto const upper=find(side+TEXT("arm"));
		auto const elbow=find(side+TEXT("forearm"));
		auto const wrist=find(side+TEXT("hand"));
		auto const thigh=find(side+TEXT("upleg"));
		auto const knee=find(side+TEXT("leg"));
		auto const foot=find(side+TEXT("foot"));
		if (upper==INDEX_NONE || elbow==INDEX_NONE || wrist==INDEX_NONE || thigh==INDEX_NONE || knee==INDEX_NONE || foot==INDEX_NONE)
		{
			return false;
		}
		auto const segment=[&](int32 const first,int32 const second,double const width,double const depth,
			double const start,double const end,bool const inverse)
		{
			auto const at=[&](double const t) { return FMath::Lerp(pivot(first),pivot(second),t); };
			loft({{at(start),width*.66,depth*.68,first},{at(start+.052),width*.91,depth*.9,first},
				{at(inverse ? .64 : .30),width,depth,first},
				{at(.72),width*(inverse ? .98 : .78),depth*(inverse ? .94 : .79),first},
				{at(end-.035),width*.63,depth*.70,first},{at(end),width*.55,depth*.58,first}},plum,forward,.88);
		};
		block(pivot(upper),up,FVector(3.4,3.7,4.2),upper,dark);
		auto const armAxis=(pivot(elbow)-pivot(upper)).GetSafeNormal();
		loft({{pivot(upper)-armAxis*4.4,.12,.12,upper},{pivot(upper)-armAxis*2.1,4.55,4.5,upper},
			{pivot(upper)+armAxis*1.2,5.0,5.1,upper},{pivot(upper)+armAxis*5.0,4.53,4.55,upper},
			{pivot(upper)+armAxis*6.5,3.5,3.8,upper}},armor,forward,.77);
		block(pivot(elbow),up,FVector(2.9,3.35,3.0),elbow,dark);
		block(pivot(elbow)+(side==TEXT("left") ? right : -right)*2.55,right,FVector(2.12,2.18,1.15),elbow,trim);
		block(pivot(knee),up,FVector(4.1,4.15,4.75),knee,dark);
		block(pivot(knee)+forward*3.35,forward,FVector(3.40,3.4,1.92),knee,trim);
		segment(upper,elbow,4.0,4.2,.22,.88,false);
		segment(elbow,wrist,3.6,3.9,.13,.96,false);
		segment(thigh,knee,6.9,6.65,.05,.87,false);
		segment(knee,foot,5.05,5.55,.12,.93,false);
		auto const palmAxis=(pivot(wrist)-pivot(elbow)).GetSafeNormal();
		auto const across=FVector::CrossProduct(forward,palmAxis).GetSafeNormal();
		loft({{pivot(wrist)-palmAxis*.35,1.42,1.14,wrist},{pivot(wrist)+palmAxis*1.35,2.15,1.22,wrist},
			{pivot(wrist)+palmAxis*3.9,2.42,1.18,wrist},{pivot(wrist)+palmAxis*5.35,1.86,.83,wrist}},skin,forward,.68);
		for (int32 finger=0; finger<4; ++finger)
		{
			auto const point=pivot(wrist)+palmAxis*(4.1-(finger==3 ? .65 : 0.0))+across*((finger-1.5)*1.07);
			auto const length=3.45-FMath::Abs(finger-1)*.49;
			loft({{point,.62,.60,wrist},{point+palmAxis*1.1,.61,.57,wrist},
				{point+palmAxis*(length*.73)+forward*.65,.50,.48,wrist},
				{point+palmAxis*length+forward*1.3,.12,.12,wrist}},skin,forward);
		}
		auto const thumb=pivot(wrist)+palmAxis*1.85-across*1.65;
		loft({{thumb,.88,.74,wrist},{thumb-across*1.25+palmAxis*1.15,.79,.70,wrist},
			{thumb-across*1.62+palmAxis*2.75+forward*.74,.12,.12,wrist}},skin,forward);
		auto const& anklePoint=pivot(foot);
		auto const ground=FMath::Min(bounds.Origin.Z-extent.Z+1.0,anklePoint.Z-8.0);
		auto const heel=FVector(anklePoint.X,anklePoint.Y,ground);
		loft({{heel+forward*3.4+up*.30,3.6,7.1,foot},{heel+forward*3.7+up*.80,4.0,7.9,foot},
			{heel+forward*3.8+up*2.3,4.05,7.75,foot},{heel+forward*3.1+up*4.7,3.78,6.8,foot},
			{heel+forward*1.1+up*7.8,3.12,4.25,foot},{anklePoint+up*1.4,2.86,3.12,foot},
			{anklePoint+up*4.2,2.88,3.11,foot}},skin,forward,.61);
	}
