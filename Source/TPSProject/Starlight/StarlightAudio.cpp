#include "StarlightGame.h"
#include "StarlightSite.h"
#include "Components/AudioComponent.h"
#include "Sound/SoundWave.h"

void AStarlightCharacter::InitializeSoundscape()
{
	// Hard references keep room changes free of synchronous asset loads.
	auto Wave = [](const TCHAR* Name)
	{
		const FString Path = FString::Printf(TEXT("/Game/Starlight/Audio/SW_%s.SW_%s"),Name,Name);
		return ConstructorHelpers::FObjectFinder<USoundWave>(*Path).Object.Get();
	};
	MusicTracks = {Wave(TEXT("NightOrbit")), Wave(TEXT("ServiceLights")),
		Wave(TEXT("GlassGarden")), Wave(TEXT("DynamoPulse"))};
	Fractures = {Wave(TEXT("IceBreak")), Wave(TEXT("VineBreak")), Wave(TEXT("AmberBreak"))};
	CoreBloom = Wave(TEXT("CoreBloom"));

	auto Voice = [this](const TCHAR* Name, USoundWave* Sound, float Volume)
	{
		auto* Audio = CreateDefaultSubobject<UAudioComponent>(FName(Name));
		Audio->SetupAttachment(RootComponent);
		Audio->bAutoActivate = false;
		Audio->bAllowSpatialization = false;
		Audio->bStopWhenOwnerDestroyed = true;
		Audio->bCanPlayMultipleInstances = false;
		Audio->SetSound(Sound);
		Audio->SetVolumeMultiplier(Volume);
		return Audio;
	};
	CurrentMusic = Voice(TEXT("ScoreA"),nullptr,1.f);
	NextMusic = Voice(TEXT("ScoreB"),nullptr,1.f);
	BreakVoice = Voice(TEXT("CrystalFracture"),nullptr,.72f);
	ReturnVoice = Voice(TEXT("FlaskReturn"),Wave(TEXT("StarlightReturn")),.51f);
	ResearchVoice = Voice(TEXT("ResearchSuccess"),Wave(TEXT("ResearchComplete")),.60f);
}

void AStarlightCharacter::SetMusicRoom(int32 Room)
{
	if (Room == MusicRoom || !MusicTracks.IsValidIndex(Room+1)) { return; }
	const float Blend = Room==TitleRoom ? 1.6f : 1.25f;
	if (CurrentMusic->IsPlaying()) { CurrentMusic->FadeOut(Blend,0.f); }
	Swap(CurrentMusic,NextMusic);
	CurrentMusic->Stop();
	CurrentMusic->SetSound(MusicTracks[Room+1]);
	CurrentMusic->FadeIn(Blend,Room==TitleRoom ? .36f : .25f);
	MusicRoom = Room;
	LastMusicChange = Elapsed;
}

void AStarlightCharacter::UpdateRoomMusic(const AStarlightSite& Site)
{
	// Add a 60 cm buffer on each side of the two doorways to prevent rapid switching.
	if (Elapsed-LastMusicChange < 1.25f) { return; }
	const double X = Site.GetTransform().InverseTransformPosition(GetActorLocation()).X;
	const int32 Room = X > (MusicRoom==2 ? 3440 : 3560) ? 2 :
		(X > (MusicRoom>=1 ? 1040 : 1160) ? 1 : 0);
	SetMusicRoom(FMath::Min(Room,Zone));
}

void AStarlightCharacter::PlayFracture(const AStarlightCrystal& Crystal)
{
	const bool bCore = Crystal.IsCore();
	BreakVoice->SetSound(bCore ? CoreBloom.Get() : Fractures[Crystal.GetRoomIndex()].Get());
	BreakVoice->SetPitchMultiplier(bCore ? 1.f : FMath::FRandRange(.95f,1.05f) * (Crystal.IsDense() ? .88f : 1.f));
	BreakVoice->Play();
}
