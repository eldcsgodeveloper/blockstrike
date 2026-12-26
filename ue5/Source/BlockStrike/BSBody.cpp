#include "BSBody.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "PhysicsEngine/ConstraintInstance.h"
#include "PhysicsEngine/PhysicsAsset.h"
#include "PhysicsEngine/PhysicsConstraintTemplate.h"
#include "PhysicsEngine/SkeletalBodySetup.h"
#include "ReferenceSkeleton.h"

namespace
{
	/** The bones as they stand in the soldier's own rest pose, and which way he faces in it. */
	struct FRest
	{
		TMap<FName, FTransform> T;
		FVector Left = FVector::ZeroVector, Up = FVector(0.0, 0.0, 1.0), Ahead = FVector::ZeroVector;
		explicit FRest(const USkeletalMesh* Mesh)
		{
			const FReferenceSkeleton& R = Mesh->GetRefSkeleton();
			const TArray<FTransform>& L = R.GetRefBonePose();
			TArray<FTransform> C;
			C.SetNum(L.Num());
			for (int32 I = 0; I < L.Num(); ++I)
			{
				const int32 P = R.GetParentIndex(I);
				C[I] = P == INDEX_NONE ? L[I] : L[I] * C[P];
				T.Add(R.GetBoneName(I), C[I]);
			}
			Left = (At(TEXT("LeftUpLeg")) - At(TEXT("RightUpLeg"))).GetSafeNormal2D();
			Ahead = At(TEXT("LeftToeBase")) + At(TEXT("RightToeBase")) - At(TEXT("LeftFoot")) - At(TEXT("RightFoot"));
			Ahead = (Ahead - Left * (Ahead | Left)).GetSafeNormal2D();
		}
		FVector At(FName N) const { const FTransform* X = T.Find(N); return X ? X->GetLocation() : FVector::ZeroVector; }
		FQuat Rot(FName N) const { const FTransform* X = T.Find(N); return X ? X->GetRotation() : FQuat::Identity; }
	};

	struct FMaker
	{
		UPhysicsAsset* Pa;
		const FRest& R;
		/** One part: a capsule about the line from A to B, given in the rest pose. */
		void Part(FName Bone, const FVector& A, const FVector& B, float Radius, float Kilo) const
		{
			const FTransform* T = R.T.Find(Bone);
			if (!T)
			{
				return;
			}
			const double S = FMath::Max(1e-4, FMath::Abs(T->GetScale3D().X));
			USkeletalBodySetup* X = NewObject<USkeletalBodySetup>(Pa, NAME_None, RF_Transient);
			X->BoneName = Bone;
			X->PhysicsType = PhysType_Default;
			X->CollisionTraceFlag = CTF_UseSimpleAsComplex;
			X->bNeverNeedsCookedCollisionData = true;
			FKSphylElem E;
			E.Center = T->InverseTransformPosition((A + B) * 0.5);
			const FVector D = T->GetRotation().UnrotateVector(B - A);
			E.Rotation = D.IsNearlyZero(0.01) ? FRotator::ZeroRotator : FRotationMatrix::MakeFromZ(D).Rotator();
			E.Radius = float(Radius / S);
			E.Length = float(FVector::Dist(A, B) / S);
			X->AggGeom.SphylElems.Add(E);
			X->DefaultInstance.SetMassOverride(Kilo);
			X->DefaultInstance.InertiaTensorScale = FVector(1.8);
			X->DefaultInstance.LinearDamping = 0.05f;
			X->DefaultInstance.AngularDamping = 0.6f;
			X->CreatePhysicsMeshes();
			Pa->SkeletalBodySetups.Add(X);
		}
		/** One joint. Axis is what it twists about, Side what Swing2 turns about; Mid is the middle of its reach, away from the rest pose. */
		void Joint(FName Child, FName Parent, const FVector& Axis, const FVector& Side, const FQuat& Mid, float Twist, float Swing1, float Swing2) const
		{
			if (!R.T.Contains(Child) || !R.T.Contains(Parent))
			{
				return;
			}
			UPhysicsConstraintTemplate* X = NewObject<UPhysicsConstraintTemplate>(Pa, NAME_None, RF_Transient);
			FConstraintInstance& C = X->DefaultInstance;
			C.JointName = Child;
			C.ConstraintBone1 = Child;
			C.ConstraintBone2 = Parent;
			const FQuat F = FRotationMatrix::MakeFromXY(Axis, Side).ToQuat();
			C.SetRefFrame(EConstraintFrame::Frame1, FTransform(R.Rot(Child).Inverse() * F));
			C.SetRefFrame(EConstraintFrame::Frame2, FTransform(R.Rot(Parent).Inverse() * Mid * F, R.T[Parent].InverseTransformPosition(R.At(Child))));
			C.SetLinearLimits(LCM_Locked, LCM_Locked, LCM_Locked, 0.f);
			C.SetAngularTwistLimit(ACM_Limited, Twist);
			C.SetAngularSwing1Limit(ACM_Limited, Swing1);
			C.SetAngularSwing2Limit(ACM_Limited, Swing2);
			C.ProfileInstance.ConeLimit.bSoftConstraint = false;
			C.ProfileInstance.TwistLimit.bSoftConstraint = false;
			C.SetDisableCollision(true);
			C.SetProjectionParams(true, 1.f, 0.f, 4.f, 180.f);
			Pa->ConstraintSetup.Add(X);
		}
	};
	FQuat About(const FVector& From, const FVector& Toward, float Deg) { return FQuat(FVector::CrossProduct(From, Toward).GetSafeNormal(), FMath::DegreesToRadians(Deg)); }
}

UPhysicsAsset* BSBody::Make(USkeletalMesh* Mesh, UObject* Outer)
{
	if (!Mesh)
	{
		return nullptr;
	}
	const FRest R(Mesh);
	if (R.Left.IsNearlyZero() || R.Ahead.IsNearlyZero() || !R.T.Contains(TEXT("LeftForeArm")))
	{
		return nullptr;
	}
	UPhysicsAsset* Pa = NewObject<UPhysicsAsset>(Outer, NAME_None, RF_Transient);
	const FMaker M{ Pa, R };
	const FVector L = R.Left, U = R.Up, A = R.Ahead;
	const FName Hips = TEXT("Hips"), Low = TEXT("Spine1"), Chest = TEXT("Spine2"), Head = TEXT("Head");
	const FVector H = R.At(Hips), S1 = R.At(Low), S2 = R.At(Chest), Hd = R.At(Head);
	M.Part(Hips, H + L * 7.0 - U * 2.0, H - L * 7.0 - U * 2.0, 12.f, 13.f);
	M.Part(Low, S1 + L * 6.0 + U * 3.0, S1 - L * 6.0 + U * 3.0, 12.f, 9.f);
	M.Part(Chest, S2 + L * 8.0 + U * 15.0, S2 - L * 8.0 + U * 15.0, 13.f, 21.f);
	M.Part(Head, Hd + U * 5.0 + A * 1.5, Hd + U * 9.0 + A * 1.5, 10.f, 6.f);
	M.Joint(Low, Hips, U, L, About(U, A, 8.f), 25.f, 20.f, 32.f);
	M.Joint(Chest, Low, U, L, About(U, A, 5.f), 18.f, 15.f, 22.f);
	M.Joint(Head, Chest, U, L, About(U, A, 6.f), 55.f, 32.f, 42.f);
	for (int32 I = 0; I < 2; ++I)
	{
		const FString Sd = I ? TEXT("Right") : TEXT("Left");
		const FVector Out = I ? -L : L;
		const FName Arm(*(Sd + TEXT("Arm"))), Fore(*(Sd + TEXT("ForeArm"))), Hand(*(Sd + TEXT("Hand"))), Fingers(*(Sd + TEXT("HandMiddle1")));
		const FName Thigh(*(Sd + TEXT("UpLeg"))), Shin(*(Sd + TEXT("Leg"))), Foot(*(Sd + TEXT("Foot")));
		const FVector Pa1 = R.At(Arm), Pf = R.At(Fore), Ph = R.At(Hand), Pt = R.At(Thigh), Ps = R.At(Shin), Po = R.At(Foot);
		const FVector Da = (Pf - Pa1).GetSafeNormal(), Df = (Ph - Pf).GetSafeNormal(), Dt = (Ps - Pt).GetSafeNormal(), Ds = (Po - Ps).GetSafeNormal();
		const FVector Dh = R.T.Contains(Fingers) ? (R.At(Fingers) - Ph).GetSafeNormal() : Df;
		M.Part(Arm, Pa1 + Da * 3.0, Pf - Da * 3.0, 5.4f, 2.6f);
		M.Part(Fore, Pf + Df * 3.0, Ph - Df * 2.0, 4.4f, 1.8f);
		M.Part(Hand, Ph + Dh * 3.0, Ph + Dh * 11.0, 3.6f, 1.f);
		M.Part(Thigh, Pt + Dt * 7.0, Ps - Dt * 4.0, 8.2f, 9.5f);
		M.Part(Shin, Ps + Ds * 3.0, Po - Ds * 6.0, 6.2f, 4.6f);
		M.Part(Foot, Po - U * 5.0 - A * 3.0, Po - U * 5.0 + A * 14.0, 4.6f, 1.8f);
		// shoulder and hip turn every way, within reason
		M.Joint(Arm, Chest, Da, FVector::CrossProduct(Da, A), About(Da, A, 28.f), 60.f, 72.f, 82.f);
		M.Joint(Thigh, Hips, Dt, L, About(Dt, A, 32.f) * About(Dt, Out, 10.f), 38.f, 40.f, 66.f);
		// elbow and knee are hinges: they fold one way and never the other
		const FVector Fold = FVector::CrossProduct(Da, Df).GetSafeNormal();
		const float Bent = FMath::RadiansToDegrees(FMath::Acos(float(Da | Df)));
		M.Joint(Fore, Arm, Fold, Df, About(Da, Df, 70.f - Bent), 68.f, 7.f, 7.f);
		M.Joint(Shin, Thigh, FVector::CrossProduct(Ds, -A).GetSafeNormal(), Ds, About(Ds, -A, 64.f), 66.f, 6.f, 6.f);
		M.Joint(Hand, Fore, Df, FVector::CrossProduct(Df, U), FQuat::Identity, 95.f, 50.f, 50.f);
		M.Joint(Foot, Shin, FVector::CrossProduct(A, -U).GetSafeNormal(), A, About(A, -U, 14.f), 36.f, 20.f, 20.f);
	}
	Pa->UpdateBodySetupIndexMap();
	Pa->UpdateBoundsBodiesArray();
	// parts that touch in any pose don't push each other about
	auto Apart = [Pa](FName X, FName Y)
	{
		const int32 I = Pa->FindBodyIndex(X), J = Pa->FindBodyIndex(Y);
		if (I != INDEX_NONE && J != INDEX_NONE) { Pa->DisableCollision(I, J); }
	};
	for (const UPhysicsConstraintTemplate* X : Pa->ConstraintSetup) { Apart(X->DefaultInstance.ConstraintBone1, X->DefaultInstance.ConstraintBone2); }
	Apart(Head, Low);	Apart(Hips, Chest); Apart(TEXT("LeftUpLeg"), TEXT("RightUpLeg"));
	for (const TCHAR* Sd : { TEXT("Left"), TEXT("Right") })
	{
		auto N = [Sd](const TCHAR* X) { return FName(*(FString(Sd) + X)); };
		Apart(N(TEXT("Arm")), Low); Apart(N(TEXT("Arm")), Head); Apart(N(TEXT("Arm")), N(TEXT("Hand"))); Apart(N(TEXT("UpLeg")), Low); Apart(N(TEXT("UpLeg")), N(TEXT("Foot")));
	}
	return Pa;
}

void BSBody::Seat(USkeletalMeshComponent* M)
{
	for (FConstraintInstance* C : M->Constraints)
	{
		if (C)
		{
			const FTransform P = M->GetSocketTransform(C->ConstraintBone2), X = M->GetSocketTransform(C->ConstraintBone1);
			C->SetRefPosition(EConstraintFrame::Frame2, P.InverseTransformPosition(X.GetLocation()));
		}
	}
}
