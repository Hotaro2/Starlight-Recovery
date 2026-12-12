#if WITH_DEV_AUTOMATION_TESTS
#include "StarlightGame.h"
#include "StarlightSite.h"
#include "Camera/CameraComponent.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "UnrealClient.h"

// Play the real map with a fresh pawn. Only movement, view, button and HUD
// commands are issued. Energy, ore damage, inventory and gates are read-only.
namespace
{
	class FRecoveryRun : public IAutomationLatentCommand
	{
		using U = EStarlightUpgrade;
		FAutomationTestBase& Test;
		float Started = 0, NextLog = 0, NextAction = 0, Since = 0, LastTarget = 0;
		int32 Stage = 0, Room = 0, Bed = -1, Spent = 0, Purchases = 0, Stops = 0;
		bool bSurge = false, bRegen = false;
		bool bSeekingCore = false, bCaptured = false, bFiring = false, bSupply = false, bRefill = false;
		TWeakObjectPtr<AStarlightCrystal> Target;
		TWeakObjectPtr<AStarlightCrystal> Skip;
		float LastMotion = 0;
		FVector LastPosition = FVector::ZeroVector;
		FVector Destination = FVector::ZeroVector;
		enum class ETask { Choose, Approach, Aim, Collect, Return };
		ETask Task = ETask::Choose;

		static void Capture(const TCHAR* Name)
		{
			if (FApp::CanEverRender() && FParse::Param(FCommandLine::Get(),TEXT("RecoveryPreview")))
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
					FPaths::Combine(FPaths::ProjectSavedDir(), Name)), true, false);
			}
		}

		static void Hold(APlayerController& PC, FKey Key, bool& State, bool Down)
		{
			if (Down == State) { return; }
			State = Down;
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(Key,Down ? IE_Pressed : IE_Released,Down ? 1.f : 0.f));
		}

		static bool Walk(AStarlightCharacter& P, const FVector& Point, float Range = 55)
		{
			const FVector Delta = Point - P.GetActorLocation();
			if (Delta.SizeSquared2D() < Range*Range) { return true; }
			P.AddMovementInput(Delta.GetSafeNormal2D(),FMath::Clamp(float(Delta.Size2D()/240.),.36f,1.f));
			return false;
		}

		void Log(const TCHAR* Name, AStarlightCharacter& P)
		{
			const FString Line = FString::Printf(TEXT("RecoveryRun %s time=%.2f total=%d passive=%d fragments=%d shots=%d spent=%d upgrades=%d supplies=%d pos=%s"),
				Name,P.GetElapsed(),P.GetTotalEnergy(),P.GetPassiveTotal(),P.GetFragments(),P.GetShots(),Spent,Purchases,Stops,*P.GetActorLocation().ToCompactString());
			UE_LOG(LogTemp,Display,TEXT("%s"),*Line);
			if (FCString::Strcmp(Name,TEXT("progress")) != 0) { Test.AddInfo(Line); }
		}

		bool Research(AStarlightCharacter& P, APlayerController& PC)
		{
			// Buy in order when affordable, skipping items that are still locked.
			struct FPlan { U Kind; int32 Rank; };
			static const FPlan Plan[] = {
				{U::Magnet,1},{U::Power,1},{U::Collector,1},{U::Capacity,1},{U::Power,2},
				{U::Yield,1},{U::Reload,1},{U::Haste,1},{U::Power,3},{U::Regrowth,1},
				{U::Chain,1},{U::Relay,1},{U::Regen,1},{U::Magnet,2},{U::Bridge,1},
				{U::Power,4},{U::Capacity,2},{U::Resonance,1},{U::Reserve,1},{U::Duplicate,1},
				{U::Surge,1},{U::Drone,1},{U::Sync,1},{U::Combo,1},{U::Haste,2},
				{U::Power,5},{U::Chain,2},{U::Yield,2},{U::Collector,2},{U::Survey,1},
				{U::Amplifier,1},{U::Power,6},{U::Pierce,1},{U::Drone,2},{U::Regen,2},
				{U::Boost,1},{U::Capacity,3},{U::Relay,2},{U::Haste,3},{U::Resonance,2},
				{U::Surge,2},{U::Yield,3},{U::Amplifier,2},{U::Reload,2}
			};
			for (const auto& Want : Plan)
			{
				if (P.Level(Want.Kind) >= Want.Rank) { continue; }
				const int32 I = static_cast<int32>(Want.Kind);
				const auto State = P.PurchaseStatus(I);
				if (State == EStarlightPurchase::Unaffordable) { break; }
				if (State != EStarlightPurchase::Ready) { continue; }
				if (!P.IsShopOpen())
				{
					P.ToggleShop();
					NextAction = P.GetElapsed()+1.3f;
					return true;
				}
				const int32 Cost = P.UpgradeAt(I).PriceAt(P.Level(Want.Kind));
				PC.GetHUD()->NotifyHitBoxClick(FName(*FString::Printf(TEXT("Track%d"),I/3+1)));
				PC.GetHUD()->NotifyHitBoxClick(FName(*FString::Printf(TEXT("Offer%d"),I%3+1)));
				if (!Test.TestEqual(TEXT("Research card selected"), P.Level(Want.Kind), Want.Rank)) { return false; }
				Spent += Cost;
				if (Want.Kind==U::Amplifier && Want.Rank==1) { Capture(TEXT("Recovery-Orbit.png")); }
				if (Want.Kind==U::Surge && Want.Rank==1) { Capture(TEXT("Recovery-Surge.png")); }
				if (++Purchases==1) { Log(TEXT("firstUpgrade"),P); }
				NextAction=P.GetElapsed()+.85f;
				return true;
			}
			if (P.IsShopOpen()) { P.ToggleShop(); NextAction=P.GetElapsed()+.45f; return true; }
			return false;
		}

	public:
		explicit FRecoveryRun(FAutomationTestBase& In) : Test(In) {}
		virtual bool Update() override
		{
			UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
			auto* PC = World ? World->GetFirstPlayerController() : nullptr;
			auto* Player = PC ? Cast<AStarlightCharacter>(PC->GetPawn()) : nullptr;
			if (!Player || !PC->GetHUD()) { Test.AddError(TEXT("Open Lvl_Starlight in game mode")); return true; }
			auto& P = *Player;
			auto* Site = P.GetStarlightMode()->GetSite();
			if (!Stage)
			{
				Test.TestEqual(TEXT("Empty wallet"),P.GetEnergy(),0);
				Test.TestEqual(TEXT("No lifetime energy"),P.GetTotalEnergy(),0);
				PC->GetHUD()->NotifyHitBoxClick(TEXT("StartRecovery"));
				Started=World->GetTimeSeconds();
				Stage=1;
				return false;
			}
			if (P.GetOpening()!=EStarlightOpening::Playing)
			{
				if (World->GetTimeSeconds()-Started < 10) { return false; }
				Test.AddError(TEXT("Opening stalled")); return true;
			}
			const float T=P.GetElapsed();
			const int32 Total=P.GetTotalEnergy();
			const FVector At=P.GetActorLocation();
			if (P.GetEnergy()+Spent!=Total || P.GetRecoveredTotal()+P.GetPassiveTotal()!=Total || T>1300 || World->GetTimeSeconds()-Started>1820)
			{
				Log(TEXT("failure"),P); Test.AddError(TEXT("Run timed out or wallet mismatch")); return true;
			}
			const int32 Milestones[]={P.EntrySeamGoal,P.ZoneGoal(0),P.GreenhouseSeamGoal,P.ZoneGoal(1),P.ZoneGoal(2)};
			const TCHAR* Names[]={TEXT("seam"),TEXT("greenhouse"),TEXT("upper"),TEXT("reactor"),TEXT("shield")};
			while (Stage<=5 && Total>=Milestones[Stage-1]) { Log(Names[Stage-1],P); ++Stage; }
			if (At.Equals(LastPosition,3.) && T-LastMotion>45.f && !P.IsComplete())
			{
				Log(TEXT("blocked"),P); Test.AddError(TEXT("No movement for 45 seconds")); return true;
			}
			if (!At.Equals(LastPosition,3.)) { LastMotion=T; LastPosition=At; }
			if (!bSurge && P.GetSurgeTime()>0) { bSurge=true; Capture(TEXT("Recovery-Active.png")); }
			if (!bRegen && P.GetRegenProgress()>0) { bRegen=true; }
			if (T>=NextLog) { Log(TEXT("progress"),P); NextLog+=60; }
			if (P.IsComplete())
			{
				Hold(*PC,EKeys::LeftMouseButton,bFiring,false);
				if (!P.AreResultsReady()) { return false; }
				if (!bCaptured) { Capture(TEXT("Recovery-End.png")); bCaptured=true; return false; }
				Log(TEXT("ending"),P);
				Test.TestTrue(TEXT("Root shocks and ring resonance observed"),P.GetRootHits()>0 && P.GetChargedBreaks()>0);
				Test.TestTrue(TEXT("Charge burst and spare cell regeneration active"),bSurge && bRegen);
				Test.TestTrue(TEXT("Both gates and core cleared"),Stage==6 && Site->IsGreenhouseOpen() && Site->IsReactorOpen() && !Site->IsShieldVisible());
				Test.TestTrue(TEXT("Manual recovery, cell supply and automation used"),P.GetFragments()>0 && Stops>0 && P.GetPassiveTotal()>0);
				Test.TestTrue(TEXT("Earned and purchased every research type"),[&]{
					for (int32 I=0; I<P.UpgradeCount; ++I) { if (P.Level(static_cast<U>(I))==0) { return false; } }
					return true; }());
				return true;
			}
			if (T<NextAction) { return false; }
			const bool bCore = Stage==6 && Room==2;
			if (Task==ETask::Choose && !bRefill && !bCore && Research(P,*PC)) { return false; }
			if (P.IsShopOpen()) { Test.AddError(TEXT("Purchase failed")); return true; }
			if (P.IsReloading()) { return false; }
			if (P.GetAmmo()==0 && P.GetCells()==0) { bRefill=true; }
			if (bRefill)
			{
				Hold(*PC,EKeys::LeftMouseButton,bFiring,false);
				Task=ETask::Choose;
				const FVector Pads[]={{-725,-725,0},{1580,-790,0},{3820,-805,0}};
				if (P.GetCells()>=P.ReserveSize())
				{
					Hold(*PC,EKeys::E,bSupply,false);
					if (Walk(P,{Pads[Room].X,0,0})) { ++Stops; bRefill=false; }
				}
				else if (P.GetSupplyIndex()==Room) { Hold(*PC,EKeys::E,bSupply,true); }
				else if (Room==2 && At.X>3930) { Walk(P,{3820,0,0}); }
				else { Walk(P,Pads[Room]+FVector(-35,85,0)); }
				return false;
			}
			if (P.GetZone()>Room)
			{
				Hold(*PC,EKeys::LeftMouseButton,bFiring,false);
				Task=ETask::Choose;
				const float Gate=Room==0 ? 1100.f : 3500.f;
				if (FMath::Abs(At.Y)>100) { Walk(P,{At.X,0,0}); return false; }
				if (Room==0 ? !Site->IsGreenhouseOpen() : !Site->IsReactorOpen()) { return false; }
				if (Walk(P,{Gate+285,0,0})) { ++Room; Bed=-1; Log(TEXT("entered"),P); }
				return false;
			}
			// Work from the central aisle, then approach the broken bed to collect.
			if (Task==ETask::Choose)
			{
				const FVector Beds[][5]={
					{{-340,-240,0},{-230,235,0},{175,-620,0},{460,585,0},{780,630,0}},
					{{1570,440,0},{2200,-420,0},{2780,595,0},{3090,-620,0},{2680,810,0}},
					{{3920,490,0},{4100,-590,0},{4780,675,0},{4890,-670,0},{0,0,0}}
				};
				const int32 Count=Room==2 ? 4 : 5;
				Bed=(Bed+1)%Count;
				bSeekingCore=bCore;
				Destination=bCore ? FVector(4540,0,0) : Beds[Room][Bed];
				if (!bCore && Bed==4 && Total<(Room==0 ? P.EntrySeamGoal : P.GreenhouseSeamGoal)) { return false; }
				Task=ETask::Approach;
				Since=T;
				Skip.Reset();
			}
			if (Task==ETask::Approach)
			{
				if (!Walk(P,{Destination.X,0,0})) { return false; }
				Target.Reset();
				LastTarget=T;
				Since=T;
				Task=ETask::Aim;
			}
			if (Task==ETask::Aim)
			{
				if (bCore && !bSeekingCore)
				{
					Hold(*PC,EKeys::LeftMouseButton,bFiring,false);
					Task=ETask::Return;
					return false;
				}
				if (!Target.IsValid() || !Target->IsAvailable() || T-LastTarget>10.f)
				{
					Hold(*PC,EKeys::LeftMouseButton,bFiring,false);
					if (Target.IsValid() && Target->IsAvailable()) { Skip=Target; }
					Target.Reset();
					double Best=1.e9;
					for (TActorIterator<AStarlightCrystal> It(World); It; ++It)
					{
						if (!It->IsAvailable() || It->IsSeamLocked() || It->GetRoomIndex()!=Room ||
							It->IsCore()!=bCore || *It==Skip.Get()) { continue; }
						const FVector Pos=It->GetActorLocation();
						if (!bCore && (FVector::Dist2D(Pos,Destination)>(Bed==4 ? 495 : 195) ||
							It->IsDense()!=(Bed==4))) { continue; }
						const double Score=FVector::Dist2D(Pos,At);
						if (Score<Best) { Target=*It; Best=Score; }
					}
					if (!Target.IsValid() || (!bCore && T-Since>26.f))
					{
						Task=ETask::Collect;
						Since=T;
						return false;
					}
					LastTarget=T;
				}
				const auto* Cam=P.FindComponentByClass<UCameraComponent>();
				PC->SetControlRotation((Target->GetActorLocation()-Cam->GetComponentLocation()).Rotation());
				if (T-LastTarget>.85f)
				{
					if (P.GetFocusedCrystal()==Target.Get()) { Hold(*PC,EKeys::LeftMouseButton,bFiring,true); }
					else if (T-LastTarget>1.65f)
					{
						Hold(*PC,EKeys::LeftMouseButton,bFiring,false);
						Skip=Target;
						Target.Reset();
					}
				}
				return false;
			}
			if (Task==ETask::Collect)
			{
				if (Walk(P,Destination,94) || T-Since>3.f)
				{
					Task=ETask::Return;
					NextAction=T+.75f;
				}
				return false;
			}
			if (Walk(P,{At.X,0,0})) { Task=ETask::Choose; }
			return false;
		}
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarlightRecoveryRun, "TPSProject.Starlight.NaturalRun",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FStarlightRecoveryRun::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FRecoveryRun(*this));
	return true;
}
#endif
