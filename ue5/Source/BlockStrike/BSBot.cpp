#include "BSGame.h"
#include "BSCharacter.h"
#include "BSNade.h"
#include "BSPlays.h"
#include "BSSense.h"
#include "BSWorld.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/CharacterMovementComponent.h"

namespace
{
	/** How good they are: easy, normal, hard. */
	struct FLevel
	{
		float React;   // seconds from seeing a man to the first shot
		float Turn;    // how fast the aim comes round
		float Err;     // how far off the first aim is, in degrees
		float Settle;  // how fast it gets better
		float Head;    // how often they go for the head
		float Spread;  // extra spread
		float Still;   // how often they stop before they shoot
		float Crouch;
		int32 Nades;
		float Whiff;   // how often a surprise throws the first shots wide
		float Trade;   // how often he answers for a man next to him
		float Nerve;   // how well he keeps his place when he hears something
		float Peek;    // how often he works a corner: a shoulder out, back, and again
	};
	const FLevel Levels[3] = { { 0.7f, 5.f, 8.f, 1.3f, 0.12f, 1.5f, 0.2f, 0.f, 1, 0.4f, 0.3f, 0.35f, 0.15f }, { 0.38f, 9.f, 5.f, 2.4f, 0.32f, 0.95f, 0.6f, 0.2f, 2, 0.2f, 0.7f, 0.7f, 0.6f }, { 0.2f, 15.f, 2.8f, 4.4f, 0.55f, 0.6f, 1.f, 0.5f, 3, 0.08f, 0.95f, 0.92f, 0.92f } };
	/** Between two of them, or a little past the last. */
	FLevel Blend(float Skill)
	{
		const int32 I = Skill < 1.f ? 0 : 1;
		const FLevel& A = Levels[I];
		const FLevel& B = Levels[I + 1];
		const float K = Skill - I;
		auto M = [K](float P, float Q) { return P + (Q - P) * K; };
		return { FMath::Max(0.12f, M(A.React, B.React)), M(A.Turn, B.Turn), FMath::Max(1.6f, M(A.Err, B.Err)), M(A.Settle, B.Settle), FMath::Min(0.8f, M(A.Head, B.Head)), FMath::Max(0.4f, M(A.Spread, B.Spread)), FMath::Min(1.f, M(A.Still, B.Still)), FMath::Min(0.7f, M(A.Crouch, B.Crouch)), FMath::RoundToInt32(M(float(A.Nades), float(B.Nades))), FMath::Max(0.04f, M(A.Whiff, B.Whiff)), FMath::Min(1.f, M(A.Trade, B.Trade)), FMath::Min(1.f, M(A.Nerve, B.Nerve)), FMath::Min(1.f, M(A.Peek, B.Peek)) };
	}
	/** The same since 1.16, measured against people: the first shot comes as soon after seeing a man as theirs does, and it goes where they look. */
	const FLevel Sharp_[3] = { { 0.46f, 8.f, 5.f, 2.6f, 0.2f, 0.7f, 0.5f, 0.1f, 1, 0.25f, 0.5f, 0.55f, 0.35f }, { 0.26f, 14.f, 3.f, 5.f, 0.42f, 0.28f, 0.9f, 0.3f, 2, 0.1f, 0.85f, 0.85f, 0.8f }, { 0.19f, 19.f, 2.1f, 7.5f, 0.58f, 0.15f, 1.f, 0.45f, 3, 0.05f, 0.97f, 0.95f, 0.95f } };
	FLevel Grade(const ABSBot* B, float Skill)
	{
		if (!B->Can(ABSBot::Aims)) { return Blend(Skill); }
		Skill = FMath::Min(Skill, B->Cap);
		// normal is a match for a decent player, not for the best: what these numbers do was measured against the bots people used to beat two to one
		Skill = Skill < 1.f ? Skill * 0.4f : 0.4f + (Skill - 1.f) * 1.3f;
		const int32 I = Skill < 1.f ? 0 : 1;
		const FLevel& P = Sharp_[I];
		const FLevel& Q = Sharp_[I + 1];
		const float K = Skill - I;
		auto M = [K](float X, float Y) { return X + (Y - X) * K; };
		FLevel L = { FMath::Max(0.14f, M(P.React, Q.React)), FMath::Min(25.f, M(P.Turn, Q.Turn)), FMath::Max(1.3f, M(P.Err, Q.Err)), M(P.Settle, Q.Settle), FMath::Min(0.75f, M(P.Head, Q.Head)), FMath::Max(0.08f, M(P.Spread, Q.Spread)), FMath::Min(1.f, M(P.Still, Q.Still)), FMath::Min(0.6f, M(P.Crouch, Q.Crouch)), FMath::RoundToInt32(M(float(P.Nades), float(Q.Nades))), FMath::Max(0.02f, M(P.Whiff, Q.Whiff)), FMath::Min(1.f, M(P.Trade, Q.Trade)), FMath::Min(1.f, M(P.Nerve, Q.Nerve)), FMath::Min(1.f, M(P.Peek, Q.Peek)) };
		// no two of them play alike
		if (B->Style == ABSBot::Entry) { L.Peek *= 0.7f; L.React *= 0.94f; }
		else if (B->Style == ABSBot::Tapper) { L.Head = FMath::Min(0.85f, L.Head + 0.22f); L.Err *= 0.92f; }
		else if (B->Style == ABSBot::Anchor) { L.Nerve = FMath::Min(1.f, L.Nerve + 0.1f); L.Crouch += 0.12f; }
		return L;
	}
	enum EJob { Roam, Attack, Hold, Lurk };
}

ABSBot::ABSBot()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ABSBot::PostInitializeComponents()
{
	Super::PostInitializeComponents();
	if (GetNetMode() != NM_Client)
	{
		InitPlayerState();
	}
}

void ABSBot::Brief(int32 Number)
{
	const ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	const ABSPlayerState* S = GetPlayerState<ABSPlayerState>();
	Num = Number;
	Path.Reset();
	Route.Reset();
	Foe.Reset();
	Goal = Watch = Heard = FVector::ZeroVector;
	HeardT = -99.f;
	SeenT = LostT = StuckT = HoldT = NadeT = WaitT = PeekT = UseT = NextPlan = BurstT = RestT = BlindT = ChaseT = 0.f;
	NadeKind = -1;
	TradeT = OrderT = -99.f;
	Slow = 1.f;
	AlarmT = 0.f;
	bThrown = bHolding = bCrouchy = false;
	CoverT = PeepT = HelpT = 0.f;
	HoldAt = Peep = CoverAt = FVector::ZeroVector;
	HoldI = -1;
	HoldPick = -1.f;
	Smoked.Reset();
	bHeadShot = Gm && FMath::FRand() < Grade(this, Gm->Skill).Head;
	bKeen = Gm && (Rival >= 0 || FMath::FRand() < Gm->Wits());
	JigT = -1.f;
	NextJig = 0.f;
	QuietT = PushStay = NextNade = RallyT = 0.f;
	PushAfter = FMath::FRand() < 0.3f ? FMath::FRandRange(2.f, 7.f) : FMath::FRandRange(8.f, 26.f);
	PopT = -1.f;
	Mates = -1;
	Crew = PushN = 0;
	PushAt = FVector::ZeroVector;
	bSoftNade = bPop = bSneak = false;
	NadesLeft = Gm ? Grade(this, Gm->Skill).Nades : 0;
	Script.Reset();
	ScriptHold = 0.f;
	Lately.Reset();
	LatelyT = -99.f;
	Fired = -1;
	RestAt = 0.f;
	Job = Roam;
	if (Style == Entry) { PushAfter *= 0.6f; } else if (Style == Anchor) { PushAfter += 12.f; }
	if (!Gm || !S || !Gm->Map.IsValid() || Gm->Mode != EBSMode::Bomb || !Gm->Map->Sites.Num())
	{
		bHolding = Gm && S && S->Team == 0 && Gm->Mode == EBSMode::Kill && Number % 2 == 0;
		return;
	}
	if (S->Team == 0)
	{
		// all together, two and two from both sides, or three together while the fourth walks the other way on his own
		MySite = Gm->Site;
		const TArray<TArray<FVector>>& R = Gm->Map->Routes[MySite];
		Crew = Gm->Tactic == ABSGameMode::Split ? int32(Number >= 2) : Gm->Tactic == ABSGameMode::Solo && Number == 2 ? 2 : 0;
		Job = Crew == 2 ? Lurk : Attack;
		if (R.Num())
		{
			Route = R[(Gm->Way + (Crew ? 1 : 0)) % R.Num()];
		}
		if (Rival == FBSRivals::Tallow && R.Num() > 1)
		{
			// he comes late and from the other side
			Job = Lurk;
			Crew = 2;
			Route = R[(Gm->Way + 1) % R.Num()];
		}
		else if (Rival == FBSRivals::Vex) { Job = Attack; Crew = 0; Number = 0; Route = R.Num() ? R[Gm->Way % R.Num()] : Route; }
		WaitT = Job == Lurk ? FMath::FRandRange(1.f, 5.f) : Number * 0.3f;
		bSneak = Job == Lurk;
	}
	else
	{
		Job = Hold;
		static const int32 Posts[6][4] = { { 0, 1, 2, 0 }, { 1, 0, 2, 1 }, { 0, 1, 0, 1 }, { 0, 1, 1, 0 }, { 2, 0, 1, 0 }, { 1, 0, 2, 1 } };
		MySite = Posts[(Gm->Way * 7 + Gm->Site) % 6][Number % 4];
		const int32 Known = Rival >= 0 ? const_cast<ABSGameMode*>(Gm)->PostOf(Rival == FBSRivals::Tallow ? 0 : Rival == FBSRivals::Marrow ? 1 : Rival == FBSRivals::Vex ? 2 : 3) : bKeen && Gm->bLearn ? const_cast<ABSGameMode*>(Gm)->PostOf(Number) : -1;
		MySite = Known >= 0 ? Known : MySite;
		if (!Gm->Map->CTHold[MySite].Num())
		{
			MySite = Number % 2;
		}
		// they usually come early: be there. They usually take their time: don't leave it to them
		const float Due = Can(Mind) && bKeen && (Gm->bLearn || Gm->bRivals) ? Gm->Rivals.Arrive(*Gm->Map) : 0.f;
		if (Due > 0.f && Style != Entry) { PushAfter = Due < 28.f ? FMath::Max(PushAfter, Due + 14.f) : Due > 50.f ? PushAfter * 0.6f : PushAfter; }
	}
	if (Gm->IsBoss(this))
	{
		// where the people were told he would be
		MySite = Gm->Site;
		PushAfter = 999.f;
		return;
	}
	if (Number < 8) { Copy(const_cast<ABSGameMode*>(Gm), S->Team); }
}

/** Every second round or so he plays it the way a real player once did: his way, his place, his angle. */
void ABSBot::Copy(ABSGameMode* Gm, uint8 Team)
{
	if (!Can(Copies) || !Gm->Map->Sites.Num() || Gm->Map->bScars || FMath::FRand() > FMath::Clamp(0.3f + 0.22f * Gm->Skill, 0.2f, 0.75f)) { return; }
	const FBSPlays::FMapPlays& L = FBSPlays::Of(Gm->Map->Id);
	const ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	const bool bLong = Me && BSGuns::List[FMath::Min<int32>(Me->Rifle, BSGuns::Num - 1)].bSniper;
	int32 Best = -1;
	float Top = 0.f;
	for (int32 I = 0; I < L.Plays.Num(); ++I)
	{
		const FBSPlay& P = L.Plays[I];
		if (P.Team != Team || Gm->Taken.Contains(I) || P.Way.Num() < 3) { continue; }
		// what brought kills more often than what didn't, and a rifleman's round for a man with a rifle
		const float V = FMath::FRand() * (1.f + 0.8f * P.Kills) * (P.Snipes() == bLong ? 1.f : 0.35f);
		if (V > Top) { Top = V; Best = I; }
	}
	if (Best < 0) { return; }
	Gm->Taken.Add(Best);
	const FBSPlay& P = L.Plays[Best];
	for (const FVector2f& X : P.Way) { const FVector V(X.X, X.Y, 90.f); if (Gm->Map->Open[Gm->Map->Cell(V)]) { Script.Add(V); } } // people stand on crates too
	if (Script.Num() < 3) { Script.Reset(); return; }
	ScriptAt = Script.Last();
	ScriptYaw = P.Yaw;
	ScriptHold = FMath::Clamp(P.Hold * FMath::FRandRange(0.9f, 1.8f), 1.5f, 16.f);
	WaitT = FMath::FRandRange(0.f, 0.5f);
	bSneak = false;
	++Gm->Copied;
}

/** One step of it. False: it is over, or something matters more. */
bool ABSBot::Follow(ABSCharacter* Me, ABSGameMode* Gm)
{
	if (!Script.Num() && ScriptHold <= 0.f) { return false; }
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const float Now = GetWorld()->GetTimeSeconds(), Left = Gs->EndsAt - Gs->Clock();
	const FVector At = Me->GetActorLocation();
	bool bEnd = Gs->Phase != EBSPhase::Live || Me->bHasBomb || Left < (Me->Team == 0 ? 50.f : 15.f) || (Me->Team == 0 && Gs->Bomb.Get());
	// the others are under attack at a site: that comes first
	if (Me->Team == 1 && Now - Gm->CallT[1] < 2.f && Gs->SiteAt(Gm->CallAt[1], 1900.f) >= 0 && FVector::Dist2D(Gm->CallAt[1], At) > 1500.f && FMath::FRand() < 0.25f) { bEnd = true; }
	if (bEnd)
	{
		Script.Reset();
		ScriptHold = 0.f;
		if (Me->Team == 0) { Onward(); }
		return false;
	}
	while (Script.Num() && FVector::Dist2D(Script[0], At) < 230.f) { Script.RemoveAt(0); }
	if (Script.Num())
	{
		Goal = Script[FMath::Min(2, Script.Num() - 1)];
		if (Script.Num() < 4 && Watch.IsZero()) { Watch = ScriptAt + FRotator(0.f, ScriptYaw, 0.f).Vector() * 900.f; }
		return true;
	}
	ScriptHold -= 0.3f;
	Goal = Gm->Map->Open[Gm->Map->Cell(ScriptAt)] ? ScriptAt : At;
	HoldAt = Goal;
	Watch = Watch.IsZero() || FVector::Dist2D(Watch, At) > 1500.f ? At + FRotator(0.f, ScriptYaw, 0.f).Vector() * 900.f : Watch;
	if (ScriptHold <= 0.f && Me->Team == 0) { Onward(); }
	return true;
}

/** With nothing but opponents in mind: from one good place to the next, a look from each, and never the same round twice. */
void ABSBot::Prowl(ABSCharacter* Me, ABSGameMode* Gm)
{
	const FVector At = Me->GetActorLocation();
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Goal.IsZero() && FVector::Dist2D(Goal, At) < 150.f && RestAt > 0.f)
	{
		// there: a few seconds behind the sights
		RestAt -= 0.3f;
		Watch = Watch.IsZero() ? At + FRotator(0.f, ScriptYaw, 0.f).Vector() * 900.f : Watch;
		if (RestAt > 0.f) { return; }
		Goal = FVector::ZeroVector;
	}
	if (!Goal.IsZero() && Path.Num() && FVector::Dist2D(Goal, At) >= 150.f && Now < GoalBy) { return; }
	const TArray<FBSAngle>& L = FBSPlays::Of(Gm->Map->Id).Angles;
	float Top = -1.e9f;
	FVector To = Gm->RandomSpot();
	float Yaw = 0.f;
	bool bStay = false;
	const FVector Fw = GetControlRotation().Vector();
	for (int32 I = 0; I < 10; ++I)
	{
		const bool bKnown = L.Num() && I < 6;
		const FBSAngle* A = bKnown ? &L[FMath::RandHelper(L.Num())] : nullptr;
		const FVector P = A ? Gm->NearestOpen(FVector(A->At.X, A->At.Y, 90.f)) : Gm->RandomSpot();
		const float D = FVector::Dist2D(P, At);
		// near enough to get there, far enough to be somewhere else; ahead rather than back; where a shot was heard a moment ago
		float V = FMath::FRand() * 1.2f + (A ? 0.7f : 0.f) - FMath::Abs(D - 1900.f) / 2200.f + 0.35f * float((P - At).GetSafeNormal2D() | Fw);
		if (Now - HeardT < 9.f && FVector::Dist2D(P, Heard) < 1300.f) { V += 1.1f; }
		for (const FVector& Q : Lately) { if (FVector::Dist2D(P, Q) < 700.f) { V -= 0.9f; } }
		if (D < 500.f) { V -= 2.f; }
		if (V > Top) { Top = V; To = P; bStay = A != nullptr; Yaw = A ? A->Yaw : 0.f; }
	}
	Goal = To;
	GoalBy = Now + 14.f;
	Lately.Add(To);
	if (Lately.Num() > 4) { Lately.RemoveAt(0); }
	ScriptYaw = Yaw;
	RestAt = bStay && FMath::FRand() < (Style == Anchor ? 0.7f : Style == Entry ? 0.2f : 0.42f) ? FMath::FRandRange(1.5f, 4.5f) : 0.f;
	++Gm->Prowls;
}

bool ABSBot::Asked(uint8 Kind, const FVector& At, const FVector& From)
{
	const ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	if (!Gm || !Gs || !Me || Me->bDead || Me->UseSince > 0.f || (Gs->Phase == EBSPhase::Planted && Me->Team == 1)) { return false; }
	if (Gs->Phase != EBSPhase::Freeze && Gs->Phase != EBSPhase::Live && Gs->Phase != EBSPhase::Planted) { return false; }
	// asked before the round has begun, it counts from the start
	const float Now = GetWorld()->GetTimeSeconds() + (Gs->Phase == EBSPhase::Freeze ? FMath::Max(0.f, Gs->EndsAt - Gs->Clock()) : 0.f);
	const int32 S = Gs->SiteAt(At, 1200.f);
	bArrived = false;
	if (Kind == BSPoint::Go && Me->Team == 0 && S >= 0 && Gs->Phase != EBSPhase::Planted && S < 2)
	{
		// the other site after all: straight there, all of them
		if (S != MySite) { MySite = S; Route.Reset(); Path.Reset(); bThrown = false; }
		OrderT = -99.f;
		return true;
	}
	if (Kind == BSPoint::Wait)
	{
		OrderAt = Me->GetActorLocation();
		OrderLook = At;
		OrderT = Now + 8.f;
		bArrived = true;
		return true;
	}
	OrderAt = Gm->NearestOpen(At);
	OrderLook = FVector::ZeroVector;
	OrderT = Now + 16.f;
	Path.Reset();
	return true;
}

void ABSBot::Onward()
{
	const APawn* Me = GetPawn();
	int32 Near = 0;
	for (int32 I = 1; Me && I < Route.Num(); ++I) { if (FVector::DistSquared2D(Route[I], Me->GetActorLocation()) < FVector::DistSquared2D(Route[Near], Me->GetActorLocation())) { Near = I; } }
	if (Near) { Route.RemoveAt(0, Near); }
	WaitT = 0.f;
}

void ABSBot::Hear(const FVector& At)
{
	// a sound says roughly where, and the further off the rougher; a better ear is closer to it
	const ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	const float Far = GetPawn() ? FVector::Dist2D(At, GetPawn()->GetActorLocation()) : 0.f;
	Heard = At + FRotator(0.f, FMath::FRand() * 360.f, 0.f).Vector() * Far * FMath::FRand() * (Gm ? FMath::Max(0.05f, 0.24f - 0.09f * Gm->Skill) : 0.1f);
	HeardT = GetWorld()->GetTimeSeconds();
}

void ABSBot::Avenge(const FVector& Killer)
{
	const ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	if (Gm && !Foe.IsValid() && FMath::FRand() < Grade(this, Gm->Skill).Trade)
	{
		TradeAt = Killer;
		TradeT = GetWorld()->GetTimeSeconds() + 4.f;
		WaitT = 0.f;
		NextPlan = FMath::FRandRange(0.1f, 0.35f);
	}
}

void ABSBot::Shot(ABSCharacter* From)
{
	// turn to whoever did it
	if (From && !Foe.IsValid())
	{
		Hear(From->GetActorLocation());
		ThinkT = 0.f;
	}
}

ABSCharacter* ABSBot::Look() const
{
	const ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	ABSCharacter* Best = nullptr;
	float Near = 9000.f;
	const FVector Eye = Me->EyePos(), Fw = GetControlRotation().Vector();
	const ABSGameMode* Mode_ = Rival >= 0 ? GetWorld()->GetAuthGameMode<ABSGameMode>() : nullptr;
	const FString* Grudge = Mode_ && Mode_->bRivals && !Mode_->Rivals.Hates[Rival].IsEmpty() ? &Mode_->Rivals.Hates[Rival] : nullptr;
	auto Owes = [](const ABSCharacter* C, const FString& Who) { const APlayerState* P = C->GetPlayerState(); return P && P->GetPlayerName() == Who; };
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		if (It->bDead || !Me->IsEnemy(*It))
		{
			continue;
		}
		const FVector To = It->EyePos() - Eye;
		// one he has a score to settle with counts as nearer than he is
		const float Dist = To.Size() * (Grudge && Owes(*It, *Grudge) ? 0.55f : 1.f);
		if (Dist >= Near || (*It != Foe.Get() && Dist > 250.f && (To.GetSafeNormal() | Fw) < 0.45f))
		{
			continue;
		}
		FHitResult Hit;
		FCollisionQueryParams Q(SCENE_QUERY_STAT(BSSight), true, Me);
		const bool bHead = !GetWorld()->LineTraceSingleByChannel(Hit, Eye, It->EyePos() - FVector(0.f, 0.f, 8.f), ECC_Visibility, Q);
		if ((bHead || !GetWorld()->LineTraceSingleByChannel(Hit, Eye, It->GetActorLocation(), ECC_Visibility, Q)) && !ABSSmoke::Hides(GetWorld(), Eye, It->EyePos()))
		{
			Near = Dist;
			Best = *It;
		}
	}
	return Best;
}

bool ABSBot::GoTo(ABSCharacter* Me, const ABSGameMode* Gm, const FVector& To)
{
	if (FVector::Dist2D(Me->GetActorLocation(), To) < 90.f)
	{
		Path.Reset();
		return true;
	}
	if (!Path.Num() || FVector::Dist2D(Path.Last(), To) > 250.f)
	{
		bool bWise = false;
		if (Can(Ways) && Gm->Sense.IsValid() && !Gm->Map->bScars && Gm->Skill > 0.4f)
		{
			// round the squares that look onto a place he fears or a man he has just seen, if that isn't far; and not always the same line
			TArray<int32, TInlineAllocator<6>> Bad;
			for (const FVector& P : Gm->Fear(Me->Team, bKeen)) { if (Bad.Num() < 5 && FVector::Dist2D(P, To) > 500.f) { Bad.Add(Gm->Map->Cell(P)); } }
			if (LastSeen.SizeSquared() > 1.f && GetWorld()->GetTimeSeconds() - HeardT < 6.f && FVector::Dist2D(LastSeen, To) > 500.f) { Bad.Add(Gm->Map->Cell(LastSeen)); }
			const FBSSense& Sn = *Gm->Sense;
			bWise = Sn.Path(*Gm->Map, Gm->Map->Cell(Me->GetActorLocation()), Gm->Map->Cell(Gm->NearestOpen(To)), [&](int32 K)
			{
				float C = FMath::Frac(FMath::Sin(K * 12.9898f + Num * 78.233f) * 43758.547f) * 0.22f;
				for (const int32 B : Bad) { C += Sn.Sees(B, K) ? 0.7f : 0.f; }
				return FMath::Min(C, 1.7f);
			}, Path);
		}
		if (!bWise) { Gm->FindPath(Me->GetActorLocation(), To, Path); }
		if (Gm->Map->bScars)
		{
			// boards in the way: go round, unless that is twenty metres further
			TArray<FVector> Round;
			if (Gm->FindPath(Me->GetActorLocation(), To, Round, false) && Round.Num() <= Path.Num() + 10) { Path = Round; }
		}
	}
	return !Path.Num();
}

bool ABSBot::TryNade(ABSCharacter* Me, const FVector& To, int32 Kind, bool bSoft)
{
	const float D = FVector::Dist2D(Me->GetActorLocation(), To), Now = GetWorld()->GetTimeSeconds();
	if (Me->Nades[Kind - BSGuns::HE] <= 0 || NadesLeft <= 0 || Now < NextNade || D < (bSoft ? 180.f : 600.f) || D > (bSoft ? 800.f : 2500.f) || NadeKind >= 0 || PopT > 0.f || Foe.IsValid() || Me->UseSince > 0.f)
	{
		return false;
	}
	NextNade = Now + 1.2f;
	if (Kind == BSGuns::Flash)
	{
		// never into the eyes of a person on his own side
		for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
		{
			const FVector See = To - It->GetActorLocation();
			if (*It != Me && !It->bDead && It->IsPlayerControlled() && !Me->IsEnemy(*It) && See.Size() < 2200.f && (See.GetSafeNormal2D() | It->GetControlRotation().Vector()) > 0.3f) { return false; }
		}
	}
	// try the arcs from flat to steep and keep the first that comes down close enough
	const FVector Eye = Me->EyePos();
	const float Yaw = (To - Me->GetActorLocation()).Rotation().Yaw, V = bSoft ? 800.f : Kind == BSGuns::Smoke ? 2000.f : Kind == BSGuns::HE ? 1850.f : 1700.f, Near = bSoft ? 130.f : 260.f;
	const FCollisionObjectQueryParams O(ECC_WorldStatic);
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSArc), false);
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { Q.AddIgnoredActor(*It); }
	float Best = Near, Found = 0.f;
	for (float Pitch = bSoft ? -20.f : -8.f; Pitch <= 66.f; Pitch += 4.f)
	{
		const FVector Fw = FRotator(Pitch, Yaw, 0.f).Vector();
		FVector P = Eye + Fw * 30.f, Sp = Fw * V + FVector(0.f, 0.f, 130.f);
		FHitResult H;
		bool bHit = false;
		for (int32 I = 0; I < 40 && !bHit; ++I)
		{
			const FVector N = P + Sp * 0.07f - FVector(0.f, 0.f, 0.5f * 1500.f * 0.07f * 0.07f);
			bHit = GetWorld()->LineTraceSingleByObjectType(H, P, N, O, Q) || (N.Z > P.Z && GetWorld()->LineTraceSingleByChannel(H, P, N, ECC_Visibility, Q));
			P = bHit ? H.ImpactPoint : N;
			Sp.Z -= 1500.f * 0.07f;
			bHit = bHit || P.Z < -50.f;
		}
		// it has to come down on the ground there, not against a wall on the way; it rolls on a little
		const float Off = FVector::Dist2D(P + Fw.GetSafeNormal2D() * (bSoft ? 60.f : 110.f), To);
		if (bHit && H.ImpactNormal.Z > 0.6f && Off < Best) { Best = Off; Found = Pitch + 0.01f; }
		if (Best < Near * 0.45f) { break; }
	}
	if (Found == 0.f) { return false; }
	NadeKind = Kind;
	NadeAt = To;
	NadeT = 0.f;
	NadePitch = Found;
	bSoftNade = bSoft;
	bPop = false;
	--NadesLeft;
	if (ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>()) { ++Gm->Thrown[Kind - BSGuns::HE]; Gm->Lobs += bSoft ? 1 : 0; }
	Me->Equip(Kind);
	return true;
}

bool ABSBot::PopNade(ABSCharacter* Me, ABSGameMode* Gm, const FVector& At, const FVector& Out)
{
	const FVector P = Me->GetActorLocation(), To = (At - Out).GetSafeNormal2D(), Sd = (Out - P).GetSafeNormal2D();
	const float D = FVector::Dist2D(At, P);
	const int32 Kind = FMath::FRand() < 0.7f ? int32(BSGuns::Flash) : int32(BSGuns::HE);
	const float Was = NextNade;
	for (const float Far : { 380.f, 520.f, 260.f })
	{
		for (const float Wide : { 60.f, 160.f })
		{
			if (Kind == BSGuns::HE && D - Far > 650.f) { continue; } // it would hurt nobody there
			NextNade = Was;
			if (TryNade(Me, Out + To * FMath::Min(Far, D * 0.7f) + Sd * Wide, Kind, true)) { bPop = true; return true; }
		}
	}
	return false;
}

bool ABSBot::Rally(const ABSCharacter* Me, const ABSGameMode* Gm)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (Crew == 2 || Gs->EndsAt - Gs->Clock() < 45.f || GetWorld()->GetTimeSeconds() - HeardT < 2.f) { return false; }
	const bool bDoor = Route.Num() <= 1;
	if (Can(Mind))
	{
		// a mate's flash has just gone off: now. One is still in his hand: a moment
		if (GetWorld()->GetTimeSeconds() - Gm->PopAt[0] < 2.2f) { return false; }
		for (TActorIterator<ABSBot> It(GetWorld()); It && RallyT < 5.f; ++It)
		{
			const ABSCharacter* C = Cast<ABSCharacter>(It->GetPawn());
			if (*It != this && C && !C->bDead && C->Team == 0 && It->Throws() && FVector::Dist2D(C->GetActorLocation(), Me->GetActorLocation()) < 1500.f) { return true; }
		}
	}
	bool bMate = false, bOther = false;
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
	{
		const ABSCharacter* C = Cast<ABSCharacter>(It->GetPawn());
		if (*It == this || !C || C->bDead || C->Team != 0 || It->Crew == 2) { continue; }
		const bool bBack = It->Route.Num() > Route.Num() || (It->Route.Num() == Route.Num() && FVector::Dist2D(C->GetActorLocation(), Me->GetActorLocation()) > 800.f);
		if (It->Crew == Crew) { bMate = bMate || bBack; }
		else { bOther = bOther || It->Route.Num() > 1 || (It->Route.Num() == 1 && FVector::Dist2D(C->GetActorLocation(), It->Route[0]) > 900.f); }
	}
	RallyT += 0.3f;
	return (bMate && RallyT < 3.5f) || (bDoor && bOther && RallyT < 7.f);
}

bool ABSBot::Venture(ABSCharacter* Me, ABSGameMode* Gm, const FVector& At)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const float Now = GetWorld()->GetTimeSeconds();
	int32 Up = 0;
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It) { Up += *It != Me && !It->bDead && It->Team == 1 ? 1 : 0; }
	const bool bLost = Mates > Up;
	Mates = Up;
	if (bLost)
	{
		// a mate has gone down: a moment to listen, then he moves, quietly, to where it happened
		QuietT = 0.f;
		PushAfter = FMath::FRandRange(1.5f, 6.f);
		PushAt = FVector::ZeroVector;
		bSneak = true;
		PushN = -1;
	}
	const bool bNoise = Now - HeardT < 1.5f && FVector::Dist2D(Heard, At) < 2000.f;
	if (bNoise && PushAt.IsZero() && PushN >= 0) { QuietT = 0.f; PushAfter = FMath::FRandRange(4.f, 11.f); }
	if (PushAt.IsZero())
	{
		QuietT += 0.3f;
		if (QuietT < PushAfter || Me->ReloadLeft > 0.f) { return false; }
		QuietT = 0.f;
		const float Late = Gs->EndsAt - Gs->Clock();
		if (Late < 12.f) { return false; } // the clock is on his side now
		if (PushN < 0 && Now - Gm->CallT[1] < 12.f && FVector::Dist2D(Gm->CallAt[1], At) > 500.f)
		{
			PushAt = Gm->NearestOpen(Gm->CallAt[1]);
			PushLook = Gm->CallAt[1];
		}
		else if (Gm->Map->Sites.Num() > 1 && PushN >= 0 && FMath::FRand() < 0.28f && Late < 85.f)
		{
			// quiet for too long here: over to the other side, through the middle, and he stays there
			const int32 To = MySite < 2 ? 1 - MySite : FMath::RandRange(0, 1);
			const TArray<FBSMap::FHold>& H = Gm->Map->CTHold[To];
			if (!H.Num()) { PushAfter = 6.f; return false; }
			const FBSMap::FHold& P = H[FMath::RandHelper(H.Num())];
			MySite = To;
			PushAt = P.At;
			PushLook = P.Look;
			bSneak = FMath::FRand() < 0.4f;
		}
		else
		{
			// up one of the ways they come, part of the way to where they started
			const TArray<TArray<FVector>>& R = Gm->Map->Routes[MySite < 2 ? MySite : FMath::RandRange(0, 1)];
			TArray<FVector> Out;
			if (!R.Num() || !Gm->FindPath(R[FMath::RandHelper(R.Num())].Last(), Gm->Home0(), Out) || Out.Num() < 6) { PushAfter = 99.f; return false; }
			const int32 I = FMath::Clamp(FMath::RoundToInt32(Out.Num() * FMath::FRandRange(0.12f, 0.45f)), 1, Out.Num() - 5);
			PushAt = Out[I];
			PushLook = Out[I + 4];
			bSneak = FMath::FRand() < 0.6f;
		}
		PushN = FMath::Max(1, PushN + 1);
		PushStay = FMath::FRandRange(3.f, 7.f);
		++Gm->Pushes;
	}
	if (FVector::Dist2D(PushAt, At) < 160.f)
	{
		PushStay -= 0.3f;
		if (PushStay <= 0.f)
		{
			// nobody here either: a little further some other time, or back to his place for now
			PushAt = FVector::ZeroVector;
			PushAfter = PushN < 3 && FMath::FRand() < 0.5f ? FMath::FRandRange(0.3f, 2.f) : FMath::FRandRange(3.f, 10.f);
			bSneak = false;
			return false;
		}
	}
	Goal = PushAt;
	Watch = Watch.IsZero() ? PushLook : Watch;
	return true;
}

/** From behind this corner: a place a step or two away from which that spot can be seen, and this one from which it can't. */
bool ABSBot::Corner(const ABSCharacter* Me, const ABSGameMode* Gm, const FVector& At, FVector& Out) const
{
	const FVector P = Me->GetActorLocation(), To = (At - P).GetSafeNormal2D(), Rt(-To.Y, To.X, 0.f), Look = At + FVector(0.f, 0.f, 45.f), Up(0.f, 0.f, 62.f);
	FHitResult H;
	FCollisionQueryParams Q(SCENE_QUERY_STAT(BSCorner), false, Me);
	if (!GetWorld()->LineTraceSingleByChannel(H, P + Up, Look, ECC_Visibility, Q)) { return false; } // he stands in the open already
	for (const float D : { 60.f, 95.f, 130.f })
	{
		for (const float Sd : { 1.f, -1.f })
		{
			for (const float Fw : { 0.f, 50.f })
			{
				const FVector X = P + Rt * (D * Sd) + To * Fw;
				const int32 C = Gm->Map->Cell(X);
				if (!Gm->Map->Open.IsValidIndex(C) || !Gm->Map->Open[C] || GetWorld()->LineTraceSingleByObjectType(H, P, X + (X - P).GetSafeNormal() * 36.f, FCollisionObjectQueryParams(ECC_WorldStatic), Q)) { continue; }
				if (!GetWorld()->LineTraceSingleByChannel(H, X + Up, Look, ECC_Visibility, Q)) { Out = X; return true; }
			}
		}
	}
	return false;
}

int32 ABSBot::Post(const TArray<FVector>& At, const ABSGameMode* Gm, uint8 Team)
{
	int32 Best = 0;
	float Top = -1.f;
	for (int32 I = 0; I < At.Num(); ++I)
	{
		float V = FMath::FRandRange(0.6f, 1.4f) * (bKeen && (Gm->bLearn || Gm->bRivals) ? Gm->Rivals.Worth(*Gm->Map, Team, At[I]) : 1.f);
		for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
		{
			const ABSCharacter* C = Cast<ABSCharacter>(It->GetPawn());
			if (*It != this && C && !C->bDead && C->Team == Team && FVector::Dist2D(It->HoldAt, At[I]) < 200.f) { V *= 0.12f; }
		}
		if (V > Top) { Top = V; Best = I; }
	}
	if (At.Num()) { HoldAt = At[Best]; }
	return Best;
}

bool ABSBot::Assist(ABSCharacter* Me, ABSGameMode* Gm, const FVector& At)
{
	const float Now = GetWorld()->GetTimeSeconds();
	if (!Can(Joins) || !Gm->Sense.IsValid() || Now < HelpT || Me->UseSince > 0.f) { return false; }
	for (TActorIterator<ABSBot> It(GetWorld()); It; ++It)
	{
		const ABSCharacter* C = Cast<ABSCharacter>(It->GetPawn());
		const ABSCharacter* F = It->Fights();
		if (*It == this || !C || C->bDead || C->Team != Me->Team || !F || F->bDead || FVector::Dist2D(C->GetActorLocation(), At) > (Job == Hold ? 1300.f : 1800.f)) { continue; }
		if (FMath::FRand() > Grade(this, Gm->Skill).Trade) { HelpT = Now + 2.5f; return false; }
		const int32 S = Gm->Sense->Flank(*Gm->Map, Gm->Map->Cell(At), Gm->Map->Cell(C->GetActorLocation()), Gm->Map->Cell(F->GetActorLocation()), 6);
		if (S < 0) { HelpT = Now + 0.6f; return false; }
		Goal = Gm->Map->Mid(S);
		Watch = F->GetActorLocation();
		WaitT = 0.f;
		HelpT = Now + 0.8f;
		HeardT = FMath::Max(HeardT, Now - 1.f); // eyes that way while he runs
		Heard = Watch;
		++Gm->Helps;
		return true;
	}
	return false;
}

bool ABSBot::Cover(ABSCharacter* Me, ABSGameMode* Gm, const ABSCharacter* From)
{
	if (!Can(Hides) || !Gm->Sense.IsValid() || !From) { return false; }
	const int32 K = Gm->Sense->Hide(*Gm->Map, Gm->Map->Cell(Me->GetActorLocation()), Gm->Map->Cell(From->GetActorLocation()), 4);
	if (K < 0 || !Gm->Sense->Path(*Gm->Map, Gm->Map->Cell(Me->GetActorLocation()), K, [](int32) { return 0.f; }, Path)) { return false; }
	CoverAt = Gm->Map->Mid(K);
	CoverT = 2.6f;
	++Gm->Covers;
	return true;
}

/** Decides where to be and where to look while nobody is in sight. */
void ABSBot::Plan(ABSCharacter* Me, ABSGameMode* Gm)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const TSharedPtr<FBSMap> M = Gm->Map;
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector At = Me->GetActorLocation();
	const FLevel L = Grade(this, Gm->Skill);
	Me->bWantUse = false;
	Watch = FVector::ZeroVector;

	if (CoverT > 0.f)
	{
		// out of his sight: reload, get his breath, sights on where the man must come round
		Goal = CoverAt;
		Watch = LastSeen;
		return;
	}
	if (!(Gs->Phase == EBSPhase::Planted && Gm->Defuser.Get() == Me) && !Me->bHasBomb && Now > TradeT && Assist(Me, Gm, At)) { return; }
	const bool bNoise = Now - HeardT < 3.f;
	if (bNoise)
	{
		Watch = Heard;
	}
	else if (Me->Team < 2 && Gm->Mode != EBSMode::Free && Now - Gm->CallT[Me->Team] < 2.5f && FVector::Dist(Gm->CallAt[Me->Team], At) < (Job == Hold ? 1300.f : 2200.f))
	{
		Watch = Gm->CallAt[Me->Team]; // a team mate has just called him out
	}
	if (Now < OrderT && !(Gs->Phase == EBSPhase::Planted && Me->Team == 1))
	{
		// somebody has asked him; after he has been there a moment he goes back to his own plan
		if (!bArrived && FVector::Dist2D(OrderAt, At) < 260.f) { bArrived = true; OrderT = FMath::Min(OrderT, Now + 6.f); }
		Goal = bArrived ? At : OrderAt;
		Watch = !Watch.IsZero() ? Watch : bArrived ? OrderLook : FVector::ZeroVector;
		return;
	}
	bWary = false;
	if (bKeen && Watch.IsZero())
	{
		// a corner that has cost them before: eyes on it as soon as it comes into view
		for (const FVector& P : Gm->Fear(Me->Team, bKeen))
		{
			const float D = FVector::Dist2D(P, At);
			FHitResult Ht;
			FCollisionQueryParams Qp(SCENE_QUERY_STAT(BSHot), true, Me);
			if (D > 350.f && D < 3200.f && ((P - At).GetSafeNormal2D() | (Goal.IsZero() ? Me->GetActorForwardVector() : (Goal - At).GetSafeNormal2D())) > -0.2f && !GetWorld()->LineTraceSingleByChannel(Ht, Me->EyePos(), P + FVector(0.f, 0.f, 55.f), ECC_Visibility, Qp))
			{
				Watch = P;
				bWary = Job != Hold;
				break;
			}
		}
	}
	if (Now < TradeT)
	{
		// not away from a bomb that is down, and not while on the wires
		const bool bTied = Gs->Phase == EBSPhase::Planted && Gs->Bomb && ((Me->Team == 0 && FVector::Dist2D(TradeAt, Gs->Bomb->GetActorLocation()) > 1800.f) || Gm->Defuser.Get() == Me);
		if (Job == Hold && Gs->Phase == EBSPhase::Live && FVector::Dist2D(TradeAt, At) > 1000.f)
		{
			// a defender lets them come: walking into three men one at a time loses the round
			Goal = At;
			Watch = TradeAt;
			return;
		}
		if (!bTied && FVector::Dist2D(TradeAt, At) > 200.f)
		{
			Goal = TradeAt;
			Watch = TradeAt;
			return;
		}
		TradeT = -99.f;
	}
	if (Job == Roam)
	{
		if (Gm->Mode == EBSMode::Kill && Me->Team == 0)
		{
			// half of them wait in their room; a noise close by brings the others
			if (bHolding && !(bNoise && FVector::Dist(Heard, At) < 900.f))
			{
				Goal = At;
				HoldT -= 0.3f;
				if (HoldT <= 0.f && !bNoise)
				{
					HoldT = FMath::FRandRange(1.5f, 4.f);
					Heard = At + FRotator(0.f, FMath::FRand() * 360.f, 0.f).Vector() * 600.f;
				}
				Watch = bNoise ? Heard : Heard;
				return;
			}
			if (bNoise)
			{
				Goal = Gm->NearestOpen(Heard);
				return;
			}
		}
		else if (bNoise && FMath::FRand() < 0.5f)
		{
			Goal = Gm->NearestOpen(Heard); // a sound can come from the top of a crate
			return;
		}
		if (Can(Roams)) { Prowl(Me, Gm); return; }
		if (Goal.IsZero() || !Path.Num() || FVector::Dist2D(Goal, At) < 150.f)
		{
			Goal = Gm->RandomSpot();
		}
		return;
	}
	const bool bPlanted = Gs->Phase == EBSPhase::Planted && Gs->Bomb;
	if (Follow(Me, Gm)) { return; }
	if (Me->Team == 0)
	{
		if (bPlanted)
		{
			// guard it
			const FVector B = Gs->Bomb->GetActorLocation();
			const int32 S = FMath::Max(0, Gs->SiteAt(B, 1200.f));
			const TArray<FBSMap::FHold>& H = M->THold[S];
			// somebody is on the wires: the nearest man goes to stop him, sooner the better he is
			bool bWires = false, bNearest = true;
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				bWires = bWires || (!It->bDead && It->Team == 1 && It->UseSince > 0.f);
				bNearest = bNearest && !(*It != Me && It->Team == 0 && !It->bDead && FVector::Dist(It->GetActorLocation(), B) < FVector::Dist(At, B));
			}
			AlarmT = bWires ? AlarmT + 0.3f : 0.f;
			// something for the man on the wires, if it can reach him from here
			if (AlarmT > 0.6f && !bNearest && TryNade(Me, B, BSGuns::HE)) { return; }
			if (AlarmT > 0.4f + L.React * 1.5f && (bNearest || AlarmT > 2.f))
			{
				Goal = B;
				Watch = B;
				return;
			}
			if (bNoise && FVector::Dist(Heard, At) < 1600.f && FMath::Frac(HeardT * 7.3f + Num * 0.37f) > L.Nerve)
			{
				Goal = Heard; // he can't sit still
				return;
			}
			if (H.Num())
			{
				const FBSMap::FHold& P = H[Place(H, 1000.f + S, Gm, 0)];
				Goal = P.At;
				if (Watch.IsZero())
				{
					Watch = FMath::Fmod(Now + Num * 3.f, 7.f) < 4.5f ? P.Look : B;
				}
			}
			return;
		}
		if (Gs->Bomb && !Me->bHasBomb)
		{
			// somebody has to fetch it: the nearest man
			const FVector B = Gs->Bomb->GetActorLocation();
			bool bMine = true;
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				bMine = bMine && !(*It != Me && It->Team == 0 && !It->bDead && !It->IsPlayerControlled() && FVector::Dist(It->GetActorLocation(), B) < FVector::Dist(At, B));
			}
			if (bMine)
			{
				Goal = B;
				return;
			}
		}
		if (Route.Num())
		{
			Goal = Route[0];
			if (FVector::Dist2D(Goal, At) < 220.f)
			{
				if (Rally(Me, Gm)) { Goal = At; Watch = Watch.IsZero() ? (Route.Num() > 1 ? Route[1] : M->Plant[MySite]) : Watch; }
				else { Route.RemoveAt(0); RallyT = 0.f; }
			}
			// smoke for the way in
			if (!bThrown && Route.Num() <= 1 && L.Nades > 0 && Crew != 2 && M->CTHold[MySite].Num())
			{
				// the rivals throw at the corner they were shot from last time
				const FVector* Spot = bKeen ? Gm->Fear(Me->Team, true).FindByPredicate([&](const FVector& P) { return Gs->SiteAt(P, 1900.f) == MySite; }) : nullptr;
				bThrown = Spot && TryNade(Me, *Spot, Rival == FBSRivals::Vex ? int32(BSGuns::Flash) : int32(BSGuns::HE));
				if (!bThrown && Can(Mind) && Num == 0 && Gm->Sense.IsValid())
				{
					// the smoke goes on the place that looks straight at the way in and has cost them most
					float Top = 0.f;
					FVector Spot2 = FVector::ZeroVector;
					for (const FBSMap::FHold& Q : M->CTHold[MySite])
					{
						const float* V = Gm->Heat[0].Find(M->Cell(Q.At));
						const float K = (V ? *V : 0.3f) * (Gm->Sense->Sees(M->Cell(Q.At), M->Cell(Route.Num() ? Route[0] : At)) ? 2.f : 1.f);
						if (K > Top) { Top = K; Spot2 = Q.At; }
					}
					bThrown = Top > 0.f && TryNade(Me, Spot2, BSGuns::Smoke);
				}
				bThrown = bThrown || TryNade(Me, M->CTHold[MySite][Num % M->CTHold[MySite].Num()].At, Num == 0 ? int32(BSGuns::Smoke) : Num == 1 ? int32(BSGuns::HE) : int32(BSGuns::Flash));
			}
			else if (bNoise && FMath::FRand() < 0.15f) { TryNade(Me, Heard, FMath::FRand() < 0.5f ? int32(BSGuns::HE) : int32(BSGuns::Flash)); }
			return;
		}
		if (Me->bHasBomb)
		{
			Goal = M->Plant[MySite];
			if (FVector::Dist2D(Goal, At) < 120.f && Gs->SiteAt(At) >= 0)
			{
				Me->bWantUse = true;
			}
			return;
		}
		const TArray<FBSMap::FHold>& H = M->THold[MySite];
		if (H.Num())
		{
			const FBSMap::FHold& P = H[Place(H, 2000.f + MySite, Gm, 0)];
			Goal = P.At;
			Watch = Watch.IsZero() ? P.Look : Watch;
		}
		return;
	}
	if (bPlanted)
	{
		const FVector B = Gs->Bomb->GetActorLocation();
		ABSCharacter* D = Gm->Defuser.Get();
		if (!D || D->bDead || (D->IsPlayerControlled() && D->UseSince <= 0.f) || (D != Me && !D->IsPlayerControlled() && FVector::Dist(D->GetActorLocation(), B) > FVector::Dist(At, B) + 800.f && D->UseSince <= 0.f))
		{
			Gm->Defuser = Me;
			D = Me;
		}
		// a flash onto the site before they go in
		if (!bThrown && FVector::Dist2D(B, At) > 700.f && Gs->EndsAt - Gs->Clock() > 9.f) { bThrown = TryNade(Me, B, FMath::FRand() < 0.6f ? int32(BSGuns::Flash) : int32(BSGuns::HE)); if (bThrown) { return; } }
		if (D == Me)
		{
			// with time to spare he waits a moment for the others, rather than walking in alone
			bool bAlone = false;
			for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
			{
				bAlone = bAlone || (*It != Me && !It->bDead && It->Team == 1 && !It->IsPlayerControlled() && FVector::Dist2D(It->GetActorLocation(), B) > 1900.f);
			}
			if (bAlone && Gm->Skill > 0.7f && Gs->EndsAt - Gs->Clock() > 26.f && FVector::Dist2D(B, At) < 1700.f && FVector::Dist2D(B, At) > 600.f)
			{
				Goal = At;
				Watch = Watch.IsZero() ? B : Watch;
				return;
			}
			Goal = B;
			if (FVector::Dist2D(B, At) < 130.f)
			{
				Me->bWantUse = true;
				Goal = At;
			}
			return;
		}
		const int32 S = FMath::Max(0, Gs->SiteAt(B, 1200.f));
		const TArray<FBSMap::FHold>& H = M->CTHold[S];
		Goal = H.Num() ? H[(Num + Gm->Way) % H.Num()].At : B;
		Watch = Watch.IsZero() ? (H.Num() ? H[(Num + Gm->Way) % H.Num()].Look : B) : Watch;
		return;
	}
	// a call from a team mate: go and help, one man stays
	if (Now - Gm->CallT[1] < 5.f && ChaseT < Now - 6.f && M->Sites.Num() > 1)
	{
		const int32 S = Gs->SiteAt(Gm->CallAt[1], 1900.f);
		ChaseT = Now;
		if (S >= 0 && S != MySite && FMath::FRand() < (MySite == 2 ? 0.95f : 0.35f + 0.4f * L.Nerve))
		{
			MySite = S;
			PushAt = FVector::ZeroVector;
			bSneak = false;
		}
	}
	if (Can(Mind) && Gs->Phase == EBSPhase::Live && L.Nades > 0)
	{
		// smoke on the way in means they are about to come through it: something into it, once
		for (TActorIterator<ABSSmoke> It(GetWorld()); It; ++It)
		{
			if (It->GetGameTimeSinceCreation() > 5.f || Smoked.Get() == *It || FVector::Dist2D(It->GetActorLocation(), At) > 2300.f) { continue; }
			Smoked = *It;
			if (FMath::FRand() < Gm->Wits() * 0.6f && (TryNade(Me, It->GetActorLocation(), BSGuns::HE) || TryNade(Me, It->GetActorLocation(), BSGuns::Flash))) { ++Gm->Answers; return; }
		}
		// they come at much the same time every round: a smoke or an explosive in the way just before
		const float Due = bKeen && Num < 2 && !bThrown && (Gm->bLearn || Gm->bRivals) ? Gm->Rivals.Arrive(*M) : 0.f, In = Gs->Clock() - Gm->LiveAt;
		if (Due > 0.f && Due < 45.f && In > Due - 6.f && In < Due + 2.f && HoldI >= 0 && M->CTHold[MySite].IsValidIndex(HoldI))
		{
			const FVector In_ = M->CTHold[MySite][HoldI].Look;
			bThrown = TryNade(Me, In_, Num == 0 ? int32(BSGuns::Smoke) : int32(BSGuns::HE)) || TryNade(Me, In_, BSGuns::Flash);
			if (bThrown) { ++Gm->Answers; return; }
		}
	}
	// grenades at a noise that comes no closer
	if (bNoise && FMath::FRand() < 0.12f && TryNade(Me, Heard, FMath::FRand() < 0.55f ? int32(BSGuns::HE) : int32(BSGuns::Flash))) { return; }
	if (Gs->Phase == EBSPhase::Live && M->Sites.Num() && Venture(Me, Gm, At)) { return; }
	const TArray<FBSMap::FHold>& H = M->CTHold[MySite];
	if (!H.Num())
	{
		Goal = Goal.IsZero() ? Gm->RandomSpot() : Goal;
		return;
	}
	const FBSMap::FHold& P = H[Place(H, MySite * 100.f + int32(PeekT / 14.f), Gm, 1)];
	Goal = P.At;
	PeekT += 0.3f;
	// in place he keeps his sights on the way in; only a noise close by, or bad nerves, turn him round
	const bool bSteady = FVector::Dist2D(P.At, At) < 200.f && FVector::Dist(Watch, At) > 800.f && Now > TradeT && FMath::Frac(HeardT * 7.3f + Num * 0.37f) < L.Nerve;
	Watch = Watch.IsZero() || bSteady ? P.Look : Watch;
}

int32 ABSBot::Place(const TArray<FBSMap::FHold>& H, float Key, const ABSGameMode* Gm, uint8 Team)
{
	if (!Can(Mind)) { return (Num + Gm->Way + (Key < 1000.f ? int32(Key) % 100 : 0)) % H.Num(); }
	if (Key != HoldPick || !H.IsValidIndex(HoldI))
	{
		TArray<FVector> At;
		for (const FBSMap::FHold& Q : H) { At.Add(Q.At); }
		HoldPick = Key;
		HoldI = Post(At, Gm, Team);
	}
	return HoldI;
}

/** Starts to work a corner, if there is one and he is good enough to think of it. */
void ABSBot::Work(ABSCharacter* Me, ABSGameMode* Gm, const FVector& At)
{
	const float Now = GetWorld()->GetTimeSeconds();
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (JigT > 0.f || Now < NextJig || Me->UseSince > 0.f || Me->Def().Slot > 2 || (Gs->Phase == EBSPhase::Planted && (Me->Team == 1 ? Gs->EndsAt - Gs->Clock() < 16.f : false))) { return; }
	NextJig = Now + FMath::FRandRange(3.f, 6.f);
	const float D = FVector::Dist2D(At, Me->GetActorLocation());
	FVector Out;
	if (D < 350.f || D > 4200.f || FMath::FRand() > Grade(this, Gm->Skill).Peek || !Corner(Me, Gm, At, Out)) { return; }
	JigIn = Me->GetActorLocation();
	JigOut = Out;
	JigLook = At + FVector(0.f, 0.f, 55.f);
	JigN = FMath::RandRange(2, 4);
	JigK = FMath::FRandRange(0.05f, 0.3f);
	bJigOut = false;
	// sometimes something goes round the corner first, underhand, and he follows it
	if (D < 2600.f && FMath::FRand() < 0.5f && PopNade(Me, Gm, At, Out)) { return; }
	JigT = 5.f;
	++Gm->Jiggles;
}

void ABSBot::Tick(float Dt)
{
	Super::Tick(Dt);
	ABSCharacter* Me = Cast<ABSCharacter>(GetPawn());
	ABSGameMode* Gm = GetWorld()->GetAuthGameMode<ABSGameMode>();
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	if (!Me || Me->bDead || !Gm || !Gs)
	{
		Path.Reset();
		return;
	}
	const FLevel L = Grade(this, Gm->Skill);
	const float Now = GetWorld()->GetTimeSeconds();
	BlindT = FMath::Max(0.f, BlindT - Dt);
	WaitT = Gs->Phase == EBSPhase::Freeze ? WaitT : FMath::Max(0.f, WaitT - Dt);
	if (Gs->Phase == EBSPhase::Freeze || Gs->Phase == EBSPhase::Done)
	{
		Me->WantFire(false);
		return;
	}

	ThinkT -= Dt;
	if (ThinkT <= 0.f)
	{
		ThinkT = FMath::FRandRange(0.09f, 0.15f);
		ABSCharacter* See = BlindT > 0.f ? nullptr : Look();
		if (See && See != Foe.Get())
		{
			// a man already standing still with his sights on the way in is quicker than the one who walks into them
			const FVector Dir = (See->GetActorLocation() - Me->GetActorLocation()).GetSafeNormal();
			const bool bReady = Me->GetVelocity().Size2D() < 60.f && (GetControlRotation().Vector() | Dir) > 0.8f;
			SeenT = bReady ? L.React * (Me->Team == 1 ? 0.6f : 0.34f) : 0.f;
			const float Round = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(GetControlRotation().Vector() | Dir), -1.f, 1.f)));
			if (Can(Aims))
			{
				// nobody shoots sooner than an eye and a finger allow; the man he has only just lost is no surprise
				const bool bAgain = Lost.Get() == See && Now - LatelyT < 2.5f;
				SeenT = FMath::Min(FMath::Max(SeenT, bAgain ? L.React * 0.4f : 0.f), FMath::Max(0.f, L.React - 0.13f));
			}
			// caught off guard, now and then: late, and the first shots go wide
			const bool bWhiff = !bReady && FMath::FRand() < L.Whiff;
			Slow = bWhiff ? FMath::FRandRange(1.3f, 1.8f) : FMath::FRandRange(0.85f, 1.2f);
			const float A = FMath::FRand() * 2.f * PI;
			// the further the sights have to come round, the wider the first try
			Err = FVector2D(FMath::Cos(A), FMath::Sin(A) * 0.6f) * L.Err * FMath::FRandRange(0.6f, 1.2f) * (Can(Aims) ? FMath::Clamp(0.4f + Round / 45.f, 0.4f, 1.5f) : 1.f) * (bReady ? (Me->Team == 1 ? 0.32f : 0.45f) : bWhiff ? 1.7f : 1.f);
			bHeadShot = FMath::FRand() < L.Head;
			bCrouchy = FMath::FRand() < L.Crouch;
			BurstT = RestT = 0.f;
			Gm->Call(Me->Team, See->GetActorLocation());
		}
		if (See)
		{
			Foe = See;
			LostT = 0.f;
			LastSeen = See->GetActorLocation();
		}
		else if (Foe.IsValid())
		{
			LostT += 0.12f;
			if (LostT > 0.5f || Foe->bDead)
			{
				if (!Foe->bDead)
				{
					Hear(LastSeen);
				}
				const bool bAlive = !Foe->bDead;
				Lost = Foe.Get();
				LatelyT = Now;
				if (!bAlive && Can(Aims) && Job == Hold && Script.Num() == 0 && FMath::FRand() < 0.45f) { HoldPick = -1.f; } // they know now where he stands
				Foe.Reset();
				if (bAlive && CoverT <= 0.f) { Work(Me, Gm, LastSeen); }
			}
		}
	}

	if (!Foe.IsValid() && NadeKind < 0 && Now - HeardT < 1.2f && JigT <= 0.f && FVector::Dist2D(Heard, Me->GetActorLocation()) < 2600.f) { Work(Me, Gm, Heard); }
	JigT -= Dt;
	FRotator Want = GetControlRotation();
	FVector Go = FVector::ZeroVector;
	float Turn = 6.f, Pace = 1.f;
	bool bShoot = false, bDuck = false;
	Me->BotSpread = L.Spread;
	// the gun climbs for them as it does for people; how much of it they hold down is a matter of skill
	Me->BotClimb = !Can(Hand) ? 0.25f : FMath::Clamp(Gm->Skill < 1.f ? FMath::Lerp(0.62f, 0.28f, Gm->Skill) : FMath::Lerp(0.28f, 0.08f, Gm->Skill - 1.f), 0.05f, 0.62f);
	CoverT -= Dt;
	if (NadeKind >= 0 && !Foe.IsValid())
	{
		// throwing: aim up along the arc, let go, take the rifle again
		NadeT += Dt;
		Want = FRotator(NadePitch, (NadeAt - Me->GetActorLocation()).Rotation().Yaw, 0.f);
		SetControlRotation(FMath::RInterpTo(GetControlRotation(), Want, Dt, 12.f));
		Me->FaceRotation(GetControlRotation(), Dt);
		const bool bLet = NadeT > 0.7f && NadeT < 0.85f;
		if (bSoftNade) { if (bLet) { Me->StartThrow(true); } } else { Me->WantFire(bLet); }
		if (NadeT > 1.35f)
		{
			// his own flash is still in the air: he looks away until it has gone off
			if (bPop) { PopT = NadeKind == BSGuns::Flash ? 1.25f : 1.35f; }
			NadeKind = -1;
			Me->EquipSlot(1);
		}
		return;
	}
	if (NadeKind >= 0)
	{
		NadeKind = -1;
		Me->EquipSlot(1);
	}
	if (PopT > 0.f)
	{
		PopT -= Dt;
		if (Foe.IsValid()) { PopT = -1.f; }
		else if (PopT > 0.f)
		{
			SetControlRotation(FMath::RInterpTo(GetControlRotation(), FRotator(0.f, (JigIn - JigLook).Rotation().Yaw, 0.f), Dt, 9.f));
			Me->FaceRotation(GetControlRotation(), Dt);
			Me->WantFire(false);
			return;
		}
		else { JigT = 5.f; JigK = 0.02f; ++Gm->Jiggles; }
	}
	if (Foe.IsValid() && !Foe->bDead)
	{
		SeenT += Dt;
		Err = FMath::Vector2DInterpTo(Err, FVector2D::ZeroVector, Dt, L.Settle);
		// the eye is a little behind a man who moves
		const FVector Mark = Foe->EyePos() - FVector(0.f, 0.f, bHeadShot ? 2.f : 38.f) - Foe->GetVelocity() * (!Can(Hand) ? 0.f : FMath::Max(0.008f, 0.09f - 0.042f * Gm->Skill));
		const FVector To = Mark - Me->EyePos();
		const float Dist = To.Size() / 100.f;
		Want = To.Rotation() + FRotator(Err.Y + FMath::Sin(Now * 1.9f + Num) * L.Spread * 0.35f, Err.X + FMath::Sin(Now * 1.3f + Num * 2.f) * L.Spread * 0.5f, 0.f);
		Turn = L.Turn;
		const float Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(GetControlRotation().Vector() | To.GetSafeNormal()), -1.f, 1.f)));
		const bool bAim = Can(Aims), bLongGun = Me->Def().bSniper;
		// his sights have to be on the man, not near him
		const float Need = !bAim ? 0.9f + FMath::RadiansToDegrees(FMath::Atan(0.3f / FMath::Max(Dist, 1.f))) : (bLongGun ? 0.12f : 0.3f / (0.6f + Gm->Skill) + (BurstT > 0.f && Me->Shot > 1.f ? 0.8f : 0.f)) + FMath::RadiansToDegrees(FMath::Atan((bHeadShot && !bLongGun ? 0.15f : 0.22f) / FMath::Max(Dist, 1.f)));
		// long bursts close by, taps far away
		if (RestT > 0.f)
		{
			// far away he waits until the gun has come down again
			RestT = Can(Hand) && Gm->Skill > 0.7f && Dist > 16.f && Me->Shot > 2.f ? FMath::Max(RestT - Dt, 0.01f) : RestT - Dt;
			if (RestT <= 0.f)
			{
				BurstT = bAim ? (Dist < 12.f ? FMath::FRandRange(0.9f, 1.6f) : Dist < 25.f ? FMath::FRandRange(0.35f, 0.7f) : FMath::FRandRange(0.12f, 0.32f)) : Dist < 10.f ? FMath::FRandRange(0.8f, 1.4f) : Dist < 25.f ? FMath::FRandRange(0.28f, 0.6f) : FMath::FRandRange(0.05f, 0.25f);
			}
		}
		else if (BurstT > 0.f)
		{
			BurstT -= Dt;
			if (BurstT <= 0.f)
			{
				RestT = bAim ? (Dist < 12.f ? FMath::FRandRange(0.06f, 0.16f) : Dist < 25.f ? FMath::FRandRange(0.14f, 0.28f) : FMath::FRandRange(0.2f, 0.36f)) : Dist < 10.f ? FMath::FRandRange(0.1f, 0.25f) : FMath::FRandRange(0.25f, 0.55f);
			}
		}
		else
		{
			BurstT = 0.4f;
		}
		bShoot = SeenT > L.React * Slow && BurstT > 0.f && Off < Need && LostT < 0.3f;
		if (bAim && bLongGun && Me->ShotCount != Fired)
		{
			// one shot, and out of sight while the bolt goes round
			if (Fired >= 0 && Dist > 9.f && CoverT < -1.f && Me->UseSince <= 0.f && FMath::FRand() < L.Nerve * 0.75f) { Cover(Me, Gm, Foe.Get()); if (CoverT > 0.f) { CoverT = 1.3f; } }
			Fired = Me->ShotCount;
		}
		StrafeT -= Dt;
		if (StrafeT <= 0.f)
		{
			StrafeT = FMath::FRandRange(0.25f, 0.7f);
			Strafe = float(FMath::RandRange(-1, 1));
		}
		const bool bStop = Me->Def().bSniper || (Dist > 8.f && L.Still >= FMath::Frac(Num * 0.37f + 0.3f) && SeenT > L.React * 0.6f && BurstT > 0.f);
		Go = bStop ? FVector::ZeroVector : Me->GetActorRightVector() * Strafe;
		if (Brain && Gm->Skill > 0.6f)
		{
			// a tap the other way to stand still at once; and no shot at a distance before he does
			const FVector V = Me->GetVelocity() * FVector(1.f, 1.f, 0.f);
			if (Can(Hand) && bStop && V.Size() > 110.f) { Go = -V.GetSafeNormal(); }
			bShoot = bShoot && (!Can(Hand) || Dist < 14.f || V.Size() < 190.f);
			// an empty gun or a losing fight: out of his sight, if there is somewhere close
			const bool bEmpty = Me->ReloadLeft > 0.f || (Me->GetMag() == 0 && Dist > 9.f), bLosing = Me->Health < 45.f && Me->Tag > 0.6f && Foe->Health > Me->Health;
			const bool bTied = Me->UseSince > 0.f || (Gs->Phase == EBSPhase::Planted && Me->Team == 1 && Gs->EndsAt - Gs->Clock() < 14.f);
			if ((bEmpty || bLosing) && !bTied && CoverT < -2.f)
			{
				CoverT = -0.5f; // asked and answered for a moment
				if (FMath::FRand() < (bEmpty ? L.Nerve : L.Nerve * 0.6f)) { Cover(Me, Gm, Foe.Get()); }
			}
			if (CoverT > 0.f)
			{
				while (Path.Num() && FVector::Dist2D(Path[0], Me->GetActorLocation()) < 70.f) { Path.RemoveAt(0); }
				Go = Path.Num() ? (Path[0] - Me->GetActorLocation()).GetSafeNormal2D() : FVector::ZeroVector;
				JigT = -1.f;
				if (Me->GetMag() == 0) { Me->StartReload(); }
			}
		}
		if (JigT > 0.f && CoverT <= 0.f)
		{
			// he shoots from the edge and goes back behind it between bursts, or when he has been hit
			JigT = FMath::Max(JigT, 1.f);
			const FVector Back = (JigIn - Me->GetActorLocation()) * FVector(1.f, 1.f, 0.f);
			Go = RestT > 0.f || Me->Tag > 0.55f ? (Back.Size() > 14.f ? Back.GetSafeNormal() : FVector::ZeroVector) : Go * 0.4f;
			JigLook = Foe->EyePos();
		}
		bDuck = bCrouchy && bShoot && Dist > 12.f;
		Me->bWantUse = Me->UseSince > 0.f && Gs->Phase == EBSPhase::Planted && Gs->EndsAt - Gs->Clock() < 6.f; // too late to stop now
		if (Me->GetMag() == 0 && Me->Def().Slot == 1 && Dist < 18.f && CoverT <= 0.f)
		{
			Me->EquipSlot(2);
		}
	}
	else if (JigT > 0.f && Me->UseSince <= 0.f)
	{
		// a shoulder out and back, two or three times, the sights on where he must be; then he makes up his mind
		JigK -= Dt;
		const FVector To = ((bJigOut ? JigOut : JigIn) - Me->GetActorLocation()) * FVector(1.f, 1.f, 0.f);
		if (JigK <= 0.f || (To.Size() < 16.f && JigK < 0.16f))
		{
			bJigOut = !bJigOut;
			JigK = bJigOut ? FMath::FRandRange(0.26f, 0.42f) : FMath::FRandRange(0.3f, 0.75f);
			if (!bJigOut && --JigN <= 0) { JigT = -1.f; ++Gm->Clears; NextPlan = 0.f; }
		}
		Go = To.Size() > 10.f ? To.GetSafeNormal() : FVector::ZeroVector;
		Want = (JigLook - Me->EyePos()).Rotation();
		Turn = FMath::Max(L.Turn, 9.f);
		StuckT = 0.f;
		if (Me->GetMag() < Me->Def().Mag * 0.35f && !bJigOut) { Me->StartReload(); JigT = -1.f; }
	}
	else
	{
		NextPlan -= Dt;
		if (NextPlan <= 0.f)
		{
			NextPlan = 0.3f;
			Plan(Me, Gm);
		}
		bool bThere = true;
		if (!Goal.IsZero() && WaitT <= 0.f && Me->UseSince <= 0.f)
		{
			bThere = GoTo(Me, Gm, Goal);
		}
		if (!bThere && Path.Num())
		{
			const FVector To = Path[0] - Me->GetActorLocation();
			if (To.Size2D() < 75.f)
			{
				Path.RemoveAt(0);
			}
			Go = To.GetSafeNormal2D();
			const FVector Ahead = Path.IsValidIndex(4) ? Path[4] : Path.Num() ? Path.Last() : Me->GetActorLocation() + Go * 100.f;
			Want = FRotator(0.f, (Ahead - Me->GetActorLocation()).Rotation().Yaw, 0.f);
			// near the end of the way they look where trouble would come from
			if (!Watch.IsZero() && (bWary || Path.Num() < 5 || Now - HeardT < 2.f))
			{
				Want = FRotator(0.f, (Watch - Me->GetActorLocation()).Rotation().Yaw, 0.f);
			}
			else if (Can(Eyes) && Gm->Sense.IsValid() && Gm->Skill > 0.45f && Path.Num())
			{
				// sights on the next angle before he comes to it, not on the wall ahead
				PeepT -= Dt;
				if (PeepT <= 0.f)
				{
					PeepT = 0.2f;
					const FVector Was = Peep;
					if (!Gm->Sense->Angle(*Gm->Map, Gm->Map->Cell(Me->GetActorLocation()), Gm->Map->Cell(Path[FMath::Min(2, Path.Num() - 1)]), Go, Gm->Heat[Me->Team & 1], Peep)) { Peep = FVector::ZeroVector; }
					Gm->Angles += !Peep.IsZero() && FVector::Dist2D(Peep, Was) > 300.f ? 1 : 0;
				}
				// only what lies ahead of him: a man who looks away from where he runs is seen first
				if (!Peep.IsZero() && ((Peep - Me->GetActorLocation()).GetSafeNormal2D() | Go) > 0.5f)
				{
					Want = FRotator(0.f, (Peep - Me->GetActorLocation()).Rotation().Yaw, 0.f);
					Turn = 7.f + 2.f * Gm->Skill;
				}
			}
			Pace = Now - HeardT < 2.5f && FVector::Dist(Heard, Me->GetActorLocation()) < 1500.f ? 0.55f : bSneak && (Job == Lurk ? Gs->Phase == EBSPhase::Live && Gs->EndsAt - Gs->Clock() > 40.f : !PushAt.IsZero()) ? 0.5f : 1.f;
			FVector Aim;
			if (Gs->Built && Gm->Map->bScars && Gs->Built->Barred(Me->GetActorLocation(), Me->GetActorLocation() + Go * 330.f, Aim))
			{
				// boards in the way: stand back and shoot them down
				Want = (Aim - Me->EyePos()).Rotation();
				const float Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(GetControlRotation().Vector() | Want.Vector()), -1.f, 1.f)));
				Go = FVector::Dist2D(Aim, Me->GetActorLocation()) < 210.f ? -Go : FVector::ZeroVector;
				bShoot = Off < 7.f;
				StuckT = 0.f;
			}
			// somebody coming the other way: each keeps to his right, so they pass
			for (TActorIterator<ABSCharacter> It(GetWorld()); It && !Go.IsNearlyZero(); ++It)
			{
				const FVector Gap = (It->GetActorLocation() - Me->GetActorLocation()) * FVector(1.f, 1.f, 0.f);
				if (*It != Me && !It->bDead && Gap.Size() < 105.f && (Gap.GetSafeNormal() | Go) > 0.35f)
				{
					Go = (Go * 0.45f + FVector(-Go.Y, Go.X, 0.f) * Side).GetSafeNormal();
					break;
				}
			}
			StuckT = Me->GetVelocity().Size2D() < 60.f ? StuckT + Dt : 0.f;
			if (StuckT > 0.8f)
			{
				StuckT = 0.f;
				Path.Reset();
				Me->PressJump();
				// there may be a crate on his right: try the other side next, and after a few goes stay where he is for a while
				Side = -Side;
				if (++Stuck >= 4) { Stuck = 0; WaitT = 4.f; }
				Goal = Job == Roam ? FVector::ZeroVector : Goal;
			}
		}
		else if (!Watch.IsZero())
		{
			// holding: eyes on the way in, with small looks to the side
			Want = FRotator(0.f, (Watch - Me->GetActorLocation()).Rotation().Yaw + FMath::Sin(Now * 0.6f + Num) * 9.f, 0.f);
			bDuck = Job != Roam && Num % 3 == 1;
		}
		if (Me->Def().Slot != 1 && Me->ReloadLeft <= 0.f)
		{
			Me->EquipSlot(1);
		}
		else if (Me->GetMag() < Me->Def().Mag * (Can(Aims) && Now - HeardT < 3.f ? 0.25f : 0.6f)) // not with somebody round the corner
		{
			Me->StartReload();
		}
	}
	if (BlindT > 0.f)
	{
		Want = GetControlRotation() + FRotator(0.f, FMath::Sin(Now * 3.f) * 20.f, 0.f);
		Go = -Me->GetActorForwardVector();
		bShoot = false;
	}
	SetControlRotation(FMath::RInterpTo(GetControlRotation(), Want, Dt, Turn));
	Me->FaceRotation(GetControlRotation(), Dt);
	if (Me->UseSince <= 0.f)
	{
		Me->AddMovementInput(Go, Pace);
	}
	// once down he stays down between two bursts: up and down with every one of them looks like a twitch
	DuckT = bDuck ? 0.55f : DuckT - Dt;
	DuckT > 0.f ? Me->Crouch() : Me->UnCrouch();
	Me->WantFire(bShoot && Me->UseSince <= 0.f);
	if (Me->Def().bSniper) { Me->Scope = Me->ReloadLeft <= 0.f && ((Foe.IsValid() && !Foe->bDead && FVector::Dist(Foe->GetActorLocation(), Me->GetActorLocation()) > 700.f) || (Can(Aims) && !Foe.IsValid() && !Path.Num() && !Watch.IsZero() && Me->GetVelocity().Size2D() < 30.f && FVector::Dist2D(Watch, Me->GetActorLocation()) > 800.f)) ? 1 : 0; }
	if (Me->Def().Slot < 3)
	{
		Me->Reserves[Me->Held] = 90;
	}
}
