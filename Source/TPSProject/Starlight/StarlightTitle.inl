// Drawn in StarlightHUD.cpp with the same design coordinates as the research screen.
const FName LaunchButton(TEXT("StartRecovery"));
const FName GuideButton(TEXT("FieldGuide"));
const FName BackButton(TEXT("ReturnToTitle"));
const FName SkipButton(TEXT("SkipArrival"));

// Batch the star field, glow falloffs and mineral facets by depth plane.
struct FTitleMesh
{
	const FDisplay& UI;
	TArray<FSlateVertex> Vertices;
	TArray<SlateIndex> Indices;

	explicit FTitleMesh(const FDisplay& InUI) : UI(InUI) {}
	SlateIndex Vertex(FVector2f P, FLinearColor Color)
	{
		return Vertices.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
			UI.Geometry.GetAccumulatedRenderTransform(), P*UI.Scale, FVector2f(.5f,.5f),Color.ToFColor(true)));
	}

	void Face(SlateIndex A, SlateIndex B, SlateIndex C)
	{
		Indices.Add(A); Indices.Add(B); Indices.Add(C);
	}

	void Glow(float X, float Y, float W, float H, FLinearColor Color, float Tilt=0)
	{
		const SlateIndex Center = Vertex({X,Y},Color);
		for (int32 I=0; I<=48; ++I)
		{
			const float A=I*UE_TWO_PI/48;
			const FVector2f D=FVector2f(W*FMath::Cos(A),H*FMath::Sin(A)).GetRotated(Tilt);
			const SlateIndex J=Vertex(FVector2f(X,Y)+D,Alpha(Color,0));
			if (I>0) { Face(Center,J-1,J); }
		}
	}

	void Star(float X, float Y, float R, FLinearColor C)
	{
		const SlateIndex Center=Vertex({X,Y},C);
		for (int32 I=0; I<8; ++I)
		{
			const float A=I*UE_PI*.25f;
			const float Length = (I%2) ? R*.32f : R;
			Vertex({X+Length*FMath::Cos(A),Y+Length*FMath::Sin(A)},C);
			Face(Center,Center+1+I,Center+1+(I+1)%8);
		}
	}

	void Flush()
	{
		FSlateDrawElement::MakeCustomVerts(UI.Elements,++UI.Layer,FSlateResourceHandle(),Vertices,Indices,nullptr,0,0);
		Vertices.Reset();
		Indices.Reset();
	}
};

void DrawSky(const FDisplay& UI, float W, float H, float T, float CX, float CY)
{
	UI.Fade(0,0,W,H,FLinearColor(.002f,.004f,.021f),FLinearColor(.032f,.018f,.095f));
	FTitleMesh Sky(UI);
	Sky.Glow(CX+30,CY,724,558,FLinearColor(.10f,.11f,.56f,.66f),-21);
	Sky.Glow(CX-110,CY+127,810,173,Alpha(Iris,.26f),-32);
	Sky.Glow(CX+65,CY+26,565,92,Alpha(Ice,.13f),-32);
	Sky.Glow(W*.13f,H*.48f,W*.41f,H*.59f,Alpha(Iris,.09f));
	Sky.Glow(CX,H*.95f,940,235,FLinearColor(.22f,.11f,.51f,.85f));
	FRandomStream Stars(1738);
	for (int32 I=0; I<780; ++I)
	{
		const float X=Stars.FRand()*W;
		const float Y=Stars.FRand()*H;
		const float V=.61f+.35f*FMath::Sin(T*(.5f+Stars.FRand())+I);
		const float Size=I%37==0 ? 2.5f+V*3 : .48f+Stars.FRand()*1.25f;
		const FLinearColor Tint=I%7==0 ? Amber : Snow;
		if (I%37==0) { Sky.Glow(X,Y,Size*3,Size*3,Alpha(Tint,V*.29f)); }
		Sky.Star(X,Y+FMath::Sin(I+T*.26f)*3,Size,Alpha(Tint,V));
	}
	// A distant ridge and a near one silhouette the orbital horizon.
	for (int32 Layer=0; Layer<2; ++Layer)
	{
		const FLinearColor Edge=Layer ? Night : FLinearColor(.047f,.056f,.173f);
		for (int32 I=0; I<=80; ++I)
		{
			const float X=W*I/80;
			const float D=FMath::Abs(X/W-.69f);
			const float Y=H-(Layer ? 37 : 78)-D*72+Stars.FRandRange(-18,18)+18*FMath::Sin(.42f*I+Layer);
			const SlateIndex J=Sky.Vertex({X,Y},Edge);
			Sky.Vertex({X,H},Night);
			if (I>0) { Sky.Face(J-2,J-1,J); Sky.Face(J,J-1,J+1); }
		}
	}
	Sky.Flush();
	for (int32 I=0; I<3; ++I)
	{
		const float P=FMath::Fmod(T*.17f+I*.33f,1.f);
		const float X=CX+425-1030*P;
		const float Y=CY-345+492*P-I*63;
		const float Opacity=.7f*FMath::Sin(UE_PI*P);
		UI.Line({X,Y},{X+74,Y-35},Alpha(Ice,.38f*Opacity));
		UI.Diamond(X,Y,4,Alpha(Snow,Opacity));
	}
}

void DrawPrism(FTitleMesh& Mesh, FVector2f Center, float Radius, float Spin, float Tilt)
{
	// Orthographic projection of a cut hexagonal crystal. Sort translucent facets back to front.
	const auto Project=[&](FVector3f P)
	{
		return Center+FVector2f(P.X,P.Y*.16f-P.Z).GetRotated(Tilt)*Radius;
	};
	struct FFacet
	{
		FVector3f A,B,C;
		FLinearColor CA,CB,CC;
		float Depth() const { return A.Y+B.Y+C.Y; }
	};
	TArray<FFacet,TInlineAllocator<24>> Faces;
	const FVector3f Top(0,0,1.13f), Bottom(0,0,-1.15f);
	const FLinearColor Blue(.035f,.13f,.65f), Violet(.31f,.115f,.85f), Teal(.015f,.81f,.96f);
	for (int32 I=0; I<6; ++I)
	{
		const auto Corner=[&](int32 J,bool Upper)
		{
			const float A=Spin+UE_TWO_PI*J/6+(Upper ? .23f : 0);
			const float R=Upper ? .55f : .44f;
			return FVector3f(R*FMath::Cos(A),R*FMath::Sin(A),Upper ? .45f : -.36f);
		};
		const FVector3f A=Corner(I,true), B=Corner(I+1,true), C=Corner(I,false), D=Corner(I+1,false);
		const float Phase=.5f+.5f*FMath::Cos(Spin+I*UE_TWO_PI/6);
		const FLinearColor Light=FMath::Lerp(Teal,Iris,Phase);
		const FLinearColor Dark=FMath::Lerp(Blue,Violet,Phase);
		Faces.Add({Top,A,B,Snow,Light,I%2 ? Ice : Dark});
		Faces.Add({A,B,C,Light,I%2 ? Snow : Teal,Dark});
		Faces.Add({C,D,B,Blue,Light,I%2 ? Dark : Ice});
		Faces.Add({Bottom,D,C,Ice,I%2 ? Blue : Violet,Light});
	}
	Faces.Sort([](const FFacet& A,const FFacet& B){return A.Depth()>B.Depth();});
	for (const FFacet& F : Faces)
	{
		const SlateIndex A=Mesh.Vertex(Project(F.A),F.CA);
		const SlateIndex B=Mesh.Vertex(Project(F.B),F.CB);
		const SlateIndex C=Mesh.Vertex(Project(F.C),F.CC);
		Mesh.Face(A,B,C);
	}
}

void DrawOrrery(const FDisplay& UI, float X, float Y, float T, float Size)
{
	const float R=Size*187;
	const float Spin=T*.29f;
	FTitleMesh Lights(UI);
	Lights.Glow(X,Y,R*1.62f,R*1.62f,Alpha(Ice,.33f));
	Lights.Glow(X,Y,R*.9f,R*1.24f,Alpha(Iris,.76f),12);
	Lights.Flush();
	UI.Arc(X,Y,R,R,Alpha(Ice,.47f));
	UI.Arc(X,Y,R+8,R+8,Alpha(Iris,.7f),1.4f,T*7,133);
	UI.Arc(X,Y,R+8,R+8,Alpha(Amber,.85f),1.4f,T*7+162,104);
	UI.Arc(X,Y,R*1.29f,R*1.29f,Alpha(Iris,.45f));
	UI.Arc(X,Y,R*1.66f,R*.42f,Alpha(Amber,.82f),2,180,180,-22);
	UI.Arc(X,Y,R*1.50f,R*.33f,Alpha(Snow,.6f),1,180,180,-22);
	UI.Arc(X,Y,R*1.34f,R*.49f,Alpha(Ice,.52f),1.5f,180,180,48);
	for (int32 I=0; I<60; ++I)
	{
		const float A=I*UE_TWO_PI/60+T*.045f;
		const FVector2D Dir(FMath::Cos(A),FMath::Sin(A));
		UI.Line(FVector2D(X,Y)+Dir*R*1.26f,FVector2D(X,Y)+Dir*R*(I%5 ? 1.24f : 1.20f),
			Alpha(I%5 ? Iris : Amber,.8f),I%5 ? 1 : 2);
	}
	for (int32 I=0; I<7; ++I)
	{
		const float A=I*UE_TWO_PI/7-T*.083f;
		const float DX=R*1.29f*FMath::Cos(A);
		const float DY=R*1.29f*FMath::Sin(A);
		Lights.Glow(X+DX,Y+DY,35,35,Alpha(Ice,.26f));
		if (I%3==0) { DrawPrism(Lights,{X+DX,Y+DY},18+I,Spin+I,33+I*12); }
		else { Lights.Star(X+DX,Y+DY,I%2 ? 12 : 8,I%2 ? Amber : Snow); }
	}
	const float Bob=FMath::Sin(T*1.4f)*9;
	DrawPrism(Lights,{X,Y+Bob},R*.77f,Spin,12);
	Lights.Glow(X,Y+Bob,R*.66f,R*.66f,Alpha(Ice,.35f));
	Lights.Glow(X,Y+Bob,R*.5f,R*.07f,Alpha(Snow,.8f),-22);
	Lights.Star(X,Y+Bob,27+5*FMath::Sin(T*2),Snow);
	Lights.Flush();
	UI.Arc(X,Y,R*1.34f,R*.49f,Alpha(Ice,.7f),1.5f,0,180,48);
	UI.Arc(X,Y,R*1.50f,R*.33f,Alpha(Snow,.76f),1,0,180,-22);
	UI.Arc(X,Y,R*1.66f,R*.42f,Amber,2,0,180,-22);
	const FVector2f P=FVector2f(R*1.66f*FMath::Cos(Spin*2),R*.42f*FMath::Sin(Spin*2)).GetRotated(-22);
	if (FMath::Sin(Spin*2)>0 || FMath::Abs(P.X)>R*.43f)
	{
		Lights.Glow(X+P.X,Y+P.Y,48,48,Alpha(Amber,.65f));
		Lights.Star(X+P.X,Y+P.Y,17,Amber);
		Lights.Flush();
	}
}

void DrawTitle(const FDisplay& UI, float W, float H, const AStarlightCharacter& Pilot)
{
	const float T=Pilot.GetTitleTime();
	const float X=W*.5f-535, Y=H*.5f;
	const float CX=W*.5f+265, CY=Y-18;
	const float Arrival=Pilot.GetApproachTime();
	const float Zoom=FMath::SmoothStep(0.f,.75f,Arrival);
	DrawSky(UI,W,H,T,CX,CY);
	DrawOrrery(UI,CX-Zoom*265,CY,T,1+Zoom*.52f);
	UI.Fade(0,0,X+562,H,Alpha(Night,.86f),Alpha(Night,0));
	const float Left=X-680*FMath::SmoothStep(0.f,.55f,Arrival);
	UI.Emblem(Left+21,Y-165,20,Amber,T);
	UI.Label(Left+57,Y-177,TEXT("궤도 정비창    /    전력 복구 임무"),Amber,14,true);
	const FString Title(TEXT("별빛 회수반"));
	UI.Label(Left-5,Y-123,Title,Alpha(Iris,.45f),63,true);
	UI.Label(Left-5,Y-128,Title,Snow,63,true);
	UI.Label(Left-3,Y-128,Title,Snow,63,true);
	UI.Label(Left+2,Y-9,TEXT("흩어진 별빛을 모아 온실의 전력을 복구하세요."),Fog,15);
	const bool bStart=UI.IsOver(Left,Y+76,315,62);
	const bool bGuide=UI.IsOver(Left,Y+151,315,50);
	UI.Fade(Left,Y+76,315,62,bStart ? Snow : Iris,bStart ? Mint : Ice,12);
	UI.Diamond(Left+32,Y+107,11,Night);
	UI.Label(Left+59,Y+92,TEXT("게임 시작"),Night,18,true);
	UI.Box(Left+235,Y+92,61,30,7,Alpha(Night,.14f));
	UI.Label(Left+265,Y+97,TEXT("Enter"),Night,12,true,true);
	UI.PanelAt(Left,Y+151,315,50,bGuide ? Raised : Panel,bGuide ? Iris : Stroke,11);
	UI.Label(Left+59,Y+164,TEXT("조작 안내"),bGuide ? Snow : Fog,15,true);
	UI.Arc(Left+32,Y+176,10,10,Iris,1.5f);
	UI.Label(Left+32,Y+166,TEXT("?"),Iris,12,true,true);
	UI.Key(Left+249,Y+165,33,TEXT("H"),Iris);
	if (Pilot.GetOpening()==EStarlightOpening::Title)
	{
		UI.HitBox(Left,Y+76,315,62,LaunchButton);
		UI.HitBox(Left,Y+151,315,50,GuideButton);
	}
	else if (Pilot.GetOpening()==EStarlightOpening::Guide)
	{
		UI.Rect(0,0,W,H,Alpha(Night,.76f));
		const float MX=W*.5f;
		UI.PanelAt(MX-312,Y-244,624,488,Night,Iris,18);
		UI.Emblem(MX-262,Y-192,22,Iris,T);
		UI.Label(MX-222,Y-213,TEXT("조작 안내"),Snow,23,true);
		Constellation(UI,MX+50,Y-192,.8f,T);
		const TCHAR* Keys[]={TEXT("W A S D"),TEXT("Space"),TEXT("우클릭"),TEXT("좌클릭"),TEXT("E"),TEXT("R"),TEXT("Tab")};
		const TCHAR* Tips[]={TEXT("이동"),TEXT("점프  ·  공중에서 한 번 더 누르면 이단 점프"),
			TEXT("누르는 동안 확대 조준"),TEXT("한 번 누르면 발사  ·  누르고 있으면 자동 연사"),
			TEXT("보급기 앞에서 길게 눌러 예비 셀 충전"),TEXT("예비 셀을 사용해 장전"),TEXT("장비 연구 열기  ·  원하는 장비를 클릭해 강화")};
		for (int32 I=0; I<UE_ARRAY_COUNT(Keys); ++I)
		{
			const float Row=Y-148+I*40;
			UI.Rect(MX-270,Row,540,1,Stroke);
			UI.Key(MX-265,Row+10,84,Keys[I],Ice);
			UI.Label(MX-155,Row+9,Tips[I],Snow,12);
		}
		UI.Fade(MX-120,Y+160,240,47,UI.IsOver(MX-120,Y+160,240,47) ? Snow : Iris,Ice,9);
		UI.Label(MX,Y+172,TEXT("돌아가기    ·    Enter"),Night,13,true,true);
		UI.HitBox(MX-120,Y+160,240,47,BackButton);
	}
}

void DrawArrival(const FDisplay& UI, float W, float H, const AStarlightCharacter& Pilot)
{
	const float A=Pilot.GetApproachTime();
	const float End=AStarlightCharacter::ApproachDuration;
	const float Amount=1-FMath::SmoothStep(End-1.1f,End,A);
	if (A<.75f) { DrawTitle(UI,W,H,Pilot); }
	else
	{
		UI.Rect(0,0,W,46*Amount,Night);
		UI.Rect(0,H-46*Amount,W,46*Amount,Night);
		const float K=FMath::SmoothStep(.94f,1.6f,A)*(1-FMath::SmoothStep(3.46f,4.48f,A));
		if (K>0)
		{
			const float X=72-42*(1-K), Y=H-207;
			UI.Fade(0,Y-22,550,157,Alpha(Night,.94f*K),Alpha(Night,0));
			UI.Diamond(X+8,Y+16,10,Alpha(Ice,K));
			UI.Label(X+33,Y+4,TEXT("구역 01    /    궤도 정비창"),Alpha(Ice,K),13,true);
			UI.Label(X,Y+33,TEXT("정비 구역"),Alpha(Snow,K),28,true);
			UI.Label(X,Y+87,TEXT("누적 에너지 200를 모아 온실 연결문을 여세요."),Alpha(Snow,K),13);
		}
	}
	const float Flash=A<.75f ? FMath::SmoothStep(.32f,.75f,A) : 1-FMath::SmoothStep(.75f,1.3f,A);
	if (Flash>0) { UI.Rect(0,0,W,H,Alpha(FLinearColor(.64f,.81f,1.f),Flash)); }
	if (A>.85f && A<End-.3f)
	{
		const bool Over=UI.IsOver(W-227,H-99,191,42);
		UI.PanelAt(W-227,H-99,191,42,Over ? Raised : Panel);
		UI.Key(W-215,H-89,57,TEXT("Space"),Ice);
		UI.Label(W-145,H-89,TEXT("건너뛰기"),Snow,12,true);
		UI.HitBox(W-227,H-99,191,42,SkipButton);
	}
}
