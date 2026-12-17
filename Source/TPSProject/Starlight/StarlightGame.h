#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "Public/TPSPlayer.h"
#include "StarlightGame.generated.h"

class AStarlightCrystal;
class AStarlightSite;
class UAnimSequence;

enum class EStarlightUpgrade : uint8
{
	Power, Chain, Pierce,
	Magnet, Yield, Combo,
	Collector, Relay, Sync,
	Boost, Bridge, Survey,
	Capacity, Reload, Reserve,
	Haste, Resonance, Regen,
	Regrowth, Duplicate, Surge,
	Drone, Amplifier,
	Count
};

struct FStarlightUpgrade
{
	const TCHAR* Name;
	const TCHAR* Detail;
	int32 BasePrice;
	int32 MaxRank;
	int32 EntryLimit;
	int32 GreenhouseLimit;
	int32 RequiredEnergy = 0;
	EStarlightUpgrade Prerequisite = EStarlightUpgrade::Count;

	int32 PriceAt(int32 CurrentRank) const;
	int32 LimitIn(int32 Zone) const;
};

enum class EStarlightOpening : uint8 { Title, Guide, Approach, Playing };

enum class EStarlightPurchase : uint8 { Ready, Unaffordable, SectorLocked, MilestoneLocked, Prerequisite, Maxed };

UCLASS()
class AStarlightCharacter : public ATPSPlayer
{
	GENERATED_BODY()

public:
	AStarlightCharacter();
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupPlayerInputComponent(UInputComponent* Input) override;
	virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& OutResult) override;
	virtual void Jump() override;
	virtual void Fire() override;

	EStarlightOpening GetOpening() const { return Opening; }
	float GetTitleTime() const { return TitleTime; }
	float GetApproachTime() const { return ApproachTime; }
	static constexpr float ApproachDuration = 5.2f;
	void ToggleGuide();
	void BeginApproach();
	void FinishApproach();

	int32 MagazineSize() const;
	int32 ReserveSize() const;
	float ReloadSeconds() const;
	int32 DamagePerShot() const;
	float PassiveEnergyPerSecond() const;
	float GetSurgeTime() const { return SurgeTime; }
	int32 GetSurgeCharge() const { return SurgeCharge; }
	int32 GetPassiveTotal() const { return PassiveTotal; }
	int32 GetRecoveredTotal() const { return RecoveredTotal; }
	int32 GetRootHits() const { return RootHits; }
	int32 GetChargedBreaks() const { return ChargedBreaks; }
	int32 GetFragments() const { return Fragments; }
	int32 GetShots() const { return Shots; }
	float RegrowSeconds(bool bDense) const;
	float GetRegenProgress() const;
	int32 MaxAmmoAt(int32 Rank) const;
	int32 CellsAt(int32 Rank) const;
	float ReloadAt(int32 Rank) const;
	int32 Level(EStarlightUpgrade Upgrade) const;
	bool IsReloading() const;
	float ReloadProgress() const;
	float SupplyProgress() const { return SupplyTime; }
	int32 GetAmmo() const { return Ammo; }
	int32 GetCells() const { return Cells; }
	int32 GetEnergy() const { return Energy; }
	int32 GetTotalEnergy() const { return TotalEnergy; }
	int32 GetZone() const { return Zone; }
	int32 GetSupplyIndex() const { return SupplyIndex; }
	int32 GetCategory() const { return Category; }
	bool IsShopOpen() const { return bShopOpen; }
	bool AreResultsReady() const { return bResultsReady; }
	bool IsComplete() const { return bComplete; }
	float GetElapsed() const { return Elapsed; }
	float GetHitFlash() const { return HitFlash; }
	float GetShotFlash() const { return ShotFlash; }
	int32 GetRecentGain() const { return GainTime > 0.f ? RecentGain : 0; }
	int32 GetCrystalMarks() const { return CrystalMarks; }
	const FString& GetNotice() const { return Notice; }
	const AStarlightCrystal* GetFocusedCrystal() const;
	const class AStarlightGameMode* GetStarlightMode() const;
	static const FStarlightUpgrade& UpgradeAt(int32 Index);
	static int32 ZoneGoal(int32 ZoneIndex);
	static constexpr int32 UpgradeCount = static_cast<int32>(EStarlightUpgrade::Count);
	static constexpr int32 CategoryCount = (UpgradeCount + 2) / 3;
	static constexpr int32 GreenhouseSeamGoal = 500;
	static constexpr int32 EntrySeamGoal = 40;
	FString DescribeRankChange(EStarlightUpgrade Upgrade, int32 Rank) const;
	EStarlightPurchase PurchaseStatus(int32 Index) const;
	void SelectCategory(int32 Index);
	void ToggleShop();
	void RestartMission();
	FTransform GetToolTransform() const;
	FVector GetFlaskIntake() const;
	void ReceiveFragment(int32 Amount);

	void CollectEnergy(int32 Amount);
#if WITH_EDITOR
	void GrantTestEnergy();
#endif
	void CrystalBroken(AStarlightCrystal* Crystal);
	void CompleteMission();
	void ShowMissionResults();
	FTimerHandle ResultsTimer;
	bool BuyUpgrade(int32 Index);

private:
	bool IsPlaying() const { return Opening == EStarlightOpening::Playing; }
	EStarlightOpening Opening = EStarlightOpening::Title;
	float TitleTime = 0.f;
	float ApproachTime = 0.f;
	TWeakObjectPtr<class UAudioComponent> ArrivalCue;
	UPROPERTY()
	TObjectPtr<class USoundWave> ArrivalSound;
	// Two decks allow a crossfade. Each event has its own bounded voice.
	void InitializeSoundscape();
	void SetMusicRoom(int32 Room);
	void UpdateRoomMusic(const AStarlightSite& Site);
	void PlayFracture(const AStarlightCrystal& Crystal);
	UPROPERTY()
	TArray<TObjectPtr<USoundWave>> MusicTracks;
	UPROPERTY()
	TArray<TObjectPtr<USoundWave>> Fractures;
	UPROPERTY()
	TObjectPtr<USoundWave> CoreBloom;
	UPROPERTY()
	TObjectPtr<UAudioComponent> CurrentMusic;
	UPROPERTY()
	TObjectPtr<UAudioComponent> NextMusic;
	UPROPERTY()
	TObjectPtr<UAudioComponent> BreakVoice;
	UPROPERTY()
	TObjectPtr<UAudioComponent> ReturnVoice;
	UPROPERTY()
	TObjectPtr<UAudioComponent> ResearchVoice;
	static constexpr int32 TitleRoom = -1;
	int32 MusicRoom = -2;
	float LastMusicChange = -10.f;

	void UpdateAutomation(float Delta);
	void UpdateDrone(float Delta);
	int32 HarvestAmount() const;
	void StartAim();
	void EndAim();
	void StartSupply();
	void EndSupply();
	void Reload();
	void FinishReload();
	void PreviousCategory();
	void NextCategory();
	void BuyFirst();
	void BuySecond();
	void BuyThird();
	void Confirm(const FString& Message);
	void HitCrystal(AStarlightCrystal& Crystal, int32 Strength);
	void SetReloadLight(bool bOn);
	void MountFlask();

	UPROPERTY()
	TObjectPtr<UAnimSequence> ReloadSequence;
	UPROPERTY()
	TObjectPtr<UAnimSequence> FireSequence;
	UPROPERTY()
	TObjectPtr<class UStaticMeshComponent> CellIndicator;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> RecoveryFlask;
	FTimerHandle FlaskPulseTimer;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DroneBody;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> DroneRing;
	float DroneTime = 0.f;
	float RegenTime = 0.f;
	float SurgeTime = 0.f;
	int32 SurgeCharge = 0;
	int32 PassiveTotal = 0;
	int32 RecoveredTotal = 0;
	int32 RootHits = 0;
	int32 ChargedBreaks = 0;
	int32 Fragments = 0;
	int32 Shots = 0;

	FTimerHandle ReloadTimer;
	TArray<int32> Upgrades;
	TWeakObjectPtr<AStarlightCrystal> FocusedCrystal;
	int32 Ammo = 10;
	int32 Cells = 2;
	int32 Energy = 0;
	int32 TotalEnergy = 0;
	int32 Zone = 0;
	int32 Category = 0;
	int32 SupplyIndex = INDEX_NONE;
	int32 CrystalMarks = 0;
	int32 RecentGain = 0;
	float SupplyTime = 0;
	float AutoTime = 0;
	float SyncTime = 0;
	float ComboTime = 0;
	float Elapsed = 0;
	float NoticeTime = 0;
	float HitFlash = 0;
	float ShotFlash = 0;
	float LastShotTime = -1;
	float ReloadDuration = 0;
	float FocusTime = 0;
	float GainTime = 0;
	bool bBlockHeldFire = false;
	bool bSupplyHeld = false;
	bool bPrecisionAim = false;
	bool bShopOpen = false;
	bool bComplete = false;
	bool bResultsReady = false;
	FString Notice;
};

UCLASS()
class AStarlightHUD : public AHUD
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void NotifyHitBoxClick(FName BoxName) override;
	void SetMenuInput(bool bOpen);

private:
	TSharedPtr<class SWidget> Overlay;
	TWeakObjectPtr<class UGameViewportClient> OverlayViewport;
};

UCLASS()
class AStarlightGameMode : public AGameModeBase
{
	GENERATED_BODY()

public:
	AStarlightGameMode();
	virtual void StartPlay() override;
	AStarlightSite* GetSite() const { return Site; }

private:
	UPROPERTY()
	TObjectPtr<AStarlightSite> Site;
};
