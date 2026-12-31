#pragma once
#include <cstdint>
#include <cmath>
// Pure, host-testable game logic shared by firmware and test/test_logic.cpp.
namespace ba {
enum class Trap : uint8_t { Spear, Spikes, Bricks, Crumble, Reaper };
struct Rng { uint32_t s; explicit Rng(uint32_t seed=1):s(seed?seed:1){}
  uint32_t next(){ s^=s<<13; s^=s>>17; s^=s<<5; return s; }
  float f(){ return (next()>>8)*(1.0f/16777216.0f); }
  int range(int a,int b){ return a+(int)(next()%(uint32_t)(b-a+1)); } };
inline float heightM(float steps){ return steps*0.6f; }
// Difficulty plateaus (~83m), never scales to impossible.
inline float barrelSpeed(float m){ float t=m/83.0f; if(t>1)t=1; return 1.12f+0.75f*t; } // steps/s
inline float barrelInterval(float m){ float v=3.4f-m*0.02f; return v<2.0f?2.0f:v; }
inline int trapSpacingMin(float m){ return m>=50?11:15; }
inline int trapSpacingMax(float m){ return m>=50?16:19; }
// Front-only lethality: contact ahead of hero tread kills; rear/coat passes. Ears never kill.
inline bool frontContact(float rel){ return rel>=-0.15f; } // rel = hazardStep-heroStep, ahead positive
inline bool earOnly(float hazardBottomY,float headTopY){ return hazardBottomY<headTopY; }
struct Generator {
  Rng rng; int nextAnchor=10; int placed=0; int lastType=-1, runSame=0;
  bool crumbleGuaranteed=false, reaperGuaranteed=false;
  explicit Generator(uint32_t seed):rng(seed){}
  // Returns anchor step; type via out. Teaching order spear, spikes, bricks; unlocks by height.
  int next(Trap &out){
    int anchor=nextAnchor; float m=heightM((float)anchor); Trap t;
    if(placed==0) t=Trap::Spear;
    else if(placed==1) t=Trap::Spikes;
    else if(placed==2) t=Trap::Bricks;
    else if(!crumbleGuaranteed && m>=20){ t=Trap::Crumble; crumbleGuaranteed=true; }
    else if(!reaperGuaranteed && m>=40){ t=Trap::Reaper; reaperGuaranteed=true; }
    else {
      // weights spear26 spikes23 bricks19 crumble18 reaper14, gated by unlock height
      for(int tries=0;;++tries){
        float r=rng.f()*100.0f;
        t = r<26?Trap::Spear : r<49?Trap::Spikes : r<68?Trap::Bricks : r<86?Trap::Crumble : Trap::Reaper;
        bool ok = (t==Trap::Spear)||(t==Trap::Spikes&&m>=10)||(t==Trap::Bricks&&m>=15)||
                  (t==Trap::Crumble&&m>=20)||(t==Trap::Reaper&&m>=40);
        if(ok && !((int)t==lastType && runSame>=2)) break;
        if(tries>20){ t=Trap::Spear; break; }
      }
      if(t==Trap::Crumble) crumbleGuaranteed=true;
      if(t==Trap::Reaper) reaperGuaranteed=true;
    }
    if((int)t==lastType) runSame++; else { lastType=(int)t; runSame=1; }
    placed++; out=t;
    nextAnchor=anchor+rng.range(trapSpacingMin(m),trapSpacingMax(m));
    return anchor;
  }
};
inline int crumbleGroupSize(Rng&r){ return r.range(2,3); } // always 2..3
} // namespace ba
