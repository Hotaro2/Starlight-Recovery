#include "StarlightSite.h"

#include "Components/PointLightComponent.h"
#include "Components/BoxComponent.h"
#include "Components/PostProcessComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"

void AStarlightSite::BuildReactor()
{
	// Keep the facets readable under the emissive rings and the final flare.
	auto* Bounds = CreateDefaultSubobject<UBoxComponent>(TEXT("DynamoGradeBounds"));
	Bounds->SetupAttachment(RootComponent);
	Bounds->SetRelativeLocation({4690, 0, 400});
	Bounds->InitBoxExtent({1100, 1120, 550});
	Bounds->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	auto* Grade = CreateDefaultSubobject<UPostProcessComponent>(TEXT("DynamoGrade"));
	Grade->SetupAttachment(Bounds);
	Grade->bUnbound = false;
	Grade->BlendRadius = 180;
	Grade->Settings.bOverride_AutoExposureBias = true;
	Grade->Settings.AutoExposureBias = -.87f;
	Grade->Settings.bOverride_BloomIntensity = true;
	Grade->Settings.BloomIntensity = .29f;
	Grade->Settings.bOverride_MotionBlurAmount = true;
	Grade->Settings.MotionBlurAmount = .055f;

	const FVector Hub(5290, 0, CoreHeight);
	for (int32 Side : {-1, 1})
	{
		const FString Bank = FString::Printf(TEXT("Dynamo%d_"), Side);
		auto* Door = Piece(Bank + TEXT("Shutter"), TEXT("SM_DynamoDoor"), TEXT(""),
			{3500, 0, 194.0+Side*96.5}, FVector(100), {0, 0, Side < 0 ? 180.0 : 0.0});
		Door->SetMobility(EComponentMobility::Movable);
		Shutters.Add(Door);
		for (int32 J = 0; J < 5; ++J)
		{
			LockBars.Add(Piece(Bank+TEXT("Charge")+FString::FromInt(J), TEXT("Cube"), TEXT("M_Brass"),
				{3429, Side*301.0, 56.0+J*70}, {10, 21, 50}, FRotator::ZeroRotator, false));
		}
		for (int32 J = 0; J < 5; ++J)
		{
			const FString Bay = Bank + FString::FromInt(J);
			const double X = 3720 + J*453;
			Piece(Bay+TEXT("Casing"), TEXT("Cube"), TEXT("M_ReactorIron"),
				{X, Side*1100.0, 429}, {450, 60, 856}, FRotator::ZeroRotator, false);
			Piece(Bay+TEXT("Condenser"), TEXT("SM_Cell"), TEXT("M_ReactorAlloy"),
				{X, Side*1048.0, 405}, {195, 146, 738}, FRotator::ZeroRotator, false);
			Piece(Bay+TEXT("Bus"), TEXT("Cube"), TEXT("M_Plasma"),
				{X, Side*969.0, 396}, {17, 9, 518}, FRotator::ZeroRotator, false);
			Piece(Bay+TEXT("Pipe"), TEXT("SM_ReturnManifold"), TEXT(""),
				{X+146, Side*1030.0, 436}, {185, 401, 196}, {0, 0, 90}, false);
			Piece(Bay+TEXT("Brace"), TEXT("Cube"), TEXT("M_Brass"),
				{X, Side*878.0, 768}, {42, 538, 34}, {0, 0, Side*31.0}, false);
		}
		Piece(Bank+TEXT("RampTrack"), TEXT("Cube"), TEXT("M_Plasma"),
			{4405, Side*202.0, 90}, {650, 6, 4}, {13.5, 0, 0}, false);
		Piece(Bank+TEXT("Walkway"), TEXT("Cube"), TEXT("M_Brass"),
			{4970, Side*202.0, 152}, {482, 10, 4}, FRotator::ZeroRotator, false);
		Piece(Bank+TEXT("Rail"), TEXT("Cube"), TEXT("M_Gunmetal"),
			{4650, Side*678.0, 900}, {2320, 60, 42}, FRotator::ZeroRotator, false);
		Lamp(Bank+TEXT("Glow"), {4855, Side*490.0, 462}, FColor(255,119,53), 3300, 930);
	}
	Piece(TEXT("DynamoBackdrop"), TEXT("Cube"), TEXT("M_ReactorIron"),
		{5755,0,454}, {17,2200,913}, FRotator::ZeroRotator, false);
	Piece(TEXT("DynamoCeiling"), TEXT("Cube"), TEXT("M_ReactorIron"),
		{4650,0,955}, {2300,2220,30}, FRotator::ZeroRotator, false)->SetCastShadow(true);
	Piece(TEXT("Stator"), TEXT("SM_Stator"), TEXT(""), {5690,0,CoreHeight}, FVector(100), FRotator::ZeroRotator, false);
	for (int32 I = 0; I < 24; ++I)
	{
		if (I == 6) { continue; }
		const float Angle = I*15.f;
		const FQuat AroundAxis(FVector::ForwardVector, FMath::DegreesToRadians(Angle));
		const FVector P = FVector(5725,0,CoreHeight) + AroundAxis.RotateVector(FVector(0,492,0));
		Piece(TEXT("Radiator")+FString::FromInt(I), TEXT("Cube"), I%3 ? TEXT("M_ReactorAlloy") : TEXT("M_Brass"),
			P, {27, 192, 17}, AroundAxis.Rotator(), false);
	}
	// The two axis offsets leave a clear view of the crystal from the approach ramp.
	for (int32 I = 0; I < 2; ++I)
	{
		const FVector Center = Hub + FVector(I ? 109 : 227,0,0);
		auto* Rotor = Piece(TEXT("DynamoRotor")+FString::FromInt(I), TEXT("SM_DynamoRotor"), TEXT(""),
			Center, FVector(I ? 90 : 126), FRotator::ZeroRotator, false);
		Rotor->SetMobility(EComponentMobility::Movable);
		Rotors.Add(Rotor);
	}

	const auto Effect = [&](const FString& Name, const TCHAR* Mesh, const TCHAR* Tint)
	{
		auto* Part = Piece(Name, Mesh, Tint, Hub, FVector(100), FRotator::ZeroRotator, false);
		Part->SetMobility(EComponentMobility::Movable);
		Part->SetVisibility(false);
		return Part;
	};
	Shield = Effect(TEXT("DynamoShield"), TEXT("SM_DynamoField"), TEXT(""));
	Starburst = Effect(TEXT("CoreFlare"), TEXT("Sphere"), TEXT("M_HotFilament"));
	LightColumn = Effect(TEXT("ReactorBeam"), TEXT("Cylinder"), TEXT("M_StarLine"));
	for (int32 I = 0; I < 3; ++I)
	{
		Waves.Add(Effect(TEXT("Shockwave")+FString::FromInt(I), TEXT("SM_DynamoWave"), TEXT("")));
		Streaks.Add(Effect(TEXT("Corona")+FString::FromInt(I), TEXT("SM_CoronaStreaks"), TEXT("")));
	}
}

void AStarlightSite::SetReactorZone(int32 NewZone)
{
	Gates[1]->SetVisibility(false);
	Gates[1]->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (NewZone == 0)
	{
		bReactorStarted = false;
		ReactorSupplyLamp->SetIntensity(0);
		ReactorDoorTime = 0;
		NovaAge = ShieldAge = -1.f;
		Shield->SetVisibility(true);
		Starburst->SetVisibility(false);
		LightColumn->SetVisibility(false);
		for (auto* Wave : Waves) { Wave->SetVisibility(false); }
		for (auto* Streak : Streaks) { Streak->SetVisibility(false); }
		UpdateShutters();
		CoreLamp->SetLightColor(FColor(100, 170, 255));
		CoreLamp->SetIntensity(2400);
	}
	if (NewZone >= 2 && !bReactorStarted)
	{
		bReactorStarted = true;
		SetActorTickEnabled(true);
	}
	if (NewZone >= 3 && NovaAge < 0.f)
	{
		NovaAge = 0.f;
		for (int32 I : {0, 2})
		{
			Waves[I]->EmptyOverrideMaterials();
			Streaks[I]->EmptyOverrideMaterials();
		}
		ShieldAge = -1.f;
		Shield->SetVisibility(false);
		CoreLamp->SetLightColor(FColor(255, 167, 70));
		UpdateReactorEffects();
	}
}

void AStarlightSite::UpdateShutters()
{
	const float Slide = FMath::SmoothStep(1.f, ReactorDoorDuration, ReactorDoorTime);
	for (int32 I = 0; I < Shutters.Num(); ++I)
	{
		const double SignZ = I == 0 ? -1.0 : 1.0;
		Shutters[I]->SetRelativeLocation({3500,0,194.0 + SignZ*(96.5+Slide*209)});
		Shutters[I]->SetVisibility(!IsReactorOpen());
		Shutters[I]->SetCollisionEnabled(IsReactorOpen() ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
	}
	const int32 Powered = FMath::Min(5,FMath::FloorToInt(ReactorDoorTime*5));
	if (Powered == PoweredBars) { return; }
	PoweredBars = Powered;
	for (int32 I=0; I<LockBars.Num(); ++I)
	{
		LockBars[I]->SetMaterial(0, StarlightArt::Material(I%5 < Powered ? TEXT("M_Plasma") : TEXT("M_Brass")));
	}
	GateLamps[1]->SetMaterial(0, StarlightArt::Material(Powered==5 ? TEXT("M_Mint") : TEXT("M_Amber")));
}

bool AStarlightSite::IsShieldVisible() const
{
	return Shield->IsVisible();
}

void AStarlightSite::ReleaseShield()
{
	ShieldAge = 0.f;
	for (int32 I = 0; I < Waves.Num(); ++I)
	{
		for (auto* Part : {Waves[I], Streaks[I]})
		{
			Part->SetMaterialByName(TEXT("M_HotFilament"), StarlightArt::Material(TEXT("M_IonWake")));
			Part->SetMaterialByName(TEXT("M_Plasma"), StarlightArt::Material(TEXT("M_StarLine")));
		}
	}
	CoreLamp->SetLightColor(FColor(101, 203, 255));
	UpdateReactorEffects();
}

void AStarlightSite::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (IsGreenhouseOpening()) { UpdateServiceDoor(DeltaSeconds); }
	if (bReactorStarted) { UpdateReactor(DeltaSeconds); }
	else if (!IsGreenhouseOpening()) { SetActorTickEnabled(false); }
}

void AStarlightSite::UpdateReactor(float DeltaSeconds)
{
	if (!IsReactorOpen())
	{
		ReactorDoorTime = FMath::Min(ReactorDoorTime+DeltaSeconds, ReactorDoorDuration);
		UpdateShutters();
		if (IsReactorOpen()) { ReactorSupplyLamp->SetIntensity(900); }
	}
	const float Speed = NovaAge >= 0 ? 1.7f : (bCorePowered ? 1.1f : .48f);
	RotorAngle = FMath::Fmod(RotorAngle+Speed*DeltaSeconds, UE_TWO_PI);
	// Each quarter-turn powers one group of three. Keep ordinary beds mineable.
	const int32 Bed = FMath::Clamp(FMath::FloorToInt(RotorAngle * 4.f / UE_TWO_PI), 0, 3);
	if (IsReactorOpen() && ActiveBed != Bed && NovaAge < 0.f)
	{
		ActiveBed = Bed;
		for (int32 I=0; I<ReactorBeds.Num(); ++I)
		{
			if (ReactorBeds[I].IsValid()) { ReactorBeds[I]->SetCharged(I/3 == Bed); }
		}
	}
	for (int32 I=0; I<Rotors.Num(); ++I)
	{
		const FQuat Tilt(FVector::UpVector, I ? -.32f : .18f);
		const FQuat Spin(FVector::ForwardVector, I ? -RotorAngle*2.f : RotorAngle);
		Rotors[I]->SetRelativeRotation(Tilt*Spin);
	}
	if (Shield->IsVisible()) { Shield->SetRelativeRotation(FRotator(0, RotorAngle*42, 0)); }
	if (ShieldAge >= 0.f) { ShieldAge += DeltaSeconds; }
	if (NovaAge >= 0.f) { NovaAge += DeltaSeconds; }
	if (ShieldAge >= 0.f || NovaAge >= 0.f) { UpdateReactorEffects(); }
}

void AStarlightSite::UpdateReactorEffects()
{
	const bool bFinale = NovaAge >= 0;
	const float Age = bFinale ? NovaAge : ShieldAge;
	const float Lifetime = bFinale ? 2.65f : 1.1f;
	const float Phase = FMath::Clamp(Age/Lifetime,0.f,1.f);
	if (!bFinale)
	{
		Shield->SetRelativeScale3D(FVector(1.f + .38f*FMath::SmoothStep(0.f,.32f,Age)));
		Shield->SetVisibility(Age < .32f);
	}
	// Offset the three fronts so the expanding blast keeps a readable silhouette.
	for (int32 I=0; I<Waves.Num(); ++I)
	{
		const float T = (Phase - I*.095f)/.79f;
		const bool bVisible = T >= 0 && T < 1;
		Waves[I]->SetVisibility(bVisible);
		Streaks[I]->SetVisibility(bVisible);
		if (!bVisible) { continue; }
		const float Radius = (bFinale ? .35f : 1.4f) + (bFinale ? 7.f : 2.8f)*(1.f-FMath::Square(1.f-T));
		const float Width = 1.f - T;
		Waves[I]->SetRelativeScale3D({Width, Radius, Radius});
		Waves[I]->SetRelativeRotation(FRotator(I==0 ? 0 : 64, I*47.f, Age*43));
		Streaks[I]->SetRelativeScale3D(FVector(Radius*(.85f+I*.12f)));
		Streaks[I]->SetRelativeRotation(FRotator(13*I, -17*I, Age*(I+1)*17));
	}
	Starburst->SetVisibility(bFinale && Age<.46f);
	Starburst->SetRelativeScale3D(FVector(FMath::Max(.001f, 2.45f*(1.f - Age/.46f))));
	if (bFinale)
	{
		const float BeamWidth = .03f + .43f*FMath::Sin(UE_PI*Phase);
		LightColumn->SetVisibility(Phase < 1);
		LightColumn->SetRelativeScale3D({BeamWidth,BeamWidth,11});
	}
	CoreLamp->SetIntensity(2200 + (bFinale ? 34000 : 12000)*FMath::Square(1-Phase));
	if (Phase >= 1)
	{
		CoreLamp->SetLightColor(bFinale ? FColor(120,255,204) : FColor(255,154,65));
		if (bFinale) { SetActorTickEnabled(false); }
		else { ShieldAge = -1; }
	}
}
