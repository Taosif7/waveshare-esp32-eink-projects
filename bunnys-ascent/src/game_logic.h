#pragma once
#include <cstdint>
#include <cmath>
// Pure, host-testable game logic. Constants mirror the JS Space version exactly
// (parity audit 2026-12-31): geometry in steps, height 0.6m/step, floor/17 steps.
namespace ba {
enum class Trap : uint8_t { Spear, Spikes, Bricks, Crumble, Reaper };
// mulberry32, same as JS generator RNG.
struct Rng { uint32_t s; explicit Rng(uint32_t seed=1):s(seed){}
  uint32_t next(){ s+=0x6D2B79F5u; uint32_t z=s; z=(z^(z>>15))*(z|1u); z^=z+((z^(z>>7))*(z|61u)); return z^(z>>14); }
  float f(){ return (next()>>8)*(1.0f/16777216.0f); }
  int range(int a,int b){ return a+(int)(next()%(uint32_t)(b-a+1)); } };
inline float heightM(float steps){ return steps*0.6f; }
// Barrels (JS): baseSpeed=1.12+min(0.75,m*0.009) plateau ~83m; spawnT below.
inline float barrelSpeed(float m){ float v=m*0.009f; if(v>0.75f)v=0.75f; return 1.12f+v; }
inline float barrelInterval(float m){ float v=4.4f-m*0.035f; return v<2.0f?2.0f:v; } // +rand*0.9 at spawn
inline float barrelKindSpeed(int kind){ return kind==1?1.38f:kind==2?0.78f:1.0f; } // fast/heavy
inline int barrelKind(float m,float roll){ // fast 25% >14m, else heavy roll>0.80 >22m
  if(m>14&&roll<0.25f)return 1; if(m>22&&roll>0.80f)return 2; return 0; }
// Front-only lethality (JS frontLethal): rel>=-0.25 kills; rear-first passes. Ears never kill.
inline bool frontContact(float rel){ return rel>=-0.25f; }
inline int gapMin(float anchorM){ return anchorM<10?15:anchorM<25?14:anchorM<50?12:11; }
inline int gapMax(float anchorM){ return anchorM<10?19:anchorM<25?20:anchorM<50?18:16; }
inline float anchorOffset(Trap t){ return t==Trap::Spikes?0.4f:t==Trap::Bricks?0.2f:t==Trap::Reaper?0.6f:0.0f; }
inline bool pairCompatible(Trap a,Trap b){ // spear->spikes/bricks, spikes/bricks->spear
  if(a==Trap::Spear)return b==Trap::Spikes||b==Trap::Bricks;
  if(a==Trap::Spikes||a==Trap::Bricks)return b==Trap::Spear; return false; }
struct Generator {
  Rng rng; float nextAnchor=10; int placed=0; int lastType=-1, runSame=0;
  bool crumbleGuaranteed=false, reaperGuaranteed=false;
  bool pairPending=false; Trap pairFirst=Trap::Spear;
  explicit Generator(uint32_t seed):rng(seed){}
  Trap pick(float m){
    // weights spear 3 (<40m) / 2.2, spikes 2.6, bricks 2.2, crumble 2.2, reaper 1.7; unlock-gated
    const float w[5]={m<40?3.0f:2.2f,2.6f,2.2f,2.2f,1.7f};
    const float unlock[5]={0,10,15,20,40};
    for(int tries=0;;++tries){
      float total=0; for(int i=0;i<5;i++) if(m>=unlock[i]) total+=w[i];
      float r=rng.f()*total; Trap t=Trap::Spear;
      for(int i=0;i<5;i++){ if(m<unlock[i])continue; if(r<w[i]){t=(Trap)i;break;} r-=w[i]; }
      if(!((int)t==lastType&&runSame>=2)) return t; // never 3 same in a row
      if(tries>30){ for(int i=0;i<5;i++) if(m>=unlock[i]&&i!=lastType) return (Trap)i; }
    }
  }
  // Returns anchor step (incl. JS anchor offset); type via out.
  float next(Trap &out){
    float anchor=nextAnchor; float m=heightM(anchor); Trap t; bool wasPair=pairPending;
    if(placed==0) t=Trap::Spear;                    // teaching order, cursor step10 ~6m
    else if(placed==1) t=Trap::Spikes;
    else if(placed==2) t=Trap::Bricks;
    else if(pairPending){                            // forced compatible partner, gap was 8
      t = pairFirst==Trap::Spear ? (rng.f()<0.5f?Trap::Spikes:Trap::Bricks) : Trap::Spear;
      pairPending=false;
    }
    else if(!crumbleGuaranteed && m>=20){ t=Trap::Crumble; crumbleGuaranteed=true; }
    else if(!reaperGuaranteed && m>=40){ t=Trap::Reaper; reaperGuaranteed=true; }
    else { t=pick(m); if(t==Trap::Crumble)crumbleGuaranteed=true; if(t==Trap::Reaper)reaperGuaranteed=true; }
    if((int)t==lastType) runSame++; else { lastType=(int)t; runSame=1; }
    placed++; out=t;
    // 50m+ compatible pairs: 22%, gap 8, never crumble/reaper, never chained
    if(!wasPair && m>=50 && (t==Trap::Spear||t==Trap::Spikes||t==Trap::Bricks) && rng.f()<0.22f){
      pairPending=true; pairFirst=t; nextAnchor=anchor+8;
    } else {
      nextAnchor=anchor+rng.range(gapMin(m),gapMax(m));
      // guarantees: crumble by 34m (step<=56), reaper by 54m (step<=90)
      if(placed>=3&&!crumbleGuaranteed&&nextAnchor>56)nextAnchor=56;
      if(crumbleGuaranteed&&!reaperGuaranteed&&nextAnchor>90)nextAnchor=90;
    }
    return anchor+anchorOffset(t);
  }
};
inline int crumbleGroupSize(Rng&r){ return r.range(2,3); } // always 2..3
// Trap phase cycles (JS): spear idle.8/tele.6/thrust.12/hold.35/retract.35/cool.9=3.12
// spikes .7/.5/.12/.8/.3/.9=3.32; reaper fade.8/charge1.5/turn.35/run1.8/fadeout.6/hidden.9=5.95
// bricks idle.5/tele1.1/drop.42/shatter.55/cool1.0 (never wraps/revives)
inline float trapCycle(Trap t){ switch(t){case Trap::Spear:return 3.12f;case Trap::Spikes:return 3.32f;
  case Trap::Reaper:return 5.95f;case Trap::Bricks:return 3.57f;default:return 99;} }
inline float activationRadius(Trap t){ switch(t){case Trap::Spear:return 7.5f;case Trap::Spikes:return 6.5f;
  case Trap::Bricks:return 4.8f;case Trap::Reaper:return 7.0f;default:return 99;} }
} // namespace ba
