#if WITH_DEV_AUTOMATION_TESTS

// Focused boundary and presentation fixtures inject milestone values. Never
// use this test for progression timings. NaturalRun starts at zero.

#include "StarlightGame.h"
#include "StarlightSite.h"
#include "Camera/CameraComponent.h"
#include "AudioMixerBlueprintLibrary.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"
#include "Components/StaticMeshComponent.h"
#include "Materials/MaterialInterface.h"
#include "Engine/GameViewportClient.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "InputKeyEventArgs.h"
#include "Misc/AutomationTest.h"
#include "Misc/Paths.h"
#include "Misc/ScopeExit.h"
#include "HAL/FileManager.h"
#include "UnrealClient.h"
#include "Widgets/SViewport.h"
#include "Widgets/SWindow.h"

namespace
{
	const int32 PowerIndex = static_cast<int32>(EStarlightUpgrade::Power);
	const int32 CapacityIndex = static_cast<int32>(EStarlightUpgrade::Capacity);
	const int32 ReloadIndex = static_cast<int32>(EStarlightUpgrade::Reload);

	class FStarlightPlaythrough : public IAutomationLatentCommand
	{
	public:
		explicit FStarlightPlaythrough(FAutomationTestBase& InTest) : Test(InTest) {}

		virtual bool Update() override
		{
			UWorld* World = GEngine->GameViewport ? GEngine->GameViewport->GetWorld() : nullptr;
			APlayerController* PC = World ? World->GetFirstPlayerController() : nullptr;
			AStarlightCharacter* Pilot = PC ? Cast<AStarlightCharacter>(PC->GetPawn()) : nullptr;
			if (!Pilot)
			{
				if (FPlatformTime::Seconds() - Start < 10) { return false; }
				Test.AddError(TEXT("The Starlight map did not spawn its player and game mode."));
				return true;
			}
			const float Now = World->GetTimeSeconds();
			AStarlightSite* Site = Pilot->GetStarlightMode()->GetSite();
			if (bAudio && Step==7 && Playing(Pilot,TEXT("FlaskReturn"),TEXT("SW_StarlightReturn"))) { bHeardReturn = true; }
			ON_SCOPE_EXIT
			{
				const bool bOpening = bRecordTitle && Step>=-3 && Step<=1;
				const bool bMine = bRecordMining && (Step == 4 || Step == 5 || Step == 6 || Step == 60 || Step == 61 || Step == 62 || Step == 7);
				const bool bGate = bRecordGate && Step >= 70 && Step <= 78;
				const bool bCore = bRecordReactor && ((Step >= 80 && Step <= 86) || (Step >= 12 && Step <= 16));
				if ((bMine || bGate || bCore || bOpening) && Now - LastFrame >= (bCore || bOpening ? .03f : .055f) && !FScreenshotRequest::IsScreenshotRequested())
				{
					const FString Folder = FPaths::Combine(FPaths::ProjectSavedDir(), bOpening ? TEXT("OpeningFrames") : bCore ? TEXT("ReactorFrames") : bGate ? TEXT("GreenhouseFrames") : TEXT("MaintenanceFrames"));
					int32& Frame = bOpening ? OpeningFrame : bCore ? ReactorFrame : bGate ? GateFrame : ClipFrame;
					if (Frame == 0) { IFileManager::Get().MakeDirectory(*Folder, true); }
					FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(FPaths::Combine(Folder,
						FString::Printf(TEXT("%s-%04d.png"), bOpening ? TEXT("opening") : bCore ? TEXT("core") : bGate ? TEXT("gate") : TEXT("mine"), Frame++))), true, false);
					LastFrame = Now;
				}
			};
			switch (Step)
			{
			case -6:
				if (Now < .5f) { return false; }
				if (bAudio)
				{
					UAudioMixerBlueprintLibrary::StartRecordingOutput(World,60.f);
					CheckMusic(Pilot,TEXT("SW_NightOrbit"));
				}
				Test.TestTrue(TEXT("Title waits for input without starting the clock"), Pilot->GetOpening()==EStarlightOpening::Title && Pilot->GetElapsed()==0);
				Pilot->ToggleShop();
				Test.TestFalse(TEXT("Research is unavailable before departure"),Pilot->IsShopOpen());
				Screenshot(TEXT("Starlight-Title.png"));
				Advance(Now);
				return false;
			case -5:
				if (Now - Last < .25f) { return false; }
				if (FApp::CanEverRender()) { Test.TestTrue(TEXT("Open controls with mouse"),Click({249,535})); }
				else { Pilot->ToggleGuide(); }
				Test.TestTrue(TEXT("Guide visible"), Pilot->GetOpening()==EStarlightOpening::Guide);
				Screenshot(TEXT("Starlight-Guide.png"));
				Advance(Now);
				return false;
			case -4:
				if (Now - Last < .25f) { return false; }
				if (FApp::CanEverRender()) { Test.TestTrue(TEXT("Return to title"),Click({640,542})); }
				else { Pilot->ToggleGuide(); }
				Test.TestTrue(TEXT("Guide dismissed"),Pilot->GetOpening()==EStarlightOpening::Title);
				Advance(Now);
				return false;
			case -3:
				if (Now - Last < 2.2f) { return false; }
				if (!FApp::CanEverRender()) { Pilot->BeginApproach(); }
				else if (bSkip) { Tap(EKeys::Enter); }
				else { Test.TestTrue(TEXT("Start clicked"),Click({260,467})); }
				Test.TestTrue(TEXT("Opening begins"),Pilot->GetOpening()==EStarlightOpening::Approach);
				Advance(Now);
				return false;
			case -2:
				if (Now - Last < 1.75f) { return false; }
				Test.TestTrue(TEXT("Arrival keeps the clock at zero"),Pilot->GetElapsed()==0);
				Screenshot(TEXT("Starlight-Arrival.png"));
				Advance(Now);
				return false;
			case -1:
				if (Now - Last < .15f) { return false; }
				if (bSkip && Pilot->GetOpening()==EStarlightOpening::Approach)
				{
					if (FApp::CanEverRender()) { Tap(EKeys::SpaceBar); }
					else { Pilot->FinishApproach(); }
					Test.TestTrue(TEXT("Space skips the rest of the intro"),Pilot->GetOpening()==EStarlightOpening::Playing);
				}
				if (Pilot->GetOpening()!=EStarlightOpening::Playing)
				{
					if (Now - Last < 4.f) { return false; }
					Test.AddError(TEXT("Intro did not release gameplay input"));
					return true;
				}
				Test.TestTrue(TEXT("Arrival restores game input"),!PC->ShouldShowMouseCursor() && !PC->IsMoveInputIgnored() && !PC->IsLookInputIgnored());
				Test.TestTrue(TEXT("Mission clock begins at handoff"),Pilot->GetElapsed() < .15f);
				Advance(Now);
				return false;
			case 0:
				if (Now-Last < .35f) { return false; }
				Test.TestTrue(TEXT("Starlight map selected"), World->GetMapName().EndsWith(TEXT("Lvl_Starlight")));
				Test.TestNotNull(TEXT("Custom carbine art"), StarlightArt::Mesh(TEXT("SM_PulseCarbine")));
				Test.TestTrue(TEXT("Carbine barrel points forwards in the idle pose"),
					FVector::DotProduct(Pilot->GetToolTransform().GetUnitAxis(EAxis::X), Pilot->GetActorForwardVector()) > .93);
				Test.TestNotNull(TEXT("Service ore model"), StarlightArt::Mesh(TEXT("SM_ServiceOre")));
				Test.TestNotNull(TEXT("Recovery flask model"), StarlightArt::Mesh(TEXT("SM_RecoveryFlask")));
				Test.TestTrue(TEXT("Flask intake sits above and behind the pilot"),
					(Pilot->GetFlaskIntake()-Pilot->GetActorLocation()).Z > 10 &&
					FVector::DotProduct(Pilot->GetFlaskIntake()-Pilot->GetActorLocation(), Pilot->GetActorForwardVector()) < -4);
				if (bAudio)
				{
					CheckMusic(Pilot,TEXT("SW_ServiceLights"));
					Test.TestFalse(TEXT("Insufficient funds reject purchase"),Pilot->BuyUpgrade(PowerIndex));
					Test.TestFalse(TEXT("No success sound on denied research"), Playing(Pilot,TEXT("ResearchSuccess"),TEXT("SW_ResearchComplete")));
				}
				Test.TestEqual(TEXT("Initial rounds"), Pilot->GetAmmo(), 10);
				Test.TestEqual(TEXT("Initial reserve"), Pilot->GetCells(), 2);
				Screenshot(TEXT("Starlight-Korean-HUD.png"));
				Advance(Now);
				return false;
			case 1:
				if (Now - Last < (bRecordTitle ? 1.3f : .35f)) { return false; }
				Pilot->SetActorLocation({-725, -725, 99});
				Key(*PC, EKeys::E, IE_Pressed);
				Advance(Now);
				return false;
			case 2:
				if (Now - Last < .4f) { return false; }
				Test.TestEqual(TEXT("Brief E hold does not award a full cell"), Pilot->GetCells(), 2);
				Test.TestTrue(TEXT("Supply indicator progresses"), Pilot->SupplyProgress() > 0.f);
				Screenshot(TEXT("Starlight-UI-Supply.png"));
				Advance(Now);
				return false;
			case 3:
				if (Now - Last < .76f) { return false; }
				Key(*PC, EKeys::E, IE_Released);
				Test.TestEqual(TEXT("Holding E refills a spare cell"), Pilot->GetCells(), 3);
				Test.TestEqual(TEXT("Supply leaves the active magazine alone"), Pilot->GetAmmo(), 10);
				Pilot->SetActorLocation({-670, -318, 99});
				PC->SetControlRotation(FRotator::ZeroRotator);
				Entry = FindCrystal(*World, {-415, -300, 65});
				LowSeam = FindCrystal(*World, {697, 489, 78});
				HighSeam = FindCrystal(*World, {2289, 790, 255});
				Core = FindCrystal(*World, {5290, 0, 425});
				if (!Entry.IsValid() || !LowSeam.IsValid() || !HighSeam.IsValid() || !Core.IsValid())
				{
					Test.AddError(TEXT("The mining and core crystals were not found."));
					return true;
				}
				Test.TestTrue(TEXT("Entry rich seam is initially inactive"), LowSeam->IsSeamLocked());
				Advance(Now);
				return false;
			case 4:
				Aim(*Pilot, *PC, Entry->GetActorLocation());
				if (Now - Last < .6f) { return false; }
				Mouse(*PC, EKeys::LeftMouseButton, true);
				Advance(Now);
				return false;
			case 5:
				if (Pilot->GetAmmo() > 6 && Now - Last < 2.f) { return false; }
				Mouse(*PC, EKeys::LeftMouseButton, false);
				Test.TestTrue(TEXT("Left mouse alone keeps the wide view"), Pilot->FindComponentByClass<UCameraComponent>()->FieldOfView > 80.f);
				Test.TestEqual(TEXT("Holding fire uses four rounds"), Pilot->GetAmmo(), 6);
				Test.TestEqual(TEXT("Four unupgraded rounds leave the starting crystal at 4 HP"), Entry->GetHealth(), 4);
				Test.TestEqual(TEXT("Unbroken crystal produces no energy"), Pilot->GetEnergy(), 0);
				Test.TestEqual(TEXT("All three fracture branches are visible at four HP"), Entry->VisibleFaults(), 3);
				Advance(Now);
				return false;
			case 6:
				if (Now - Last < .16f) { return false; }
				if (!bFractureCaptured) { Screenshot(TEXT("Starlight-Crystal-HP.png")); bFractureCaptured = true; }
				if (Now - Last < .39f) { return false; }
				Test.TestEqual(TEXT("Releasing the mouse stops fire"), Pilot->GetAmmo(), 6);
				Mouse(*PC, EKeys::LeftMouseButton, true);
				Mouse(*PC, EKeys::LeftMouseButton, false);
				Step = 59;
				Last = Now;
				return false;
			case 59:
				if (Pilot->GetAmmo() == 6 && Now - Last < .35f) { return false; }
				Test.TestEqual(TEXT("A quick tap fires one round"), Pilot->GetAmmo(), 5);
				Test.TestTrue(TEXT("Each shot pulses the reticle"), Pilot->GetShotFlash() > 0.f);
				if (bAudio)
				{
					Test.TestTrue(TEXT("Ice breaks with its own sound"),Playing(Pilot,TEXT("CrystalFracture"),TEXT("SW_IceBreak")));
					Test.TestFalse(TEXT("Break does not play collection"),Playing(Pilot,TEXT("FlaskReturn"),TEXT("SW_StarlightReturn")));
				}
				Test.TestFalse(TEXT("Fifth basic round breaks the starting crystal"), Entry->IsAvailable());
				BrokenAt = Now;
				for (TActorIterator<AStarlightSpark> It(World); It; ++It) { Spark = *It; break; }
				Test.TestTrue(TEXT("Breaking the ore creates collectible starlight"), Spark.IsValid());
				Step = 60;
				Last = Now;
				return false;
			case 60:
				if (Now - Last < .32f) { return false; }
				Test.TestEqual(TEXT("A quick tap does not start a burst"), Pilot->GetAmmo(), 5);
				Test.TestTrue(TEXT("Starlight waits beyond the magnet radius"), Spark.IsValid() && !Spark->IsFlying());
				Test.TestEqual(TEXT("Breaking ore at range gives no immediate credit"), Pilot->GetEnergy(), 0);
				Last = Now;
				Step = 62;
				return false;
			case 62:
				Pilot->AddMovementInput(FVector::ForwardVector);
				if (Spark.IsValid() && !Spark->IsFlying() && Now-Last < 2.f) { return false; }
				Last = Now;
				Step = 61;
				return false;
			case 61:
				Pilot->AddMovementInput(FVector::ForwardVector);
				if (Now - Last < .23f) { return false; }
				Test.TestTrue(TEXT("Starlight follows the recovery path"), Spark.IsValid() && Spark->IsFlying());
				Test.TestEqual(TEXT("Energy is credited only at the intake"), Pilot->GetEnergy(), 0);
				Screenshot(TEXT("Starlight-Maintenance-Collection.png"));
				Last = Now;
				Step = 7;
				return false;
			case 7:
				if (Now - Last < .85f) { return false; }
				Test.TestFalse(TEXT("The collected spark is consumed"), Spark.IsValid());
				if (bAudio) { Test.TestTrue(TEXT("Return sound on arrival"),bHeardReturn); }
				Test.TestEqual(TEXT("Picking up the fragment grants four energy"), Pilot->GetEnergy(), 4);
				Pilot->CollectEnergy(90);
				Test.TestTrue(TEXT("Entry rich seam opens at forty cumulative energy"), !LowSeam->IsSeamLocked());
				Test.TestTrue(TEXT("First output purchase"), Pilot->BuyUpgrade(PowerIndex));
				if (bAudio) { Test.TestTrue(TEXT("Purchase sounds on success"),Playing(Pilot,TEXT("ResearchSuccess"),TEXT("SW_ResearchComplete"))); }
				Test.TestTrue(TEXT("Second output purchase"), Pilot->BuyUpgrade(PowerIndex));
				Test.TestTrue(TEXT("Third output purchase"), Pilot->BuyUpgrade(PowerIndex));
				Test.TestEqual(TEXT("Three upgrades give ten damage"), Pilot->DamagePerShot(), 10);
				Test.TestTrue(TEXT("Fourth output rank requires the greenhouse"),
					Pilot->PurchaseStatus(PowerIndex) == EStarlightPurchase::SectorLocked);
				Pilot->CollectEnergy(AStarlightCharacter::ZoneGoal(0) - 1 - Pilot->GetTotalEnergy());
				Pilot->SetActorLocation({-660, -8, 99});
				PC->SetControlRotation({-3, 0, 0});
				Step = 69;
				Last = Now;
				return false;
			case 69:
				if (Now - Last < 1.25f) { return false; }
				Step = 70;
				Last = Now;
				return false;
			case 70:
				if (Now - Last < .7f) { return false; }
				Test.TestEqual(TEXT("No cable lights below the greenhouse threshold"), Site->GetPoweredCablePairs(), 0);
				Test.TestTrue(TEXT("The closed service gate blocks the player capsule"), BlocksGate(*World, *Pilot, 1070));
				Pilot->CollectEnergy(1);
				Test.TestEqual(TEXT("200 lifetime energy begins the greenhouse sequence"), Pilot->GetZone(), 1);
				Test.TestEqual(TEXT("Only the nearest pair powers on at the threshold"), Site->GetPoweredCablePairs(), 1);
				Test.TestTrue(TEXT("The spent balance is below the lifetime threshold"), Pilot->GetEnergy() < Pilot->ZoneGoal(0));
				Last = Now;
				Step = 71;
				return false;
			case 71:
				if (Now - Last < .80f) { return false; }
				Test.TestTrue(TEXT("Power progresses in pairs"), Site->GetPoweredCablePairs() >= 3 && Site->GetPoweredCablePairs() <= 5);
				Test.TestTrue(TEXT("Cable order and gate collision match the visible scene"),
					CheckCableMaterials(*Site) && BlocksGate(*World,*Pilot,1070));
				Test.TestEqual(TEXT("Greenhouse station waits for power"), Site->SupplyNear({1580,-790,99},1), INDEX_NONE);
				Screenshot(TEXT("Starlight-Greenhouse-Power.png"));
				Step = 72;
				return false;
			case 72:
				if (Now - Last < 1.76f) { return false; }
				Pilot->AddMovementInput(FVector::ForwardVector);
				if (Now - Last < 2.38f) { return false; }
				Test.TestEqual(TEXT("Both cables are fully lit before the leaves part"), Site->GetPoweredCablePairs(), AStarlightSite::CablePairs);
				Test.TestTrue(TEXT("The moving leaves expose a partial opening"), PartialDoorGap(*Site));
				Screenshot(TEXT("Starlight-Greenhouse-Doors.png"));
				Step = 73;
				return false;
			case 73:
				Pilot->AddMovementInput(FVector::ForwardVector);
				if (Now - Last < 3.08f) { return false; }
				if (bAudio) { CheckMusic(Pilot,TEXT("SW_ServiceLights")); }
				Test.TestTrue(TEXT("Greenhouse opens a traversable doorway"), Site->IsGreenhouseOpen() && !BlocksGate(*World,*Pilot,1070));
				Test.TestTrue(TEXT("Reactor entrance stays shut"), BlocksGate(*World,*Pilot,3500));
				Test.TestEqual(TEXT("Completed cycle enables the second cell station"), Site->SupplyNear({1580,-790,99},1),1);
				Site->SetZone(1);
				Test.TestTrue(TEXT("Repeated zone notification preserves an open greenhouse"), Site->IsGreenhouseOpen());
				Step = 74;
				return false;
			case 74:
				Pilot->AddMovementInput(FVector::ForwardVector);
				PC->SetControlRotation({6, 1, 0});
				if (Pilot->GetActorLocation().X < 1640 && Now - Last < 11.f) { return false; }
				Test.TestTrue(TEXT("Player walks through the gate into the greenhouse"), Pilot->GetActorLocation().X >= 1640);
				Step = 75;
				Last = Now;
				return false;
			case 75:
				if (Now - Last < .76f) { return false; }
				if (bAudio) { CheckMusic(Pilot,TEXT("SW_GlassGarden")); }
				Screenshot(TEXT("Starlight-Greenhouse.png"));
				GardenOre = FindCrystal(*World, {2098,-405,73});
				if (!GardenOre.IsValid()) { Test.AddError(TEXT("Missing greenhouse ore")); return true; }
				Step = 76;
				Last = Now;
				return false;
			case 76:
				if (Now - Last < .30f) { return false; }
				if (Now - Last < 1.14f)
				{
					const float Alpha = FMath::SmoothStep(.30f,1.14f,Now - Last);
					PC->SetControlRotation({6-15*Alpha,1-52*Alpha,0});
					return false;
				}
				Aim(*Pilot,*PC,GardenOre->GetActorLocation());
				if (Now - Last < 1.58f) { return false; }
				Pilot->Fire();
				Test.TestEqual(TEXT("Root-covered ore takes a normal mining hit"), GardenOre->GetHealth(),56);
				Test.TestTrue(TEXT("Mining reveals the first fault beneath the roots"), GardenOre->VisibleFaults()==1);
				Step = 77;
				Last = Now;
				return false;
			case 77:
				if (Now - Last < .33f) { return false; }
				Screenshot(TEXT("Starlight-Greenhouse-Roots.png"));
				Step = 78;
				Last = Now;
				return false;
			case 78:
				if (Now - Last < .52f) { return false; }
				Step = 79;
				Last = Now;
				return false;
			case 79:
				if (Now - Last < .32f) { return false; }
				if (Pilot->IsReloading()) { return false; }
				Pilot->Fire();
				if (++GardenShots < 6) { Last = Now; return false; }
				if (bAudio) { Test.TestTrue(TEXT("Vine break audio"),Playing(Pilot,TEXT("CrystalFracture"),TEXT("SW_VineBreak"))); }
				Test.TestFalse(TEXT("Seven upgraded hits break the rootbound crystal"), GardenOre->IsAvailable());
				BrokenAt = Now;
				Pilot->CollectEnergy(50);
				Key(*PC, EKeys::Tab, IE_Pressed);
				Step = 8;
				Last = Now;
				return false;
			case 8:
				if (Now - Last < .36f) { return false; }
				Key(*PC, EKeys::Tab, IE_Released);
				Test.TestTrue(TEXT("Tab opens research"), Pilot->IsShopOpen());
				Step = 91;
				Last = Now;
				return false;
			case 91:
			case 92:
			case 93:
			case 94:
			{
				if (Now - Last < .10f) { return false; }
				const int32 Category = Step-91;
				if (FApp::CanEverRender())
				{
					Test.TestTrue(TEXT("Research tab responds to a mouse click"),Click({283,221.0+Category*41}));
					Test.TestEqual(TEXT("Research tab selects the requested category"),Pilot->GetCategory(),Category);
					Screenshot(*FString::Printf(TEXT("Starlight-UI-Research-%d.png"),Category+1));
				}
				Advance(Now);
				return false;
			}
			case 95:
				if (Now - Last < .12f) { return false; }
				if (FApp::CanEverRender())
				{
					Test.TestTrue(TEXT("Slate handles a click on the cell equipment tab"), Click({283, 385}));
					Test.TestEqual(TEXT("Click selects the cell equipment tab"), Pilot->GetCategory(), 4);
					Test.TestTrue(TEXT("Slate handles a click on the capacity card"), Click({515, 238}));
				}
				else
				{
					Pilot->SelectCategory(4);
					PC->GetHUD()->NotifyHitBoxClick(TEXT("Offer1"));
				}
				Test.TestEqual(TEXT("Research button upgrades cell capacity"), Pilot->MagazineSize(), 12);
				if (FApp::CanEverRender())
				{
					Test.TestTrue(TEXT("Slate handles a click on the capacity upgrade button"), Click({1004, 282}));
				}
				else { Test.TestTrue(TEXT("Capacity can be bought again"), Pilot->BuyUpgrade(CapacityIndex)); }
				Test.TestEqual(TEXT("Two capacity purchases give fourteen rounds"), Pilot->MagazineSize(), 14);
				Test.TestTrue(TEXT("First reload upgrade"), Pilot->BuyUpgrade(ReloadIndex));
				Test.TestTrue(TEXT("Second reload upgrade"), Pilot->BuyUpgrade(ReloadIndex));
				Test.TestTrue(TEXT("Two reload purchases give 0.96 seconds"), FMath::IsNearlyEqual(Pilot->ReloadSeconds(), .96f, .001f));
				Screenshot(TEXT("Starlight-Korean-Research.png"));
				Last = Now;
				Step = 9;
				return false;
			case 9:
				if (Now - Last < .32f) { return false; }
				if (FApp::CanEverRender())
				{
					Test.TestTrue(TEXT("Slate handles the research close button"), Click({1053, 121}));
				}
				else { Pilot->ToggleShop(); }
				Test.TestFalse(TEXT("Close button returns to gameplay"), Pilot->IsShopOpen());
				Test.TestFalse(TEXT("Closing research hides the menu cursor"), PC->ShouldShowMouseCursor());
				Key(*PC, EKeys::R, IE_Pressed);
				Advance(Now);
				return false;
			case 10:
				if (Now - Last < .24f) { return false; }
				Key(*PC, EKeys::R, IE_Released);
				Test.TestTrue(TEXT("R starts timed reload"), Pilot->IsReloading());
				Screenshot(TEXT("Starlight-UI-Reload.png"));
				Test.TestEqual(TEXT("Reload spends one spare cell"), Pilot->GetCells(), 1);
				Advance(Now);
				return false;
			case 11:
				if (Now - Last < .82f) { return false; }
				Test.TestEqual(TEXT("Reload fills the expanded magazine"), Pilot->GetAmmo(), 14);
				Test.TestFalse(TEXT("Reload finished"), Pilot->IsReloading());
				PC->SetControlRotation(FRotator(70,0,0));
				Mouse(*PC, EKeys::RightMouseButton, true);
				Last = Now;
				Step = 100;
				return false;
			case 100:
				if (Now - Last < .4f) { return false; }
				Test.TestTrue(TEXT("Right mouse zooms after closing research"), Pilot->FindComponentByClass<UCameraComponent>()->FieldOfView < 61.f);
				Test.TestEqual(TEXT("Zoom alone does not fire"), Pilot->GetAmmo(), 14);
				Mouse(*PC, EKeys::LeftMouseButton, true, true);
				Last = Now;
				Step = 101;
				return false;
			case 101:
				if (Pilot->GetAmmo() > 12 && Now - Last < 1.f) { return false; }
				Mouse(*PC, EKeys::LeftMouseButton, false, true);
				Mouse(*PC, EKeys::RightMouseButton, false);
				Test.TestEqual(TEXT("Held left mouse fires repeatedly during zoom"), Pilot->GetAmmo(), 12);
				Test.TestTrue(TEXT("A missed shot also pulses the reticle"), Pilot->GetShotFlash() > 0.f);
				Test.TestTrue(TEXT("Upper seam waits for its milestone"), HighSeam->IsSeamLocked());
				Pilot->CollectEnergy(AStarlightCharacter::GreenhouseSeamGoal - Pilot->GetTotalEnergy());
				Test.TestFalse(TEXT("Upper seam opens at 500"), HighSeam->IsSeamLocked());
				Pilot->CollectEnergy(Pilot->ZoneGoal(1)-1 - Pilot->GetTotalEnergy());
				Test.TestTrue(TEXT("Reserve upgrade for the core"),Pilot->BuyUpgrade(static_cast<int32>(EStarlightUpgrade::Reserve)));
				Pilot->SetActorLocation({1580,-790,99});
				Key(*PC,EKeys::E,IE_Pressed);
				Step=102;
				Last=Now;
				return false;
			case 102:
				if (Now-Last<3.25f) { return false; }
				Key(*PC,EKeys::E,IE_Released);
				Test.TestEqual(TEXT("Stocked before reactor"),Pilot->GetCells(),4);
				Pilot->SetActorLocation({2630, -8, 99});
				PC->SetControlRotation(FRotator::ZeroRotator);
				Last = Now;
				Step = 90;
				return false;
			case 90:
				if (Now - Last < .65f) { return false; }
				Step = 80;
				Last = Now;
				return false;
			case 80:
				if (Now - Last < .65f) { return false; }
				Test.TestTrue(TEXT("At 1199 the reactor is inaccessible"), Pilot->GetZone()==1 && BlocksGate(*World,*Pilot,3500));
				Pilot->CollectEnergy(1);
				Test.TestEqual(TEXT("1200 starts the reactor"), Pilot->GetZone(), 2);
				Advance(Now);
				return false;
			case 81:
				if (Now - Last < .78f) { return false; }
				Test.TestTrue(TEXT("The shutters stay closed during the lamp sequence"), BlocksGate(*World,*Pilot,3500));
				if (auto* Rotor = FindObjectFast<UStaticMeshComponent>(Site,TEXT("DynamoRotor0")))
				{
					RotorStart = Rotor->GetRelativeRotation().Quaternion();
				}
				Advance(Now);
				return false;
			case 82:
				if (Now - Last < .94f) { return false; }
				Test.TestTrue(TEXT("The shutters are moving"), Site->ReactorDoorProgress()>.5f && !Site->IsReactorOpen());
				Screenshot(TEXT("Starlight-Reactor-Door.png"));
				Advance(Now);
				return false;
			case 83:
			{
				if (Now - Last < 1.03f) { return false; }
				Test.TestTrue(TEXT("The reactor opens fully"), Site->IsReactorOpen() && !BlocksGate(*World,*Pilot,3500));
				auto* Rotor = FindObjectFast<UStaticMeshComponent>(Site,TEXT("DynamoRotor0"));
				Test.TestTrue(TEXT("The outer rotor turns"), Rotor && !Rotor->GetRelativeRotation().Quaternion().Equals(RotorStart,.01));
				Advance(Now);
				return false;
			}
			case 84:
				Aim(*Pilot,*PC,Core->GetActorLocation());
				if (Pilot->GetActorLocation().X < 4500)
				{
					if (Now - Last > 6.f)
					{
						Test.AddError(TEXT("Reactor approach blocked at ") + Pilot->GetActorLocation().ToString());
						return true;
					}
					Pilot->AddMovementInput(FVector::ForwardVector);
					return false;
				}
				Pilot->CollectEnergy(Pilot->ZoneGoal(2)-1 - Pilot->GetTotalEnergy());
				Last = Now;
				Step = 12;
				return false;
			case 12:
				Aim(*Pilot, *PC, Core->GetActorLocation());
				if (Now - Last < .75f) { return false; }
				if (bAudio) { CheckMusic(Pilot,TEXT("SW_DynamoPulse")); }
				Test.TestTrue(TEXT("2999 still protects the targeted core"), Pilot->GetFocusedCrystal() == Core.Get() && Core->IsSeamLocked() && Site->IsShieldVisible());
				Pilot->Fire();
				Test.TestEqual(TEXT("The shield prevents damage"), Core->GetHealth(), 640);
				Screenshot(TEXT("Starlight-Reactor-Shield.png"));
				Last = Now;
				Step = 85;
				return false;
			case 85:
				if (Now - Last < .65f) { return false; }
				Pilot->CollectEnergy(1);
				Test.TestFalse(TEXT("Core shield releases at 3000"), Core->IsSeamLocked());
				Advance(Now);
				return false;
			case 86:
				if (Now - Last < .25f) { return false; }
				Screenshot(TEXT("Starlight-Reactor-Release.png"));
				Last = Now;
				Step = 13;
				return false;
			case 13:
				Aim(*Pilot, *PC, Core->GetActorLocation());
				if (Now - Last < 1.02f) { return false; }
				Test.TestFalse(TEXT("The field vanishes"), Site->IsShieldVisible());
				Screenshot(TEXT("Starlight-Korean-Reactor.png"));
				Advance(Now);
				return false;
			case 14:
				if (Now - Last < .30f) { return false; }
				if (Pilot->IsComplete())
				{
					Test.TestEqual(TEXT("Upgraded rounds clear the reactor"), CoreShots, 64);
					if (bAudio) { Test.TestTrue(TEXT("Core gets its own finale"),Playing(Pilot,TEXT("CrystalFracture"),TEXT("SW_CoreBloom"))); }
					Test.TestFalse(TEXT("The nova is unobstructed"), Pilot->AreResultsReady());
					Screenshot(TEXT("Starlight-Reactor-Nova.png"));
					Advance(Now);
					return false;
				}
				if (Pilot->IsReloading()) { return false; }
				if (Pilot->GetAmmo()==0 && Pilot->GetCells()==0)
				{
					Test.AddError(TEXT("Fixture ran out of cells")); return true;
				}
				if (CoreShots == 64)
				{
					Test.AddError(TEXT("The reactor did not complete after 64 upgraded pulse shots."));
					return true;
				}
				Pilot->Fire();
				++CoreShots;
				Last = Now;
				return false;
			case 15:
				if (!bShockwaveCaptured && Now - Last >= .68f)
				{
					bShockwaveCaptured = true;
					Screenshot(TEXT("Starlight-Reactor-Shockwave.png"));
					return false;
				}
				if (Now - Last < 2.65f) { return false; }
				Test.TestTrue(TEXT("Results appear after the nova"), Pilot->AreResultsReady());
				if (bAudio)
				{
					UAudioMixerBlueprintLibrary::StopRecordingOutput(World,EAudioRecordingExportType::WavFile,TEXT("Starlight-Playthrough"),TEXT(""));
				}
				Screenshot(TEXT("Starlight-Korean-Complete.png"));
				Advance(Now);
				return false;
			case 16:
				if (Now - Last < .7f) { return false; }
				Advance(Now);
				return false;
			default:
				if (Now - BrokenAt < 18.2f) { return false; }
				Test.TestTrue(TEXT("Regrowth restores the service crystal"), Entry->IsAvailable());
				Test.TestEqual(TEXT("Regrowth clears every fracture"), Entry->VisibleFaults(), 0);
				Test.TestTrue(TEXT("Rootbound ore also regrows intact"), GardenOre->IsAvailable() && GardenOre->VisibleFaults() == 0);
				return true;
			}
		}

	private:
		const bool bAudio = FParse::Param(FCommandLine::Get(),TEXT("StarlightAudioTest"));
		bool bHeardReturn = false;

		static bool Playing(AStarlightCharacter* Pilot,FName Voice,FName Expected,bool bLoop=false)
		{
			auto* Component = FindObjectFast<UAudioComponent>(Pilot,Voice);
			const auto* Wave = Component ? Cast<USoundWave>(Component->GetSound()) : nullptr;
			return Wave && Wave->GetFName()==Expected && Wave->bLooping==bLoop && Component->IsPlaying();
		}

		void CheckMusic(AStarlightCharacter* Pilot,FName Track)
		{
			Test.TestTrue(FString::Printf(TEXT("Loop playing: %s"),*Track.ToString()),
				Playing(Pilot,TEXT("ScoreA"),Track,true) || Playing(Pilot,TEXT("ScoreB"),Track,true));
		}

		static bool BlocksGate(UWorld& World, AStarlightCharacter& Pilot, float X)
		{
			FHitResult Hit;
			return World.SweepSingleByChannel(Hit, FVector(X-118,0,98), FVector(X+118,0,98),
				FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(34,78), FCollisionQueryParams(SCENE_QUERY_STAT(GateTest),false,&Pilot));
		}

		static bool CheckCableMaterials(AStarlightSite& Site)
		{
			for (int32 Side : {-1,1})
			{
				for (int32 I=0; I<AStarlightSite::CablePairs; ++I)
				{
					const FName Name(*FString::Printf(TEXT("ServiceWall%d_AirlockFeed%d"),Side,I));
					auto* Light = FindObjectFast<UStaticMeshComponent>(&Site, Name);
					auto* Expected = StarlightArt::Material(I < Site.GetPoweredCablePairs() ? TEXT("M_Mint") : TEXT("M_CopperTube"));
					if (!Light || !Expected || Light->GetMaterial(0)!=Expected) { return false; }
				}
			}
			return true;
		}

		static bool PartialDoorGap(AStarlightSite& Site)
		{
			auto* Left = FindObjectFast<UStaticMeshComponent>(&Site, TEXT("ServiceWall-1_AirlockLeaf"));
			auto* Right = FindObjectFast<UStaticMeshComponent>(&Site, TEXT("ServiceWall1_AirlockLeaf"));
			return Left && Right && Left->GetRelativeLocation().Y < -200 && Left->GetRelativeLocation().Y > -472
				&& Right->GetRelativeLocation().Y > 200 && Right->GetRelativeLocation().Y < 472;
		}

		static AStarlightCrystal* FindCrystal(UWorld& World, const FVector& Position)
		{
			for (TActorIterator<AStarlightCrystal> It(&World); It; ++It)
			{
				if (It->GetActorLocation().Equals(Position, 1.f)) { return *It; }
			}
			return nullptr;
		}

		static void Key(APlayerController& PC, FKey Key, EInputEvent Event)
		{
			PC.InputKey(FInputKeyEventArgs::CreateSimulated(Key, Event, Event == IE_Pressed ? 1.f : 0.f));
		}

		static void Tap(FKey KeyCode)
		{
			FSlateApplication& Slate = FSlateApplication::Get();
			const FKeyEvent Event(KeyCode,FModifierKeysState(),0,false,0,0);
			Slate.ProcessKeyDownEvent(Event);
			Slate.ProcessKeyUpEvent(Event);
		}

		void Mouse(APlayerController& PC, FKey Button, bool bDown, bool bAiming = false)
		{
			if (!FApp::CanEverRender())
			{
				Key(PC, Button, bDown ? IE_Pressed : IE_Released);
				return;
			}
			UGameViewportClient* Client = GEngine->GameViewport;
			const TSharedPtr<SWindow> Window = Client->GetWindow();
			const TSharedPtr<SViewport> Viewport = Client->GetGameViewportWidget();
			if (!Window || !Viewport) { Test.AddError(TEXT("No game viewport for mouse input")); return; }
			const FGeometry& Geometry = Viewport->GetCachedGeometry();
			const FVector2D Point = Geometry.LocalToAbsolute(Geometry.GetLocalSize() * .5f);
			TSet<FKey> Buttons;
			if (bAiming) { Buttons.Add(EKeys::RightMouseButton); }
			if (bDown) { Buttons.Add(Button); }
			const FPointerEvent Event(FSlateApplication::CursorPointerIndex, Point, Point, Buttons, Button, 0, FModifierKeysState());
			FSlateApplication& Slate = FSlateApplication::Get();
			if (bDown) { Slate.ProcessMouseButtonDownEvent(Window->GetNativeWindow(), Event); }
			else { Slate.ProcessMouseButtonUpEvent(Event); }
		}

		static bool Click(FVector2D DesignPoint)
		{
			UGameViewportClient* Client = GEngine->GameViewport;
			const TSharedPtr<SWindow> Window = Client->GetWindow();
			const TSharedPtr<SViewport> Viewport = Client->GetGameViewportWidget();
			if (!Window.IsValid() || !Viewport.IsValid()) { return false; }

			const FGeometry& Geometry = Viewport->GetCachedGeometry();
			const FVector2D Size = Geometry.GetLocalSize();
			const double Scale = FMath::Min(Size.X / 1280.0, Size.Y / 720.0);
			const FVector2D Screen = Geometry.LocalToAbsolute(Size * .5 + (DesignPoint - FVector2D(640, 360)) * Scale);
			FSlateApplication& Slate = FSlateApplication::Get();
			const uint32 Pointer = FSlateApplication::CursorPointerIndex;
			const TSet<FKey> LeftPressed{EKeys::LeftMouseButton};
			const TSet<FKey> Released;
			const FModifierKeysState Modifiers;
			const FPointerEvent Down(Pointer, Screen, Screen, LeftPressed, EKeys::LeftMouseButton, 0, Modifiers);
			const FPointerEvent Up(Pointer, Screen, Screen, Released, EKeys::LeftMouseButton, 0, Modifiers);
			const bool bDown = Slate.ProcessMouseButtonDownEvent(Window->GetNativeWindow(), Down);
			const bool bUp = Slate.ProcessMouseButtonUpEvent(Up);
			return bDown && bUp;
		}

		static void Aim(AStarlightCharacter& Pilot, APlayerController& PC, const FVector& Target)
		{
			const UCameraComponent* Camera = Pilot.FindComponentByClass<UCameraComponent>();
			PC.SetControlRotation((Target - Camera->GetComponentLocation()).Rotation());
		}

		static void Screenshot(const TCHAR* Filename)
		{
			if (FParse::Param(FCommandLine::Get(), TEXT("StarlightPreview")))
			{
				FScreenshotRequest::RequestScreenshot(FPaths::ConvertRelativePathToFull(
					FPaths::Combine(FPaths::ProjectSavedDir(), Filename)), true, false);
			}
		}

		void Advance(float Now) { Last = Now; ++Step; }
		FAutomationTestBase& Test;
		TWeakObjectPtr<AStarlightCrystal> Entry;
		TWeakObjectPtr<AStarlightCrystal> LowSeam;
		TWeakObjectPtr<AStarlightCrystal> HighSeam;
		TWeakObjectPtr<AStarlightCrystal> Core;
		double Start = FPlatformTime::Seconds();
		float Last = 0;
		float BrokenAt = 0;
		bool bFractureCaptured = false;
		const bool bRecordMining = FParse::Param(FCommandLine::Get(), TEXT("StarlightMiningSequence"));
		float LastFrame = 0;
		int32 ClipFrame = 0;
		const bool bRecordGate = FParse::Param(FCommandLine::Get(), TEXT("StarlightGreenhouseSequence"));
		int32 GateFrame = 0;
		const bool bRecordReactor = FParse::Param(FCommandLine::Get(), TEXT("StarlightReactorSequence"));
		int32 ReactorFrame = 0;
		bool bShockwaveCaptured = false;
		FQuat RotorStart = FQuat::Identity;
		int32 GardenShots = 0;
		TWeakObjectPtr<AStarlightCrystal> GardenOre;
		TWeakObjectPtr<AStarlightSpark> Spark;
		int32 Step = -6;
		const bool bRecordTitle = FParse::Param(FCommandLine::Get(), TEXT("StarlightTitleSequence"));
		const bool bSkip = FParse::Param(FCommandLine::Get(), TEXT("StarlightTestSkip"));
		int32 OpeningFrame = 0;
		int32 CoreShots = 0;
	};
}

IMPLEMENT_SIMPLE_AUTOMATION_TEST(FStarlightPlaythroughTest, "TPSProject.Starlight.MilestoneFixtures",
	EAutomationTestFlags::ClientContext | EAutomationTestFlags::ProductFilter)

bool FStarlightPlaythroughTest::RunTest(const FString& Parameters)
{
	ADD_LATENT_AUTOMATION_COMMAND(FStarlightPlaythrough(*this));
	return true;
}

#endif

