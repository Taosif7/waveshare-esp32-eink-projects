#include "../src/game_logic.h"
#include <cstdio>
#include <cassert>
#include <set>
int main(){
  // generator: teaching order, unlocks, spacing, no 3-in-row, endless to 5000m
  for(uint32_t seed=1;seed<=6;seed++){
    ba::Generator g(seed*7919); int prev=-1,last=-1,same=0,count=0; bool cr=false,rp=false;
    std::set<long long> windows; long long win=0;
    while(ba::heightM((float)g.nextAnchor)<5000){
      ba::Trap t; int a=g.next(t); float m=ba::heightM((float)a); count++;
      if(count==1)assert(t==ba::Trap::Spear); if(count==2)assert(t==ba::Trap::Spikes); if(count==3)assert(t==ba::Trap::Bricks);
      if(t==ba::Trap::Spikes)assert(m>=10||count==2);
      if(t==ba::Trap::Bricks)assert(m>=15||count==3);
      if(t==ba::Trap::Crumble){assert(m>=20);cr=true;}
      if(t==ba::Trap::Reaper){assert(m>=40);rp=true;}
      if(prev>=0){int sp=a-prev; assert(sp>=8&&sp<=19);}
      if((int)t==last)same++;else{last=(int)t;same=1;} assert(same<3);
      win=((win*5)+(int)t)%1000000007LL; if(count>12)assert(!windows.count(win)); windows.insert(win);
      prev=a;
    }
    assert(cr&&rp); printf("seed %u traps=%d ok\n",seed,count);
  }
  ba::Rng r(42); for(int i=0;i<1000;i++){int g=ba::crumbleGroupSize(r);assert(g>=2&&g<=3);}
  assert(ba::frontContact(0.5f)&&!ba::frontContact(-0.5f));
  assert(ba::barrelSpeed(500)==ba::barrelSpeed(83));
  assert(ba::barrelInterval(500)>=2.0f);
  printf("all logic tests passed\n");
}
