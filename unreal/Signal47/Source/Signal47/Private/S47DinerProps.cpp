#include "S47DinerProps.h"
#include "S47DinerArcade.h"

#include "Components/MeshComponent.h"
#include "Engine/Texture.h"
#include "Materials/MaterialInterface.h"
#include "S47Diner.h"
#include "S47Drawings.h"
#include "S47Inter.h"
#include "S47Main.h"
#include "S47NpcTalk.h"
#include "S47TownLayer.h"
#include "S47UI.h"
#include "S47Web.h"
#include "S47World.h"
#include "TimerManager.h"

namespace
{
	FS47Diner* DinerOf(const US47Main* M) { return M && M->TownLayer && M->TownLayer->Diner ? M->TownLayer->Diner.Get() : nullptr; }
	bool InDiner(const US47Main* M) { return M && M->World && M->World->Area == TEXT("diner"); }
	void Toast(US47Main* M, const FString& Text, float Secs) { if (M && M->UI) M->UI->Toast(Text, Secs); }

	// E15, the clipping by the door (world/Diner.ts draws it; the export has its canvas as the frame's paper texture, 1000 or more high).
	FS47Doc Clipping(US47Main* M)
	{
		static FString Url;
		if (Url.IsEmpty())
		{
			UTexture* C = nullptr;
			if (FS47Diner* Dn = DinerOf(M))
			{
				Dn->Obj(TEXT("clipping")).Traverse([&C](FS47Obj O)
				{
					const FS47WebNode* N = O.W ? O.W->Node(O.I) : nullptr;
					const UMeshComponent* Mc = N ? Cast<UMeshComponent>(N->Comp.Get()) : nullptr;
					if (!Mc) return;
					for (int32 k = 0; k < Mc->GetNumMaterials(); ++k)
					{
						UTexture* T = nullptr;
						const UMaterialInterface* Mi = Mc->GetMaterial(k);
						if (Mi && Mi->GetTextureParameterValue(FMaterialParameterInfo(TEXT("Map")), T) && T && T->GetSurfaceHeight() >= 1000) C = T;
					}
				});
			}
			if (C) Url = S47Drawings::Clipping(C);
		}
		FS47Doc D;
		D.Id = TEXT("e15"); D.Title = TEXT("E15 / The Sentinel clipping"); D.Kind = TEXT("photo"); D.Page = TEXT(""); D.Image = Url; D.Stamp = TEXT("E15");
		D.Transcript = TEXT("The Pecos Valley Sentinel, July 1947, cut out and framed by the diner door. LIGHT HELD OVER MESA FOR AN HOUR. Ranchers on the old survey road watched a steady glow; the Army field office cites weather equipment.\n\nThe photograph: a flat mesa, a steady light high over it, two ranchers at a fence. Low to the right of the mesa, a smudge with a short tail. The right-hand edge of the picture is trimmed close.");
		return D;
	}

	// The radio on low behind the counter: Roswell's morning programme, four lines 4.4 s apart.
	void Radio(US47Main* M)
	{
		static bool bBusy = false;
		if (bBusy || !M || !M->Web) return;
		bBusy = true;
		const TArray<FString> Parts = {
			TEXT("RADIO: \"...clearing after last night's dry storms west of the Magdalenas. Cold this morning, high around seventy.\""),
			// (A14, Tom 22 November: no real person's name; the Masters' winner is "a veteran of forty-six")
			TEXT("RADIO: \"A veteran of forty-six won the Masters yesterday. Thirty on the back nine. Nobody saw it coming.\""),
			TEXT("RADIO: \"And if you are up at this hour, Halley's comet is low in the south around midnight this week. Get away from town lights.\""),
		};
		const TWeakObjectPtr<US47Main> W = M;
		FTimerManager& Tm = M->Web->GetWorldTimerManager();
		for (int32 i = 0; i <= Parts.Num(); ++i)
		{
			FTimerHandle H;
			const FString P = i < Parts.Num() ? Parts[i] : FString();
			auto Fn = [W, P] { if (P.IsEmpty()) { bBusy = false; return; } if (W.IsValid()) Toast(W.Get(), P, 4.2f); };
			if (i == 0) Fn(); else Tm.SetTimer(H, FTimerDelegate::CreateLambda(Fn), float(i * 4.4), false);
		}
	}

	void BindNow(US47Main* M, FS47Diner& Dn)
	{
		static TWeakPtr<FS47Diner> Bound;
		if (!M || !M->Inter || !M->TownLayer || Bound.Pin() == M->TownLayer->Diner) return;
		Bound = M->TownLayer->Diner;
		US47Inter* Inter = M->Inter;
		auto Add = [&](const TCHAR* Id, const TCHAR* Label, TFunction<void()> Use, double Range = 2.4)
		{
			const FS47Obj Px = Dn.Proxy(Id);
			if (!Px) return;
			FS47Interactable It;
			It.Id = FString(TEXT("diner:")) + Id; It.Object = Px; It.Range = Range;
			const FString L = Label;
			It.Label = [M, L] { return InDiner(M) ? L : FString(); };
			It.Use = MoveTemp(Use);
			Inter->Add(It);
		};
		auto Say = [M](const TCHAR* Text, float Secs) { const FString T = Text; return [M, T, Secs] { Toast(M, T, Secs); }; };
		Add(TEXT("waitress"), TEXT("The waitress"), Say(TEXT("She is wiping the same stretch of counter."), 2.8f), 2.8);
		// NPC-TALK-20261124 (s47.npc.TalkOnBody): the hatch answers only while somebody is behind it (the waitress on her shift, the cook
		// pouring); before, "The waitress" stood on the hatch at any hour, with her away and the cook's body walking elsewhere
		if (FS47Interactable* Hatch = Inter->Get(TEXT("diner:waitress"))) Hatch->Label = [M] { return InDiner(M) ? S47NpcTalk::HatchLabel(M, TEXT("The waitress")) : FString(); };
		Add(TEXT("driver"), TEXT("A driver at the counter"), Say(TEXT("He is eating eggs and not looking up."), 2.8f), 2.6);
		Add(TEXT("coffee"), TEXT("The coffee pot"), Say(TEXT("Fresh, or near enough."), 2.4f));
		Add(TEXT("counter"), TEXT("The radio behind the counter"), [M] { Radio(M); });
		Add(TEXT("clipping"), TEXT("The clipping by the door"), [M] { if (M->UI) M->UI->Document(Clipping(M), [] {}); });
		Add(TEXT("payphone"), TEXT("Payphone"), Say(TEXT("A payphone in a niche. A dime for a local call."), 2.8f));
		Add(TEXT("booth"), TEXT("A booth by the window"), Say(TEXT("A booth by the window, the vinyl cold. The paper placemat: WELCOME TO CALICHE! A LITTLE HISTORY WHILE YOU WAIT. 1819: The Alderete family grazes sheep here. 1887: Silver! 1894: No more silver. 1897: The post office names us for our dirt. 1923: A well driller finds a cave under Main Street. 1937: The highway is paved. 1958: The dishes go up north of town. Today: You! Ask your waitress about the lights. She will say: what about them!"), 16.f)); // N1110: the placemat (Caliche history)
		Add(TEXT("menu"), TEXT("Menu board"), Say(TEXT("Coffee .35. Two eggs any style 1.95. Green chile stew 2.95. Pie .95, under a glass dome on the counter."), 4.2f));
		Add(TEXT("jukebox"), TEXT("Jukebox"), Say(TEXT("A card in the glass, in ballpoint: OUT OF ORDER. It has been there a while."), 3.2f));
		Add(TEXT("window"), TEXT("Window"), Say(TEXT("The lot, the highway, the dark."), 3.6f));
		Add(TEXT("door"), TEXT("Door"), Say(TEXT("The door sticks in the cold and lets it in."), 2.6f));
		Add(TEXT("sign"), TEXT("Sign"), Say(TEXT("MESA DINER / OPEN ALL NIGHT. One letter of the neon buzzes."), 3));
		Add(TEXT("rig"), TEXT("Rig"), Say(TEXT("A tractor and a refrigerated trailer, the unit running. The driver's."), 3), 4.5);
		S47DinerProps::ApplyWorld(M);
		S47DinerArcade::Build(M, Dn);
	}
}

void S47DinerProps::Bind(US47Main* M)
{
	if (!M || !M->Web) return;
	const TWeakObjectPtr<US47Main> W = M;
	M->Web->GetWorldTimerManager().SetTimerForNextTick([W]
	{
		if (FS47Diner* Dn = W.IsValid() ? DinerOf(W.Get()) : nullptr) BindNow(W.Get(), *Dn);
	});
}

void S47DinerProps::ApplyWorld(US47Main* M)
{
	FS47Diner* Dn = DinerOf(M);
	if (!Dn) return;
	FS47Obj Cup = Dn->Obj(TEXT("cup"));
	if (Cup) Cup.SetVisible(true);
	if (Cup && Cup.Parent()) if (FS47Obj His = Dn->Obj(TEXT("regularCup"))) His.SetVisible(false);
	Dn->SetSignLit(true);
}
