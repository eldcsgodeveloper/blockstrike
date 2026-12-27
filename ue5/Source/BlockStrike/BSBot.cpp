#include "BSGame.h"
#include "BSCharacter.h"
#include "BSNade.h"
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
	const FLevel Levels[3] = { { 0.7f, 5.f, 8.f, 1.3f, 0.12f, 1.5f, 0.2f, 0.f, 0, 0.4f, 0.3f, 0.35f, 0.15f }, { 0.38f, 9.f, 5.f, 2.4f, 0.32f, 0.95f, 0.6f, 0.2f, 1, 0.2f, 0.7f, 0.7f, 0.6f }, { 0.2f, 15.f, 2.8f, 4.4f, 0.55f, 0.6f, 1.f, 0.5f, 2, 0.08f, 0.95f, 0.92f, 0.92f } };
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
	TradeT = -99.f;
	Slow = 1.f;
	AlarmT = 0.f;
	bThrown = bHolding = bCrouchy = false;
	bHeadShot = Gm && FMath::FRand() < Blend(Gm->Skill).Head;
	bKeen = Gm && (Rival >= 0 || FMath::FRand() < Gm->Wits());
	JigT = -1.f;
	NextJig = 0.f;
	Job = Roam;
	if (!Gm || !S || !Gm->Map.IsValid() || Gm->Mode != EBSMode::Bomb || !Gm->Map->Sites.Num())
	{
		bHolding = Gm && S && S->Team == 0 && Gm->Mode == EBSMode::Kill && Number % 2 == 0;
		return;
	}
	if (S->Team == 0)
	{
		// the group takes one way in; now and then one man takes the other
		MySite = Gm->Site;
		Job = Number == 2 && Gm->Way % 3 == 0 ? Lurk : Attack;
		const TArray<TArray<FVector>>& R = Gm->Map->Routes[MySite];
		if (R.Num())
		{
			Route = R[(Gm->Way + (Job == Lurk ? 1 : 0)) % R.Num()];
		}
		if (Rival == FBSRivals::Tallow && R.Num() > 1)
		{
			// he comes late and from the other side
			Job = Lurk;
			Route = R[(Gm->Way + 1) % R.Num()];
		}
		else if (Rival == FBSRivals::Vex) { Job = Attack; Number = 0; Route = R.Num() ? R[Gm->Way % R.Num()] : Route; }
		WaitT = Job == Lurk ? FMath::FRandRange(4.f, 9.f) : Number * 0.5f;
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
	}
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
	if (Gm && !Foe.IsValid() && FMath::FRand() < Blend(Gm->Skill).Trade)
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
	for (TActorIterator<ABSCharacter> It(GetWorld()); It; ++It)
	{
		if (It->bDead || !Me->IsEnemy(*It))
		{
			continue;
		}
		const FVector To = It->EyePos() - Eye;
		const float Dist = To.Size();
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
		Gm->FindPath(Me->GetActorLocation(), To, Path);
		if (Gm->Map->bScars)
		{
			// boards in the way: go round, unless that is twenty metres further
			TArray<FVector> Round;
			if (Gm->FindPath(Me->GetActorLocation(), To, Round, false) && Round.Num() <= Path.Num() + 10) { Path = Round; }
		}
	}
	return !Path.Num();
}

bool ABSBot::TryNade(ABSCharacter* Me, const FVector& To, int32 Kind)
{
	const float D = FVector::Dist2D(Me->GetActorLocation(), To);
	if (Me->Nades[Kind - BSGuns::HE] <= 0 || D < 700.f || D > 2300.f || NadeKind >= 0 || Foe.IsValid())
	{
		return false;
	}
	// it has to leave the hand without hitting a wall two metres away
	const FVector Up = (To - Me->GetActorLocation()).GetSafeNormal2D() + FVector(0.f, 0.f, 0.6f);
	FHitResult H;
	if (GetWorld()->LineTraceSingleByChannel(H, Me->EyePos(), Me->EyePos() + Up * 350.f, ECC_Visibility))
	{
		return false;
	}
	NadeKind = Kind;
	NadeAt = To;
	NadeT = 0.f;
	Me->Equip(Kind);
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

/** Decides where to be and where to look while nobody is in sight. */
void ABSBot::Plan(ABSCharacter* Me, ABSGameMode* Gm)
{
	const ABSGameState* Gs = GetWorld()->GetGameState<ABSGameState>();
	const TSharedPtr<FBSMap> M = Gm->Map;
	const float Now = GetWorld()->GetTimeSeconds();
	const FVector At = Me->GetActorLocation();
	const FLevel L = Blend(Gm->Skill);
	Me->bWantUse = false;
	Watch = FVector::ZeroVector;

	const bool bNoise = Now - HeardT < 3.f;
	if (bNoise)
	{
		Watch = Heard;
	}
	else if (Me->Team < 2 && Gm->Mode != EBSMode::Free && Now - Gm->CallT[Me->Team] < 2.5f && FVector::Dist(Gm->CallAt[Me->Team], At) < (Job == Hold ? 1300.f : 2200.f))
	{
		Watch = Gm->CallAt[Me->Team]; // a team mate has just called him out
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
		if (Goal.IsZero() || !Path.Num() || FVector::Dist2D(Goal, At) < 150.f)
		{
			Goal = Gm->RandomSpot();
		}
		return;
	}
	const bool bPlanted = Gs->Phase == EBSPhase::Planted && Gs->Bomb;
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
				const FBSMap::FHold& P = H[(Num + Gm->Way) % H.Num()];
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
				Route.RemoveAt(0);
			}
			// smoke for the way in
			if (!bThrown && Route.Num() <= 1 && L.Nades > 0 && Num != 1 && M->CTHold[MySite].Num())
			{
				// the rivals throw at the corner they were shot from last time
				const FVector* Spot = bKeen ? Gm->Fear(Me->Team, true).FindByPredicate([&](const FVector& P) { return Gs->SiteAt(P, 1900.f) == MySite; }) : nullptr;
				bThrown = Spot && TryNade(Me, *Spot, Rival == FBSRivals::Vex ? int32(BSGuns::Flash) : int32(BSGuns::HE));
				bThrown = bThrown || TryNade(Me, M->CTHold[MySite][Num % M->CTHold[MySite].Num()].At, Num == 0 ? int32(BSGuns::Smoke) : int32(BSGuns::Flash));
			}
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
			const FBSMap::FHold& P = H[(Num + Gm->Way) % H.Num()];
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
		}
	}
	const TArray<FBSMap::FHold>& H = M->CTHold[MySite];
	if (!H.Num())
	{
		Goal = Goal.IsZero() ? Gm->RandomSpot() : Goal;
		return;
	}
	const FBSMap::FHold& P = H[(Num + Gm->Way + int32(PeekT / 14.f)) % H.Num()];
	Goal = P.At;
	PeekT += 0.3f;
	// in place he keeps his sights on the way in; only a noise close by, or bad nerves, turn him round
	const bool bSteady = FVector::Dist2D(P.At, At) < 200.f && FVector::Dist(Watch, At) > 800.f && Now > TradeT && FMath::Frac(HeardT * 7.3f + Num * 0.37f) < L.Nerve;
	Watch = Watch.IsZero() || bSteady ? P.Look : Watch;
	// high explosive at a noise that comes no closer
	if (bNoise && !bThrown && L.Nades > 1 && FMath::FRand() < 0.12f)
	{
		bThrown = TryNade(Me, Heard, BSGuns::HE);
	}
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
	if (D < 350.f || D > 4200.f || FMath::FRand() > Blend(Gm->Skill).Peek || !Corner(Me, Gm, At, Out)) { return; }
	JigIn = Me->GetActorLocation();
	JigOut = Out;
	JigLook = At + FVector(0.f, 0.f, 55.f);
	JigN = FMath::RandRange(2, 4);
	JigT = 5.f;
	JigK = FMath::FRandRange(0.05f, 0.3f);
	bJigOut = false;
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
	const FLevel L = Blend(Gm->Skill);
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
			// caught off guard, now and then: late, and the first shots go wide
			const bool bWhiff = !bReady && FMath::FRand() < L.Whiff;
			Slow = bWhiff ? FMath::FRandRange(1.3f, 1.8f) : FMath::FRandRange(0.85f, 1.2f);
			const float A = FMath::FRand() * 2.f * PI;
			Err = FVector2D(FMath::Cos(A), FMath::Sin(A) * 0.6f) * L.Err * FMath::FRandRange(0.6f, 1.2f) * (bReady ? (Me->Team == 1 ? 0.32f : 0.45f) : bWhiff ? 1.7f : 1.f);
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
				Foe.Reset();
				if (bAlive) { Work(Me, Gm, LastSeen); }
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
	if (NadeKind >= 0 && !Foe.IsValid())
	{
		// throwing: aim up along the arc, let go, take the rifle again
		NadeT += Dt;
		const float V = NadeKind == BSGuns::Smoke ? 2000.f : NadeKind == BSGuns::HE ? 1850.f : 1700.f, D = FVector::Dist2D(NadeAt, Me->GetActorLocation());
		const float Pitch = FMath::RadiansToDegrees(0.5f * FMath::Asin(FMath::Clamp(1500.f * D / (V * V), 0.f, 1.f)));
		Want = FRotator(Pitch - 2.f, (NadeAt - Me->GetActorLocation()).Rotation().Yaw, 0.f);
		SetControlRotation(FMath::RInterpTo(GetControlRotation(), Want, Dt, 10.f));
		Me->FaceRotation(GetControlRotation(), Dt);
		Me->WantFire(NadeT > 0.7f && NadeT < 0.85f);
		if (NadeT > 1.5f)
		{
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
	if (Foe.IsValid() && !Foe->bDead)
	{
		SeenT += Dt;
		Err = FMath::Vector2DInterpTo(Err, FVector2D::ZeroVector, Dt, L.Settle);
		const FVector Mark = Foe->EyePos() - FVector(0.f, 0.f, bHeadShot ? 2.f : 38.f);
		const FVector To = Mark - Me->EyePos();
		const float Dist = To.Size() / 100.f;
		Want = To.Rotation() + FRotator(Err.Y + FMath::Sin(Now * 1.9f + Num) * L.Spread * 0.35f, Err.X + FMath::Sin(Now * 1.3f + Num * 2.f) * L.Spread * 0.5f, 0.f);
		Turn = L.Turn;
		const float Off = FMath::RadiansToDegrees(FMath::Acos(FMath::Clamp(float(GetControlRotation().Vector() | To.GetSafeNormal()), -1.f, 1.f)));
		const float Need = 0.9f + FMath::RadiansToDegrees(FMath::Atan(0.3f / FMath::Max(Dist, 1.f)));
		// long bursts close by, taps far away
		if (RestT > 0.f)
		{
			RestT -= Dt;
			if (RestT <= 0.f)
			{
				BurstT = Dist < 10.f ? FMath::FRandRange(0.8f, 1.4f) : Dist < 25.f ? FMath::FRandRange(0.28f, 0.6f) : FMath::FRandRange(0.05f, 0.25f);
			}
		}
		else if (BurstT > 0.f)
		{
			BurstT -= Dt;
			if (BurstT <= 0.f)
			{
				RestT = Dist < 10.f ? FMath::FRandRange(0.1f, 0.25f) : FMath::FRandRange(0.25f, 0.55f);
			}
		}
		else
		{
			BurstT = 0.4f;
		}
		bShoot = SeenT > L.React * Slow && BurstT > 0.f && Off < Need && LostT < 0.3f;
		StrafeT -= Dt;
		if (StrafeT <= 0.f)
		{
			StrafeT = FMath::FRandRange(0.25f, 0.7f);
			Strafe = float(FMath::RandRange(-1, 1));
		}
		const bool bStop = Me->Def().bSniper || (Dist > 8.f && L.Still >= FMath::Frac(Num * 0.37f + 0.3f) && SeenT > L.React * 0.6f && BurstT > 0.f);
		Go = bStop ? FVector::ZeroVector : Me->GetActorRightVector() * Strafe;
		if (JigT > 0.f)
		{
			// he shoots from the edge and goes back behind it between bursts, or when he has been hit
			JigT = FMath::Max(JigT, 1.f);
			const FVector Back = (JigIn - Me->GetActorLocation()) * FVector(1.f, 1.f, 0.f);
			Go = RestT > 0.f || Me->Tag > 0.55f ? (Back.Size() > 14.f ? Back.GetSafeNormal() : FVector::ZeroVector) : Go * 0.4f;
			JigLook = Foe->EyePos();
		}
		bDuck = bCrouchy && bShoot && Dist > 12.f;
		Me->bWantUse = Me->UseSince > 0.f && Gs->Phase == EBSPhase::Planted && Gs->EndsAt - Gs->Clock() < 6.f; // too late to stop now
		if (Me->GetMag() == 0 && Me->Def().Slot == 1 && Dist < 18.f)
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
			Pace = Now - HeardT < 2.5f && FVector::Dist(Heard, Me->GetActorLocation()) < 1500.f ? 0.55f : 1.f;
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
		else if (Me->GetMag() < Me->Def().Mag * 0.6f)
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
	bDuck ? Me->Crouch() : Me->UnCrouch();
	Me->WantFire(bShoot && Me->UseSince <= 0.f);
	if (Me->Def().bSniper) { Me->Scope = Foe.IsValid() && !Foe->bDead && Me->ReloadLeft <= 0.f && FVector::Dist(Foe->GetActorLocation(), Me->GetActorLocation()) > 700.f ? 1 : 0; }
	if (Me->Def().Slot < 3)
	{
		Me->Reserves[Me->Held] = 90;
	}
}
