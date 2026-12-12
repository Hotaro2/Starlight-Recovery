#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StarlightSite.generated.h"

class AStarlightCharacter;
class UMaterialInterface;
class UStaticMesh;
class UStaticMeshComponent;
class UWidgetComponent;
class AStarlightCrystal;

namespace StarlightArt
{
	UStaticMesh* Mesh(const TCHAR* Name);
	UMaterialInterface* Material(const TCHAR* Name);
	UStaticMesh* Primitive(const TCHAR* Name);
}

UCLASS()
class AStarlightSite : public AActor
{
	GENERATED_BODY()

public:
	AStarlightSite();
	virtual void OnConstruction(const FTransform& Transform) override;
	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	void SetZone(int32 NewZone);
	bool IsGreenhouseOpening() const { return bGreenhouseTriggered && DoorFraction < 1.f; }
	bool IsGreenhouseOpen() const { return DoorFraction >= 1.f; }
	bool IsReactorOpen() const { return ReactorDoorTime >= ReactorDoorDuration; }
	bool IsShieldVisible() const;
	float ReactorDoorProgress() const { return ReactorDoorTime / ReactorDoorDuration; }
	int32 GetPoweredCablePairs() const { return PoweredCablePairs; }
	static constexpr int32 CablePairs = 7;
	void SetHarvestProgress(int32 TotalEnergy);
	void SetBridgeEnabled();
	bool IsOnServiceDeck(const FVector& Position) const;
	void ActivateCollector(int32 Index);
	void ShowHarvest(bool bUseRelay);
	int32 SupplyNear(const FVector& Position, int32 Zone) const;

private:
	UStaticMeshComponent* Piece(const FString& Name, const TCHAR* Shape, const TCHAR* Tint,
		const FVector& At, const FVector& Size, const FRotator& Rotation = FRotator::ZeroRotator,
		bool bSolid = true);
	void Sign(const FString& Name, const FString& Label, const FVector& At, const FRotator& Facing, const FColor& Color, float Height);
	class UPointLightComponent* Lamp(const FString& Name, const FVector& At, const FColor& Color, float Brightness, float Radius);
	void BuildRoom(int32 Zone, float Center, float HalfLength, float HalfWidth, const TCHAR* Trim);
	void BuildServiceBay();
	void BuildGreenhouse();
	void BuildReactor();
	void SetReactorZone(int32 NewZone);
	void UpdateReactor(float DeltaSeconds);
	void UpdateServiceDoor(float DeltaSeconds);
	void UpdateShutters();
	void ReleaseShield();
	void UpdateReactorEffects();
	void SetDoorFraction(float Alpha);
	void SetPoweredCablePairs(int32 Count);
	void SpawnCrystals();
	void InstallSigns();

	struct FPart
	{
		UStaticMeshComponent* Component;
		FString Shape;
		FString Tint;
	};
	TArray<FPart> Parts;
	struct FDoorPanel
	{
		UStaticMeshComponent* Component;
		FVector ClosedPosition;
		int32 Side;
	};
	TArray<FDoorPanel> ServiceDoorParts;
	float DoorFraction = 0.f;
	float OpeningElapsed = 0.f;
	int32 PoweredCablePairs = 0;
	bool bGreenhouseTriggered = false;
	TArray<UStaticMeshComponent*> ServicePowerLights;
	struct FSign
	{
		UWidgetComponent* Component;
		FString Text;
		FColor Color;
	};
	TArray<FSign> Signs;
	TArray<TWeakObjectPtr<AStarlightCrystal>> EntrySeam;
	TArray<TWeakObjectPtr<AStarlightCrystal>> UpperSeam;
	TWeakObjectPtr<AStarlightCrystal> CoreCrystal;
	TArray<TWeakObjectPtr<AStarlightCrystal>> ReactorBeds;
	int32 ActiveBed = INDEX_NONE;
	bool bEntrySeamOpen = false;
	bool bUpperSeamOpen = false;
	bool bCorePowered = false;
	static constexpr float ReactorDoorDuration = 2.6f;
	static constexpr double CoreHeight = 425;
	int32 PoweredBars = -1;
	float ReactorDoorTime = 0.f;
	float RotorAngle = 0.f;
	float ShieldAge = -1.f;
	float NovaAge = -1.f;
	bool bReactorStarted = false;
	TArray<UStaticMeshComponent*> Shutters;
	TArray<UStaticMeshComponent*> LockBars;
	TArray<UStaticMeshComponent*> Rotors;
	TArray<UStaticMeshComponent*> Waves;
	TArray<UStaticMeshComponent*> Streaks;
	UStaticMeshComponent* Shield = nullptr;
	UStaticMeshComponent* Starburst = nullptr;
	UStaticMeshComponent* LightColumn = nullptr;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Gates;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> GateLamps;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Shortcut;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> SupplyLamp;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> ReactorSupplyLamp;
	UPROPERTY()
	TObjectPtr<UPointLightComponent> CoreLamp;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> CollectorEmitters;
	UPROPERTY()
	TObjectPtr<class UInstancedStaticMeshComponent> Stars;
};

UCLASS()
class AStarlightCrystal : public AActor
{
	GENERATED_BODY()

public:
	AStarlightCrystal();
	void Initialize(int32 InZone, int32 InHealth, int32 InEnergy, bool bInCore, bool bInDense = false, bool bLocked = false);
	void ReceivePulse(AStarlightCharacter& Player, int32 Strength);
	bool IsAvailable() const { return !IsHidden() && Health > 0; }
	bool IsCore() const { return bCore; }
	int32 GetRoomIndex() const { return Zone; }
	bool IsCharged() const { return bCharged; }
	void SetCharged(bool bActive);
	bool IsDense() const { return bDense; }
	bool IsSeamLocked() const { return bSeamLocked; }
	int32 GetHealth() const { return Health; }
	int32 GetMaxHealth() const { return MaxHealth; }
	int32 GetYield() const { return Reward; }
	const TCHAR* GetMineralName() const;
	void SetSeamReady();
	int32 VisibleFaults() const;

private:
	void Regrow();
	void RestoreMaterial();
	void UpdateFaults();

	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Tendrils;
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Plinth;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Faults;
	FTimerHandle RegrowHandle;
	FTimerHandle FlashHandle;
	int32 Health = 1;
	int32 MaxHealth = 1;
	int32 Reward = 5;
	int32 Zone = 0;
	bool bCore = false;
	bool bCharged = false;
	bool bDense = false;
	bool bSeamLocked = false;
};

UCLASS()
class AStarlightSpark : public AActor
{
	GENERATED_BODY()

public:
	AStarlightSpark();
	void Initialize(AStarlightCharacter& Target, int32 InAmount);
	bool IsFlying() const { return FlightTime >= 0.f; }
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Body;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Trail;
	FVector FlightStart = FVector::ZeroVector;
	FVector Takeoff = FVector::ZeroVector;
	float FlightTime = -1;
	float Duration = .58f;
	TWeakObjectPtr<AStarlightCharacter> Collector;
	int32 Amount = 0;
	float Age = 0;
};

UCLASS()
class AStarlightFlash : public AActor
{
	GENERATED_BODY()

public:
	AStarlightFlash();
	void Beam(const FVector& Start, const FVector& End, bool bChain);
	void Burst(const FVector& At, bool bCore);
	virtual void Tick(float DeltaSeconds) override;

private:
	UPROPERTY()
	TObjectPtr<UStaticMeshComponent> Strip;
	UPROPERTY()
	TArray<TObjectPtr<UStaticMeshComponent>> Shards;
	TArray<FVector> Velocities;
	float Age = 0;
	float Span = 0.17f;
	float LengthScale = 1;
	bool bBurst = false;
};
