#include "StarlightSite.h"

#include "StarlightGame.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Components/WidgetComponent.h"
#include "Engine/StaticMesh.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "Materials/MaterialInterface.h"
#include "Styling/CoreStyle.h"
#include "TimerManager.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	const FVector SupplyPositions[] = {{-725, -725, 0}, {1580, -790, 0}, {3820, -805, 0}};
	const FVector CollectorPositions[] = {{-590, 755, 0}, {1755, 594, 0}};
}

UStaticMesh* StarlightArt::Mesh(const TCHAR* Name)
{
	return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Game/Starlight/Art/%s.%s"), Name, Name), nullptr, LOAD_NoWarn);
}

UMaterialInterface* StarlightArt::Material(const TCHAR* Name)
{
	return LoadObject<UMaterialInterface>(nullptr, *FString::Printf(TEXT("/Game/Starlight/Art/%s.%s"), Name, Name), nullptr, LOAD_NoWarn);
}

UStaticMesh* StarlightArt::Primitive(const TCHAR* Name)
{
	return LoadObject<UStaticMesh>(nullptr, *FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"), Name, Name));
}

AStarlightSite::AStarlightSite()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("SiteOrigin"));

	BuildRoom(0, 0, 1100, 1020, TEXT("M_CopperTube"));
	BuildRoom(1, 2300, 1200, 1130, TEXT("M_Verdigris"));
	BuildRoom(2, 4650, 1150, 1110, TEXT("M_Amber"));
	Piece(TEXT("BackWall"), TEXT("Cube"), TEXT("M_Wall"), {-1100, 0, 200}, {55, 2080, 400});
	Piece(TEXT("EndWall"), TEXT("Cube"), TEXT("M_Wall"), {5800, 0, 235}, {65, 2240, 470});

	for (int32 Index = 0; Index < 2; ++Index)
	{
		const float X = Index == 0 ? 1100 : 3500;
		for (int32 Side : {-1, 1})
		{
			Piece(FString::Printf(TEXT("GateWing_%d_%d"), Index, Side),
				TEXT("Cube"), TEXT("M_Wall"), {X, Side * 718.0f, 190}, {72, 855, 380});
			Piece(FString::Printf(TEXT("GateJamb_%d_%d"), Index, Side),
				TEXT("Cube"), TEXT("M_Frame"), {X, Side * 305.0f, 210}, {128, 46, 420});
		}
		Piece(FString::Printf(TEXT("GateCrown_%d"), Index), TEXT("Cube"), TEXT("M_Frame"),
			{X, 0, 417}, {128, 672, 48});
		Gates.Add(Piece(FString::Printf(TEXT("GatePanel_%d"), Index), TEXT("Cube"), TEXT("M_Bulkhead"),
			{X, 0, 195}, {52, 594, 390}));
		GateLamps.Add(Piece(FString::Printf(TEXT("GateLight_%d"), Index), TEXT("Cube"), TEXT("M_Amber"),
			{X - 64, 0, 416}, {6, 322, 12}, FRotator::ZeroRotator, false));
	}

	BuildServiceBay();
	BuildGreenhouse();
	Sign(TEXT("EntrySign"), TEXT("온실 연결문"), {978, 0, 492}, {0, 180, 0}, FColor(200, 235, 239), 38);
	Sign(TEXT("GreenhouseSign"), TEXT("발전실 연결문"), {3379, 0, 466}, {0, 180, 0}, FColor(185, 255, 205), 39);
	Sign(TEXT("ReactorSign"), TEXT("03  발전실"), {5610, 0, 910}, {0, 180, 0}, FColor(255, 203, 131), 50);

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(SupplyPositions); ++Index)
	{
		const FVector P = SupplyPositions[Index];
		Piece(FString::Printf(TEXT("SupplyPad_%d"), Index), TEXT("SM_Pad"), TEXT("M_Frame"), P + FVector(0, 0, 4),
			{420, 390, 12}, FRotator::ZeroRotator, false);
		Piece(FString::Printf(TEXT("SupplyMark_%d"), Index), TEXT("SM_Ring"), TEXT("M_Ice"), P + FVector(0, 0, 10),
			{355, 355, 6}, FRotator::ZeroRotator, false);
		Piece(FString::Printf(TEXT("SupplyHousing_%d"), Index), TEXT("SM_Supply"), TEXT("M_Bulkhead"), P + FVector(65, -66, 64),
			{127, 108, 128}, FRotator(0, -20, 0));
		Piece(FString::Printf(TEXT("SupplyCap_%d"), Index), TEXT("SM_Cell"), TEXT("M_Ice"), P + FVector(43, -51, 120),
			{53, 35, 22}, FRotator(0, -20, 12), false);
		Sign(FString::Printf(TEXT("SupplySign_%d"), Index), TEXT("셀 보급  ·  E"), P + FVector(-13, -50, 186),
			{0, 180, 0}, FColor(146, 225, 255), 24);
		UPointLightComponent* L = Lamp(FString::Printf(TEXT("SupplyLantern_%d"), Index), P + FVector(0, 0, 87),
			FColor(75, 192, 255), Index == 0 ? 900 : 0, 325);
		if (Index == 1) { SupplyLamp = L; }
		if (Index == 2) { ReactorSupplyLamp = L; }
	}

	for (int32 Index = 0; Index < UE_ARRAY_COUNT(CollectorPositions); ++Index)
	{
		const FString Unit = FString::Printf(TEXT("Collector_%d_"), Index);
		const FVector P = CollectorPositions[Index];
		Piece(Unit + TEXT("Base"), TEXT("SM_Pad"), TEXT("M_Frame"), P + FVector(0, 0, 33),
			{158, 158, 66});
		Piece(Unit + TEXT("Tank"), TEXT("SM_Cell"), TEXT("M_Bulkhead"), P + FVector(0, 0, 106),
			{116, 116, 105}, FRotator::ZeroRotator, false);
		CollectorEmitters.Add(Piece(Unit + TEXT("Emitter"), TEXT("SM_Ring"), TEXT("M_Offline"),
			P + FVector(0, 0, 143), {145, 145, 19}, FRotator::ZeroRotator, false));
		Sign(Unit + TEXT("Label"), TEXT("자동 수집기"), P + FVector(0, 0, 204),
			{0, 180, 0}, FColor(154, 218, 196), 22);
	}

	// A wide approach and two sloping decks allow aimed movement on the way to the core.
	BuildReactor();
	Piece(TEXT("CoreRamp"), TEXT("Cube"), TEXT("M_ReactorAlloy"), {4410, 0, 67}, {650, 470, 38}, {13.5, 0, 0});
	Piece(TEXT("CoreDeck"), TEXT("Cube"), TEXT("M_ReactorIron"), {5160, 0, 128}, {1000, 795, 44});
	// Side ramps connect the raised core deck to both active mining lanes.
	for (int32 Side : {-1,1})
	{
		const FRotator Slope(0,0,Side*26.565);
		Piece(FString::Printf(TEXT("RecoveryRamp_%d"),Side),TEXT("Cube"),TEXT("M_ReactorAlloy"),
			{4900,Side*527.,63},{475,344,21},Slope);
		for (int32 Edge : {-1,1})
		{
			Piece(FString::Printf(TEXT("RampTrim_%d_%d"),Side,Edge),TEXT("Cube"),TEXT("M_Amber"),
				{4900.+Edge*214,Side*532.,74},{7,342,3},Slope,false);
		}
	}
	Piece(TEXT("CoreDeckTrim"), TEXT("SM_Ring"), TEXT("M_Amber"), {5290, 0, 154}, {505, 505, 8},
		FRotator::ZeroRotator, false);
	Piece(TEXT("CoreHousing"), TEXT("SM_Pad"), TEXT("M_ReactorAlloy"), {5290, 0, 170}, {321, 321, 40},
		FRotator::ZeroRotator, false);
	for (int32 Index = 0; Index < 6; ++Index)
	{
		const float Angle = (Index + .5f) * UE_TWO_PI / 6;
		const FVector P = FVector(5290, 0, 220) + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0) * 340;
		Piece(FString::Printf(TEXT("CorePillar_%d"), Index), TEXT("SM_Capacitor"), TEXT(""), P, FVector(100),
			FRotator(0, FMath::RadiansToDegrees(Angle), 0));
	}
	Piece(TEXT("GreenhouseTerrace"), TEXT("Cube"), TEXT("M_Verdigris"), {2720, 830, 161}, {1050, 265, 35});
	Piece(TEXT("TerraceExit"), TEXT("Cube"), TEXT("M_Verdigris"), {3220, 539, 76}, {260, 630, 33}, {0, 0, -15});
	Piece(TEXT("TerraceGuide"), TEXT("Cube"), TEXT("M_Mint"), {2720, 954, 182}, {1030, 8, 5},
		FRotator::ZeroRotator, false);
	Sign(TEXT("UpperSeamSign"), TEXT("고농축 광맥  ·  누적 500"), {2700, 763, 429},
		{0, -90, 0}, FColor(155, 255, 208), 33);
	Piece(TEXT("EntrySeamBed"), TEXT("SM_Pad"), TEXT("M_Panel"), {783, 651, 8}, {482, 510, 16},
		FRotator::ZeroRotator, false);
	Sign(TEXT("EntrySeamSign"), TEXT("정비 광맥  ·  누적 40"), {980, 610, 390},
		{0, 180, 0}, FColor(145, 213, 255), 27);
	Shortcut = Piece(TEXT("ServiceBridge"), TEXT("Cube"), TEXT("M_Frame"), {1797, 830, 82},
		{805, 270, 33}, {12.3, 0, 0});
	CoreLamp = Lamp(TEXT("CoreLamp"), {5110, 0, 450}, FColor(255, 152, 76), 1100, 870);

	Stars = CreateDefaultSubobject<UInstancedStaticMeshComponent>(TEXT("DistantStars"));
	Stars->SetupAttachment(RootComponent);
	Stars->SetStaticMesh(StarlightArt::Primitive(TEXT("Sphere")));
	Stars->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Stars->SetCanEverAffectNavigation(false);
	Stars->SetCastShadow(false);

	UDirectionalLightComponent* Sun = CreateDefaultSubobject<UDirectionalLightComponent>(TEXT("Sun"));
	Sun->SetupAttachment(RootComponent);
	Sun->SetRelativeRotation({-56, -35, 0});
	Sun->SetIntensity(2.1f);
	Sun->SetLightColor(FColor(176, 209, 255));
	Sun->SetMobility(EComponentMobility::Movable);
}

UStaticMeshComponent* AStarlightSite::Piece(const FString& Name, const TCHAR* Shape, const TCHAR* Tint,
	const FVector& At, const FVector& Size, const FRotator& Rotation, bool bSolid)
{
	UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(FName(*Name));
	Component->SetupAttachment(RootComponent);
	Component->SetRelativeLocation(At);
	Component->SetRelativeRotation(Rotation);
	Component->SetRelativeScale3D(Size / 100.0);
	Component->SetCollisionProfileName(bSolid ? TEXT("BlockAll") : TEXT("NoCollision"));
	Component->SetCanEverAffectNavigation(false);
	Component->SetCastShadow(bSolid);
	const TCHAR* Fallback = FCString::Strncmp(Shape, TEXT("SM_"), 3) == 0 ? TEXT("Cube") : Shape;
	Component->SetStaticMesh(StarlightArt::Primitive(Fallback));
	Parts.Add({Component, Shape, Tint});
	return Component;
}

void AStarlightSite::Sign(const FString& Name, const FString& Label, const FVector& At,
	const FRotator& Facing, const FColor& Color, float Height)
{
	UWidgetComponent* Signboard = CreateDefaultSubobject<UWidgetComponent>(FName(*(Name + TEXT("_Hangul"))));
	Signboard->SetupAttachment(RootComponent);
	Signboard->SetRelativeLocation(At);
	Signboard->SetRelativeRotation(Facing);
	Signboard->SetRelativeScale3D(FVector(Height / 56.f));
	Signboard->SetDrawSize(FVector2D(760, 112));
	Signboard->SetBlendMode(EWidgetBlendMode::Transparent);
	Signboard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Signboard->SetTwoSided(true);
	Signboard->SetTickWhenOffscreen(true);
	Signs.Add({Signboard, Label, Color});
}

void AStarlightSite::InstallSigns()
{
	TInlineComponentArray<UTextRenderComponent*> LegacySigns(this);
	for (UTextRenderComponent* Legacy : LegacySigns) { Legacy->SetVisibility(false); }
	if (!FSlateApplication::IsInitialized() || !FApp::CanEverRender()) { return; }

	for (const FSign& Signboard : Signs)
	{
		Signboard.Component->SetManuallyRedraw(false);
		Signboard.Component->SetRedrawTime(1.f);
		Signboard.Component->SetSlateWidget(
			SNew(SBox)
			.HAlign(HAlign_Center)
			.VAlign(VAlign_Center)
			[
				SNew(STextBlock)
				.Font(FCoreStyle::GetDefaultFontStyle(TEXT("Bold"), 44))
				.ColorAndOpacity(FSlateColor(FLinearColor(Signboard.Color)))
				.Text(FText::FromString(Signboard.Text))
			]);
		Signboard.Component->RequestRedraw();
	}
}

UPointLightComponent* AStarlightSite::Lamp(const FString& Name, const FVector& At, const FColor& Color,
	float Brightness, float Radius)
{
	UPointLightComponent* Light = CreateDefaultSubobject<UPointLightComponent>(FName(*Name));
	Light->SetupAttachment(RootComponent);
	Light->SetRelativeLocation(At);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetLightColor(Color);
	Light->SetIntensity(Brightness);
	Light->SetAttenuationRadius(Radius);
	Light->SetCastShadows(false);
	return Light;
}

void AStarlightSite::BuildRoom(int32 Zone, float Center, float HalfLength, float HalfWidth, const TCHAR* Trim)
{
	const FString Prefix = FString::Printf(TEXT("Room%d_"), Zone);
	Piece(Prefix + TEXT("Deck"), TEXT("Cube"), Zone == 0 ? TEXT("M_ServiceDeck") : (Zone == 1 ? TEXT("M_HothouseSoil") : TEXT("M_Deck")), {Center, 0, -31}, {HalfLength * 2, HalfWidth * 2, 62});
	for (int32 Side : {-1, 1})
	{
		const FString Rail = Prefix + FString::FromInt(Side);
		Piece(Rail + TEXT("_Base"), TEXT("Cube"), Zone == 1 ? TEXT("M_Verdigris") : TEXT("M_Wall"),
			{Center, Side * HalfWidth, 99}, {HalfLength * 2, 57, 198});
		Piece(Rail + TEXT("_Rim"), TEXT("Cube"), Zone == 1 ? TEXT("M_BarkRidge") : TEXT("M_Frame"),
			{Center, Side * HalfWidth, 203}, {HalfLength * 2, 69, 12});
		if (Zone == 1) { continue; } // The glasshouse has its own arched bays and plant beds.
		Piece(Rail + TEXT("_Guide"), TEXT("Cube"), Trim,
			{Center, Side * 397.0f, 2}, {HalfLength * 2 - 76, 6, 4}, FRotator::ZeroRotator, false);

		for (int32 Index = 0; Index < 5; ++Index)
		{
			const float X = Center + (Index - 2.0f) * HalfLength * 0.43f;
			const FString Bay = Rail + TEXT("_Bay") + FString::FromInt(Index);
			Piece(Bay + TEXT("_Post"), TEXT("SM_Cell"), TEXT("M_Bulkhead"),
				{X, Side * HalfWidth, 269}, {86, 110, 630});
			Piece(Bay + TEXT("_Glow"), TEXT("Cube"), Trim,
				{X, Side * (HalfWidth - 56), 257}, {14, 6, 108}, FRotator::ZeroRotator, false);
			Piece(Bay + TEXT("_DeckPanel"), TEXT("SM_Pad"), Zone == 0 ? TEXT("M_ServiceDeck") : TEXT("M_Panel"),
				{X, Side * (HalfWidth * .66f), 2}, {HalfLength * .38f, HalfWidth * .45f, 4},
				FRotator::ZeroRotator, false);
			if (Index == 1 || Index == 3)
			{
				const FColor Color = Zone == 0 ? FColor(244, 184, 130)
					: (Zone == 1 ? FColor(105, 255, 184) : FColor(255, 160, 91));
				Lamp(Bay + TEXT("_Lamp"), {X, Side * (HalfWidth - 520), 430}, Color, 1850, 1050);
			}
		}
	}
	if (Zone != 0) { return; }
	for (int32 Index = 0; Index < 5; ++Index)
	{
		Piece(Prefix + TEXT("Rib_") + FString::FromInt(Index), TEXT("Cube"), Zone == 0 ? TEXT("M_Gunmetal") : TEXT("M_Frame"),
			{Center + (Index - 2) * HalfLength * .43f, 0, 590}, {46, HalfWidth * 2 + 65, 35});
	}
}

void AStarlightSite::OnConstruction(const FTransform& Transform)
{
	Super::OnConstruction(Transform);
	Stars->SetMaterial(0, StarlightArt::Material(TEXT("M_Ice")));
	Stars->ClearInstances();
	FRandomStream Placement(46123);
	for (int32 Index = 0; Index < 132; ++Index)
	{
		const FVector P(Placement.FRandRange(-1600, 11500), Placement.FRandRange(-6400, 6400),
			Placement.FRandRange(830, 5100));
		const double Size = Placement.FRandRange(.031f, .095f);
		Stars->AddInstance(FTransform(FRotator::ZeroRotator, P, FVector(Size)));
	}
	TMap<FString, UStaticMesh*> Meshes;
	TMap<FString, UMaterialInterface*> Materials;
	for (const FPart& Part : Parts)
	{
		if (Part.Shape.StartsWith(TEXT("SM_")))
		{
			if (!Meshes.Contains(Part.Shape)) { Meshes.Add(Part.Shape, StarlightArt::Mesh(*Part.Shape)); }
			if (UStaticMesh* MeshAsset = Meshes[Part.Shape]) { Part.Component->SetStaticMesh(MeshAsset); }
		}
		if (Part.Tint.IsEmpty()) { continue; }
		if (!Materials.Contains(Part.Tint)) { Materials.Add(Part.Tint, StarlightArt::Material(*Part.Tint)); }
		if (UMaterialInterface* MaterialAsset = Materials[Part.Tint]) { Part.Component->SetMaterial(0, MaterialAsset); }
	}
	SetZone(0);
	Shortcut->SetVisibility(false);
	Shortcut->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	InstallSigns();
}

void AStarlightSite::BeginPlay()
{
	Super::BeginPlay();
	SetZone(0);
	InstallSigns();
	SpawnCrystals();
}

void AStarlightSite::SetZone(int32 NewZone)
{
	// The service entrance is covered by the two moving, collidable leaves.
	Gates[0]->SetVisibility(false);
	Gates[0]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (NewZone == 0)
	{
		bGreenhouseTriggered = false;
		OpeningElapsed = 0;
		SetActorTickEnabled(false);
		SetDoorFraction(0);
		PoweredCablePairs = -1;
		SetPoweredCablePairs(0);
		GateLamps[0]->SetMaterial(0, StarlightArt::Material(TEXT("M_Amber")));
		SupplyLamp->SetIntensity(0);
	}
	else if (!bGreenhouseTriggered)
	{
		bGreenhouseTriggered = true;
		OpeningElapsed = 0;
		SetPoweredCablePairs(1);
		SetActorTickEnabled(true);
	}
	SetReactorZone(NewZone);
}

void AStarlightSite::SetBridgeEnabled()
{
	Shortcut->SetVisibility(true);
	Shortcut->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
}

bool AStarlightSite::IsOnServiceDeck(const FVector& Position) const
{
	const FVector P = GetTransform().InverseTransformPosition(Position);
	return P.X > 1470 && P.X < 3410 && P.Y > 656 && P.Y < 1004 && P.Z > 122;
}

void AStarlightSite::SetHarvestProgress(int32 TotalEnergy)
{
	if (!bEntrySeamOpen && TotalEnergy >= AStarlightCharacter::EntrySeamGoal)
	{
		bEntrySeamOpen = true;
		for (const auto& Crystal : EntrySeam) { if (Crystal.IsValid()) { Crystal->SetSeamReady(); } }
	}
	if (!bUpperSeamOpen && TotalEnergy >= AStarlightCharacter::GreenhouseSeamGoal)
	{
		bUpperSeamOpen = true;
		for (const auto& Crystal : UpperSeam) { if (Crystal.IsValid()) { Crystal->SetSeamReady(); } }
	}
	if (!bCorePowered && TotalEnergy >= AStarlightCharacter::ZoneGoal(2))
	{
		bCorePowered = true;
		if (CoreCrystal.IsValid()) { CoreCrystal->SetSeamReady(); }
		ReleaseShield();
	}
}

void AStarlightSite::ActivateCollector(int32 Index)
{
	CollectorEmitters[Index]->SetMaterial(0, StarlightArt::Material(TEXT("M_Mint")));
}

void AStarlightSite::ShowHarvest(bool bUseRelay)
{
	const int32 Count = bUseRelay ? 2 : 1;
	for (int32 Index = 0; Index < Count; ++Index)
	{
		if (AStarlightFlash* Glow = GetWorld()->SpawnActor<AStarlightFlash>())
		{
			const FVector Origin = CollectorEmitters[Index]->GetComponentLocation();
			Glow->Beam(Origin, Origin + FVector(0, 0, 205), true);
		}
	}
}

int32 AStarlightSite::SupplyNear(const FVector& Position, int32 Zone) const
{
	for (int32 Index = 0; Index < UE_ARRAY_COUNT(SupplyPositions); ++Index)
	{
		if (Zone >= Index && (Index == 0 || (Index == 1 ? IsGreenhouseOpen() : IsReactorOpen())) && FVector::DistSquared(Position, GetTransform().TransformPosition(SupplyPositions[Index])) < FMath::Square(219.0))
		{
			return Index;
		}
	}
	return INDEX_NONE;
}

void AStarlightSite::SpawnCrystals()
{
	const FVector Beds[][12] = {
		{{-415, -300, 65}, {-340, -182, 54}, {-235, -240, 80}, {-325, 222, 64}, {-245, 303, 55}, {-120, 200, 80},
		 {65, -650, 76}, {185, -575, 58}, {272, -660, 89}, {391, 565, 90}, {483, 648, 63}, {578, 545, 66}},
		{{1490, 401, 67}, {1577, 504, 99}, {1681, 419, 76}, {2098, -405, 73}, {2197, -500, 101}, {2291, -386, 70},
		 {2670, 576, 80}, {2779, 658, 100}, {2890, 572, 72}, {2990, -644, 101}, {3100, -548, 74}, {3200, -660, 91}},
		{{3810, 440, 91}, {3915, 567, 60}, {4008, 482, 108}, {3970, -529, 73}, {4085, -649, 101}, {4183, -534, 73},
		 {4680, 650, 80}, {4780, 737, 99}, {4890, 651, 81}, {4882, -650, 89}, {5008, -711, 107}, {5105, -642, 72}}
	};
	const int32 Integrity[] = {20, 66, 202};
	const int32 Energy[] = {4, 10, 16};
	for (int32 Room = 0; Room < 3; ++Room)
	{
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(Beds[0]); ++Index)
		{
			const FVector P = GetTransform().TransformPosition(Beds[Room][Index]);
			const FRotator Rotation(0, Index * 27 + Room * 17, 0);
			AStarlightCrystal* Crystal = GetWorld()->SpawnActor<AStarlightCrystal>(P, Rotation);
			if (Crystal) { Crystal->Initialize(Room, Integrity[Room], Energy[Room], false); }
			if (Room == 2) { ReactorBeds.Add(Crystal); }
		}
	}
	const FVector EntryDeposits[] = {{697, 489, 78}, {771, 618, 80}, {909, 663, 89}, {768, 808, 79}};
	const FVector UpperDeposits[] = {{2289, 790, 255}, {2500, 803, 270}, {2730, 834, 270},
		{2880, 810, 263}, {3030, 864, 258}, {3136, 787, 249}};
	for (const FVector& Deposit : EntryDeposits)
	{
		if (AStarlightCrystal* Crystal = GetWorld()->SpawnActor<AStarlightCrystal>(
			GetTransform().TransformPosition(Deposit), FRotator(0, 25, 0)))
		{
			Crystal->Initialize(0, 36, 9, false, true, true);
			EntrySeam.Add(Crystal);
		}
	}
	for (const FVector& Deposit : UpperDeposits)
	{
		if (AStarlightCrystal* Crystal = GetWorld()->SpawnActor<AStarlightCrystal>(
			GetTransform().TransformPosition(Deposit), FRotator(0, -26, 0)))
		{
			Crystal->Initialize(1, 120, 22, false, true, true);
			UpperSeam.Add(Crystal);
		}
	}
	AStarlightCrystal* Core = GetWorld()->SpawnActor<AStarlightCrystal>(
		GetTransform().TransformPosition({5290, 0, CoreHeight}), FRotator(0, 18, 0));
	if (Core)
	{
		Core->Initialize(2, 640, 0, true, false, true);
		CoreCrystal = Core;
	}
}

AStarlightCrystal::AStarlightCrystal()
{
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Crystal"));
	RootComponent = Body;
	Body->SetCollisionProfileName(TEXT("BlockAll"));
	Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
	Body->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Body->SetCanEverAffectNavigation(false);
	Plinth = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Pedestal"));
	Plinth->SetupAttachment(Body);
	Plinth->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	for (int32 I = 0; I < 3; ++I)
	{
		UStaticMeshComponent* Fault = CreateDefaultSubobject<UStaticMeshComponent>(FName(*FString::Printf(TEXT("Fault%d"), I)));
		Fault->SetupAttachment(Body);
		Fault->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Fault->SetCastShadow(false);
		Fault->SetVisibility(false);
		Faults.Add(Fault);
	}
	Tendrils = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CrystalChipWest"));
	Tendrils->SetupAttachment(Body);
	Tendrils->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void AStarlightCrystal::Initialize(int32 InZone, int32 InHealth, int32 InEnergy, bool bInCore, bool bInDense, bool bLocked)
{
	Zone = InZone;
	Health = MaxHealth = InHealth;
	Reward = InEnergy;
	bCore = bInCore;
	bDense = bInDense;
	bSeamLocked = bLocked;
	if (bCore)
	{
		Body->SetStaticMesh(StarlightArt::Mesh(TEXT("SM_HelioCore")));
		RestoreMaterial();
		return;
	}
	UStaticMesh* CrystalMesh = StarlightArt::Mesh(TEXT("SM_ServiceOre"));
	if (!CrystalMesh) { CrystalMesh = StarlightArt::Primitive(TEXT("Sphere")); }
	Body->SetStaticMesh(CrystalMesh);
	const double Size = 0.78 + Zone * 0.11 + (bDense ? .17 : 0);
	Body->SetWorldScale3D(FVector(Size, Size, Size * 1.35));
	if (Zone == 1)
	{
		Tendrils->SetStaticMesh(StarlightArt::Mesh(TEXT("SM_OreTendrils")));
	}
	Plinth->SetStaticMesh(StarlightArt::Mesh(Zone == 1 ? TEXT("SM_RootboundBed") : TEXT("SM_ServiceBed")));
	for (int32 I = 0; I < Faults.Num(); ++I)
	{
		Faults[I]->SetStaticMesh(StarlightArt::Mesh(*FString::Printf(TEXT("SM_OreFault%d"), I + 1)));
	}
	RestoreMaterial();
}

const TCHAR* AStarlightCrystal::GetMineralName() const
{
	if (bCore) { return TEXT("발전실 핵 결정"); }
	if (bCharged) { return TEXT("공명 발전석 ×2"); }
	if (bDense) { return TEXT("고농축 광맥"); }
	return Zone == 0 ? TEXT("얼음 결정") : (Zone == 1 ? TEXT("온실 결정") : TEXT("발전석"));
}

void AStarlightCrystal::SetCharged(bool bActive)
{
	if (bCharged == bActive) { return; }
	bCharged = bActive;
	Plinth->SetMaterial(0, StarlightArt::Material(bActive ? TEXT("M_Plasma") : TEXT("M_Frame")));
	RestoreMaterial();
}

void AStarlightCrystal::SetSeamReady()
{
	bSeamLocked = false;
	RestoreMaterial();
}

int32 AStarlightCrystal::VisibleFaults() const
{
	int32 Count = 0;
	for (const UStaticMeshComponent* Fault : Faults) { if (Fault->IsVisible()) { ++Count; } }
	return Count;
}

void AStarlightCrystal::UpdateFaults()
{
	const float Remaining = float(Health) / MaxHealth;
	const float Thresholds[] = {1.f, .61f, .31f};
	for (int32 I = 0; I < Faults.Num(); ++I)
	{
		Faults[I]->SetVisibility(Health > 0 && Remaining < Thresholds[I]);
	}
}

void AStarlightCrystal::RestoreMaterial()
{
	if (!bCore)
	{
		const TCHAR* Slots[] = {TEXT("M_Azurite"), TEXT("M_JadeFacet"), TEXT("M_PolarFacet")};
		const TCHAR* Green[] = {TEXT("M_ViridianOre"), TEXT("M_JadeOre"), TEXT("M_CitronOre")};
		const TCHAR* Warm[] = {TEXT("M_CopperTube"), TEXT("M_SafetyPaint"), TEXT("M_WorkLight")};
		for (int32 I = 0; I < UE_ARRAY_COUNT(Slots); ++I)
		{
			const TCHAR* Tint = bCharged ? (I==0 ? TEXT("M_IonWake") : TEXT("M_StarLine")) : (bDense || Zone == 2) ? Warm[I] : (Zone == 1 ? Green[I] : Slots[I]);
			Body->SetMaterialByName(Slots[I], StarlightArt::Material(bSeamLocked ? TEXT("M_Offline") : Tint));
		}
		UpdateFaults();
		return;
	}
	Body->SetMaterialByName(TEXT("M_GoldenFacet"), StarlightArt::Material(bSeamLocked ? TEXT("M_ReactorAlloy") : TEXT("M_GoldenFacet")));
	Body->SetMaterialByName(TEXT("M_Sunstone"), StarlightArt::Material(Health <= MaxHealth / 3 ? TEXT("M_Plasma") : TEXT("M_Sunstone")));
}

void AStarlightCrystal::ReceivePulse(AStarlightCharacter& Player, int32 Strength)
{
	if (!IsAvailable() || bSeamLocked || Player.GetZone() < Zone) { return; }
	Health -= Strength;
	if (Health > 0)
	{
		if (!bCore)
		{
			UpdateFaults();
			Body->SetMaterialByName(TEXT("M_PolarFacet"), StarlightArt::Material(TEXT("M_StarLine")));
		}
		else { Body->SetMaterialByName(TEXT("M_GoldenFacet"), StarlightArt::Material(TEXT("M_HotFilament"))); }
		GetWorldTimerManager().SetTimer(FlashHandle, this, &AStarlightCrystal::RestoreMaterial, 0.10f);
		return;
	}

	if (!bCore)
	{
		Body->SetVisibility(false);
		if (Zone == 1) { Tendrils->SetVisibility(false); }
		UpdateFaults();
	}
	else { SetActorHiddenInGame(true); }
	SetActorEnableCollision(false);
	GetWorldTimerManager().ClearTimer(FlashHandle);
	Player.CrystalBroken(this);
	if (!bCore)
	{
		GetWorldTimerManager().SetTimer(RegrowHandle, this, &AStarlightCrystal::Regrow, Player.RegrowSeconds(bDense));
	}
}

void AStarlightCrystal::Regrow()
{
	Health = MaxHealth;
	RestoreMaterial();
	Body->SetVisibility(true);
	if (Zone == 1) { Tendrils->SetVisibility(true); }
	SetActorHiddenInGame(false);
	SetActorEnableCollision(true);
}

AStarlightSpark::AStarlightSpark()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("StarlightPath"));
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("EnergyFragment"));
	Body->SetupAttachment(RootComponent);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetCastShadow(false);
	for (int32 I = 0; I < 7; ++I)
	{
		UStaticMeshComponent* Part = CreateDefaultSubobject<UStaticMeshComponent>(FName(*FString::Printf(TEXT("LightTrail%d"), I)));
		Part->SetupAttachment(RootComponent);
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetVisibility(false);
		Trail.Add(Part);
	}
}

void AStarlightSpark::Initialize(AStarlightCharacter& Target, int32 InAmount)
{
	Collector = &Target;
	Amount = InAmount;
	Body->SetStaticMesh(StarlightArt::Mesh(TEXT("SM_Crystal")));
	Body->SetMaterial(0, StarlightArt::Material(TEXT("M_StarLine")));
	Body->SetRelativeScale3D({.105, .105, .20});
	UStaticMesh* Segment = StarlightArt::Primitive(TEXT("Cylinder"));
	UMaterialInterface* Glow = StarlightArt::Material(TEXT("M_StarLine"));
	for (UStaticMeshComponent* Part : Trail) { Part->SetStaticMesh(Segment); Part->SetMaterial(0, Glow); }
	SetLifeSpan(42.f);
}

void AStarlightSpark::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!Collector.IsValid()) { Destroy(); return; }
	Age += DeltaSeconds;
	Body->AddLocalRotation({0, DeltaSeconds * 140, DeltaSeconds * 44});
	if (!IsFlying())
	{
		Body->SetRelativeLocation(FVector(0, 0, 8 + 5 * FMath::Sin(Age * 3.8f)));
		const double Range = 190 + 56 * Collector->Level(EStarlightUpgrade::Magnet);
		if (Age < .18f || FVector::DistSquared(GetActorLocation(), Collector->GetActorLocation()) > FMath::Square(Range)) { return; }
		FlightStart = Body->GetComponentLocation();
		Body->SetRelativeLocation(FVector::ZeroVector);
		Takeoff = FlightStart + FVector(0, 0, 75) + Collector->GetActorRightVector() * 44;
		Duration = FMath::Clamp(float(FVector::Distance(FlightStart, Collector->GetFlaskIntake())) / 460.f, .44f, .77f);
		FlightTime = 0;
		SetLifeSpan(0.f);
	}
	FlightTime += DeltaSeconds;
	const float Progress = FMath::Min(FlightTime / Duration, 1.f);
	const FVector Intake = Collector->GetFlaskIntake();
	const FVector Approach = Intake + Collector->GetActorRightVector() * 60
		- Collector->GetActorForwardVector() * 54 + FVector(0, 0, 52);
	const auto PointAt = [&](double T)
	{
		const double U = 1 - T;
		return FlightStart*(U*U*U) + Takeoff*(3*U*U*T) + Approach*(3*U*T*T) + Intake*(T*T*T);
	};
	const FVector Head = PointAt(Progress);
	SetActorLocation(Head);
	const double Size = 1. - .74 * FMath::SmoothStep(.64f, 1.f, Progress);
	Body->SetRelativeScale3D(FVector(.105, .105, .20) * Size);
	FVector Previous = Head;
	for (int32 I = 0; I < Trail.Num(); ++I)
	{
		const FVector Next = PointAt(FMath::Max(0., Progress - (I+1)*.034));
		const FVector Delta = Previous - Next;
		Trail[I]->SetVisibility(Delta.SizeSquared() > .01);
		const double Width = .049 * (1. - double(I)/Trail.Num());
		Trail[I]->SetWorldScale3D({Width, Width, Delta.Size()/100.});
		Trail[I]->SetWorldLocationAndRotation((Next+Previous)*.5, FRotationMatrix::MakeFromZ(Delta.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector)).Rotator());
		Previous = Next;
	}
	if (Progress >= 1.f)
	{
		Collector->ReceiveFragment(Amount);
		Destroy();
	}
}

AStarlightFlash::AStarlightFlash()
{
	PrimaryActorTick.bCanEverTick = true;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Effect"));
	Strip = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("PulseBeam"));
	Strip->SetupAttachment(RootComponent);
	Strip->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Strip->SetCastShadow(false);
	for (int32 Index = 0; Index < 8; ++Index)
	{
		UStaticMeshComponent* Shard = CreateDefaultSubobject<UStaticMeshComponent>(
			FName(*FString::Printf(TEXT("Shard_%d"), Index)));
		Shard->SetupAttachment(RootComponent);
		Shard->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Shard->SetCastShadow(false);
		Shards.Add(Shard);
	}
}

void AStarlightFlash::Beam(const FVector& Start, const FVector& End, bool bChain)
{
	const FVector Travel = End - Start;
	SetActorLocation((Start + End) * .5);
	SetActorRotation(Travel.Rotation());
	LengthScale = FMath::Max(1., Travel.Size()) / 100.0;
	Span = bChain ? .26f : .14f;
	Strip->SetStaticMesh(StarlightArt::Primitive(TEXT("Cube")));
	Strip->SetMaterial(0, StarlightArt::Material(bChain ? TEXT("M_Mint") : TEXT("M_Flash")));
	Strip->SetRelativeScale3D({LengthScale, .045, .045});
}

void AStarlightFlash::Burst(const FVector& At, bool bCore)
{
	bBurst = true;
	Span = bCore ? 1.7f : .62f;
	// The large burst only happens once. Keep the normal mining effect small.
	if (bCore)
	{
		while (Shards.Num() < 36)
		{
			auto* Fragment = NewObject<UStaticMeshComponent>(this);
			Fragment->SetupAttachment(RootComponent);
			Fragment->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Fragment->SetCastShadow(false);
			Fragment->RegisterComponent();
			Shards.Add(Fragment);
		}
	}
	SetActorLocation(At);
	UStaticMesh* Shape = StarlightArt::Mesh(TEXT("SM_Crystal"));
	UMaterialInterface* Color = StarlightArt::Material(bCore ? TEXT("M_GoldenFacet") : TEXT("M_JadeFacet"));
	UMaterialInterface* Glint = StarlightArt::Material(bCore ? TEXT("M_IonWake") : TEXT("M_StarLine"));
	for (UStaticMeshComponent* Shard : Shards)
	{
		const FVector Direction = (FMath::VRand() + (bCore ? FVector(-.35, 0, .28) : FVector(0, 0, .65))).GetSafeNormal();
		Shard->SetStaticMesh(Shape);
		Shard->SetMaterial(0, Velocities.Num() % 3 == 1 ? Glint : Color);
		Shard->SetRelativeScale3D({.13, .11, .26});
		Shard->SetRelativeRotation(Direction.Rotation());
		Velocities.Add(Direction * (bCore ? FMath::FRandRange(325.f, 645.f) : 260.0f));
	}
}

void AStarlightFlash::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	Age += DeltaSeconds;
	if (Age >= Span) { Destroy(); return; }

	const double Fade = 1.0 - Age / Span;
	if (bBurst)
	{
		for (int32 Index = 0; Index < Shards.Num(); ++Index)
		{
			Velocities[Index].Z -= DeltaSeconds * 390;
			Shards[Index]->AddRelativeLocation(Velocities[Index] * DeltaSeconds);
			Shards[Index]->AddRelativeRotation({0, 300 * DeltaSeconds, 145 * DeltaSeconds});
			const double Size = Shards.Num() > 8 ? 1.4 + .36*(Index % 5) : 1.;
			Shards[Index]->SetRelativeScale3D(FVector(.15, .105, .30) * (Size * Fade));
		}
	}
	else
	{
		Strip->SetRelativeScale3D({LengthScale, .049 * Fade, .049 * Fade});
	}
}
