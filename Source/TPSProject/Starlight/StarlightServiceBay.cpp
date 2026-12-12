#include "StarlightSite.h"
#include "Components/StaticMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Components/PostProcessComponent.h"

void AStarlightSite::BuildServiceBay()
{
	UBoxComponent* Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("ServiceLightingBounds"));
	Bounds->SetupAttachment(RootComponent);
	Bounds->SetRelativeLocation({-200, 0, 210});
	Bounds->InitBoxExtent({1350, 1150, 650});
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	UPostProcessComponent* Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("ServiceLighting"));
	Grade->SetupAttachment(Bounds);
	Grade->bUnbound = false;
	Grade->BlendRadius = 220;
	Grade->Settings.bOverride_AutoExposureBias = true;
	Grade->Settings.AutoExposureBias = -.8f;
	Grade->Settings.bOverride_MotionBlurAmount = true;
	Grade->Settings.MotionBlurAmount = .07f;
	Grade->Settings.bOverride_BloomIntensity = true;
	Grade->Settings.BloomIntensity = .20f;

	// Leave the centre aisle, both equipment stations and the mineral beds walkable.
	for (int32 Side : {-1, 1})
	{
		const FString Wall = FString::Printf(TEXT("ServiceWall%d_"), Side);
		const double Y = 976.0 * Side;
		const FRotator Facing(0, Side * 90.0, 0);
		for (int32 Bay = 0; Bay < 4; ++Bay)
		{
			const FString Name = Wall + FString::FromInt(Bay);
			const double X = -780.0 + Bay * 480;
			Piece(Name + TEXT("Liner"), TEXT("Cube"), TEXT("M_Gunmetal"),
				{X, Y, 270}, {455, 22, 310}, FRotator::ZeroRotator, false);
			Piece(Name + TEXT("Machine"), ((Side < 0 && Bay == 1) || (Side > 0 && Bay >= 2)) ? TEXT("SM_ExtractorWall") : TEXT("SM_DockSwitchboard"), TEXT(""),
				{X - 78, Y - 14 * Side, 266}, {115, 140, 118}, Facing, false);
			Piece(Name + TEXT("Conduits"), TEXT("SM_ReturnManifold"), TEXT(""),
				{X + 132, Y - 15 * Side, 275}, {115, 97, 133}, Facing, false);
			Piece(Name + TEXT("Haunch"), TEXT("Cube"), TEXT("M_SafetyPaint"),
				{X - 126, Y - 75 * Side, 490}, {34, 225, 29}, {0, 0, Side * 38.0}, false);
			Piece(Name + TEXT("Soffit"), TEXT("Cube"), TEXT("M_Grille"),
				{X, Y - 115 * Side, 541}, {455, 270, 18}, FRotator::ZeroRotator, false);
			Piece(Name + TEXT("Canopy"), TEXT("SM_ServiceGantry"), TEXT(""),
				{X, Y - 255 * Side, 522}, {110, 216, 84}, Facing, false);
			Piece(Name + TEXT("FloorFeed"), TEXT("SM_ReturnManifold"), TEXT(""),
				{X, Y - 27 * Side, 108}, {135, 238, 122}, Facing, false);
		}

		// The vent stacks flank the airlock and give the far wall a readable silhouette.
		const FString Lock = Wall + TEXT("Airlock");
		Piece(Lock + TEXT("Backdrop"), TEXT("Cube"), TEXT("M_Gunmetal"),
			{1054, Side * 680.0, 236}, {26, 698, 470}, FRotator::ZeroRotator, false);
		Piece(Lock + TEXT("Machinery"), Side < 0 ? TEXT("SM_ExtractorWall") : TEXT("SM_DockSwitchboard"), TEXT(""),
			{1024, Side * 592.0, 265}, {132, 235, 151}, FRotator::ZeroRotator, false);
		Piece(Lock + TEXT("Exhaust"), TEXT("SM_ReturnManifold"), TEXT(""),
			{1011, Side * 686.0, 98}, {133, 271, 141}, FRotator::ZeroRotator, false);
		Piece(Lock + TEXT("Arm"), TEXT("Cube"), TEXT("M_Ceramic"),
			{1011, Side * 334.0, 183}, {71, 36, 350}, {0, 0, Side * -12.0}, false);
		Piece(Lock + TEXT("Shoulder"), TEXT("Cube"), TEXT("M_SafetyPaint"),
			{1008, Side * 266.0, 360}, {73, 138, 28}, {0, 0, Side * -34.0}, false);
		for (int32 I = 0; I < CablePairs; ++I)
		{
			const FString Dash = Lock + TEXT("Feed") + FString::FromInt(I);
			const double X = -850.0 + 284 * I;
			Piece(Dash + TEXT("Tray"), TEXT("Cube"), TEXT("M_Gunmetal"),
				{X, Side * 396.0, 4}, {282, 23, 3}, FRotator::ZeroRotator, false);
			ServicePowerLights.Add(Piece(Dash, TEXT("Cube"), TEXT("M_CopperTube"),
				{X, Side * 396.0, 7}, {273, 12, 3}, FRotator::ZeroRotator, false));
		}
		const auto AddLeafPart = [&](const FString& Name, const TCHAR* Shape, const TCHAR* Tint,
			const FVector& P, const FVector& Size, const FRotator& Rotation, bool bSolid = false)
		{
			UStaticMeshComponent* Part = Piece(Lock + Name, Shape, Tint, P, Size, Rotation, bSolid);
			Part->SetMobility(EComponentMobility::Movable);
			ServiceDoorParts.Add({Part, P, Side});
		};
		const FVector Center(1070, Side * 149.0, 193);
		AddLeafPart(TEXT("Leaf"), TEXT("Cube"), TEXT("M_Gunmetal"), Center, {32, 298, 386}, FRotator::ZeroRotator, true);
		AddLeafPart(TEXT("Shield"), TEXT("SM_Pad"), TEXT("M_Panel"), Center + FVector(-19, 0, 6),
			{262, 223, 15}, {90, 0, 0});
		for (int32 J = 0; J < 3; ++J)
		{
			AddLeafPart(TEXT("Hazard") + FString::FromInt(J), TEXT("Cube"), TEXT("M_SafetyPaint"),
				{1038, Side * (70.0+J*40), 99}, {4, 15, 59}, {0, 0, -31});
		}
	}
	for (int32 Tile = 0; Tile < 10; ++Tile)
	{
		const double X = -947.0 + 201 * Tile;
		Piece(TEXT("ServiceAisle") + FString::FromInt(Tile), TEXT("SM_WalkwayGrate"), TEXT(""),
			{X, 0, 2}, {100, 139, 100}, FRotator::ZeroRotator, false);
	}
	Piece(TEXT("HoistRunway"), TEXT("Cube"), TEXT("M_Gunmetal"), {32, -432, 558}, {1940, 40, 49}, FRotator::ZeroRotator, false);
	Piece(TEXT("HoistBeamLip"), TEXT("Cube"), TEXT("M_SafetyPaint"), {32, -432, 532}, {1940, 57, 10}, FRotator::ZeroRotator, false);
	Piece(TEXT("SuspendedServiceHoist"), TEXT("SM_BayHoist"), TEXT(""), {75, -432, 463}, {110, 122, 108}, FRotator(0, 9, 0), false);
	Piece(TEXT("ServiceStencilBacking"), TEXT("Cube"), TEXT("M_Grille"), {1019, -601, 393}, {8, 433, 71}, FRotator::ZeroRotator, false);
	Sign(TEXT("ServiceStencil"), TEXT("01   궤도 정비창"), {1012, -601, 390}, {0, 180, 0}, FColor(232, 194, 145), 42);
	Piece(TEXT("LockHeader"), TEXT("SM_ServiceGantry"), TEXT(""), {1014, 0, 434}, {174, 314, 130},
		FRotator::ZeroRotator, false);
	Piece(TEXT("AirlockSignPlate"), TEXT("Cube"), TEXT("M_Grille"), {988, 0, 492}, {11, 360, 64}, FRotator::ZeroRotator, false);
	Piece(TEXT("SeamSignPlate"), TEXT("Cube"), TEXT("M_Grille"), {991, 610, 390}, {11, 425, 62}, FRotator::ZeroRotator, false);
	Lamp(TEXT("DockWorkLamp"), {-405, -460, 280}, FColor(255, 175, 103), 3600, 620);
	Lamp(TEXT("ServiceLockLamp"), {717, 50, 318}, FColor(255, 187, 120), 3200, 720);
}

void AStarlightSite::SetPoweredCablePairs(int32 Count)
{
	if (PoweredCablePairs == Count) { return; }
	UMaterialInterface* Lit = StarlightArt::Material(TEXT("M_Mint"));
	UMaterialInterface* Dark = StarlightArt::Material(TEXT("M_CopperTube"));
	for (int32 I = 0; I < ServicePowerLights.Num(); ++I)
	{
		const int32 Pair = I % CablePairs;
		if (PoweredCablePairs < 0 || (Pair < PoweredCablePairs) != (Pair < Count))
		{
			ServicePowerLights[I]->SetMaterial(0, Pair < Count ? Lit : Dark);
		}
	}
	PoweredCablePairs = Count;
}

void AStarlightSite::SetDoorFraction(float Alpha)
{
	DoorFraction = FMath::Clamp(Alpha, 0.f, 1.f);
	const float Slide = 335.f * FMath::SmoothStep(0.f, 1.f, DoorFraction);
	for (const FDoorPanel& DoorPart : ServiceDoorParts)
	{
		DoorPart.Component->SetRelativeLocation(DoorPart.ClosedPosition + FVector(0, DoorPart.Side * Slide, 0));
	}
}

void AStarlightSite::UpdateServiceDoor(float DeltaSeconds)
{
	constexpr float PairInterval = .25f;
	constexpr float DoorStartsAt = CablePairs * PairInterval;
	constexpr float SlideSeconds = 1.25f;
	OpeningElapsed += DeltaSeconds;
	SetPoweredCablePairs(FMath::Min(CablePairs, 1 + FMath::FloorToInt(OpeningElapsed / PairInterval)));
	if (OpeningElapsed < DoorStartsAt) { return; }
	if (DoorFraction == 0.f) { GateLamps[0]->SetMaterial(0, StarlightArt::Material(TEXT("M_Mint"))); }
	SetDoorFraction((OpeningElapsed - DoorStartsAt) / SlideSeconds);
	if (IsGreenhouseOpen())
	{
		SupplyLamp->SetIntensity(900);
	}
}

