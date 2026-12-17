#include "StarlightGame.h"
#include "StarlightSite.h"

#include "Brushes/SlateRoundedBoxBrush.h"
#include "Engine/GameViewportClient.h"
#include "EngineUtils.h"
#include "Fonts/FontMeasure.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "Rendering/DrawElements.h"
#include "Rendering/SlateRenderer.h"
#include "Styling/CoreStyle.h"
#include "Widgets/SLeafWidget.h"

namespace
{
	const FLinearColor Night(.004f,.007f,.026f,.985f);
	const FLinearColor Panel(.009f,.014f,.049f,.94f);
	const FLinearColor Raised(.034f,.047f,.115f,.98f);
	const FLinearColor Stroke(.16f,.205f,.40f,.54f);
	const FLinearColor Snow(.93f,.96f,1.f);
	const FLinearColor Fog(.55f,.64f,.84f);
	const FLinearColor Dim(.34f,.43f,.66f);
	const FLinearColor Iris(.55f,.43f,1.f);
	const FLinearColor Ice(.24f,.82f,1.f);
	const FLinearColor Mint(.24f,.97f,.69f);
	const FLinearColor Amber(1.f,.68f,.25f);
	const FLinearColor ZoneColors[] = {Ice, Mint, Amber};
	const FLinearColor SchoolColors[] = {Ice, Iris, Mint, Amber, FLinearColor(.36f,.61f,1.f), Amber, Mint, Iris};
	FLinearColor Alpha(FLinearColor Color, float Opacity) { Color.A = Opacity; return Color; }

	const TCHAR* Categories[] = {TEXT("광선 장비"), TEXT("자원 회수"), TEXT("자동 생산"), TEXT("현장 탐사"), TEXT("셀 장비"), TEXT("광선 제어"), TEXT("결정 연구"), TEXT("궤도 기술")};
	const TCHAR* Rooms[] = {TEXT("정비 구역"), TEXT("온실 채집장"), TEXT("발전실")};
	const TCHAR* Objectives[] = {TEXT("온실 연결문 열기"),TEXT("발전실 열기"),TEXT("핵 보호막 해제")};
	const FName CloseButton(TEXT("CloseResearch"));
	const FName RetryButton(TEXT("RetryShift"));
	const FName Tabs[] = {TEXT("Track1"), TEXT("Track2"), TEXT("Track3"), TEXT("Track4"), TEXT("Track5"), TEXT("Track6"), TEXT("Track7"), TEXT("Track8")};
	static_assert(UE_ARRAY_COUNT(Tabs)==AStarlightCharacter::CategoryCount &&
		UE_ARRAY_COUNT(Categories)==UE_ARRAY_COUNT(Tabs) && UE_ARRAY_COUNT(SchoolColors)==UE_ARRAY_COUNT(Tabs));
	const FName Offers[] = {TEXT("Offer1"), TEXT("Offer2"), TEXT("Offer3")};

	struct FHitTarget
	{
		FVector2D Corner;
		FVector2D Size;
		FName Name;

		bool Contains(FVector2D Point) const
		{
			const FVector2D Tail = Corner + Size;
			return Point.X >= Corner.X && Point.X <= Tail.X && Point.Y >= Corner.Y && Point.Y <= Tail.Y;
		}
	};

	struct FDisplay
	{
		FSlateWindowElementList& Elements;
		const FGeometry& Geometry;
		TArray<FHitTarget>& HitTargets;
		const FSlateFontMeasure& FontMeasure;
		const FSlateBrush* WhiteBrush;
		mutable int32 Layer;
		float Scale;
		FVector2D Mouse;

		void Rect(float X, float Y, float W, float H, const FLinearColor& Color) const
		{
			FSlateDrawElement::MakeBox(Elements, ++Layer,
				Geometry.ToPaintGeometry(FVector2D(W, H) * Scale, FSlateLayoutTransform(FVector2D(X, Y) * Scale)),
				WhiteBrush, ESlateDrawEffect::None, Color);
		}

		void Line(FVector2D From, FVector2D To, FLinearColor Color, float Thick = 1.f) const
		{
			TArray<FVector2f> Points = {FVector2f(From * Scale), FVector2f(To * Scale)};
			FSlateDrawElement::MakeLines(Elements, ++Layer, Geometry.ToPaintGeometry(),
				MoveTemp(Points), ESlateDrawEffect::None, Color, true, Thick * Scale);
		}

		float TextWidth(const FString& Value, float Size, bool bBold) const
		{
			const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(
				bBold ? TEXT("Bold") : TEXT("Regular"), FMath::Max(7.f, Size * Scale));
			return FontMeasure.Measure(FStringView(Value),Font).X / Scale;
		}

		void Label(float X, float Y, const FString& Value, FLinearColor Color, float Size,
			bool bBold = false, bool bCenter = false) const
		{
			const FSlateFontInfo Font = FCoreStyle::GetDefaultFontStyle(
				bBold ? TEXT("Bold") : TEXT("Regular"), FMath::Max(7.f, Size * Scale));
			FVector2D At = FVector2D(X, Y) * Scale;
			const FVector2D Bounds = FontMeasure.Measure(FStringView(Value), Font);
			if (bCenter) { At.X -= Bounds.X * .5; }
			FSlateDrawElement::MakeText(Elements, ++Layer,
				Geometry.ToPaintGeometry(Bounds, FSlateLayoutTransform(At)), Value, Font, ESlateDrawEffect::None, Color);
		}

		void Box(float X, float Y, float W, float H, float Radius, FLinearColor Color) const
		{
			if (W <= 0 || H <= 0) { return; }
			const FSlateRoundedBoxBrush Brush(FLinearColor::White, Radius * Scale);
			FSlateDrawElement::MakeBox(Elements, ++Layer,
				Geometry.ToPaintGeometry(FVector2D(W,H)*Scale, FSlateLayoutTransform(FVector2D(X,Y)*Scale)),
				&Brush, ESlateDrawEffect::None, Color);
		}

		void Fade(float X, float Y, float W, float H, FLinearColor A, FLinearColor B, float R = 0) const
		{
			const FVector2f Extent(W * Scale,H * Scale);
			TArray<FSlateGradientStop> Stops;
			Stops.Emplace(FVector2f::ZeroVector,A);
			Stops.Emplace(Extent,B);
			FSlateDrawElement::MakeGradient(Elements, ++Layer,
				Geometry.ToPaintGeometry(Extent, FSlateLayoutTransform(FVector2D(X,Y)*Scale)),
				MoveTemp(Stops), Orient_Vertical, ESlateDrawEffect::None, FVector4f(R,R,R,R)*Scale);
		}

		void PanelAt(float X, float Y, float W, float H, FLinearColor Fill = Panel, FLinearColor Edge = Stroke, float R = 12.f) const
		{
			Box(X,Y+3,W,H,R,Alpha(Night,.38f));
			Box(X,Y,W,H,R,Edge);
			Box(X+1,Y+1,W-2,H-2,R-1,Fill);
		}

		void Track(float X, float Y, float W, float H, float Value, FLinearColor Color) const
		{
			Box(X,Y,W,H,H*.5f,Stroke);
			const float Filled = W * FMath::Clamp(Value,0.f,1.f);
			if (Filled > 0) { Fade(X,Y,Filled,H,Color, FMath::Lerp(Color,Snow,.34f), H*.5f); }
		}

		void Arc(float X, float Y, float RX, float RY, FLinearColor Color, float Width = 1.f,
			float Start = 0.f, float Sweep = 360.f, float Tilt = 0.f) const
		{
			if (Sweep <= 0) { return; }
			const int32 Steps = FMath::Clamp(FMath::CeilToInt(Sweep * FMath::Sqrt(RX) / 36.f), 6, 96);
			TArray<FVector2f> Points;
			Points.Reserve(Steps+1);
			for (int32 I = 0; I <= Steps; ++I)
			{
				const float A = FMath::DegreesToRadians(Start + Sweep * I / Steps);
				const FVector2f P(RX*FMath::Cos(A), RY*FMath::Sin(A));
				Points.Add((FVector2f(X,Y)+P.GetRotated(Tilt))*Scale);
			}
			FSlateDrawElement::MakeLines(Elements,++Layer,Geometry.ToPaintGeometry(),MoveTemp(Points),
				ESlateDrawEffect::None,Color,true,Width*Scale);
		}

		// A single fan draws each four-point star or the six facets of a crystal.
		void Jewel(float X, float Y, float D, FLinearColor Tint, bool bStar) const
		{
			const int32 Sides = bStar ? 8 : 6;
			TArray<FSlateVertex> Verts;
			TArray<SlateIndex> Indices;
			Verts.Reserve(Sides+1);
			Indices.Reserve(Sides*3);
			const auto Add = [&](float DX, float DY, FLinearColor C)
			{
				Verts.Add(FSlateVertex::Make<ESlateVertexRounding::Disabled>(
					Geometry.GetAccumulatedRenderTransform(), FVector2f(X+DX*D,Y+DY*D)*Scale,
					FVector2f(.5f,.5f), C.ToFColor(true)));
			};
			Add(0,bStar ? 0.f : -.18f,Alpha(Snow,Tint.A));
			const FVector2f Gem[] = {{0,-1},{.67f,-.39f},{.54f,.42f},{0,1},{-.54f,.42f},{-.67f,-.39f}};
			const float Light[] = {1.2f,.46f,.8f,.21f,.48f,1.f};
			for (int32 I=0; I<Sides; ++I)
			{
				if (bStar)
				{
					const float A = I*UE_PI*.25f;
					const float R = I%2 ? .41f : 1.f;
					Add(FMath::Cos(A)*R*.82f,FMath::Sin(A)*R,Tint);
				}
				else { Add(Gem[I].X,Gem[I].Y,Alpha(Tint*Light[I],Tint.A)); }
				Indices.Add(0);
				Indices.Add(I+1);
				Indices.Add(1+(I+1)%Sides);
			}
			FSlateDrawElement::MakeCustomVerts(Elements,++Layer,FSlateResourceHandle(),Verts,Indices,nullptr,0,0);
		}

		void Diamond(float X, float Y, float D, FLinearColor Tint) const { Jewel(X,Y,D,Tint,true); }
		void Gem(float X, float Y, float D, FLinearColor Tint = Iris) const
		{
			Jewel(X,Y,D,Tint,false);
			const FVector2D Joint(X,Y-.18f*D);
			Line({X-.66f*D,Y-.39f*D},Joint,Alpha(Snow,.72f));
			Line(Joint,{X+.66f*D,Y-.39f*D},Alpha(Snow,.72f));
			Line(Joint,{X,Y+D},Alpha(Snow,.55f));
		}

		void Emblem(float X, float Y, float D, FLinearColor Tint, float T) const
		{
			Arc(X,Y,D*.8f,D*.8f,Alpha(Tint,.48f));
			Arc(X,Y,D*1.19f,D*.36f,Tint,1.25f,0,360,-29);
			Diamond(X,Y,D*.86f,Tint);
			const float A = T*.62f;
			Diamond(X+D*.8f*FMath::Cos(A),Y+D*.8f*FMath::Sin(A),D*.21f,Amber);
		}

		void Key(float X, float Y, float W, const FString& Value, FLinearColor Tint = Snow) const
		{
			Box(X,Y,W,21,4,Alpha(Tint,.17f));
			Label(X+W*.5f,Y+2,Value,Tint,10,true,true);
		}

		bool IsOver(float X, float Y, float W, float H) const
		{
			return Mouse.X >= X && Mouse.X <= X + W && Mouse.Y >= Y && Mouse.Y <= Y + H;
		}

		void HitBox(float X, float Y, float W, float H, FName Name) const
		{
			HitTargets.Add({FVector2D(X, Y) * Scale, FVector2D(W, H) * Scale, Name});
		}
	};

	FString Number(int32 Value) { return FText::AsNumber(Value).ToString(); }

	FString ShiftTime(float Elapsed)
	{
		const int32 Seconds = FMath::FloorToInt(Elapsed);
		return FString::Printf(TEXT("%02d:%02d"), Seconds / 60, Seconds % 60);
	}

	FString StatusLabel(EStarlightPurchase State, const FStarlightUpgrade& Item, int32 Zone)
	{
		switch (State)
		{
		case EStarlightPurchase::SectorLocked:
			return Item.GreenhouseLimit > 0 && Zone == 0 ? TEXT("온실 복구 후") : TEXT("발전실 진입 후");
		case EStarlightPurchase::MilestoneLocked: return FString::Printf(TEXT("누적 %d 필요"), Item.RequiredEnergy);
		case EStarlightPurchase::Prerequisite: return TEXT("수집기 필요");
		case EStarlightPurchase::Maxed: return TEXT("강화 완료");
		case EStarlightPurchase::Unaffordable: return TEXT("에너지 부족");
		default: return TEXT("강화하기");
		}
	}

	int32 Available(const AStarlightCharacter& Pilot, int32 Category)
	{
		int32 Count = 0;
		for (int32 I = 0; I < 3; ++I)
		{
			if (Pilot.PurchaseStatus(Category*3+I) == EStarlightPurchase::Ready) { ++Count; }
		}
		return Count;
	}

	void DrawObjective(const FDisplay& UI, const AStarlightCharacter& Pilot)
	{
		const int32 Zone = Pilot.GetZone();
		const FLinearColor Accent = ZoneColors[Zone];
		const int32 Start = Zone == 0 ? 0 : AStarlightCharacter::ZoneGoal(Zone-1);
		const int32 Target = AStarlightCharacter::ZoneGoal(Zone);
		const int32 Total = Pilot.GetTotalEnergy();
		const AStarlightGameMode* Mode = Pilot.GetStarlightMode();
		const AStarlightSite* Site = Mode ? Mode->GetSite() : nullptr;
		FString Goal = Zone == 2 && Total >= Target ? TEXT("핵 결정 파괴") : Objectives[Zone];
		FString Value = FString::Printf(TEXT("%d / %d"), FMath::Min(Total,Target), Target);
		float Fraction = FMath::Clamp(float(Total-Start)/(Target-Start),0.f,1.f);
		if (Zone == 1 && Site && Site->IsGreenhouseOpening())
		{
			const int32 Lit = Site->GetPoweredCablePairs();
			Goal = Lit < AStarlightSite::CablePairs ? TEXT("바닥 케이블 충전 중") : TEXT("온실 연결문 개방 중");
			Value = FString::Printf(TEXT("%d / %d"), Lit,AStarlightSite::CablePairs);
			Fraction = float(Lit)/AStarlightSite::CablePairs;
		}
		else if (Zone == 2 && Site && !Site->IsReactorOpen())
		{
			Fraction = Site->ReactorDoorProgress();
			Goal = TEXT("발전실 차단문 개방 중");
			Value = FString::Printf(TEXT("%d%%"),FMath::FloorToInt(Fraction*100));
		}

		UI.PanelAt(24,22,338,94);
		UI.Fade(25,23,222,92,Alpha(Accent,.095f),Alpha(Accent,0),11);
		UI.Arc(65,68,27,27,Stroke,2);
		UI.Arc(65,68,27,27,Accent,2.5f,-90,Fraction*360);
		UI.Emblem(65,68,17,Accent,Pilot.GetElapsed());
		UI.Label(107,31,FString::Printf(TEXT("별빛 회수반    /    구역 %02d"),Zone+1),Accent,10,true);
		UI.Label(106,49,Rooms[Zone],Snow,17,true);
		UI.Label(107,81,Goal,Fog,11);
		if (Zone==2 && Total>=Target && Site && Site->IsReactorOpen()) { Value=TEXT("보호막 해제됨"); }
		UI.Label(302,81,Value,Snow,11,true,true);
		for (int32 I=0; I<3; ++I)
		{
			UI.Diamond(298+I*18,45, I==Zone ? 8 : 5,I<=Zone ? ZoneColors[I] : Dim);
		}
	}

	void DrawEnergy(const FDisplay& UI, const AStarlightCharacter& Pilot, float W)
	{
		const float X = W - 241;
		UI.PanelAt(X,22,217,94);
		UI.Fade(X+1,23,180,92,Alpha(Iris,.13f),Alpha(Iris,0),11);
		UI.Gem(X+29,52,16);
		UI.Diamond(X+40,39,4,Amber);
		UI.Label(X+54,31,TEXT("보유 에너지"),Fog,10,true);
		UI.Label(X+53,46,Number(Pilot.GetEnergy()),Snow,Pilot.GetEnergy()>=10000 ? 17 : 21,true);
		const int32 Gain = Pilot.GetRecentGain();
		if (Gain>0) { UI.Label(X+178,51,TEXT("+")+Number(Gain),Mint,13,true,true); }
		UI.Rect(X+16,81,185,1,Stroke);
		const float Rate = Pilot.PassiveEnergyPerSecond();
		UI.Label(X+16,88,Rate>0 ? FString::Printf(TEXT("자동 생산  +%.1f/초"),Rate) : TEXT("자동 생산 대기"),Rate>0 ? Mint : Fog,10);
		UI.Label(X+177,88,ShiftTime(Pilot.GetElapsed()),Fog,10,true,true);
	}

	void DrawWeapon(const FDisplay& UI, const AStarlightCharacter& Pilot, float W, float H)
	{
		const float X = W-277;
		const float Y = H-136;
		const int32 Ammo = Pilot.GetAmmo();
		const int32 Capacity = Pilot.MagazineSize();
		const bool bLow = Ammo*4 <= Capacity;
		const FLinearColor Tint = bLow || Pilot.IsReloading() ? Amber : Ice;
		UI.PanelAt(X,Y,253,112);
		UI.Fade(X+1,Y+1,165,110,Alpha(Tint,.08f),Alpha(Tint,0),11);
		UI.Diamond(X+21,Y+22,7,Tint);
		UI.Label(X+35,Y+12,TEXT("광선 채집총"),Snow,12,true);
		UI.Label(X+204,Y+14,FString::Printf(TEXT("타격  %d"),Pilot.DamagePerShot()),Fog,10,true,true);
		UI.Label(X+16,Y+32,FString::Printf(TEXT("%02d"),Ammo),bLow ? Amber : Snow,29,true);
		UI.Label(X+76,Y+51,FString::Printf(TEXT("/ %02d발"),Capacity),Fog,12,true);
		UI.Rect(X+140,Y+41,1,35,Stroke);
		UI.Label(X+155,Y+36,TEXT("예비 셀"),Fog,10);
		UI.Label(X+218,Y+36,FString::Printf(TEXT("%d/%d"),Pilot.GetCells(),Pilot.ReserveSize()),Iris,10,true,true);
		const int32 Reserve = Pilot.ReserveSize();
		for (int32 I=0; I<Reserve; ++I)
		{
			const float CX = X+156+I*11;
			const FLinearColor C = I<Pilot.GetCells() ? Iris : Dim;
			UI.Box(CX+2,Y+58,4,2,1,C);
			UI.Box(CX,Y+61,8,14,2,C);
			if (I >= Pilot.GetCells()) { UI.Box(CX+1,Y+62,6,12,1,Panel); }
		}
		if (Pilot.IsReloading() || Ammo==0)
		{
			UI.Label(X+17,Y+84,Pilot.IsReloading() ? TEXT("장전 중") : (Pilot.GetCells()>0 ? TEXT("R로 장전") : TEXT("셀 보급 필요")),Amber,11,true);
			if (Pilot.IsReloading()) { UI.Track(X+85,Y+92,150,5,Pilot.ReloadProgress(),Amber); }
		}
		else
		{
			const float Step = 220.f/Capacity;
			for (int32 I=0; I<Capacity; ++I) { UI.Box(X+17+I*Step,Y+90,Step-2,6,1.5f,I<Ammo ? Tint : Stroke); }
		}
	}

	void DrawControls(const FDisplay& UI, const AStarlightCharacter& Pilot, float H)
	{
		int32 Ready = 0;
		for (int32 I=0; I<UE_ARRAY_COUNT(Categories); ++I) { Ready+=Available(Pilot,I); }
		const float Y = H-132;
		UI.PanelAt(24,Y,Ready ? 207 : 146,36,Panel,Alpha(Iris,.57f),9);
		UI.Key(34,Y+7,34,TEXT("Tab"),Iris);
		UI.Label(78,Y+8,TEXT("장비 연구"),Snow,11,true);
		if (Ready) { UI.Label(187,Y+9,FString::Printf(TEXT("%d개 가능"),Ready),Mint,10,true,true); }
		UI.PanelAt(24,Y+44,318,64,Panel,Stroke,10);
		const TCHAR* Keys[] = {TEXT("WASD"),TEXT("Space"),TEXT("E"),TEXT("우클릭"),TEXT("좌클릭"),TEXT("R")};
		const TCHAR* Actions[] = {TEXT("이동"),TEXT("점프"),TEXT("보급"),TEXT("줌"),TEXT("발사 / 연사"),TEXT("장전")};
		const float Offsets[] = {36,130,264};
		for (int32 I=0; I<6; ++I)
		{
			const float X = Offsets[I%3];
			const float Row = Y+52+(I/3)*26;
			const float Width = I%3==2 ? 22 : 50;
			UI.Key(X,Row,Width,Keys[I]);
			UI.Label(X+Width+7,Row+2,Actions[I],Fog,10);
		}
	}

	// The navigation and each upgrade share a small set of line and orbit motifs.
	void DrawSymbol(const FDisplay& UI, float X, float Y, EStarlightUpgrade Kind, FLinearColor Tint, float S)
	{
		const auto P = [=](float U,float V) { return FVector2D(X+S*U,Y+S*V); };
		const auto L = [&](float A,float B,float C,float D){ UI.Line(P(A,B),P(C,D),Tint,1.8f); };
		const auto Dot = [&](float U,float V,float R){ UI.Arc(X+S*U,Y+S*V,S*R,S*R,Tint,1.55f); };
		switch (Kind)
		{
		case EStarlightUpgrade::Haste:
			for (int I=-1; I<=1; ++I) { L(I*8-3,-8,I*8+3,0); L(I*8+3,0,I*8-3,8); } break;
		case EStarlightUpgrade::Resonance:
			Dot(0,0,10); UI.Diamond(X,Y,7*S,Tint); L(-13,0,-7,0); L(7,0,13,0); break;
		case EStarlightUpgrade::Regen:
			Dot(0,0,12); L(-6,0,6,0); L(0,-6,0,6); break;
		case EStarlightUpgrade::Regrowth:
			UI.Arc(X,Y,12*S,12*S,Tint,2,-40,295); UI.Gem(X,Y,7*S,Tint); L(10,-8,11,-2); break;
		case EStarlightUpgrade::Duplicate:
			UI.Gem(X-5*S,Y+3*S,8*S,Tint); UI.Gem(X+5*S,Y-3*S,8*S,Snow); break;
		case EStarlightUpgrade::Surge:
			L(3,-13,-8,1); L(-8,1,6,1); L(6,1,-3,13); break;
		case EStarlightUpgrade::Drone:
			UI.Arc(X,Y,14*S,7*S,Tint,2); UI.Diamond(X,Y,9*S,Tint); Dot(11,-5,3); break;
		case EStarlightUpgrade::Amplifier:
			Dot(0,0,5); Dot(0,0,10); L(-12,8,12,-8); L(5,-9,12,-8); L(12,-8,10,-2); break;
		case EStarlightUpgrade::Power:
			UI.Diamond(X+4*S,Y-4*S,S*10,Tint); L(-12,8,-3,-1); L(-8,12,1,3); L(-12,1,-8,-3); break;
		case EStarlightUpgrade::Chain:
			Dot(-9,7,4); Dot(9,6,4); Dot(-1,-9,4); L(-7,3,-3,-5); L(1,-5,7,2); L(-5,7,5,6); break;
		case EStarlightUpgrade::Pierce:
			Dot(0,0,9); L(-13,0,13,0); L(7,-5,13,0); L(7,5,13,0); break;
		case EStarlightUpgrade::Magnet:
			UI.Arc(X,Y+S,9*S,9*S,Tint,3*S,0,180);
			for (float A : {-9.f,9.f}) { L(A,1,A,-9); L(A-2,-6,A+2,-6); }
			UI.Diamond(X,Y-5*S,5*S,Tint); break;
		case EStarlightUpgrade::Yield:
			UI.Gem(X,Y,13*S,Tint); UI.Diamond(X+10*S,Y-9*S,4*S,Snow); break;
		case EStarlightUpgrade::Combo:
			for (int32 I=-1; I<2; ++I) { UI.Diamond(X+10*S*I,Y-4*S*I,6*S,Tint); } break;
		case EStarlightUpgrade::Collector:
			for (int32 I=-1; I<2; ++I) { L(-11,6*I,0,6*I+5); L(0,6*I+5,11,6*I); }
			L(-11,-6,0,-11); L(0,-11,11,-6); break;
		case EStarlightUpgrade::Relay:
			Dot(0,1,2); L(0,3,0,12);
			for (float R : {7.f,12.f})
			{
				for (float A : {-55.f,125.f}) { UI.Arc(X,Y+S,R*S,R*S,Tint,1.55f,A,110); }
			}
			break;
		case EStarlightUpgrade::Sync:
		case EStarlightUpgrade::Reload:
			UI.Arc(X,Y,11*S,11*S,Tint,2,-51,314);
			L(7,-13,7,-7); L(7,-7,13,-7);
			if (Kind==EStarlightUpgrade::Sync) { UI.Diamond(X,Y,7*S,Tint); }
			else { L(0,-5,0,0); L(0,0,5,3); }
			break;
		case EStarlightUpgrade::Boost:
			for (float H : {-10.f,-2.f,6.f}) { L(-10,H+6,0,H); L(0,H,10,H+6); } break;
		case EStarlightUpgrade::Bridge:
			L(-12,-4,12,-4); L(-12,1,12,1); L(-8,1,-8,10); L(8,1,8,10); L(-5,-4,0,-11); L(0,-11,5,-4); break;
		case EStarlightUpgrade::Survey:
			Dot(0,0,12); Dot(0,0,6); L(0,0,8,-9); UI.Diamond(X-6*S,Y+6*S,4*S,Snow); break;
		case EStarlightUpgrade::Capacity:
		case EStarlightUpgrade::Reserve:
		{
			const int32 Count = Kind==EStarlightUpgrade::Reserve ? 3 : 1;
			const float Half = Count==3 ? 3 : 7;
			for (int32 I=0; I<Count; ++I)
			{
				const float A = (I-(Count-1)*.5f)*9;
				UI.Box(X+(A-Half)*S,Y-9*S,2*Half*S,20*S,2,Tint);
				UI.Box(X+(A-Half+1.6f)*S,Y-7*S,(2*Half-3.2f)*S,16*S,1,Night);
				L(A-Half*.56f,-12,A+Half*.56f,-12);
				L(A-Half*.6f,5,A+Half*.6f,5);
				if (Count==1) { L(-3,0,3,0); L(-3,-4,3,-4); }
			}
			break;
		}
		default: break;
		}
	}

	void Starfield(const FDisplay& UI, float X, float Y, float W, float H, float Time)
	{
		FRandomStream Stream(2145);
		for (int32 I=0; I<48; ++I)
		{
			const float U=X+Stream.FRand()*W;
			const float V=Y+Stream.FRand()*H;
			const float Pulse=.47f+.28f*FMath::Sin(Time*1.9f+I*2.3f);
			if (I%8==0) { UI.Diamond(U,V,3.5f,Alpha(Iris,Pulse)); }
			else { UI.Box(U,V,1.6f,1.6f,.8f,Alpha(Snow,Pulse*.72f)); }
		}
	}

	void DrawOffer(const FDisplay& UI, const AStarlightCharacter& Pilot, int32 Index, int32 Row, float X, float Y)
	{
		const auto Upgrade = static_cast<EStarlightUpgrade>(Index);
		const FStarlightUpgrade& Item = AStarlightCharacter::UpgradeAt(Index);
		const EStarlightPurchase State = Pilot.PurchaseStatus(Index);
		const int32 Rank = Pilot.Level(Upgrade);
		const bool bReady = State==EStarlightPurchase::Ready;
		const bool bMax = State==EStarlightPurchase::Maxed;
		const bool bHover = UI.IsOver(X,Y,678,110);
		const FLinearColor Accent = SchoolColors[Pilot.GetCategory()];
		const FLinearColor Edge = bHover ? Accent : (bReady ? Alpha(Accent,.55f) : Stroke);
		UI.PanelAt(X,Y,678,110,bHover ? Raised : FLinearColor(.015f,.024f,.069f),Edge,12);
		UI.Fade(X+1,Y+1,196,108,Alpha(Accent,bHover ? .14f : .073f),Alpha(Accent,0),11);
		UI.Arc(X+46,Y+55,27,27,Alpha(Accent,.3f));
		UI.Arc(X+46,Y+55,27,27,Accent,2,130,78);
		UI.Diamond(X+64,Y+35,4,Amber);
		DrawSymbol(UI,X+46,Y+55,Upgrade,Accent,1.2f);
		UI.Label(X+89,Y+12,Item.Name,Snow,15,true);
		UI.Label(X+89,Y+44,Item.Detail,Fog,10);
		UI.Label(X+89,Y+72,bMax ? TEXT("모든 강화를 마쳤습니다.") : Pilot.DescribeRankChange(Upgrade,Rank),
			bMax ? Amber : Accent,12,true);
		const float Step=17.f;
		const float Start=X+426-Step*(Item.MaxRank-1);
		UI.Line({Start,Y+25},{X+426,Y+25},Stroke,1.5f);
		for (int32 I=0; I<Item.MaxRank; ++I)
		{
			const float CX = Start+Step*I;
			if (I<Rank) { UI.Diamond(CX,Y+25,8,Amber); }
			else { UI.Arc(CX,Y+25,3.2f,3.2f,Dim,1.35f); }
		}
		UI.Label(X+471,Y+16,FString::Printf(TEXT("%d / %d"),Rank,Item.MaxRank),Rank>0 ? Amber : Fog,11,true,true);
		UI.Rect(X+510,Y+18,1,74,Stroke);
		UI.Key(X+524,Y+19,22,FString::FromInt(Row+1));
		if (!bMax)
		{
			UI.Gem(X+581,Y+30,10);
			UI.Label(X+599,Y+16,Number(Item.PriceAt(Rank)),Snow,15,true);
		}
		else { UI.Label(X+607,Y+19,TEXT("최고 단계"),Amber,12,true,true); }
		if (bReady)
		{
			UI.Fade(X+526,Y+54,136,39,bHover ? Snow : FLinearColor(.49f,.77f,1),bHover ? Mint : Accent,8);
		}
		else { UI.Box(X+526,Y+54,136,39,8,Night); }
		UI.Label(X+594,Y+63,StatusLabel(State,Item,Pilot.GetZone()),bReady ? Night : (bMax ? Amber : Fog),12,true,true);
		UI.HitBox(X,Y,678,110,Offers[Row]);
	}

	void Constellation(const FDisplay& UI, float X, float Y, float S, float T)
	{
		const FVector2D Points[] = {{0,18},{50,-7},{94,8},{124,-17},{183,1},{231,-19},{264,10},{183,1},{159,23}};
		for (int32 I=1; I<UE_ARRAY_COUNT(Points); ++I)
		{
			const FVector2D A=FVector2D(X,Y)+Points[I-1]*S;
			const FVector2D B=FVector2D(X,Y)+Points[I]*S;
			UI.Line(A,B,Alpha(Iris,.45f),1);
			const float R=(I%3==1 ? 7.f : 4.f)+FMath::Sin(T*2.f+I);
			UI.Box(B.X-R,B.Y-R,2*R,2*R,R,Alpha(Iris,.1f));
			UI.Diamond(B.X,B.Y,R,I%3==1 ? Amber : Iris);
		}
	}

#include "StarlightTitle.inl"

	void DrawResearch(const FDisplay& UI, const AStarlightCharacter& Pilot, float W, float H)
	{
		const float X=W*.5f-493;
		const float Y=H*.5f-292;
		const int32 Category=Pilot.GetCategory();
		const FLinearColor Accent=SchoolColors[Category];
		UI.Rect(0,0,W,H,Alpha(Night,.71f));
		UI.PanelAt(X,Y,986,584,Night,Alpha(Iris,.52f),19);
		UI.Fade(X+1,Y+1,984,88,FLinearColor(.056f,.045f,.16f),Panel,18);
		Starfield(UI,X+215,Y+12,348,65,Pilot.GetElapsed());
		Constellation(UI,X+271,Y+43,1.14f,Pilot.GetElapsed());
		UI.Emblem(X+50,Y+44,25,Iris,Pilot.GetElapsed());
		UI.Label(X+92,Y+15,TEXT("장비 연구"),Snow,22,true);
		UI.Label(X+93,Y+54,TEXT("별빛 회수반"),Iris,10,true);
		UI.Gem(X+678,Y+44,16);
		UI.Label(X+701,Y+18,TEXT("보유 에너지"),Fog,10,true);
		UI.Label(X+701,Y+37,Number(Pilot.GetEnergy()),Snow,19,true);
		UI.Rect(X+830,Y+25,1,39,Stroke);
		const bool bCloseHover=UI.IsOver(X+852,Y+25,109,40);
		UI.Box(X+852,Y+25,109,40,8,bCloseHover ? Raised : Alpha(Snow,.06f));
		UI.Label(X+868,Y+35,TEXT("닫기"),Snow,12,true);
		UI.Key(X+912,Y+34,36,TEXT("Tab"),Fog);
		UI.HitBox(X+852,Y+25,109,40,CloseButton);
		UI.Rect(X+24,Y+89,938,1,Stroke);
		UI.Label(X+34,Y+103,TEXT("연구 계열"),Fog,11,true);
		UI.Label(X+225,Y+104,TEXT("강화 가능"),Mint,10,true,true);
		UI.Label(X+284,Y+101,Categories[Category],Accent,13,true);
		UI.Label(X+883,Y+105,TEXT("강화 비용"),Fog,10,true,true);

		int32 Total=0, Limit=0;
		for (int32 Index=0; Index<UE_ARRAY_COUNT(Categories); ++Index)
		{
			const float Row=Y+134+Index*41;
			const bool bSelected=Index==Category;
			const bool bHover=UI.IsOver(X+22,Row,237,38);
			const FLinearColor C=SchoolColors[Index];
			if (bSelected)
			{
				UI.Fade(X+22,Row,237,38,Alpha(C,.24f),Alpha(C,.06f),9);
				UI.Box(X+22,Row+6,3,26,1.5f,C);
			}
			else if (bHover) { UI.Box(X+22,Row,237,38,9,Raised); }
			DrawSymbol(UI,X+49,Row+19,static_cast<EStarlightUpgrade>(Index*3),C,.81f);
			UI.Label(X+77,Row+7,Categories[Index],bSelected || bHover ? Snow : Fog,14,true);
			const int32 Count=Available(Pilot,Index);
			if (Count>0)
			{
				UI.Box(X+214,Row+7,25,24,8,Alpha(Mint,.12f));
				UI.Label(X+226,Row+9,FString::FromInt(Count),Mint,11,true,true);
			}
			UI.HitBox(X+22,Row,237,38,Tabs[Index]);
			for (int32 Slot=0; Slot<3; ++Slot)
			{
				const int32 I=Index*3+Slot;
				if (I >= AStarlightCharacter::UpgradeCount) { break; }
				Total+=Pilot.Level(static_cast<EStarlightUpgrade>(I));
				Limit+=AStarlightCharacter::UpgradeAt(I).MaxRank;
			}
		}
		UI.Rect(X+34,Y+463,212,1,Stroke);
		UI.Label(X+34,Y+467,TEXT("전체 연구 진행도"),Fog,11);
		UI.Label(X+209,Y+467,FString::Printf(TEXT("%d / %d"),Total,Limit),Amber,11,true,true);
		UI.Track(X+34,Y+492,212,5,float(Total)/Limit,Iris);
		for (int32 Row=0; Row<3; ++Row)
		{
			if (Category*3+Row >= AStarlightCharacter::UpgradeCount)
			{
				UI.PanelAt(X+284,Y+378,678,110,Panel,Stroke);
				Constellation(UI,X+643,Y+427,.95f,Pilot.GetElapsed());
				UI.Label(X+312,Y+397,TEXT("자동 생산 현황"),Iris,13,true);
				UI.Label(X+312,Y+438,FString::Printf(TEXT("초당 %.1f   ·   누적 생산 %d"),Pilot.PassiveEnergyPerSecond(),Pilot.GetPassiveTotal()),Snow,13,true);
				break;
			}
			DrawOffer(UI,Pilot,Category*3+Row,Row,X+284,Y+136+Row*121);
		}
		UI.Rect(X+24,Y+511,938,1,Stroke);
		UI.Diamond(X+39,Y+545,7,Amber);
		const FString& Notice=Pilot.GetNotice();
		UI.Label(X+57,Y+535,Notice.IsEmpty() ? TEXT("장비를 클릭하면 한 단계 강화됩니다.") : Notice,
			Notice.IsEmpty() ? Fog : Snow,11,true);
		UI.Key(X+665,Y+534,48,TEXT("←  →"));
		UI.Label(X+722,Y+536,TEXT("계열 선택"),Fog,10);
		UI.Key(X+816,Y+534,59,TEXT("1  2  3"));
		UI.Label(X+883,Y+536,TEXT("강화"),Fog,10);
	}

	void DrawCompletion(const FDisplay& UI, const AStarlightCharacter& Pilot, float W, float H)
	{
		const float Mid=W*.5f;
		const float Y=H*.5f-200;
		UI.Rect(0,0,W,H,Alpha(Night,.72f));
		UI.PanelAt(Mid-288,Y,576,400,Night,Alpha(Amber,.6f),20);
		UI.Fade(Mid-287,Y+1,574,188,Alpha(Iris,.17f),Alpha(Ice,.05f),19);
		Starfield(UI,Mid-264,Y+18,528,140,Pilot.GetElapsed());
		Constellation(UI,Mid-248,Y+66,.64f,Pilot.GetElapsed());
		Constellation(UI,Mid+245,Y+66,-.64f,Pilot.GetElapsed());
		UI.Emblem(Mid,Y+61,37,Amber,Pilot.GetElapsed());
		UI.Label(Mid,Y+111,TEXT("임무 완료"),Amber,13,true,true);
		UI.Label(Mid,Y+137,TEXT("발전실 핵 결정 회수 완료"),Snow,25,true,true);
		for (int32 I=0; I<3; ++I)
		{
			const float X=Mid+(I-1)*158;
			UI.Diamond(X-50,Y+213,7,ZoneColors[I]);
			UI.Label(X+3,Y+203,Rooms[I],Fog,11,true,true);
		}
		UI.Rect(Mid-236,Y+238,472,1,Stroke);
		UI.Label(Mid,Y+305,FString::Printf(TEXT("조각 회수 %s    ·    자동 생산 %s"),
			*Number(Pilot.GetRecoveredTotal()),*Number(Pilot.GetPassiveTotal())),Fog,10,true,true);
		UI.Rect(Mid,Y+258,1,47,Stroke);
		UI.Label(Mid-119,Y+251,TEXT("누적 에너지"),Fog,11,false,true);
		UI.Label(Mid-119,Y+273,Number(Pilot.GetTotalEnergy()),Iris,21,true,true);
		UI.Label(Mid+119,Y+251,TEXT("작업 시간"),Fog,11,false,true);
		UI.Label(Mid+119,Y+273,ShiftTime(Pilot.GetElapsed()),Snow,21,true,true);
		const bool Hover=UI.IsOver(Mid-130,Y+329,260,46);
		UI.Fade(Mid-130,Y+329,260,46,Hover ? Snow : Iris,Hover ? Mint : Ice,10);
		UI.Label(Mid,Y+341,TEXT("다시 시작    ·    Enter"),Night,13,true,true);
		UI.HitBox(Mid-130,Y+329,260,46,RetryButton);
	}
}

class SStarlightOverlay : public SLeafWidget
{
public:
	SLATE_BEGIN_ARGS(SStarlightOverlay) {}
		SLATE_ARGUMENT(AStarlightHUD*, Owner)
	SLATE_END_ARGS()

	void Construct(const FArguments& Args) { Owner = Args._Owner; }
	virtual FVector2D ComputeDesiredSize(float ScaleMultiplier) const override { return FVector2D::ZeroVector; }
	virtual bool ComputeVolatility() const override { return true; }
	virtual bool SupportsKeyboardFocus() const override { return true; }
	virtual FReply OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;
	virtual FReply OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual void OnMouseLeave(const FPointerEvent& Event) override;
	virtual void OnFocusLost(const FFocusEvent& Event) override;
	virtual FCursorReply OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const override;
	virtual int32 OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
		FSlateWindowElementList& Elements, int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const override;

private:
	FName FindTarget(FVector2D Local) const;
	TWeakObjectPtr<AStarlightHUD> Owner;
	mutable TArray<FHitTarget> HitTargets;
	FName PressedTarget;
};

FName SStarlightOverlay::FindTarget(FVector2D Local) const
{
	const FHitTarget* Hit = HitTargets.FindByPredicate([Local](const FHitTarget& Target) { return Target.Contains(Local); });
	return Hit ? Hit->Name : NAME_None;
}

FReply SStarlightOverlay::OnKeyDown(const FGeometry& Geometry, const FKeyEvent& Event)
{
	AStarlightCharacter* Pilot = Owner.IsValid() ? Cast<AStarlightCharacter>(Owner->GetOwningPawn()) : nullptr;
	if (!Pilot || Event.IsRepeat()) { return FReply::Unhandled(); }

	const FKey Key = Event.GetKey();
	if (Pilot->GetOpening() != EStarlightOpening::Playing)
	{
		const bool bAccept = Key==EKeys::Enter || Key==EKeys::SpaceBar;
		if (Pilot->GetOpening()==EStarlightOpening::Approach)
		{
			if (bAccept) { Pilot->FinishApproach(); }
		}
		else if (Key==EKeys::H || (Pilot->GetOpening()==EStarlightOpening::Guide && (bAccept || Key==EKeys::Escape)))
		{
			Pilot->ToggleGuide();
		}
		else if (bAccept) { Pilot->BeginApproach(); }
		return FReply::Handled();
	}
	if (Pilot->IsShopOpen())
	{
		if (Key == EKeys::Tab || Key == EKeys::Escape) { Pilot->ToggleShop(); }
		else if (Key == EKeys::Left) { Pilot->SelectCategory(Pilot->GetCategory() - 1); }
		else if (Key == EKeys::Right) { Pilot->SelectCategory(Pilot->GetCategory() + 1); }
		else if (Key == EKeys::One) { Owner->NotifyHitBoxClick(Offers[0]); }
		else if (Key == EKeys::Two) { Owner->NotifyHitBoxClick(Offers[1]); }
		else if (Key == EKeys::Three) { Owner->NotifyHitBoxClick(Offers[2]); }
#if WITH_EDITOR
		else if (Key == EKeys::J) { Pilot->GrantTestEnergy(); }
#endif
		else { return FReply::Unhandled(); }
		return FReply::Handled();
	}
	if (Pilot->AreResultsReady() && Key == EKeys::Enter)
	{
		Pilot->RestartMission();
		return FReply::Handled();
	}
	return FReply::Unhandled();
}

FReply SStarlightOverlay::OnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!Owner.IsValid() || Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
	PressedTarget = FindTarget(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	return FReply::Handled();
}

FReply SStarlightOverlay::OnMouseButtonDoubleClick(const FGeometry& Geometry, const FPointerEvent& Event)
{
	return OnMouseButtonDown(Geometry, Event);
}

FReply SStarlightOverlay::OnMouseButtonUp(const FGeometry& Geometry, const FPointerEvent& Event)
{
	if (!Owner.IsValid() || Event.GetEffectingButton() != EKeys::LeftMouseButton) { return FReply::Unhandled(); }
	const FName ReleasedTarget = FindTarget(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition()));
	const FName ClickedTarget = PressedTarget;
	PressedTarget = NAME_None;
	if (!ClickedTarget.IsNone() && ReleasedTarget == ClickedTarget)
	{
		Owner->NotifyHitBoxClick(ClickedTarget);
	}
	return FReply::Handled();
}

void SStarlightOverlay::OnMouseLeave(const FPointerEvent& Event)
{
	SLeafWidget::OnMouseLeave(Event);
	PressedTarget = NAME_None;
}

void SStarlightOverlay::OnFocusLost(const FFocusEvent& Event)
{
	SLeafWidget::OnFocusLost(Event);
	PressedTarget = NAME_None;
}

FCursorReply SStarlightOverlay::OnCursorQuery(const FGeometry& Geometry, const FPointerEvent& Event) const
{
	return FCursorReply::Cursor(FindTarget(Geometry.AbsoluteToLocal(Event.GetScreenSpacePosition())).IsNone()
		? EMouseCursor::Default : EMouseCursor::Hand);
}

int32 SStarlightOverlay::OnPaint(const FPaintArgs& Args, const FGeometry& Geometry, const FSlateRect& CullingRect,
	FSlateWindowElementList& Elements, int32 LayerId, const FWidgetStyle& Style, bool bParentEnabled) const
{
	HitTargets.Reset();
	AStarlightCharacter* Pilot = Owner.IsValid() ? Cast<AStarlightCharacter>(Owner->GetOwningPawn()) : nullptr;
	const FVector2D Size = Geometry.GetLocalSize();
	const float Scale = FMath::Min(Size.X / 1280.0, Size.Y / 720.0);
	if (!Pilot || Scale <= 0.f) { return LayerId; }
	const float W = Size.X / Scale;
	const float H = Size.Y / Scale;
	const float Mid = W * .5f;
	const float MidY = H * .5f;
	const FVector2D Mouse = Geometry.AbsoluteToLocal(FSlateApplication::Get().GetCursorPos()) / Scale;
	const TSharedRef<FSlateFontMeasure> FontMeasure = FSlateApplication::Get().GetRenderer()->GetFontMeasureService();
	const FDisplay UI{Elements, Geometry, HitTargets, *FontMeasure, FCoreStyle::Get().GetBrush(TEXT("WhiteBrush")), LayerId, Scale, Mouse};

	if (Pilot->GetOpening()==EStarlightOpening::Approach) { DrawArrival(UI,W,H,*Pilot); return UI.Layer; }
	if (Pilot->GetOpening()!=EStarlightOpening::Playing) { DrawTitle(UI,W,H,*Pilot); return UI.Layer; }
	if (Pilot->IsShopOpen()) { DrawResearch(UI, *Pilot, W, H); return UI.Layer; }
	if (Pilot->IsComplete())
	{
		if (Pilot->AreResultsReady()) { DrawCompletion(UI, *Pilot, W, H); }
		return UI.Layer;
	}

	DrawObjective(UI, *Pilot);
	DrawEnergy(UI, *Pilot, W);
	DrawWeapon(UI, *Pilot, W, H);
	DrawControls(UI, *Pilot, H);

	if (Pilot->Level(EStarlightUpgrade::Surge))
	{
		const float Time = Pilot->GetSurgeTime();
		UI.PanelAt(W-241,122,217,38,Panel,Time>0 ? Amber : Stroke);
		UI.Label(W-132,130,Time>0 ? FString::Printf(TEXT("과충전 +50%%   %.1f초"),Time) :
			FString::Printf(TEXT("과충전   %d / 6"),Pilot->GetSurgeCharge()),Time>0 ? Amber : Iris,12,true,true);
	}
	if (Pilot->Level(EStarlightUpgrade::Regen) && Pilot->GetCells() < Pilot->ReserveSize())
	{
		UI.Track(W-122,H-56,78,3,Pilot->GetRegenProgress(),Mint);
	}
	const int32 Survey = Pilot->Level(EStarlightUpgrade::Survey);
	if (Survey > 0)
	{
		APlayerController* PC = Owner->GetOwningPlayerController();
		const double RangeSquared = FMath::Square(450.0 + 180 * Survey);
		for (TActorIterator<AStarlightCrystal> It(Pilot->GetWorld()); PC && It; ++It)
		{
			if (!It->IsAvailable() || It->IsSeamLocked() || (!It->IsDense() && It->GetYield() < 16) ||
				FVector::DistSquared(It->GetActorLocation(), Pilot->GetActorLocation()) > RangeSquared) { continue; }
			FVector2D Screen;
			if (PC->ProjectWorldLocationToScreen(It->GetActorLocation() + FVector(0, 0, 87), Screen))
			{
				const FVector2D Point = Screen / Scale;
				UI.Diamond(Point.X, Point.Y, 4, Amber);
				UI.Label(Point.X, Point.Y - 23, TEXT("광맥"), Amber, 9, true, true);
			}
		}
	}

	const float Pulse = Pilot->GetHitFlash();
	const float Shot = Pilot->GetShotFlash();
	const FLinearColor Reticle = Pulse>.1f ? Mint : Snow;
	for (const FVector2D& Axis : {FVector2D(1,0), FVector2D(-1,0), FVector2D(0,1), FVector2D(0,-1)})
	{
		const FVector2D Center(Mid,MidY);
		const FVector2D Inner=Center+Axis*(5.f+Shot*4);
		const FVector2D Outer=Center+Axis*(11.f+Shot*4);
		UI.Line(Inner,Outer,Alpha(Night,.82f),3);
		UI.Line(Inner,Outer,Reticle,1.4f);
	}
	if (Pulse>.05f) { UI.Diamond(Mid,MidY,3+Pulse*5,Mint); }
	else { UI.Box(Mid-1.5f,MidY-1.5f,3,3,1.5f,Snow); }

	if (const AStarlightCrystal* Crystal = Pilot->GetFocusedCrystal(); Crystal && Crystal->IsAvailable())
	{
		const bool bProtected = Crystal->IsSeamLocked();
		const float X = Mid - 114;
		const float Y = Crystal->IsCore() ? 25.f : MidY + 31;
		const FLinearColor Tint = Crystal->IsCharged() ? Ice : bProtected && Crystal->IsCore() ? Ice :
			(bProtected || Crystal->IsCore() || Crystal->IsDense() ? Amber : ZoneColors[Pilot->GetZone()]);
		UI.PanelAt(X, Y, 228, 53, Panel, Alpha(Tint,.52f));
		UI.Label(X + 12, Y + 7, Crystal->GetMineralName(), Snow, 12, true);
		UI.Label(X + 186, Y + 9, bProtected ? (Crystal->IsCore() ? TEXT("보호 중") : TEXT("비활성")) :
			FString::Printf(TEXT("%d / %d"), Crystal->GetHealth(), Crystal->GetMaxHealth()), Tint, 11, true, true);
		UI.Track(X + 12, Y + 36, 204, 4, bProtected ? (Crystal->IsCore() ? 1.f : 0.f) : float(Crystal->GetHealth()) / Crystal->GetMaxHealth(), Tint);
	}

	if (Pilot->GetSupplyIndex() != INDEX_NONE)
	{
		const float X = Mid - 158;
		const float Y = H - 117;
		const bool bFull = Pilot->GetCells() >= Pilot->ReserveSize();
		UI.PanelAt(X, Y, 316, 70);
		UI.Key(X + 13, Y + 14, 24, TEXT("E"), Mint);
		UI.Label(X + 48, Y + 13, bFull ? TEXT("예비 셀이 가득 찼습니다") : TEXT("길게 눌러 예비 셀 보급"), Snow, 13, true);
		UI.Label(X + 266, Y + 16, FString::Printf(TEXT("%d / %d"), Pilot->GetCells(), Pilot->ReserveSize()), Mint, 12, true, true);
		UI.Track(X + 14, Y + 51, 286, 5, bFull ? 1.f : Pilot->SupplyProgress(), Mint);
	}

	if (!Pilot->GetNotice().IsEmpty())
	{
		const float Half = UI.TextWidth(Pilot->GetNotice(),11,true)*.5f + 35;
		const float Y = Pilot->GetSupplyIndex()!=INDEX_NONE ? H-170 : H-101;
		UI.PanelAt(Mid-Half,Y,Half*2,39,Panel,Alpha(Iris,.48f),19);
		UI.Diamond(Mid-Half+19,Y+19,7,Amber);
		UI.Label(Mid+8,Y+10,Pilot->GetNotice(),Snow,11,true,true);
	}
	return UI.Layer;
}

void AStarlightHUD::BeginPlay()
{
	Super::BeginPlay();
	UGameViewportClient* Viewport = GetWorld()->GetGameViewport();
	if (!Viewport || !FSlateApplication::IsInitialized() || !FApp::CanEverRender()) { return; }
	Overlay = SNew(SStarlightOverlay)
		.Owner(this)
		.Visibility(EVisibility::HitTestInvisible);
	OverlayViewport = Viewport;
	Viewport->AddViewportWidgetContent(Overlay.ToSharedRef(), 25);
	const auto* Pilot = Cast<AStarlightCharacter>(GetOwningPawn());
	SetMenuInput(!Pilot || Pilot->GetOpening()!=EStarlightOpening::Playing);
}

void AStarlightHUD::EndPlay(const EEndPlayReason::Type Reason)
{
	if (Overlay.IsValid() && OverlayViewport.IsValid()) { OverlayViewport->RemoveViewportWidgetContent(Overlay.ToSharedRef()); }
	Overlay.Reset();
	Super::EndPlay(Reason);
}

void AStarlightHUD::SetMenuInput(bool bOpen)
{
	APlayerController* PC = GetOwningPlayerController();
	if (!PC) { return; }
	PC->SetShowMouseCursor(bOpen);
	if (!Overlay.IsValid()) { return; }

	Overlay->SetVisibility(bOpen ? EVisibility::Visible : EVisibility::HitTestInvisible);
	if (bOpen)
	{
		FInputModeUIOnly MenuMode;
		MenuMode.SetWidgetToFocus(Overlay);
		MenuMode.SetLockMouseToViewportBehavior(EMouseLockMode::DoNotLock);
		PC->SetInputMode(MenuMode);
	}
	else
	{
		FInputModeGameOnly GameMode;
		GameMode.SetConsumeCaptureMouseDown(false);
		PC->SetInputMode(GameMode);
	}
}

void AStarlightHUD::NotifyHitBoxClick(FName BoxName)
{
	Super::NotifyHitBoxClick(BoxName);
	AStarlightCharacter* Pilot = Cast<AStarlightCharacter>(GetOwningPawn());
	if (!Pilot) { return; }
	if (BoxName == LaunchButton) { Pilot->BeginApproach(); return; }
	if (BoxName == GuideButton || BoxName == BackButton) { Pilot->ToggleGuide(); return; }
	if (BoxName == SkipButton) { Pilot->FinishApproach(); return; }
	if (BoxName == RetryButton) { Pilot->RestartMission(); return; }
	if (!Pilot->IsShopOpen()) { return; }
	if (BoxName == CloseButton) { Pilot->ToggleShop(); return; }
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Tabs); ++Index)
	{
		if (BoxName == Tabs[Index]) { Pilot->SelectCategory(Index); return; }
	}
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(Offers); ++Index)
	{
		if (BoxName != Offers[Index]) { continue; }
		const int32 Offer = Pilot->GetCategory() * 3 + Index;
		if (Offer < AStarlightCharacter::UpgradeCount) { Pilot->BuyUpgrade(Offer); }
		return;
	}
}
