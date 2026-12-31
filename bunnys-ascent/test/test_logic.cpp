#include "../src/game_logic.h"
#include <cstdio>
#include <cassert>
#include <cmath>
#include <set>
static bool near(float a,float b){return fabsf(a-b)<1e-4f;}
int main(){
  // exact JS constants
  assert(near(ba::heightM(17),10.2f)); // floor every 17 steps
  assert(near(ba::barrelSpeed(0),1.12f)&&near(ba::barrelSpeed(50),1.57f)&&near(ba::barrelSpeed(500),1.87f));
  assert(near(ba::barrelInterval(0),4.4f)&&near(ba::barrelInterval(500),2.0f));
  assert(near(ba::barrelKindSpeed(1),1.38f)&&near(ba::barrelKindSpeed(2),0.78f));
  assert(ba::barrelKind(10,0.1f)==0&&ba::barrelKind(20,0.1f)==1&&ba::barrelKind(20,0.9f)==0&&ba::barrelKind(30,0.9f)==2);
  assert(ba::frontContact(-0.25f)&&!ba::frontContact(-0.26f));
  assert(near(ba::trapCycle(ba::Trap::Spear),3.12f)&&near(ba::trapCycle(ba::Trap::Spikes),3.32f));
  assert(near(ba::trapCycle(ba::Trap::Reaper),5.95f)&&near(ba::trapCycle(ba::Trap::Bricks),3.57f));
  assert(near(ba::activationRadius(ba::Trap::Spear),7.5f)&&near(ba::activationRadius(ba::Trap::Spikes),6.5f));
  assert(near(ba::activationRadius(ba::Trap::Bricks),4.8f)&&near(ba::activationRadius(ba::Trap::Reaper),7.0f));
  assert(ba::pairCompatible(ba::Trap::Spear,ba::Trap::Spikes)&&ba::pairCompatible(ba::Trap::Bricks,ba::Trap::Spear));
  assert(!ba::pairCompatible(ba::Trap::Crumble,ba::Trap::Spear)&&!ba::pairCompatible(ba::Trap::Spear,ba::Trap::Reaper));
  // mulberry32 determinism / reseed distinctness
  ba::Rng a(42),b(42),c(43); assert(a.next()==b.next()); assert(a.next()!=c.next());
  // generator: teach order, unlocks, guarantees, gaps/pairs, no 3-in-row, endless 5000m
  int pairs=0; long long dist[5]={0,0,0,0,0};
  for(uint32_t seed=1;seed<=6;seed++){
    ba::Generator g(seed*7919); float prev=-1; int last=-1,same=0,count=0;
    float firstCrumble=-1,firstReaper=-1; bool prevWasPairGap=false;
    std::set<long long> windows; long long win=0;
    while(ba::heightM(g.nextAnchor)<5000){
      ba::Trap t; float a=g.next(t); float m=ba::heightM(a); count++; dist[(int)t]++;
      if(count==1){assert(t==ba::Trap::Spear&&near(a,10));}
      if(count==2)assert(t==ba::Trap::Spikes&&near(a-(int)a,0.4f));
      if(count==3)assert(t==ba::Trap::Bricks);
      if(t==ba::Trap::Spikes)assert(m>=10); if(t==ba::Trap::Bricks)assert(m>=15);
      if(t==ba::Trap::Crumble){assert(m>=20); if(firstCrumble<0)firstCrumble=m;}
      if(t==ba::Trap::Reaper){assert(m>=40); if(firstReaper<0)firstReaper=m;}
      if(prev>=0){ float gap=a-prev; // anchor offsets shift gap by <=0.6
        if(gap<9.5f&&m>=50){ pairs++; assert(!prevWasPairGap); // pair gap 8, never chained
          assert(t!=ba::Trap::Crumble&&t!=ba::Trap::Reaper); prevWasPairGap=true; }
        else { assert(gap>=6.4f&&gap<=20.6f); prevWasPairGap=false; } }
      if((int)t==last)same++;else{last=(int)t;same=1;} assert(same<3);
      win=((win*5)+(int)t)%1000000007LL; if(count>12)assert(!windows.count(win)); windows.insert(win);
      prev=a;
    }
    assert(firstCrumble>0&&firstCrumble<=34.5f); assert(firstReaper>0&&firstReaper<=54.5f);
    printf("seed %u traps=%d crumble=%.1fm reaper=%.1fm ok\n",seed,count,firstCrumble,firstReaper);
  }
  assert(pairs>50); // 22% pairs past 50m actually occur
  printf("dist spear=%lld spikes=%lld bricks=%lld crumble=%lld reaper=%lld pairs=%d\n",
         dist[0],dist[1],dist[2],dist[3],dist[4],pairs);
  ba::Rng r(42); for(int i=0;i<1000;i++){int g=ba::crumbleGroupSize(r);assert(g>=2&&g<=3);}
  printf("all parity logic tests passed\n");
}
