#include "StarlightGame.h"

#include "StarlightSite.h"
#include "Public/PlayerAnim.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Camera/CameraComponent.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Components/InputComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/SkeletalMesh.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/SpringArmComponent.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"

namespace
{
	const FStarlightUpgrade Catalogue[] = {
		{TEXT("광선 출력"), TEXT("한 발의 타격량이 늘어 결정이 더 빨리 깨집니다."), 15, 6, 3, 5},
		{TEXT("연쇄 광선"), TEXT("광선이 주변 결정으로 튑니다. 강화하면 더 멀리 퍼집니다."), 32, 5, 0, 3},
		{TEXT("초점 관통"), TEXT("우클릭 조준 중 발사하면 뒤쪽 결정까지 타격합니다."), 61, 4, 0, 0},
		{TEXT("자력 회수"), TEXT("멀리서도 결정 조각을 끌어당깁니다."), 10, 5, 3, 4},
		{TEXT("결정 농축"), TEXT("결정 하나에서 회수하는 에너지가 증가합니다."), 16, 5, 2, 4},
		{TEXT("연속 채집"), TEXT("짧은 시간 안에 결정 3개를 깨면 보너스 에너지를 얻습니다."), 36, 4, 0, 2},
		{TEXT("정비실 수집기"), TEXT("정비실에서 5초마다 에너지를 생산합니다."), 26, 5, 2, 4, 40},
		{TEXT("온실 중계기"), TEXT("온실에 두 번째 수집기를 설치하고 생산량을 늘립니다."), 36, 5, 0, 3, 0, EStarlightUpgrade::Collector},
		{TEXT("수집 동기화"), TEXT("결정을 깨면 잠시 수집기가 두 배 속도로 돌아갑니다."), 47, 4, 0, 2, 0, EStarlightUpgrade::Collector},
		{TEXT("공중 추진"), TEXT("두 번째 점프에서 앞으로 추진합니다."), 13, 4, 2, 3},
		{TEXT("정비 발판"), TEXT("온실 상층에 지름길을 엽니다. 강화하면 발판 위에서 빨라집니다."), 25, 3, 0, 3},
		{TEXT("광맥 탐지"), TEXT("가까운 고농축 광맥을 벽 너머로 표시합니다."), 34, 4, 0, 2},
		{TEXT("셀 용량"), TEXT("셀 하나로 더 오래 채집할 수 있습니다."), 15, 6, 3, 5},
		{TEXT("장전 속도"), TEXT("새 셀을 끼우는 시간이 짧아집니다."), 12, 5, 3, 4},
		{TEXT("셀 보관대"), TEXT("보급기에서 더 많은 예비 셀을 챙길 수 있습니다."), 12, 4, 2, 3},
		{TEXT("광선 가속"), TEXT("광선의 발사 간격을 단축합니다."), 24, 5, 2, 4},
		{TEXT("임계 공명"), TEXT("일정 확률로 직접 맞힌 결정에 두 배의 타격을 줍니다."), 44, 4, 0, 3},
		{TEXT("셀 재생"), TEXT("보관대에 빈자리가 있으면 예비 셀을 한 개씩 복구합니다."), 42, 4, 1, 3},
		{TEXT("결정 재생 촉진"), TEXT("앞으로 깨는 일반 결정과 고농축 광맥이 빨리 자랍니다."), 21, 4, 1, 3},
		{TEXT("에너지 복제"), TEXT("일정 확률로 조각의 에너지를 두 배로 복제합니다."), 63, 4, 0, 2},
		{TEXT("과충전"), TEXT("조각 6개를 회수하면 잠시 결정 채집량이 50% 늘어납니다."), 78, 3, 0, 1, 500},
		{TEXT("궤도 드론"), TEXT("가까운 결정을 자동 채집합니다. 핵은 직접 파괴하세요."), 125, 4, 0, 1, 500},
		{TEXT("발전실 증폭기"), TEXT("정비실 수집기와 온실 중계기의 생산량을 함께 높입니다."), 185, 3, 0, 0, 0, EStarlightUpgrade::Collector}
	};
	static_assert(UE_ARRAY_COUNT(Catalogue) == static_cast<int32>(EStarlightUpgrade::Count));
	const int32 Goals[] = {200, 1200, 3000};
	constexpr int32 NumZoneGates = 2;
	constexpr float SupplySeconds = 1.0f;
	constexpr float HarvestInterval = 5.0f;
	constexpr int32 RankPricePercent = 156;

	float ShotInterval(int32 Rank) { return .27f - .024f * Rank; }
	int32 CellPeriod(int32 Rank) { return 35 - 5*Rank; }
	int32 DronePower(int32 Rank) { return 4 + 4*Rank; }
	int32 SurgeDuration(int32 Rank) { return 5 + 3*Rank; }
	constexpr int32 SurgeGoal = 6;
	int32 PulsePower(int32 Rank) { return 4 + Rank * 2; }
	int32 ArcTargets(int32 Rank) { return Rank == 0 ? 0 : 1 + Rank / 2; }
	int32 ArcRange(int32 Rank) { return 158 + Rank * 32; }
	int32 PierceTargets(int32 Rank) { return Rank == 0 ? 0 : 1 + Rank / 3; }
	int32 PierceStrength(int32 Rank) { return 45 + Rank * 11; }
	int32 YieldBoost(int32 Rank) { return Rank * 12; }
	int32 ChainReward(int32 Rank) { return Rank == 0 ? 0 : 3 + Rank * 2; }
	float ComboWindow(int32 Rank) { return 3.0f + Rank * .85f; }
	int32 CollectorYield(int32 Rank) { return Rank == 0 ? 0 : 1 + Rank; }
	int32 RelayYield(int32 Rank) { return Rank == 0 ? 0 : 1 + Rank * 3; }
	int32 SyncSeconds(int32 Rank) { return Rank == 0 ? 0 : 3 + Rank * 2; }
	int32 BoostSpeed(int32 Rank) { return Rank == 0 ? 0 : 190 + Rank * 78; }

	void DrawPulse(UWorld& World, const FVector& Start, const FVector& End, bool bChain)
	{
		if (AStarlightFlash* Effect = World.SpawnActor<AStarlightFlash>())
		{
			Effect->Beam(Start, End, bChain);
		}
	}
}

int32 FStarlightUpgrade::PriceAt(int32 CurrentRank) const
{
	return FMath::RoundToInt(BasePrice * FMath::Pow(RankPricePercent / 100.0, CurrentRank));
}

int32 FStarlightUpgrade::LimitIn(int32 Zone) const
{
	return Zone == 0 ? EntryLimit : (Zone == 1 ? GreenhouseLimit : MaxRank);
}

AStarlightCharacter::AStarlightCharacter()
{
	CrosshairUIWidget = nullptr;
	SniperUIWidget = nullptr;
	AutoPossessPlayer = EAutoReceiveInput::Disabled;
	bUseControllerRotationYaw = true;
	PrimaryActorTick.bCanEverTick = true;
	SpringArm->TargetArmLength = 316;
	SpringArm->SocketOffset = FVector(0, 72, 25);
	SpringArm->bUsePawnControlRotation = true;
	SpringArm->ProbeSize = 14;
	SpringArm->bEnableCameraLag = true;
	SpringArm->CameraLagSpeed = 16;
	GetCharacterMovement()->MaxWalkSpeed = 550;
	GetCharacterMovement()->JumpZVelocity = 460;
	GetCharacterMovement()->AirControl = .43f;
	GetCharacterMovement()->bOrientRotationToMovement = false;

	static ConstructorHelpers::FClassFinder<UAnimInstance> Animation(TEXT("/Game/Animations/ABP_Player"));
	if (Animation.Succeeded()) { GetMesh()->SetAnimInstanceClass(Animation.Class); }
	static ConstructorHelpers::FObjectFinder<UAnimSequence> ReloadAnimation(
		TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Reload.MM_Rifle_Reload"));
	static ConstructorHelpers::FObjectFinder<UAnimSequence> FireAnimation(
		TEXT("/Game/Characters/Mannequins/Anims/Rifle/MM_Rifle_Fire.MM_Rifle_Fire"));
	ReloadSequence = ReloadAnimation.Object;
	FireSequence = FireAnimation.Object;
	SniperGunComp->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	CellIndicator = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("CellIndicator"));
	CellIndicator->SetupAttachment(SniperGunComp);
	CellIndicator->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RecoveryFlask = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("RecoveryFlask"));
	RecoveryFlask->SetupAttachment(GetMesh(), TEXT("spine_03"));
	RecoveryFlask->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	RecoveryFlask->SetCanEverAffectNavigation(false);
	static ConstructorHelpers::FObjectFinder<USoundWave> Chime(TEXT("/Game/Starlight/Audio/SW_OrbitalArrival.SW_OrbitalArrival"));
	ArrivalSound = Chime.Object;
	DroneBody = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OrbitDrone"));
	DroneRing = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("OrbitHalo"));
	DroneBody->SetupAttachment(RootComponent);
	DroneRing->SetupAttachment(DroneBody);
	for (auto* Part : {DroneBody.Get(), DroneRing.Get()})
	{
		Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Part->SetCastShadow(false);
		Part->SetVisibility(false);
	}
	InitializeSoundscape();
	Upgrades.Init(0, static_cast<int32>(EStarlightUpgrade::Count));
}

void AStarlightCharacter::MountFlask()
{
	RecoveryFlask->SetStaticMesh(StarlightArt::Mesh(TEXT("SM_RecoveryFlask")));
	const USkeletalMesh* MeshAsset = GetMesh()->GetSkeletalMeshAsset();
	if (!MeshAsset) { return; }
	const FReferenceSkeleton& Skeleton = MeshAsset->GetRefSkeleton();
	const int32 Spine = Skeleton.FindBoneIndex(RecoveryFlask->GetAttachSocketName());
	if (Spine == INDEX_NONE) { return; }
	const FTransform Reference = Skeleton.GetBoneAbsoluteTransform(Spine);
	const FQuat ActorToBone = (GetMesh()->GetRelativeRotation().Quaternion() * Reference.GetRotation()).Inverse();
	RecoveryFlask->SetRelativeLocationAndRotation(ActorToBone.RotateVector(FVector(-18, 0, 14)), ActorToBone);
}

FVector AStarlightCharacter::GetFlaskIntake() const
{
	return RecoveryFlask->GetComponentTransform().TransformPosition(FVector(-4, 0, 19));
}

void AStarlightCharacter::ReceiveFragment(int32 Amount)
{
	if (!IsPlaying() || bComplete || Amount <= 0) { return; }
	++Fragments;
	RecoveredTotal += Amount;
	CollectEnergy(Amount);
	const int32 Rank = Level(EStarlightUpgrade::Surge);
	if (Rank && SurgeTime <= 0.f && ++SurgeCharge >= SurgeGoal)
	{
		SurgeTime = SurgeDuration(Rank);
		SurgeCharge = 0;
	}
	ReturnVoice->Play();
	RecoveryFlask->SetMaterialByName(TEXT("M_StarLine"), StarlightArt::Material(TEXT("M_Flash")));
	GetWorldTimerManager().SetTimer(FlaskPulseTimer, FTimerDelegate::CreateWeakLambda(this, [this]()
	{
		RecoveryFlask->SetMaterialByName(TEXT("M_StarLine"), StarlightArt::Material(TEXT("M_StarLine")));
	}), .22f, false);
}

void AStarlightCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (UStaticMesh* Tool = StarlightArt::Mesh(TEXT("SM_PulseCarbine")))
	{
		SniperGunComp->SetStaticMesh(Tool);
		const FRotator Mount(-9, 169, 18);
		constexpr double ToolScale = .60;
		const FVector GripCenter(-14, 0, -17);
		SniperGunComp->SetRelativeLocationAndRotation(-Mount.RotateVector(GripCenter * ToolScale), Mount);
		SniperGunComp->SetRelativeScale3D(FVector(ToolScale));
		SniperGunComp->SetMaterial(0, StarlightArt::Material(TEXT("M_Bulkhead")));
		if (Tool->GetStaticMaterials().Num() > 1)
		{
			SniperGunComp->SetMaterial(1, StarlightArt::Material(TEXT("M_Mint")));
		}
		CellIndicator->SetStaticMesh(StarlightArt::Mesh(TEXT("SM_Cell")));
		CellIndicator->SetRelativeLocation({2, 13, 13});
		CellIndicator->SetRelativeScale3D({.25f, .12f, .09f});
	}
	MountFlask();
	DroneBody->SetStaticMesh(StarlightArt::Primitive(TEXT("Sphere")));
	DroneBody->SetMaterial(0, StarlightArt::Material(TEXT("M_StarLine")));
	DroneBody->SetRelativeScale3D(FVector(.16));
	DroneRing->SetStaticMesh(StarlightArt::Mesh(TEXT("SM_Ring")));
	DroneRing->SetMaterial(0, StarlightArt::Material(TEXT("M_Mint")));
	DroneRing->SetRelativeScale3D({2.1,2.1,.25});
	SetReloadLight(false);
	Camera->SetFieldOfView(81.f);
	if (const auto* Mode = GetStarlightMode(); Mode && UGameplayStatics::HasOption(Mode->OptionsString, TEXT("Retry")))
	{
		Opening = EStarlightOpening::Approach;
		FinishApproach();
	}
	else { SetMusicRoom(TitleRoom); }
}

void AStarlightCharacter::ToggleGuide()
{
	if (Opening == EStarlightOpening::Guide) { Opening = EStarlightOpening::Title; }
	else if (Opening == EStarlightOpening::Title) { Opening = EStarlightOpening::Guide; }
}

void AStarlightCharacter::BeginApproach()
{
	if (Opening != EStarlightOpening::Title) { return; }
	Opening = EStarlightOpening::Approach;
	ApproachTime = 0;
	CurrentMusic->FadeOut(.72f,0.f);
	if (ArrivalSound) { ArrivalCue = UGameplayStatics::SpawnSound2D(this, ArrivalSound); }
}

void AStarlightCharacter::FinishApproach()
{
	if (Opening != EStarlightOpening::Approach) { return; }
	Opening = EStarlightOpening::Playing;
	SetMusicRoom(0);
	if (ArrivalCue.IsValid()) { ArrivalCue->FadeOut(.18f,0.f); }
	if (auto* PC = Cast<APlayerController>(GetController()))
	{
		if (auto* HUD = Cast<AStarlightHUD>(PC->GetHUD())) { HUD->SetMenuInput(false); }
	}
	Confirm(TEXT("얼음 결정을 깨고 조각 가까이 이동해 에너지를 회수하세요."));
}

void AStarlightCharacter::CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult)
{
	Super::CalcCamera(DeltaTime,OutResult);
	if (IsPlaying()) { return; }
	// End on the live spring arm, including any camera collision correction.
	const double T = FMath::SmoothStep(.55, double(ApproachDuration), double(ApproachTime));
	const double U = 1.-T;
	const FVector Start = GetActorLocation()+FVector(535,445,276);
	const FVector Control1 = GetActorLocation()+FVector(245,408,234);
	const FVector Control2 = GetActorLocation()+FVector(-125,235,158);
	const FRotator Establishing = (GetActorLocation()+FVector(1010,-180,4)-Start).Rotation();
	OutResult.Location = U*U*U*Start + 3.*U*U*T*Control1 + 3.*U*T*T*Control2 + T*T*T*OutResult.Location;
	OutResult.Rotation = FQuat::Slerp(Establishing.Quaternion(),OutResult.Rotation.Quaternion(),T).Rotator();
	OutResult.FOV = FMath::Lerp(66.f,OutResult.FOV,float(T));
}

void AStarlightCharacter::SetupPlayerInputComponent(UInputComponent* Input)
{
	Input->BindAxis(TEXT("Turn"), this, &AStarlightCharacter::Turn);
	Input->BindAxis(TEXT("LookUp"), this, &AStarlightCharacter::LookUp);
	Input->BindAxis(TEXT("Horizontal"), this, &AStarlightCharacter::MoveRight);
	Input->BindAxis(TEXT("Vertical"), this, &AStarlightCharacter::MoveForward);
	Input->BindAction(TEXT("Jump"), IE_Pressed, this, &AStarlightCharacter::Jump);
	// Preserve even a tap that starts and ends in a single frame.
	Input->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &AStarlightCharacter::Fire);
	Input->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &AStarlightCharacter::StartAim);
	Input->BindKey(EKeys::RightMouseButton, IE_Released, this, &AStarlightCharacter::EndAim);
	Input->BindKey(EKeys::LeftControl, IE_Pressed, this, &AStarlightCharacter::StartAim);
	Input->BindKey(EKeys::LeftControl, IE_Released, this, &AStarlightCharacter::EndAim);
	Input->BindKey(EKeys::E, IE_Pressed, this, &AStarlightCharacter::StartSupply);
	Input->BindKey(EKeys::E, IE_Released, this, &AStarlightCharacter::EndSupply);
	Input->BindKey(EKeys::R, IE_Pressed, this, &AStarlightCharacter::Reload);
	Input->BindKey(EKeys::Tab, IE_Pressed, this, &AStarlightCharacter::ToggleShop);
	Input->BindKey(EKeys::Left, IE_Pressed, this, &AStarlightCharacter::PreviousCategory);
	Input->BindKey(EKeys::Right, IE_Pressed, this, &AStarlightCharacter::NextCategory);
	Input->BindKey(EKeys::One, IE_Pressed, this, &AStarlightCharacter::BuyFirst);
	Input->BindKey(EKeys::Two, IE_Pressed, this, &AStarlightCharacter::BuySecond);
	Input->BindKey(EKeys::Three, IE_Pressed, this, &AStarlightCharacter::BuyThird);
	Input->BindKey(EKeys::Enter, IE_Pressed, this, &AStarlightCharacter::RestartMission);
#if WITH_EDITOR
	Input->BindKey(EKeys::J, IE_Pressed, this, &AStarlightCharacter::GrantTestEnergy);
#endif
}

const AStarlightGameMode* AStarlightCharacter::GetStarlightMode() const
{
	return GetWorld()->GetAuthGameMode<AStarlightGameMode>();
}

const AStarlightCrystal* AStarlightCharacter::GetFocusedCrystal() const { return FocusedCrystal.Get(); }

void AStarlightCharacter::Tick(float Delta)
{
	Super::Tick(Delta);
	if (!IsPlaying())
	{
		TitleTime += Delta;
		if (Opening == EStarlightOpening::Approach)
		{
			ApproachTime += Delta;
			if (ApproachTime >= ApproachDuration) { FinishApproach(); }
		}
		return;
	}
	if (!bComplete) { Elapsed += Delta; }
	HitFlash = FMath::Max(0.f, HitFlash - Delta * 4.0f);
	ShotFlash = FMath::Max(0.f, ShotFlash - Delta * 6.f);
	NoticeTime -= Delta;
	GainTime = FMath::Max(0.f, GainTime - Delta);
	if (NoticeTime <= 0) { Notice.Reset(); }
	Camera->SetFieldOfView(FMath::FInterpTo(Camera->FieldOfView, bPrecisionAim ? 59.f : 81.f, Delta, 11));
	SpringArm->TargetArmLength = FMath::FInterpTo(SpringArm->TargetArmLength, bPrecisionAim ? 230.f : 316.f, Delta, 11);

	const AStarlightGameMode* Mode = GetStarlightMode();
	if (Mode && Mode->GetSite())
	{
		if (!bComplete) { UpdateRoomMusic(*Mode->GetSite()); }
		const int32 Nearby = Mode->GetSite()->SupplyNear(GetActorLocation(), Zone);
		if (SupplyIndex != Nearby) { SupplyTime = 0; }
		SupplyIndex = Nearby;
		const int32 Bridge = Level(EStarlightUpgrade::Bridge);
		GetCharacterMovement()->MaxWalkSpeed = 550 * (Bridge > 1 && Mode->GetSite()->IsOnServiceDeck(GetActorLocation())
			? 1.0f + .12f * (Bridge - 1) : 1.0f);
	}
	if (bSupplyHeld && SupplyIndex != INDEX_NONE && Cells < ReserveSize() && !bShopOpen && !bComplete && !IsReloading())
	{
		SupplyTime += Delta / SupplySeconds;
		while (SupplyTime >= 1.f && Cells < ReserveSize())
		{
			++Cells;
			SupplyTime -= 1.f;
			Confirm(TEXT("예비 셀을 보급했습니다."));
		}
	}
	else
	{
		SupplyTime = 0;
	}

	SyncTime = FMath::Max(0.f, SyncTime - Delta);
	ComboTime = FMath::Max(0.f, ComboTime - Delta);
	if (ComboTime == 0.f) { CrystalMarks = 0; }

	// Read the current button state instead of latching a pair of action callbacks.
	// A press carried over from research must not fire when the menu closes.
	if (const APlayerController* PC = Cast<APlayerController>(GetController()); PC && !bShopOpen && !bComplete)
	{
		const bool bDown = PC->IsInputKeyDown(EKeys::LeftMouseButton);
		const bool bPressed = PC->WasInputKeyJustPressed(EKeys::LeftMouseButton);
		if (!bDown || bPressed) { bBlockHeldFire = false; }
		if (bDown && !bPressed && !bBlockHeldFire && (Ammo > 0 || Cells > 0)) { Fire(); }
	}
	FocusTime -= Delta;
	if (FocusTime <= 0.f)
	{
		FocusTime = .10f;
		const FVector Origin = Camera->GetComponentLocation();
		FHitResult Focus;
		const FCollisionQueryParams Query(SCENE_QUERY_STAT(StarlightFocus), false, this);
		GetWorld()->LineTraceSingleByChannel(Focus, Origin, Origin + Camera->GetForwardVector() * 2800, ECC_Visibility, Query);
		FocusedCrystal = Cast<AStarlightCrystal>(Focus.GetActor());
	}

	if (!bComplete) { UpdateAutomation(Delta); }
}

int32 AStarlightCharacter::HarvestAmount() const
{
	const int32 Base = CollectorYield(Level(EStarlightUpgrade::Collector)) + RelayYield(Level(EStarlightUpgrade::Relay));
	return FMath::RoundToInt(Base * (1.f + .35f * Level(EStarlightUpgrade::Amplifier)));
}

float AStarlightCharacter::RegrowSeconds(bool bDense) const
{
	return (bDense ? 30.f : 18.f) * (1.f - .12f * Level(EStarlightUpgrade::Regrowth));
}

float AStarlightCharacter::GetRegenProgress() const
{
	return RegenTime / CellPeriod(Level(EStarlightUpgrade::Regen));
}

void AStarlightCharacter::UpdateAutomation(float Delta)
{
	SurgeTime = FMath::Max(0.f, SurgeTime - Delta);
	const int32 Regen = Level(EStarlightUpgrade::Regen);
	if (Regen && Cells < ReserveSize())
	{
		RegenTime += Delta;
		if (RegenTime >= CellPeriod(Regen))
		{
			RegenTime = 0;
			++Cells;
			if (Cells == ReserveSize()) { SupplyTime = 0; }
		}
	}
	else { RegenTime = 0; }
	if (Level(EStarlightUpgrade::Drone)) { UpdateDrone(Delta); }
	if (!Level(EStarlightUpgrade::Collector)) { return; }
	AutoTime += Delta * (SyncTime > 0 ? 2.f : 1.f);
	if (AutoTime < HarvestInterval) { return; }
	AutoTime -= HarvestInterval;
	const int32 Produced = HarvestAmount();
	PassiveTotal += Produced;
	CollectEnergy(Produced);
	if (const auto* Mode = GetStarlightMode(); Mode && Mode->GetSite())
	{
		Mode->GetSite()->ShowHarvest(Level(EStarlightUpgrade::Relay) > 0);
	}
}

void AStarlightCharacter::UpdateDrone(float Delta)
{
	const float Angle = Elapsed * 1.45f;
	DroneBody->SetRelativeLocation({80*FMath::Cos(Angle), -45+70*FMath::Sin(Angle), 110+10*FMath::Sin(Angle*2)});
	DroneRing->SetRelativeRotation(FRotator(32, Elapsed*125, 0));
	DroneTime -= Delta;
	if (DroneTime > 0.f) { return; }
	DroneTime = .35f;
	const FVector Origin = DroneBody->GetComponentLocation();
	const int32 Rank = Level(EStarlightUpgrade::Drone);
	double Closest = FMath::Square(540.0 + 60*Rank);
	AStarlightCrystal* Pick = nullptr;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(OrbitDrone), false, this);
	for (TActorIterator<AStarlightCrystal> It(GetWorld()); It; ++It)
	{
		if (It->IsCore() || !It->IsAvailable() || It->IsSeamLocked() || It->GetRoomIndex() > Zone) { continue; }
		const double Distance = FVector::DistSquared(Origin, It->GetActorLocation());
		if (Distance >= Closest) { continue; }
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit,Origin,It->GetActorLocation(),ECC_Visibility,Query) &&
			Hit.GetActor()!=*It) { continue; }
		Pick = *It;
		Closest = Distance;
	}
	if (Pick)
	{
		DroneTime = 1.45f;
		DrawPulse(*GetWorld(), Origin, Pick->GetActorLocation(), true);
		Pick->ReceivePulse(*this, DronePower(Rank));
	}
}

int32 AStarlightCharacter::Level(EStarlightUpgrade Upgrade) const { return Upgrades[static_cast<int32>(Upgrade)]; }
int32 AStarlightCharacter::DamagePerShot() const { return PulsePower(Level(EStarlightUpgrade::Power)); }
int32 AStarlightCharacter::MaxAmmoAt(int32 Rank) const { return 10 + 2 * Rank; }
int32 AStarlightCharacter::CellsAt(int32 Rank) const { return 3 + Rank; }
float AStarlightCharacter::ReloadAt(int32 Rank) const { return 1.20f - .12f * Rank; }
int32 AStarlightCharacter::MagazineSize() const { return MaxAmmoAt(Level(EStarlightUpgrade::Capacity)); }
int32 AStarlightCharacter::ReserveSize() const { return CellsAt(Level(EStarlightUpgrade::Reserve)); }
float AStarlightCharacter::ReloadSeconds() const { return ReloadAt(Level(EStarlightUpgrade::Reload)); }
float AStarlightCharacter::PassiveEnergyPerSecond() const
{
	return HarvestAmount() / HarvestInterval * (SyncTime > 0.f ? 2.f : 1.f);
}

int32 AStarlightCharacter::ZoneGoal(int32 ZoneIndex)
{
	return Goals[FMath::Clamp(ZoneIndex, 0, UE_ARRAY_COUNT(Goals) - 1)];
}

const FStarlightUpgrade& AStarlightCharacter::UpgradeAt(int32 Index) { return Catalogue[Index]; }

void AStarlightCharacter::StartAim() { bPrecisionAim = IsPlaying() && !bShopOpen && !bComplete; }
void AStarlightCharacter::EndAim() { bPrecisionAim = false; }
void AStarlightCharacter::StartSupply() { bSupplyHeld = IsPlaying() && !bShopOpen && !bComplete; }
void AStarlightCharacter::EndSupply() { bSupplyHeld = false; SupplyTime = 0; }

void AStarlightCharacter::Jump()
{
	if (!IsPlaying() || bShopOpen || bComplete) { return; }
	const bool bAirAssist = Level(EStarlightUpgrade::Boost) > 0 && GetCharacterMovement()->IsFalling() && JumpCurrentCount == 1;
	Super::Jump();
	if (bAirAssist) { LaunchCharacter(GetActorForwardVector() * BoostSpeed(Level(EStarlightUpgrade::Boost)), true, false); }
}

bool AStarlightCharacter::IsReloading() const { return GetWorldTimerManager().IsTimerActive(ReloadTimer); }

float AStarlightCharacter::ReloadProgress() const
{
	return IsReloading() ? FMath::Clamp(GetWorldTimerManager().GetTimerElapsed(ReloadTimer) / ReloadDuration, 0.f, 1.f) : 0.f;
}

void AStarlightCharacter::Reload()
{
	if (!IsPlaying() || bShopOpen || bComplete || IsReloading() || Ammo == MagazineSize()) { return; }
	if (Cells <= 0)
	{
		Confirm(TEXT("예비 셀이 없습니다. 보급기 앞에서 E를 길게 누르세요."));
		return;
	}
	ReloadDuration = ReloadSeconds();
	--Cells;
	SetReloadLight(true);
	GetWorldTimerManager().SetTimer(ReloadTimer, this, &AStarlightCharacter::FinishReload, ReloadDuration, false);
	if (ReloadSequence)
	{
		if (UAnimInstance* Animation = GetMesh()->GetAnimInstance())
		{
			Animation->PlaySlotAnimationAsDynamicMontage(ReloadSequence, TEXT("DefaultSlot"),
				.10f, .13f, ReloadSequence->GetPlayLength() / ReloadDuration);
		}
	}
}

void AStarlightCharacter::FinishReload()
{
	Ammo = MagazineSize();
	SetReloadLight(false);
	Confirm(TEXT("장전을 마쳤습니다."));
}

void AStarlightCharacter::SetReloadLight(bool bOn)
{
	if (UMaterialInterface* Light = StarlightArt::Material(bOn ? TEXT("M_Amber") : (Ammo > 0 ? TEXT("M_Mint") : TEXT("M_Offline"))))
	{
		CellIndicator->SetMaterial(0, Light);
	}
}

FTransform AStarlightCharacter::GetToolTransform() const { return SniperGunComp->GetComponentTransform(); }

void AStarlightCharacter::Fire()
{
	if (!IsPlaying() || bShopOpen || bComplete || IsReloading()) { return; }
	if (Ammo <= 0) { Reload(); return; }
	const float Now = GetWorld()->GetTimeSeconds();
	if (LastShotTime + ShotInterval(Level(EStarlightUpgrade::Haste)) > Now) { return; }
	LastShotTime = Now;
	++Shots;
	--Ammo;
	ShotFlash = 1.f;
	SetReloadLight(false);
	if (UPlayerAnim* Animation = Cast<UPlayerAnim>(GetMesh()->GetAnimInstance()))
	{
		if (FireSequence)
		{
			Animation->PlaySlotAnimationAsDynamicMontage(FireSequence, TEXT("DefaultSlot"), .035f, .095f, 1.35f);
		}
		else
		{
			Animation->PlayFireAnimation();
		}
	}

	const FVector Start = Camera->GetComponentLocation();
	const FVector Direction = Camera->GetForwardVector();
	const FVector End = Start + Direction * 2800;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(StarlightPulse), false, this);
	FHitResult Hit;
	const bool bBlocked = GetWorld()->LineTraceSingleByChannel(Hit, Start, End, ECC_Visibility, Query);
	const FVector Impact = bBlocked ? Hit.ImpactPoint : End;
	const FVector Muzzle = GetToolTransform().TransformPosition(FVector(60, 0, 7));
	DrawPulse(*GetWorld(), Muzzle, Impact, false);

	if (AStarlightCrystal* Crystal = Cast<AStarlightCrystal>(Hit.GetActor()); IsValid(Crystal) && Crystal->IsAvailable())
	{
		const int32 Strength = DamagePerShot();
		const int32 Chance = 8 * Level(EStarlightUpgrade::Resonance);
		const bool bCritical = Chance && FMath::RandRange(1,100) <= Chance;
		HitCrystal(*Crystal, bCritical ? 2 * Strength : Strength);
		if (bComplete) { return; }

		const int32 PierceRank = Level(EStarlightUpgrade::Pierce);
		if (bPrecisionAim && PierceRank > 0)
		{
			Query.AddIgnoredActor(Crystal);
			FVector Through = Impact;
			for (int32 Count = 0; Count < PierceTargets(PierceRank) && !bComplete; ++Count)
			{
				FHitResult Behind;
				if (!GetWorld()->LineTraceSingleByChannel(Behind, Through + Direction * 5, End, ECC_Visibility, Query)) { break; }
				AStarlightCrystal* Next = Cast<AStarlightCrystal>(Behind.GetActor());
				if (!Next) { break; }
				HitCrystal(*Next, FMath::Max(1, Strength * PierceStrength(PierceRank) / 100));
				DrawPulse(*GetWorld(), Through, Behind.ImpactPoint, true);
				Query.AddIgnoredActor(Next);
				Through = Behind.ImpactPoint;
			}
		}
		const int32 ChainRank = Level(EStarlightUpgrade::Chain);
		if (!bComplete && ChainRank > 0)
		{
			int32 Jumps = 0;
			for (TActorIterator<AStarlightCrystal> It(GetWorld()); It && Jumps < ArcTargets(ChainRank); ++It)
			{
				AStarlightCrystal* Target = *It;
				if (Target == Crystal || !Target->IsAvailable() || Target->IsCore() ||
					FVector::DistSquared(Target->GetActorLocation(), Crystal->GetActorLocation()) > FMath::Square(double(ArcRange(ChainRank)))) { continue; }
				FCollisionQueryParams ArcQuery(SCENE_QUERY_STAT(StarlightArc), false, this);
				ArcQuery.AddIgnoredActor(Crystal);
				FHitResult ArcHit;
				if (GetWorld()->LineTraceSingleByChannel(ArcHit, Crystal->GetActorLocation(),
					Target->GetActorLocation(), ECC_Visibility, ArcQuery) && ArcHit.GetActor() != Target) { continue; }
				DrawPulse(*GetWorld(), Crystal->GetActorLocation(), Target->GetActorLocation(), true);
				HitCrystal(*Target, FMath::Max(1, Strength * (45 + 7 * ChainRank) / 100));
				++Jumps;
			}
		}
	}
	if (Ammo == 0 && Cells > 0 && !bComplete) { Reload(); }
}

void AStarlightCharacter::HitCrystal(AStarlightCrystal& Crystal, int32 Strength)
{
	if (Crystal.IsSeamLocked())
	{
		if (Crystal.IsCore()) { Confirm(TEXT("누적 에너지 3,000을 모으면 핵의 보호막이 해제됩니다.")); }
		else { Confirm(TEXT("누적 에너지를 모으면 이 광맥을 활성화할 수 있습니다.")); }
		return;
	}
	HitFlash = 1.f;
	Crystal.ReceivePulse(*this, Strength);
}

void AStarlightCharacter::CrystalBroken(AStarlightCrystal* Crystal)
{
	PlayFracture(*Crystal);
	if (AStarlightFlash* Effect = GetWorld()->SpawnActor<AStarlightFlash>())
	{
		Effect->Burst(Crystal->GetActorLocation(), Crystal->IsCore());
	}
	if (Crystal->IsCore()) { CompleteMission(); return; }

	int32 Reward = Crystal->GetYield();
	if (Crystal->IsCharged()) { ++ChargedBreaks; Reward *= 2; }
	if (SurgeTime > 0.f) { Reward += Reward/2; }
	const int32 Chance = 6 * Level(EStarlightUpgrade::Duplicate);
	const bool bDuplicate = Chance && FMath::RandRange(1,100) <= Chance;
	Reward += FMath::RoundToInt(Reward * YieldBoost(Level(EStarlightUpgrade::Yield)) / 100.0);
	SyncTime = FMath::Max(SyncTime, float(SyncSeconds(Level(EStarlightUpgrade::Sync))));
	const int32 ComboRank = Level(EStarlightUpgrade::Combo);
	if (ComboRank > 0)
	{
		ComboTime = ComboWindow(ComboRank);
		if (++CrystalMarks == 3) { Reward += ChainReward(ComboRank); CrystalMarks = 0; }
	}
	if (bDuplicate) { Reward *= 2; }
	// Only live neighbours on the same tier can carry a root shock.
	if (Crystal->GetRoomIndex() == 1)
	{
		for (TActorIterator<AStarlightCrystal> It(GetWorld()); It; ++It)
		{
			if (It->GetRoomIndex()!=1 || !It->IsAvailable() || It->IsSeamLocked() ||
				It->IsDense()!=Crystal->IsDense() || FVector::DistSquared(It->GetActorLocation(), Crystal->GetActorLocation()) > 225.*225.) { continue; }
			DrawPulse(*GetWorld(), Crystal->GetActorLocation(), It->GetActorLocation(), true);
			++RootHits;
			It->ReceivePulse(*this, It->GetMaxHealth()/4);
		}
	}
	if (AStarlightSpark* Fragment = GetWorld()->SpawnActor<AStarlightSpark>(
		Crystal->GetActorLocation(), FRotator::ZeroRotator))
	{
		Fragment->Initialize(*this, Reward);
	}
}

#if WITH_EDITOR
void AStarlightCharacter::GrantTestEnergy()
{
	if (!IsPlaying() || bComplete) { return; }
	Confirm(TEXT("테스트 · 에너지 +100"));
	CollectEnergy(100);
}
#endif

void AStarlightCharacter::CollectEnergy(int32 Amount)
{
	if (!IsPlaying() || bComplete || Amount <= 0) { return; }
	const int32 OldTotal = TotalEnergy;
	RecentGain = GainTime > 0.f ? RecentGain + Amount : Amount;
	GainTime = 1.15f;
	Energy += Amount;
	TotalEnergy += Amount;
	const int32 OldZone = Zone;
	while (Zone < NumZoneGates && TotalEnergy >= Goals[Zone]) { ++Zone; }
	if (const AStarlightGameMode* Mode = GetStarlightMode(); Mode && Mode->GetSite())
	{
		if (Zone != OldZone) { Mode->GetSite()->SetZone(Zone); }
		Mode->GetSite()->SetHarvestProgress(TotalEnergy);
	}
	if (OldTotal < ZoneGoal(2) && TotalEnergy >= ZoneGoal(2)) { Confirm(TEXT("핵 보호막이 해제됐습니다. 발전실의 핵 결정을 파괴하세요.")); }
	else if (Zone != OldZone) { Confirm(Zone == 1 ? TEXT("온실로 전력을 보냅니다. 뿌리로 연결된 결정을 노리세요.") : TEXT("발전실 개방 중 · 빛나는 발전석은 보상 2배")); }
	else if (OldTotal < GreenhouseSeamGoal && TotalEnergy >= GreenhouseSeamGoal) { Confirm(TEXT("온실 상층의 고농축 광맥이 활성화됐습니다.")); }
	else if (OldTotal < EntrySeamGoal && TotalEnergy >= EntrySeamGoal) { Confirm(TEXT("정비 구역 안쪽 광맥과 자동 수집기 연구가 열렸습니다.")); }
}

void AStarlightCharacter::ToggleShop()
{
	if (!IsPlaying() || bComplete) { return; }
	bShopOpen = !bShopOpen;
	EndAim();
	EndSupply();
	bBlockHeldFire = true;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		PC->SetIgnoreMoveInput(bShopOpen);
		PC->SetIgnoreLookInput(bShopOpen);
		if (AStarlightHUD* HUD = Cast<AStarlightHUD>(PC->GetHUD()))
		{
			HUD->SetMenuInput(bShopOpen);
		}
	}
}

void AStarlightCharacter::SelectCategory(int32 Index) { if (bShopOpen) { Category = (Index + CategoryCount) % CategoryCount; } }
void AStarlightCharacter::PreviousCategory() { SelectCategory(Category - 1); }
void AStarlightCharacter::NextCategory() { SelectCategory(Category + 1); }
void AStarlightCharacter::BuyFirst() { if (bShopOpen) { BuyUpgrade(Category * 3); } }
void AStarlightCharacter::BuySecond() { if (bShopOpen) { BuyUpgrade(Category * 3 + 1); } }
void AStarlightCharacter::BuyThird() { if (bShopOpen && Category*3+2<UpgradeCount) { BuyUpgrade(Category * 3 + 2); } }

EStarlightPurchase AStarlightCharacter::PurchaseStatus(int32 Index) const
{
	if (!Upgrades.IsValidIndex(Index) || bComplete) { return EStarlightPurchase::Maxed; }
	const FStarlightUpgrade& Item = UpgradeAt(Index);
	const int32 Rank = Upgrades[Index];
	if (Rank >= Item.MaxRank) { return EStarlightPurchase::Maxed; }
	if (Rank >= Item.LimitIn(Zone)) { return EStarlightPurchase::SectorLocked; }
	if (TotalEnergy < Item.RequiredEnergy) { return EStarlightPurchase::MilestoneLocked; }
	if (Item.Prerequisite != EStarlightUpgrade::Count && !Level(Item.Prerequisite)) { return EStarlightPurchase::Prerequisite; }
	return Energy < Item.PriceAt(Rank) ? EStarlightPurchase::Unaffordable : EStarlightPurchase::Ready;
}

FString AStarlightCharacter::DescribeRankChange(EStarlightUpgrade Upgrade, int32 Rank) const
{
	const int32 Next = Rank + 1;
	switch (Upgrade)
	{
	case EStarlightUpgrade::Power: return FString::Printf(TEXT("발당 타격량  %d → %d"), PulsePower(Rank), PulsePower(Next));
	case EStarlightUpgrade::Chain: return FString::Printf(TEXT("연쇄 %d → %d개  ·  반경 %.1f → %.1f m"), ArcTargets(Rank), ArcTargets(Next), ArcRange(Rank) / 100.f, ArcRange(Next) / 100.f);
	case EStarlightUpgrade::Pierce: return FString::Printf(TEXT("관통 %d → %d개  ·  전달 타격 %d%%"), PierceTargets(Rank), PierceTargets(Next), PierceStrength(Next));
	case EStarlightUpgrade::Magnet: return FString::Printf(TEXT("회수 반경  %.1f → %.1f m"), 1.90f + .56f * Rank, 1.90f + .56f * Next);
	case EStarlightUpgrade::Yield: return FString::Printf(TEXT("회수 에너지  +%d%% → +%d%%"), YieldBoost(Rank), YieldBoost(Next));
	case EStarlightUpgrade::Combo: return FString::Printf(TEXT("연속 채집 보너스  %d → %d"), ChainReward(Rank), ChainReward(Next));
	case EStarlightUpgrade::Collector: return FString::Printf(TEXT("5초당 생산량  %d → %d"), CollectorYield(Rank), CollectorYield(Next));
	case EStarlightUpgrade::Relay: return FString::Printf(TEXT("5초당 추가 생산량  %d → %d"), RelayYield(Rank), RelayYield(Next));
	case EStarlightUpgrade::Sync: return FString::Printf(TEXT("두 배 생산 지속 시간  %d → %d초"), SyncSeconds(Rank), SyncSeconds(Next));
	case EStarlightUpgrade::Boost: return FString::Printf(TEXT("공중 추진 속도  %.1f → %.1f m/초"), BoostSpeed(Rank) / 100.f, BoostSpeed(Next) / 100.f);
	case EStarlightUpgrade::Bridge: return Rank == 0 ? TEXT("온실 상층 지름길 설치") : FString::Printf(TEXT("발판 위 이동 속도  +%d%% → +%d%%"), 12 * (Rank - 1), 12 * Rank);
	case EStarlightUpgrade::Survey: return FString::Printf(TEXT("광맥 표시 반경  %.1f → %.1f m"), Rank == 0 ? 0.f : 4.5f + 1.8f * Rank, 4.5f + 1.8f * Next);
	case EStarlightUpgrade::Capacity: return FString::Printf(TEXT("셀당 발사 수  %d → %d발"), MaxAmmoAt(Rank), MaxAmmoAt(Next));
	case EStarlightUpgrade::Reload: return FString::Printf(TEXT("장전 시간  %.2f → %.2f초"), ReloadAt(Rank), ReloadAt(Next));
	case EStarlightUpgrade::Reserve: return FString::Printf(TEXT("예비 셀 한도  %d → %d개"), CellsAt(Rank), CellsAt(Next));
	case EStarlightUpgrade::Haste: return FString::Printf(TEXT("발사 간격  %.3f → %.3f초"), ShotInterval(Rank), ShotInterval(Next));
	case EStarlightUpgrade::Resonance: return FString::Printf(TEXT("두 배 타격 확률  %d%% → %d%%"), Rank*8, Next*8);
	case EStarlightUpgrade::Regen: return FString::Printf(TEXT("예비 셀 1개 재생  ·  %d초마다"), CellPeriod(Next));
	case EStarlightUpgrade::Regrowth: return FString::Printf(TEXT("재생 시간 단축  %d%% → %d%%"), Rank*12, Next*12);
	case EStarlightUpgrade::Duplicate: return FString::Printf(TEXT("두 배 회수 확률  %d%% → %d%%"), Rank*6, Next*6);
	case EStarlightUpgrade::Surge: return FString::Printf(TEXT("과충전 지속 시간  %d초"), SurgeDuration(Next));
	case EStarlightUpgrade::Drone: return FString::Printf(TEXT("드론 타격량  %d  ·  탐색 반경 %.1f m"), DronePower(Next), 5.4f+.6f*Next);
	case EStarlightUpgrade::Amplifier: return FString::Printf(TEXT("자동 생산 배율  %.2f → %.2f배"), 1.f+.35f*Rank, 1.f+.35f*Next);
	default: return FString();
	}
}

bool AStarlightCharacter::BuyUpgrade(int32 Index)
{
	if (!Upgrades.IsValidIndex(Index) || bComplete) { return false; }
	const FStarlightUpgrade& Item = UpgradeAt(Index);
	switch (PurchaseStatus(Index))
	{
	case EStarlightPurchase::SectorLocked: Confirm(TEXT("다음 구역을 복구하면 연구 단계가 열립니다.")); return false;
	case EStarlightPurchase::MilestoneLocked: Confirm(FString::Printf(TEXT("누적 에너지 %d가 필요합니다."), Item.RequiredEnergy)); return false;
	case EStarlightPurchase::Prerequisite: Confirm(TEXT("정비실 수집기를 먼저 설치하세요.")); return false;
	case EStarlightPurchase::Maxed: Confirm(TEXT("최고 단계에 도달했습니다.")); return false;
	case EStarlightPurchase::Unaffordable: Confirm(TEXT("강화에 필요한 에너지가 부족합니다.")); return false;
	default: break;
	}
	int32& Rank = Upgrades[Index];
	Energy -= Item.PriceAt(Rank);
	++Rank;
	ResearchVoice->Play();
	if (Index == static_cast<int32>(EStarlightUpgrade::Drone))
	{
		DroneBody->SetVisibility(true, true);
	}
	else if (Index == static_cast<int32>(EStarlightUpgrade::Bridge))
	{
		if (const AStarlightGameMode* Mode = GetStarlightMode(); Mode && Mode->GetSite()) { Mode->GetSite()->SetBridgeEnabled(); }
	}
	else if (Index == static_cast<int32>(EStarlightUpgrade::Collector) || Index == static_cast<int32>(EStarlightUpgrade::Relay))
	{
		if (const AStarlightGameMode* Mode = GetStarlightMode(); Mode && Mode->GetSite())
		{
			Mode->GetSite()->ActivateCollector(Index == static_cast<int32>(EStarlightUpgrade::Relay) ? 1 : 0);
		}
	}
	Confirm(FString::Printf(TEXT("%s %d단계 강화 완료"), Item.Name, Rank));
	return true;
}

void AStarlightCharacter::CompleteMission()
{
	if (bShopOpen) { ToggleShop(); }
	bComplete = true;
	CurrentMusic->FadeOut(.85f,0.f);
	NextMusic->FadeOut(.5f,0.f);
	EndAim();
	EndSupply();
	if (const AStarlightGameMode* Mode = GetStarlightMode(); Mode && Mode->GetSite()) { Mode->GetSite()->SetZone(3); }
	GetWorldTimerManager().SetTimer(ResultsTimer, this, &AStarlightCharacter::ShowMissionResults, 2.75f, false);
}

void AStarlightCharacter::ShowMissionResults()
{
	bResultsReady = true;
	if (APlayerController* PC = Cast<APlayerController>(GetController()))
	{
		if (AStarlightHUD* HUD = Cast<AStarlightHUD>(PC->GetHUD()))
		{
			HUD->SetMenuInput(true);
		}
	}
}

void AStarlightCharacter::RestartMission()
{
	if (bResultsReady) { UGameplayStatics::OpenLevel(this, FName(TEXT("/Game/Starlight/Lvl_Starlight")), true, TEXT("Retry")); }
}

void AStarlightCharacter::Confirm(const FString& Message) { Notice = Message; NoticeTime = 3.15f; }

AStarlightGameMode::AStarlightGameMode()
{
	DefaultPawnClass = AStarlightCharacter::StaticClass();
	HUDClass = AStarlightHUD::StaticClass();
}

void AStarlightGameMode::StartPlay()
{
	for (TActorIterator<AStarlightSite> It(GetWorld()); It; ++It) { Site = *It; break; }
	if (!Site) { Site = GetWorld()->SpawnActor<AStarlightSite>(); }
	Super::StartPlay();
}
