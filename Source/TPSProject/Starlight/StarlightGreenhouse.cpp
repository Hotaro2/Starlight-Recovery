#include "StarlightSite.h"

#include "Components/BoxComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"

void AStarlightSite::BuildGreenhouse()
{
	// Each four-metre bay carries a different pattern of missing panes.
	const int32 RoofVariants[] = {1, 2, 3, 2, 1, 3};
	for (int32 I = 0; I < UE_ARRAY_COUNT(RoofVariants); ++I)
	{
		const double X = 1300.0 + 400 * I;
		const FString Bay = FString::Printf(TEXT("GlasshouseBay%d_"), I);
		const FString Roof = FString::Printf(TEXT("SM_ConservatoryRoof%d"), RoofVariants[I]);
		Piece(Bay + TEXT("Glazing"), *Roof, TEXT(""), {X, 0, 0}, {101.01, 100, 100}, FRotator::ZeroRotator, false)->SetCastShadow(true);
		const double HangingSide = I % 2 ? 1.0 : -1.0;
		Piece(Bay + TEXT("Creepers"), TEXT("SM_GlasshouseCreeper"), TEXT(""),
			{X-198, HangingSide*576, 578}, {103, 108, 95}, {0, 0, -HangingSide*14}, false);
		for (const int32 Side : {-1, 1})
		{
			const FString Bank = Bay + FString::FromInt(Side);
			const double Y = Side * 1018.0;
			// Keep the bridge, upper seam and both service stations clear.
			const double BedHeight = Side > 0 && X >= 2200 && X <= 3150 ? 178 : 9;
			Piece(Bank + TEXT("Sill"), TEXT("SM_Pad"), TEXT("M_Verdigris"),
				{X, Y, BedHeight+13}, {329, 139, 36}, FRotator::ZeroRotator, false);
			Piece(Bank + TEXT("Loam"), TEXT("SM_Pad"), TEXT("M_HothouseSoil"),
				{X, Y, BedHeight+32}, {308, 124, 9}, FRotator::ZeroRotator, false);
			Piece(Bank + TEXT("Fern"), TEXT("SM_ConservatoryFern"), TEXT(""),
				{X-63, Y, BedHeight+32}, {134, 106, 136}, {0, I*43.0 + Side*32, 0}, false);
			Piece(Bank + TEXT("FernLow"), TEXT("SM_ConservatoryFern"), TEXT(""),
				{X+79, Y-44*Side, BedHeight+32}, {100, 122, 106}, {0, I*73.0, 0}, false);
			if ((I + (Side > 0 ? 1 : 0)) % 2 == 0)
			{
				const double Height = BedHeight > 100 ? 65 : 95;
				Piece(Bank + TEXT("Fig"), TEXT("SM_ConservatoryFig"), TEXT(""),
					{X+74, Y - Side*95, BedHeight+29}, {119, 115, Height}, {0, I*67.0, 0}, false)->SetCastShadow(true);
			}
		}
	}
	Piece(TEXT("GreenhouseFanlight"), TEXT("SM_ConservatoryFanlight"), TEXT(""),
		{3415, 0, 435}, {100, 153, 136}, FRotator::ZeroRotator, false);
	Piece(TEXT("NurseryNameplate"), TEXT("Cube"), TEXT("M_Verdigris"),
		{3390, 0, 466}, {16, 378, 61}, FRotator::ZeroRotator, false);
	Piece(TEXT("TerraceNameplate"), TEXT("Cube"), TEXT("M_Verdigris"),
		{2700, 780, 429}, {421, 20, 60}, FRotator::ZeroRotator, false);
	for (int32 Side : {-1, 1})
	{
		const FString End = FString::Printf(TEXT("NurseryEnd%d"), Side);
		Piece(End + TEXT("Timber"), TEXT("Cube"), TEXT("M_Verdigris"),
			{3442, Side*698.0, 198}, {54, 733, 396}, FRotator::ZeroRotator, false);
		Piece(End + TEXT("Lintel"), TEXT("Cube"), TEXT("M_BarkRidge"),
			{3405, Side*695.0, 389}, {26, 732, 23}, FRotator::ZeroRotator, false);
		Piece(End + TEXT("Ivy"), TEXT("SM_GlasshouseCreeper"), TEXT(""),
			{3390, Side*574.0, 386}, {137, 161, 136}, FRotator::ZeroRotator, false);
		Piece(End + TEXT("Fig"), TEXT("SM_ConservatoryFig"), TEXT(""),
			{3344, Side*773.0, 1}, {108, 131, 121}, {0, Side*36.0, 0}, false);
	}
	for (int32 I = 0; I < 4; ++I)
	{
		const FString Leg = FString::Printf(TEXT("RootGallery%d"), I);
		const double X = 2245 + I*313;
		Piece(Leg + TEXT("Pillar"), TEXT("SM_Pad"), TEXT("M_Verdigris"),
			{X, 809, 76}, {88, 170, 158}, FRotator::ZeroRotator, false);
		Piece(Leg + TEXT("Ivy"), TEXT("SM_GlasshouseCreeper"), TEXT(""),
			{X, 696, 175}, {78, 116, 70}, {0, 90, 0}, false);
	}
	for (int32 I = 0; I < 12; ++I)
	{
		const double X = 1200.0 + I*196;
		const double Y = 51.0 * FMath::Sin(I*.71);
		for (int32 Side : {-1, 1})
		{
			Piece(FString::Printf(TEXT("NurseryPaver%d_%d"), I, Side), TEXT("SM_Pad"), TEXT("M_ServiceDeck"),
				{X+Side*10, Y+Side*65, 2}, {189, 121, 9}, {0, Side*(3.0+I%3), 0}, false);
		}
	}
	// Low fronds mark the mineral beds without obscuring the shootable part of the ore.
	const FVector Fronds[] = {{1473, 561, 6}, {1752, 332, 6}, {2024,-537, 6},
		{2326,-608,6}, {2592,473,6}, {2913,672,6}, {3080,-764,6}, {3260,-491,6}};
	for (int32 I = 0; I < UE_ARRAY_COUNT(Fronds); ++I)
	{
		Piece(FString::Printf(TEXT("HarvestFrond%d"),I), TEXT("SM_ConservatoryFern"), TEXT(""),
			Fronds[I], {71, 70, 57}, {0, I*53.0, 0}, false);
	}
	for (int32 I = 0; I < 3; ++I)
	{
		const FVector At(1490 + 750.0*I, I%2 ? 398 : -381, 580);
		USpotLightComponent* Light = CreateDefaultSubobject<USpotLightComponent>(
			FName(*FString::Printf(TEXT("GlazingSunbreak%d"),I)));
		Light->SetupAttachment(RootComponent);
		Light->SetRelativeLocationAndRotation(At, FRotator(-66, I%2 ? 106 : -81, 0));
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetLightColor(FColor(255, 224, 163));
		Light->SetIntensity(18500);
		Light->SetAttenuationRadius(1140);
		Light->SetInnerConeAngle(17);
		Light->SetOuterConeAngle(39);
		Light->SetCastShadows(false);
	}
	Lamp(TEXT("NurseryAmbient"), {2195, 43, 277}, FColor(151, 220, 176), 2850, 1190);

	UBoxComponent* Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("GreenhouseGradeBounds"));
	Bounds->SetupAttachment(RootComponent);
	Bounds->SetRelativeLocation({2310, 0, 256});
	Bounds->InitBoxExtent({1100, 1120, 470});
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	UPostProcessComponent* Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("GreenhouseGrade"));
	Grade->SetupAttachment(Bounds);
	Grade->bUnbound = false;
	Grade->BlendRadius = 160;
	Grade->Settings.bOverride_AutoExposureBias = true;
	Grade->Settings.AutoExposureBias = -.42f;
	Grade->Settings.bOverride_BloomIntensity = true;
	Grade->Settings.BloomIntensity = .24f;
	Grade->Settings.bOverride_MotionBlurAmount = true;
	Grade->Settings.MotionBlurAmount = .07f;
}
