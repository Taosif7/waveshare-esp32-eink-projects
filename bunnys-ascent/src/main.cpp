// Bunny's Ascent — ESP32-C3 Super Mini + GMT130 ST7789 240x240, 1-bit.
// Port of the validated JS Space version (kept untouched as reference).
// Story: the moon went dark; carry its last ember home.
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "assets.h"
#include "game_logic.h"

namespace {
constexpr int TFT_SCLK=6,TFT_MOSI=7,TFT_DC=4,TFT_RST=10,TFT_BL=5;
constexpr int JOY_X=0,JOY_Y=1,JOY_SW=3,BOOT_GPIO=9;
constexpr int W=240,H=240;
constexpr float STEP_DX=17.0f,STEP_DY=12.3f,HERO_X=112.0f,HERO_FEET=176.0f;
SPIClass spi(FSPI); Adafruit_ST7789 tft(&spi,-1,TFT_DC,TFT_RST); Preferences prefs;
uint8_t fb[W*H/8]; uint8_t frozenFb[W*H/8]; uint16_t scan[W];

void setPx(int x,int y,bool w=true){ if((unsigned)x>=W||(unsigned)y>=H)return; uint32_t i=y*W+x; if(w)fb[i>>3]|=0x80>>(i&7); else fb[i>>3]&=~(0x80>>(i&7)); }
bool getPx(int x,int y){ if((unsigned)x>=W||(unsigned)y>=H)return false; uint32_t i=y*W+x; return fb[i>>3]&(0x80>>(i&7)); }
void clearFb(bool w=false){ memset(fb,w?0xFF:0,sizeof(fb)); }
void invertFb(){ for(auto &b:fb)b^=0xFF; }
float clampf(float v,float a,float b){return v<a?a:v>b?b:v;}
float lerpf(float a,float b,float t){return a+(b-a)*t;}
float seg(float t,float a,float b){return clampf((t-a)/(b-a),0,1);}
float smooth(float t){t=clampf(t,0,1);return t*t*(3-2*t);}
const uint8_t BAYER[4][4]={{0,8,2,10},{12,4,14,6},{3,11,1,9},{15,7,13,5}};
void ditherPx(int x,int y,float tone){ if(tone*16>BAYER[y&3][x&3]) setPx(x,y,true); }
void line(int x0,int y0,int x1,int y1,bool w=true){int dx=abs(x1-x0),sx=x0<x1?1:-1,dy=-abs(y1-y0),sy=y0<y1?1:-1,e=dx+dy;for(;;){setPx(x0,y0,w);if(x0==x1&&y0==y1)break;int e2=2*e;if(e2>=dy){e+=dy;x0+=sx;}if(e2<=dx){e+=dx;y0+=sy;}}}
void thickLine(int x0,int y0,int x1,int y1,int th,bool w=true){for(int i=0;i<th;i++)line(x0,y0+i,x1,y1+i,w);}
void rect(int x,int y,int w,int h,bool c=true){for(int j=0;j<h;j++)for(int i=0;i<w;i++)setPx(x+i,y+j,c);}
void frameRect(int x,int y,int w,int h,bool c=true){line(x,y,x+w-1,y,c);line(x,y+h-1,x+w-1,y+h-1,c);line(x,y,x,y+h-1,c);line(x+w-1,y,x+w-1,y+h-1,c);}
void disc(int cx,int cy,int r,bool c=true){for(int y=-r;y<=r;y++)for(int x=-r;x<=r;x++)if(x*x+y*y<=r*r)setPx(cx+x,cy+y,c);}
void circle(int cx,int cy,int r,bool c=true){for(int a=0;a<360;a+=2){float t=a*0.0174533f;setPx(cx+lroundf(cosf(t)*r),cy+lroundf(sinf(t)*r),c);}}
void ellipse(int cx,int cy,int rx,int ry,bool c=true){for(int a=0;a<360;a+=2){float t=a*0.0174533f;setPx(cx+lroundf(cosf(t)*rx),cy+lroundf(sinf(t)*ry),c);}}
void tri(int x0,int y0,int x1,int y1,int x2,int y2,bool c=true){
  int minx=min(x0,min(x1,x2)),maxx=max(x0,max(x1,x2)),miny=min(y0,min(y1,y2)),maxy=max(y0,max(y1,y2));
  auto edge=[](int ax,int ay,int bx,int by,int px,int py){return (px-ax)*(by-ay)-(py-ay)*(bx-ax);};
  for(int y=miny;y<=maxy;y++)for(int x=minx;x<=maxx;x++){int a=edge(x0,y0,x1,y1,x,y),b=edge(x1,y1,x2,y2,x,y),d=edge(x2,y2,x0,y0,x,y);
    if((a>=0&&b>=0&&d>=0)||(a<=0&&b<=0&&d<=0))setPx(x,y,c);}}
bool bitAt(const uint8_t*bits,int stride,int x,int y){return pgm_read_byte(bits+y*stride+(x>>3))&(0x80>>(x&7));}
void drawBitmap(const ba_art::Bitmap&b,int x,int y,float tone=1.0f){
  for(int ly=0;ly<b.h;ly++)for(int lx=0;lx<b.w;lx++){
    if(b.mask&&!bitAt(b.mask,b.stride,lx,ly))continue;
    bool w=bitAt(b.bits,b.stride,lx,ly);
    if(w&&tone<1.0f){ if(tone*16>BAYER[(y+ly)&3][(x+lx)&3])setPx(x+lx,y+ly,true); }
    else setPx(x+lx,y+ly,w);}}
void drawBitmapScaled(const ba_art::Bitmap&b,int x,int y,float s){
  int dw=lroundf(b.w*s),dh=lroundf(b.h*s);
  for(int ly=0;ly<dh;ly++)for(int lx=0;lx<dw;lx++){int sx=(int)(lx/s),sy=(int)(ly/s);
    if(b.mask&&!bitAt(b.mask,b.stride,sx,sy))continue; setPx(x+lx,y+ly,bitAt(b.bits,b.stride,sx,sy));}}
// 5x7 font (Root Bear conventions)
const uint8_t FONT[][5]={{0,0,0,0,0},{0x3E,0x51,0x49,0x45,0x3E},{0,0x42,0x7F,0x40,0},{0x42,0x61,0x51,0x49,0x46},{0x21,0x41,0x45,0x4B,0x31},{0x18,0x14,0x12,0x7F,0x10},{0x27,0x45,0x45,0x45,0x39},{0x3C,0x4A,0x49,0x49,0x30},{1,0x71,9,5,3},{0x36,0x49,0x49,0x49,0x36},{6,0x49,0x49,0x29,0x1E},{0x7E,0x11,0x11,0x11,0x7E},{0x7F,0x49,0x49,0x49,0x36},{0x3E,0x41,0x41,0x41,0x22},{0x7F,0x41,0x41,0x22,0x1C},{0x7F,0x49,0x49,0x49,0x41},{0x7F,9,9,9,1},{0x3E,0x41,0x49,0x49,0x7A},{0x7F,8,8,8,0x7F},{0,0x41,0x7F,0x41,0},{0x20,0x40,0x41,0x3F,1},{0x7F,8,0x14,0x22,0x41},{0x7F,0x40,0x40,0x40,0x40},{0x7F,2,0x0C,2,0x7F},{0x7F,4,8,0x10,0x7F},{0x3E,0x41,0x41,0x41,0x3E},{0x7F,9,9,9,6},{0x3E,0x41,0x51,0x21,0x5E},{0x7F,9,0x19,0x29,0x46},{0x46,0x49,0x49,0x49,0x31},{1,1,0x7F,1,1},{0x3F,0x40,0x40,0x40,0x3F},{0x1F,0x20,0x40,0x20,0x1F},{0x3F,0x40,0x38,0x40,0x3F},{0x63,0x14,8,0x14,0x63},{7,8,0x70,8,7},{0x61,0x51,0x49,0x45,0x43},{0,0,0x5F,0,0},{0,0x60,0x60,0,0},{8,8,8,8,8},{0,0x36,0x36,0,0},{2,1,0x51,9,6},{0x20,0x10,8,4,2},{0,5,3,0,0}};
int fontIdx(char c){ if(c>='a'&&c<='z')c-=32; if(c==' ')return 0; if(c>='0'&&c<='9')return 1+c-'0'; if(c>='A'&&c<='Z')return 11+c-'A';
  switch(c){case '!':return 37;case '.':return 38;case '-':return 39;case ':':return 40;case '?':return 41;case '/':return 42;case '\'':return 43;default:return 0;} }
void text(const char*s,int x,int y,bool w=true,int scale=1){int cx=x;for(;*s;s++){auto g=FONT[fontIdx(*s)];
  for(int col=0;col<5;col++)for(int row=0;row<7;row++)if(g[col]&(1<<row))rect(cx+col*scale,y+row*scale,scale,scale,w); cx+=6*scale;}}
int textW(const char*s,int scale=1){return (int)strlen(s)*6*scale;}
void textC(const char*s,int cx,int y,bool w=true,int scale=1){text(s,cx-textW(s,scale)/2,y,w,scale);}

void present(){ // rootbear-exact: one full-frame window per present (dirty-row multi-window removed)
  tft.startWrite();
  tft.setAddrWindow(0,0,W,H);
  for(int y=0;y<H;y++){const uint8_t*r=fb+y*(W/8);
    for(int x=0;x<W;x++)scan[x]=(r[x>>3]&(0x80>>(x&7)))?ST77XX_WHITE:ST77XX_BLACK;
    tft.writePixels(scan,W);}
  tft.endWrite();
}
// ---- input ----
int joyCx=2048,joyCy=2048; bool stickReady=false,clickReady=false;
bool centreDown(){ return (clickReady&&gpio_get_level((gpio_num_t)JOY_SW)==0)||gpio_get_level((gpio_num_t)BOOT_GPIO)==0; }
int readAxis(int p){int s=0;for(int i=0;i<4;i++)s+=analogRead(p);return s/4;}
bool stickDeflected(){ if(!stickReady)return false; int dx=readAxis(JOY_X)-joyCx,dy=readAxis(JOY_Y)-joyCy; return dx*dx+dy*dy>280*280; }
void calibrate(){ long sx=0,sy=0;int mnx=4095,mxx=0,mny=4095,mxy=0;
  for(int i=0;i<24;i++){int x=readAxis(JOY_X),y=readAxis(JOY_Y);sx+=x;sy+=y;mnx=min(mnx,x);mxx=max(mxx,x);mny=min(mny,y);mxy=max(mxy,y);delay(2);}
  joyCx=sx/24;joyCy=sy/24; stickReady=joyCx>900&&joyCx<3200&&joyCy>900&&joyCy<3200&&(mxx-mnx)<220&&(mxy-mny)<220; }
float lastAngle=0; bool angleValid=false;
float crankDeltaSteps(){ // clockwise circle = climb, ~4.3 steps/rev, reverse descends
  if(!stickReady)return 0;
  int dx=readAxis(JOY_X)-joyCx, dy=readAxis(JOY_Y)-joyCy;
  if(dx*dx+dy*dy<280*280){angleValid=false;return 0;}
  float a=atan2f((float)dy,(float)dx); float d=0;
  if(angleValid){ d=a-lastAngle; while(d>PI)d-=2*PI; while(d<-PI)d+=2*PI; }
  lastAngle=a; angleValid=true;
  return d/(2*PI)*4.3f;
}
bool centreEdge(){ static bool prev=false; static uint32_t at=0; bool now=centreDown(); bool e=false;
  if(now&&!prev&&millis()-at>60){e=true;at=millis();} prev=now; return e; }
// ---- game state ----
enum class Screen:uint8_t{Intro,Title,Play,Freeze,Tablet,Fall};
Screen screen=Screen::Intro;
float stateT=0, globalT=0;
float pos=0, bestM=0, runM=0; // pos in steps
ba::Rng rng(12345);
struct TrapInst{ ba::Trap type; float anchor; float clock; bool started; int group; float stood[3]; bool collapsed[3]; bool scarred; float reaperOff; float reaperStep; bool rearPass; };
TrapInst traps[12]; int trapCount=0;
ba::Generator gen(1);
struct Barrel{ float step; float phase; int kind; bool active; bool grazed; bool rearPass; bool touching; }; // kind 0 normal 1 fast 2 heavy
Barrel barrels[3]; float barrelTimer=2.0f;
const char* deathCause="A BOUNCING BARREL";
float freezeT=0, fallT=0, fallTorchX=0,fallTorchY=0;
float closeT=0; int seenTraps=0; float hintT=0; const char* hintText="";
float titleAccum=0, retryAccum=0, deadT=0; bool fallDeath=false;

float stepX(float rel){ return HERO_X - rel*STEP_DX; }      // ahead = up-left into facing
float stepY(float rel){ return HERO_FEET - rel*STEP_DY; }
void resetRun(){
  pos=0; runM=0; trapCount=0; gen=ba::Generator(rng.next());
  for(auto&b:barrels)b.active=false; barrelTimer=2.2f; closeT=0; seenTraps=0; hintT=0; titleAccum=0; retryAccum=0;
}
void ensureTraps(){
  // drop behind, generate ahead (endless)
  int w=0; for(int i=0;i<trapCount;i++) if(traps[i].anchor-pos>-9) traps[w++]=traps[i]; trapCount=w;
  while(trapCount<12 && gen.nextAnchor-pos<28){
    ba::Trap t; float a=gen.next(t);
    TrapInst ti{}; ti.type=t; ti.anchor=a; ti.clock=0; ti.started=false; ti.scarred=false; ti.reaperOff=0;
    ti.group=(t==ba::Trap::Crumble)?ba::crumbleGroupSize(gen.rng):1; ti.reaperStep=0; ti.rearPass=false;
    for(int i=0;i<3;i++){ti.stood[i]=0;ti.collapsed[i]=false;}
    traps[trapCount++]=ti;
  }
}
void drawPlay(float t);
void die(const char*cause){ if(screen!=Screen::Play)return; deathCause=cause; fallDeath=false;
  drawPlay(globalT); invertFb(); memcpy(frozenFb,fb,sizeof(fb)); // exact contact frame, frozen+inverted
  screen=Screen::Freeze; freezeT=0; deadT=0; retryAccum=0;
  if(runM>bestM){bestM=runM; prefs.begin("bunny",false); prefs.putFloat("best",bestM); prefs.end();} }
void startFall(){ if(screen!=Screen::Play)return; deathCause="A LETHAL FALL"; fallDeath=true; screen=Screen::Fall; fallT=0; deadT=0; retryAccum=0; fallTorchX=HERO_X-30; fallTorchY=HERO_FEET-70;
  if(runM>bestM){bestM=runM; prefs.begin("bunny",false); prefs.putFloat("best",bestM); prefs.end();} }

// ---- drawing pieces ----
void drawWall(float scroll){
  // dark masonry: per-pixel Bayer at low tone, torch falloff, sparse seams
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
    float dx=x-95,dy=y-115;
    float tone=0.05f*expf(-(dx*dx+dy*dy)/11000.0f);
    int bx=(int)(x+scroll*17), by=(int)(y+scroll*12.3f);
    if((by%18)==0||((bx+((by/18)%2)*14)%28)==0) tone+=0.025f;
    ditherPx(x,y,tone);
  }
  // pillars + arch doorway, parallax 0.82 diagonal; dark fill, lit edges
  for(int k=-1;k<3;k++){
    int px=(int)fmodf(k*110+scroll*14.0f,330)-60;
    for(int y=0;y<H;y++)for(int x=0;x<10;x++)ditherPx(px+x,y,0.045f);
    line(px+9,0,px+9,H-1);
    rect(px-2,26,14,4,false); frameRect(px-2,26,14,4);
    rect(px-2,205,14,4,false); frameRect(px-2,205,14,4);
  }
  int ax=(int)fmodf(150+scroll*14.0f,330)-60;
  for(int a=0;a<=180;a+=2){float t=a*0.0174533f;int x=ax+lroundf(cosf(t)*26),y=120-lroundf(sinf(t)*44);setPx(x,y);setPx(x,y+1);}
  line(ax-26,120,ax-26,210); line(ax+26,120,ax+26,210);
  line(ax-22,124,ax-22,210); line(ax+22,124,ax+22,210);
}
void drawSteps(){
  // posts/rail behind stairs first
  for(int i=8;i>=-7;i--){
    float rel=i-(pos-floorf(pos)); int base=(int)floorf(pos)+i; (void)base;
    float x=stepX(rel),y=stepY(rel);
    int postX=(int)(x+14), postTop=(int)(y-27);
    rect(postX,postTop,3,(int)y-postTop,false); line(postX,postTop,postX,(int)y-1);
    circle(postX+1,postTop-2,2);
    float x2=stepX(rel+1),y2=stepY(rel+1);
    line(postX,postTop+4,(int)(x2+14),(int)(y2-23));
  }
  for(int i=8;i>=-7;i--){
    float rel=i-(pos-floorf(pos)); float x=stepX(rel),y=stepY(rel);
    bool crumble=false,collapsed=false; float crack=0;
    for(int k=0;k<trapCount;k++)if(traps[k].type==ba::Trap::Crumble){
      int idx=(int)floorf(pos)+i-(int)traps[k].anchor;
      if(idx>=0&&idx<traps[k].group){crumble=true;collapsed=traps[k].collapsed[idx];crack=traps[k].stood[idx]/0.9f;}}
    if(collapsed)continue;
    // chunky tread + riser, torchlight: dark under feet, lit ahead
    float tone=clampf(0.09f+rel*0.016f,0.06f,0.22f); // dark tread, lit ahead
    for(int yy=2;yy<6;yy++)for(int xx=-18;xx<18;xx++)ditherPx((int)x+xx,(int)y+yy,tone);
    for(int yy=6;yy<17;yy++)for(int xx=-18;xx<18;xx++)ditherPx((int)x+xx,(int)y+yy,0.045f);
    line((int)x-18,(int)y,(int)x+17,(int)y); line((int)x-18,(int)y+1,(int)x+17,(int)y+1);
    line((int)x-18,(int)y,(int)x-18,(int)y+16); line((int)x+17,(int)y,(int)x+17,(int)y+16);
    for(int b=-10;b<16;b+=12)rect((int)x+b,(int)y+6,1,9); // balusters
    if(crumble){ // cracks merged into tread
      line((int)x-12,(int)y+2,(int)x-2,(int)y+5); line((int)x-2,(int)y+5,(int)x+8,(int)y+2);
      line((int)x+2,(int)y+4,(int)x+12,(int)y+8);
      if(crack>0.4f){line((int)x-8,(int)y+8,(int)x+4,(int)y+13); setPx((int)x,(int)y+16);}
    }
  }
}
void drawFlame(int x,int y,float t,float s=1.0f){
  float lean=sinf(t*11)*2*s, h=(13+sinf(t*13)*2)*s;
  tri(x-4*s,y,x+4*s,y,x+lean,y-h); tri(x-2*s,y,x+2*s,y,x+lean*0.6f,y-h*0.62f,false);
  if(((int)(t*10))%3==0)setPx(x+lean+2,y-h-3);
}
void drawHero(float t,bool falling=false){
  int frame=((int)(pos*2.2f)%4+4)%4;
  float bob=(screen==Screen::Play)?fabsf(sinf(pos*6.28f))*2:sinf(t*2)*1;
  int hx=(int)HERO_X-31, hy=(int)(HERO_FEET-64-bob);
  if(falling){hy+=(int)(fallT*fallT*160); hx-=(int)(fallT*18);}
  // cape ripple behind
  for(int i=0;i<5;i++){int yy=hy+30+i*6;int xx=hx+34+(int)(sinf(t*7+i)*3);line(xx,yy,xx+12,yy+5);}
  drawBitmap(*ba_art::heroFrames[frame],hx,hy); // sprite carries its torch/flame
  if(((int)(t*9))%3==0)setPx(hx+6,hy+8); // ember spark
  if(!falling){for(int x=-16;x<18;x++)if((x&3)!=0)setPx((int)HERO_X+x,(int)HERO_FEET+2);} // contact shadow
}
void drawBarrel(Barrel&b,float t){
  float rel=b.step-pos; float x=stepX(rel);
  float hopLen=b.kind==1?3:2, peak=b.kind==0?88:80;
  float ph=fmodf(b.phase,1.0f); float arc=powf(sinf(3.14159f*ph),0.8f);
  float y=stepY(rel)-arc*peak;
  // landing shadow + chevron
  float lx=stepX(rel-hopLen*(1-ph)), ly=stepY(rel-hopLen*(1-ph));
  ellipse((int)lx,(int)ly+3,12,3); tri((int)lx-5,(int)ly-8,(int)lx+5,(int)ly-8,(int)lx,(int)ly-2);
  int frame=((int)(b.step*2)%4+4)%4;
  float squash=ph<0.12f||ph>0.88f?0.85f:1.0f;
  int bw=b.kind==2?62:54,bh=(int)((b.kind==2?48:42)*squash);
  // scaled blit
  const ba_art::Bitmap&bmp=*ba_art::barrelFrames[frame];
  for(int ly2=0;ly2<bh;ly2++)for(int lx2=0;lx2<bw;lx2++){int sx=lx2*bmp.w/bw,sy=ly2*bmp.h/bh;
    if(bmp.mask&&!bitAt(bmp.mask,bmp.stride,sx,sy))continue;setPx((int)x-bw/2+lx2,(int)y-bh+ly2,bitAt(bmp.bits,bmp.stride,sx,sy));}
  (void)t;
}
void drawReaper(int x,int y,bool flee,float fade,float t){
  if(fade<=0.03f)return;
  // robe
  for(int yy=0;yy<34;yy++){int half=6+yy/3;for(int xx=-half;xx<half;xx++){
    if(fade<1&&fade*16<=BAYER[(y+yy)&3][(x+xx)&3])continue; setPx(x+xx,y+yy,xx==-half||xx==half-1);}}
  for(int i=-2;i<=2;i++)tri(x+i*5-3,y+34,x+i*5+3,y+34,x+i*5,y+39+((i+(int)(t*8))&1)*2);
  disc(x,y-4,8,false); circle(x,y-4,8);
  if(!flee){ disc(x,y-4,6); setPx(x-3,y-5,false);setPx(x-2,y-5,false);setPx(x+2,y-5,false);setPx(x+3,y-5,false);
    rect(x-3,y,7,2,false); for(int i=-3;i<4;i+=2)setPx(x+i,y+2,false);
    thickLine(x+8,y+22,x+22,y-22,2); // scythe raised
    for(int i=0;i<12;i++)setPx(x+22-i,y-22-(i*i)/18);
  } else { // back: hood folds + scythe slung diagonal, blade over shoulder
    line(x-5,y-9,x,y-2);line(x+5,y-9,x,y-2);line(x-6,y+8,x+4,y+24);line(x+6,y+8,x-3,y+24);
    thickLine(x-12,y+26,x+14,y-18,2);
    for(int i=0;i<12;i++)setPx(x+14-i,y-18-(i*i)/16);
  }
}
// Trap timing (validated): spear telegraph .60 thrust .12 hold .35; spikes .50/.12/.80;
// bricks stir .5 + loosen 1.1 proximity; crumble .9 stood; reaper fade/charge/turn/flee.
float trapCycle(TrapInst&ti){ return ba::trapCycle(ti.type); }
void drawTrapBehind(TrapInst&ti,float t){ // spear, spikes, reaper, brick debris: BEHIND bunny
  float rel=ti.anchor-pos; float x=stepX(rel),y=stepY(rel);
  if(rel<-3||rel>10)return;
  if(ti.type==ba::Trap::Spear){
    // crack inside step riser, height <= step; hint line; horizontal thrust toward hero (right/down-lane)
    int cx=(int)x-14,cy=(int)y+9;
    line(cx-6,cy,cx+8,cy+2,false);line(cx-4,cy+3,cx+6,cy+1,false);line(cx,cy-3,cx+3,cy+4,false);
    float c=fmodf(ti.clock,3.12f);
    if(ti.started&&c>=0.8f&&c<1.4f){ for(int i=0;i<52;i+=6)line(cx+i,cy,cx+i+3,cy); setPx(cx+2,cy-1); } // hint + glint
    else if(ti.started&&c>=1.4f&&c<2.22f){ float ext=c<1.52f?13+19*seg(c,1.4f,1.52f):c<1.87f?32:32*(1-seg(c,1.87f,2.22f));
      int len=(int)(ext*1.6f); thickLine(cx,cy,cx+len,cy,3); tri(cx+len,cy-4,cx+len,cy+5,cx+len+11,cy); rect(cx+4,cy-3,3,7); }
  } else if(ti.type==ba::Trap::Spikes){
    float c=fmodf(ti.clock,3.32f); float rise=0;
    if(ti.started){ if(c>=1.2f&&c<1.32f)rise=seg(c,1.2f,1.32f); else if(c>=1.32f&&c<2.12f)rise=1; else if(c>=2.12f&&c<2.42f)rise=1-seg(c,2.12f,2.42f); }
    for(int row=0;row<2;row++){float rx=stepX(rel+row),ry=stepY(rel+row);int n=row?3:5;
      for(int i=0;i<n;i++){int sx=(int)rx-14+i*7; rect(sx-2,(int)ry+1,5,2,false);
        if(rise>0)tri(sx-3,(int)ry+2,sx+3,(int)ry+2,sx,(int)ry+2-(int)(16*rise));}}
  } else if(ti.type==ba::Trap::Reaper){
    float c=fmodf(ti.clock,5.95f); float fade=0; bool flee=false;
    if(ti.started){
      if(c<0.8f)fade=seg(c,0,0.8f);                                        // fade in
      else if(c<2.65f)fade=1;                                              // charge+turn
      else if(c<4.45f){fade=1;flee=true;}                                  // run away: passable
      else if(c<5.05f){fade=1-seg(c,4.45f,5.05f);flee=true;}               // fade out
    }
    float off=ti.reaperStep-pos; ti.reaperOff=off;
    float rx=stepX(off),ry=stepY(off);
    drawReaper((int)rx,(int)ry-40,flee,fade,t+sinf(t*9)*1.5f);
  } else if(ti.type==ba::Trap::Bricks){
    if(ti.scarred){ // scar + debris/rubble behind bunny on tread
      rect((int)x-20,(int)y-64,26,12,false); frameRect((int)x-20,(int)y-64,26,12);
      for(int i=0;i<7;i++){int rx=(int)x-14+i*5;tri(rx,(int)y+2,rx+5,(int)y+2,rx+2,(int)y-3-(i%3));}
    }
  }
}
void drawTrapFront(TrapInst&ti,float t){ // airborne brick: IN FRONT of bunny
  if(ti.type!=ba::Trap::Bricks||!ti.started||ti.scarred)return;
  float rel=ti.anchor-pos; if(rel<-3||rel>10)return;
  float x=stepX(rel),y=stepY(rel); float c=ti.clock;
  if(c<1.6f){ // stir+loosen in wall (only once close; dormant draws nothing)
    float k=seg(c,0.5f,1.6f); int shake=k>0?(int)(sinf(t*40)*2*k):0;
    for(int r=0;r<2;r++)for(int i=0;i<2;i++){int bx=(int)x-18+i*15+shake,by=(int)y-66+r*13;
      frameRect(bx,by,14,11); for(int yy=1;yy<10;yy+=3)for(int xx=1;xx<13;xx+=3)ditherPx(bx+xx,by+yy,0.3f+0.5f*k);}
    line((int)x-22,(int)y-70,(int)x-8,(int)y-54); line((int)x+8,(int)y-72,(int)x+14,(int)y-56);
    if(c>0.5f){setPx((int)x-4,(int)y-40-(int)(fmodf(t*30,20))); ellipse((int)x,(int)y+3,6+(int)(10*k),2);} // grit+shadow
  } else if(c<2.02f){ float k=seg(c,1.6f,2.02f); float by=lerpf(y-66,y-14,k*k);
    rect((int)x-12,(int)by,24,13); frameRect((int)x-12,(int)by,24,13,false);
    if(c>1.85f)rect((int)x+14,(int)by-18,13,9); // companion, staggered
  }
}
void drawHud(){
  char buf[24]; snprintf(buf,sizeof(buf),"%dm",(int)runM);
  rect(3,3,textW(buf,2)+6,18,false); text(buf,6,5,true,2);
  snprintf(buf,sizeof(buf),"BEST %dm",(int)bestM);
  rect(W-textW(buf)-9,3,textW(buf)+6,12,false); text(buf,W-textW(buf)-6,5);
  if(closeT>0)textC("CLOSE!",120,28,true,2);
  if(hintT>0)textC(hintText,120,44,true,1);
}
void drawPlay(float t){
  clearFb(); drawWall(pos); drawSteps();
  { int fl=(int)floorf(pos/17)+1; float frel=fl*17-pos; // floor milestone every 17 steps (~10m)
    if(frel<9){ int fx=(int)stepX(frel),fy=(int)stepY(frel);
      rect(fx-24,fy-58,48,14,false); frameRect(fx-24,fy-58,48,14);
      char fb2[16]; snprintf(fb2,sizeof(fb2),"FLOOR %d",fl); textC(fb2,fx,fy-55); } }
  for(int i=0;i<trapCount;i++)drawTrapBehind(traps[i],t);
  drawHero(t,screen==Screen::Fall);
  for(int i=0;i<trapCount;i++)drawTrapFront(traps[i],t);
  for(auto&b:barrels)if(b.active)drawBarrel(b,t);
  drawHud();
}
void drawTinyTorch(int x,int y,float t){ line(x,y,x+5,y-8); rect(x+3,y-10,5,3); drawFlame(x+5,y-10,t,0.55f); }
void drawTitle(float t){
  clearFb(); drawBitmap(ba_art::title,0,0); // moonless splash
  // idle life: twinkles, halo shimmer, cape/torch flicker
  for(int i=0;i<6;i++){int x=30+i*36,y=24+(i*29)%70; if(((int)(t*2)+i)%3) {setPx(x,y);setPx(x-2,y);setPx(x+2,y);setPx(x,y-2);setPx(x,y+2);}}
  drawTinyTorch(64,164,t);
  if(fmodf(t,1.2f)<0.85f){rect(120-textW("Circle to start")/2-4,221,textW("Circle to start")+8,12,false);
    textC("Circle to start",120,224,true,1);}
  if(bestM>0){char b[20];snprintf(b,sizeof(b),"BEST %dm",(int)bestM);text(b,6,5);}
}
void drawIntro(float t){ // ~11.25s cinematic, resolves into title composition
  clearFb();
  if(t<2.9f){ // full moon shrinks whole to ember (NO crescent), text
    float k=smooth(seg(t,0.6f,2.9f));
    for(int i=0;i<40;i++){int x=(i*47)%W,y=(i*31)%150; if((i+(int)(t*2))%3)setPx(x,y);}
    int cx=(int)lerpf(84,104,k),cy=(int)lerpf(72,96,k),r=(int)lerpf(42,5,k);
    disc(cx,cy,r); if(r>14){disc(cx-r/3,cy-r/4,r/7,false);disc(cx+r/4,cy+r/6,r/9,false);disc(cx+r/6,cy-r/3,r/11,false);}
    if(t>0.8f&&t<2.7f)textC("The moon went dark.",120,196,true,1);
  } else if(t<4.2f){ // ember falls, tracked down
    float k=seg(t,2.9f,4.2f); int ex=104,ey=(int)lerpf(96,168,k*k);
    for(int i=0;i<8;i++)setPx(ex+(i%3)-1,ey-i*4);
    disc(ex,ey,3); line(10,182,110,176);line(10,196,96,188); // bridge
  } else if(t<7.0f){ // bunny close-up, held pause, pickup bloom -> tiny torch
    line(10,196,150,188);
    drawBitmapScaled(*ba_art::heroFrames[0],28,86,1.7f);
    float k=seg(t,5.6f,6.35f);
    if(k>0&&k<1){int r=(int)(k*30);circle(104,168,r);}
    if(t>=6.35f)drawTinyTorch(96,168,t);
    else disc(104,168,3);
  } else if(t<9.0f){ // tilt up tower, dark beacon, reaper passes
    for(int i=0;i<9;i++){int y=220-i*24,x0=150-i*3;
      for(int yy=0;yy<20;yy++)for(int xx=0;xx<54;xx++)ditherPx(x0+xx,y+yy,0.07f);
      frameRect(x0,y,54,20); if(i%2)frameRect(x0+22,y+5,9,12);}
    ellipse(176,34,26,7); disc(176,18,3);
    float k=seg(t,7.0f,9.0f); drawReaper((int)lerpf(210,140,k),150,true,sinf(k*PI),t);
    drawBitmap(*ba_art::heroFrames[0],18,150); drawTinyTorch(76,196,t);
    if(t>7.5f)textC("Carry its last ember home.",104,208);
  } else { // resolve: title fades in, torch matched, no jump
    float k=smooth(seg(t,9.0f,11.25f));
    drawBitmap(ba_art::title,0,0,k);
    drawTinyTorch(64,164,t);
    if(k>0.75f){rect(120-textW("Circle to start")/2-4,221,textW("Circle to start")+8,12,false);
      textC("Circle to start",120,224);}
  }
  text("SKIP: CIRCLE",6,228);
}
void drawTablet(){
  // frozen inverted frame already in fb; black tablet slides in top
  float k=smooth(seg(stateT,0,0.36f)); int ty=(int)lerpf(-86,10,k);
  rect(28,ty,184,80,false); frameRect(28,ty,184,80,false); frameRect(31,ty+3,178,74,true);
  textC("YOU DIED",120,ty+10,true,2);
  textC("BY",120,ty+30,true,1); textC(deathCause,120,ty+42,true,1);
  char b[32];snprintf(b,sizeof(b),"%dm  BEST %dm",(int)runM,(int)bestM);textC(b,120,ty+56,true,1);
  textC("CIRCLE: RETRY - CENTRE: TITLE",120,ty+68,true,1);
}
// ---- update ----
// Barrel/trap coordination (JS): trap clock held while a barrel is r in (-0.5,4.5),
// except >=50m spear/bricks may run if barrels are r>3 or r<-0.5.
bool barrelNear(){ for(auto&b:barrels)if(b.active){float r=b.step-pos; if(r>-0.5f&&r<4.5f)return true;} return false; }
bool barrelClearForCombo(){ for(auto&b:barrels)if(b.active){float r=b.step-pos; if(!(r>3||r<-0.5f))return false;} return true; }
bool barrelSpawnBlocked(){
  for(int i=0;i<trapCount;i++){TrapInst&ti=traps[i]; float rel=ti.anchor-pos;
    if(ti.type==ba::Trap::Reaper&&ti.started&&rel>-2&&rel<8)return true;
    if(ti.type==ba::Trap::Crumble&&rel>-1&&rel<6)return true;
    if((ti.type==ba::Trap::Spear||ti.type==ba::Trap::Spikes||ti.type==ba::Trap::Bricks)&&ti.started){
      float lim=runM>=50?3.0f:5.5f; if(rel>-1&&rel<lim)return true;}}
  return false;
}
void firstHint(ba::Trap t){
  int bit=1<<(int)t; if(seenTraps&bit)return; seenTraps|=bit; hintT=2.0f;
  hintText=t==ba::Trap::Spear?"SPEAR! STOP, THEN CROSS":t==ba::Trap::Spikes?"SPIKES! WAIT FOR DOWN":
    t==ba::Trap::Bricks?"LOOSE BRICKS ABOVE!":t==ba::Trap::Crumble?"CRUMBLING! KEEP MOVING":"THE REAPER! LET HIM TURN";
}
void updateTraps(float dt){
  ensureTraps();
  for(int i=0;i<trapCount&&screen==Screen::Play;i++){TrapInst&ti=traps[i]; float rel=ti.anchor-pos;
    if(ti.type==ba::Trap::Crumble){
      if(rel<7&&rel>-1)firstHint(ti.type);
      for(int g=0;g<ti.group;g++){ float r=ti.anchor+g-pos;
        if(!ti.collapsed[g]&&fabsf(r)<0.55f){ti.stood[g]+=dt; // cumulative 0.90s stood
          if(ti.stood[g]>=0.9f){ti.collapsed[g]=true; if(fabsf(r)<0.6f)startFall();}} }
      continue;
    }
    // clocks start only when telegraph visible (JS activation radii), cycle begins non-lethal
    float trigger=ba::activationRadius(ti.type);
    if(!ti.started&&rel<trigger&&rel>-1){ti.started=true;ti.clock=0;ti.rearPass=false;
      if(ti.type==ba::Trap::Reaper)ti.reaperStep=pos+4.2f; firstHint(ti.type);}
    if(!ti.started)continue;
    if(ti.type==ba::Trap::Bricks){
      if(ti.scarred)continue; // never revives in same place; scar/rubble persist
      if(ti.clock<1.6f&&rel>6.4f){ti.clock-=dt*1.6f; if(ti.clock<=0){ti.clock=0;ti.started=false;} continue;} // retreat rewinds
      if(ti.clock<1.6f&&rel>5.4f)continue; // proximity pause
    } else if(rel>trigger+1.5f){ ti.started=false; ti.clock=0; continue; } // left view: reset non-lethal
    bool hold=barrelNear()&&!(runM>=50&&(ti.type==ba::Trap::Spear||ti.type==ba::Trap::Bricks)&&barrelClearForCombo());
    if(hold&&ti.type!=ba::Trap::Bricks)continue; // fair waiting position always exists
    ti.clock+=dt;
    float c=fmodf(ti.clock,trapCycle(ti));
    if(ti.type==ba::Trap::Spear&&c>=1.4f&&c<1.87f){ // thrust+hold lethal
      if(rel>0.4f&&rel<1.9f&&ba::frontContact(rel-1.0f))die("A PIERCING SPEAR");
    } else if(ti.type==ba::Trap::Spikes){
      float rise=c>=1.2f&&c<1.32f?seg(c,1.2f,1.32f):c>=1.32f&&c<2.12f?1:c>=2.12f&&c<2.42f?1-seg(c,2.12f,2.42f):0;
      if(rise>0.35f&&((rel>-0.4f&&rel<0.5f)||(rel>0.6f&&rel<1.5f)))die("THE SPIKES");
    } else if(ti.type==ba::Trap::Bricks){
      if(ti.clock>=2.02f&&!ti.scarred){ti.scarred=true;
        if(fabsf(rel)<0.75f&&ba::frontContact(rel))die("A LOOSE BRICK");}
    } else if(ti.type==ba::Trap::Reaper){
      // absolute step: charge 1.8 steps/s toward lane, turn, run away 1.72/s (passable even solid)
      if(c>=0.8f&&c<2.3f)ti.reaperStep-=1.8f*dt;
      else if(c>=2.65f&&c<4.45f)ti.reaperStep+=1.72f*dt;
      float rr=ti.reaperStep-pos;
      if(fabsf(rr)>1.1f)ti.rearPass=false;
      bool solid=c>0.44f&&c<5.05f; // fade >55%
      if(c>=0.8f&&c<2.3f&&solid&&fabsf(rr)<0.55f){
        if(!ba::frontContact(rr))ti.rearPass=true;      // rear-first: bump/pass, sticks
        else if(!ti.rearPass)die("THE GRIM REAPER");    // head-on charge only
      }
    }
    if(ti.type!=ba::Trap::Bricks&&ti.clock>=trapCycle(ti))ti.clock=fmodf(ti.clock,trapCycle(ti));
  }
}
void spawnBarrel(float step,int kind){ for(auto&b:barrels)if(!b.active){
  b.active=true;b.step=step;b.phase=0;b.kind=kind;b.grazed=false;b.rearPass=false;b.touching=false;return;} }
void updateBarrels(float dt){
  float m=runM; barrelTimer-=dt;
  if(barrelTimer<=0){
    int active=0; bool farBarrel=false;
    for(auto&b:barrels)if(b.active){active++; if(b.step-pos>4.8f)farBarrel=true;}
    if(active<3&&!farBarrel&&!barrelSpawnBlocked()){
      spawnBarrel(pos+7.6f,ba::barrelKind(m,rng.f()));
      if(m>30&&active<2&&rng.f()<0.30f)spawnBarrel(pos+11.2f,0); // staggered double, never over engaged trap
      barrelTimer=ba::barrelInterval(m)+rng.f()*0.9f;
    } else barrelTimer=0.4f; // JS retry
  }
  for(auto&b:barrels){ if(!b.active)continue;
    float speed=ba::barrelSpeed(m)*ba::barrelKindSpeed(b.kind);
    float hopLen=b.kind==1?3:2;
    b.step-=speed*dt; b.phase+=speed*dt/hopLen;
    float rel=b.step-pos;
    if(rel<-3.2f||rel>9.5f){b.active=false;continue;}
    float ph=fmodf(b.phase,1.0f); float arc=powf(sinf(3.14159f*ph),0.8f);
    float peak=b.kind==0?88:80;
    float bottomY=stepY(rel)-arc*peak;
    float headTop=HERO_FEET-43, earTop=HERO_FEET-63; // JS body/ear boxes (ears excluded from body)
    bool overlap=fabsf(rel)<0.55f&&bottomY>earTop-6;
    if(fabsf(rel)>1.1f&&!overlap)b.rearPass=false; // classification sticks until separation
    if(overlap){
      if(bottomY<headTop){ if(!b.grazed){b.grazed=true;closeT=0.9f;} } // ear graze / sails over: CLOSE, safe
      else if(!ba::frontContact(rel))b.rearPass=true;                   // rear/coat contact passes
      else if(!b.rearPass)die("A BOUNCING BARREL");
    }
    b.touching=overlap;
    if(screen!=Screen::Play)return;
  }
}
void updatePlay(float dt){
  float d=crankDeltaSteps();
  d=clampf(d,-0.35f,0.35f); // JS applyCircle clamp per event; reverse descends
  // swept substeps: max 0.02 steps relative travel, no tunnelling at max crank speed
  float travel=fabsf(d)+ba::barrelSpeed(runM)*1.38f*dt;
  int n=(int)ceilf(travel/0.02f); if(n<1)n=1; if(n>900)n=900;
  float hFrom=pos;
  for(int i=1;i<=n&&screen==Screen::Play;i++){
    pos=hFrom+d*i/n; if(pos<0)pos=0;
    runM=max(runM,ba::heightM(pos));
    updateBarrels(dt/n);
  }
  if(closeT>0)closeT-=dt; if(hintT>0)hintT-=dt;
  if(screen==Screen::Play)updateTraps(dt);
}
} // namespace
void setup(){
  Serial.begin(115200); delay(200);
  pinMode(TFT_BL,OUTPUT); digitalWrite(TFT_BL,HIGH);
  gpio_reset_pin((gpio_num_t)JOY_X);gpio_reset_pin((gpio_num_t)JOY_Y);
  gpio_reset_pin((gpio_num_t)JOY_SW);gpio_reset_pin((gpio_num_t)BOOT_GPIO);
  analogReadResolution(12); pinMode(JOY_X,INPUT);pinMode(JOY_Y,INPUT);
  pinMode(JOY_SW,INPUT_PULLUP);pinMode(BOOT_GPIO,INPUT_PULLUP);delay(8);
  clickReady=gpio_get_level((gpio_num_t)JOY_SW)==1;
  calibrate(); for(int i=0;i<5&&!stickReady;i++){delay(40);calibrate();}
  rng=ba::Rng(micros()^(uint32_t)analogRead(JOY_X)^0x9e3779b9u);
  prefs.begin("bunny",true); bestM=prefs.getFloat("best",0); prefs.end();
  spi.begin(TFT_SCLK,-1,TFT_MOSI,-1);
  tft.init(240,240,SPI_MODE3); tft.setSPISpeed(40000000); tft.setRotation(2); tft.fillScreen(ST77XX_BLACK);
  Serial.printf("Bunny's Ascent: GMT130 ST7789 240x240 CS=-1 DC=%d RST=%d BL=%d SCK=%d MOSI=%d mode3 40MHz rot2\n",
                TFT_DC,TFT_RST,TFT_BL,TFT_SCLK,TFT_MOSI);
  if(gpio_get_level((gpio_num_t)BOOT_GPIO)==0){ // hold BOOT at power-on: panel test pattern
    clearFb(); frameRect(0,0,W,H); frameRect(4,4,W-8,H-8);
    line(0,0,W-1,H-1); line(W-1,0,0,H-1); circle(120,120,60); disc(120,120,4);
    textC("BUNNY'S ASCENT TEST",120,16,true,1);
    textC("ABCDEFGHIJKLM",120,32,true,2); textC("NOPQRSTUVWXYZ",120,50,true,2);
    textC("0123456789",120,68,true,2);
    for(int i=0;i<5;i++)for(int y=0;y<18;y++)for(int x=0;x<40;x++)
      ditherPx(20+i*42+x,190+y,0.15f+i*0.2f);
    textC("RELEASE BOOT",120,216,true,1);
    present();
    while(gpio_get_level((gpio_num_t)BOOT_GPIO)==0)delay(20);
    delay(300);
  }
  resetRun(); screen=Screen::Intro; stateT=0;
  Serial.println("Bunny's Ascent ready");
}
void loop(){
  static uint32_t last=millis(); static float acc=0;
  uint32_t now=millis(); float frameDt=min(0.1f,(now-last)/1000.0f); last=now;
  acc+=frameDt; bool drew=false;
  while(acc>=1.0f/30.0f){ // fixed 30fps logic step, render-rate independent
    acc-=1.0f/30.0f; float dt=1.0f/30.0f;
    globalT+=dt; stateT+=dt; drew=true;
    bool centre=centreEdge(); float crank=0;
    switch(screen){
      case Screen::Intro:
        crank=crankDeltaSteps();
        if(centre||stickDeflected()||stateT>=11.55f){screen=Screen::Title;stateT=0;titleAccum=0;angleValid=false;}
        else if(stateT<11.25f)drawIntro(stateT);
        else drawTitle(globalT); // held settle 11.25-11.55, shared-clock handoff
        break;
      case Screen::Title:
        crank=crankDeltaSteps(); titleAccum+=crank;
        if(centre){screen=Screen::Intro;stateT=0;angleValid=false;} // centre replays cinematic
        else if(titleAccum>0.3f){resetRun();screen=Screen::Play;stateT=0;}
        else drawTitle(globalT);
        break;
      case Screen::Play:
        updatePlay(dt);
        if(screen==Screen::Play)drawPlay(globalT);
        break;
      case Screen::Freeze: // frozen inverted frame already captured at contact
        memcpy(fb,frozenFb,sizeof(fb));
        freezeT+=dt; deadT+=dt; crankDeltaSteps(); // input ignored, angle kept fresh
        if(freezeT>0.8f){screen=Screen::Tablet;stateT=0;}
        break;
      case Screen::Fall:
        fallT+=dt; deadT+=dt; drawPlay(globalT);
        fallTorchX-=dt*30; fallTorchY+=dt*40; drawFlame((int)fallTorchX,(int)fallTorchY,globalT);
        if(fallT>=0.88f){invertFb();memcpy(frozenFb,fb,sizeof(fb));screen=Screen::Tablet;stateT=0;freezeT=0;}
        break;
      case Screen::Tablet: {
        memcpy(fb,frozenFb,sizeof(fb)); drawTablet();
        crank=crankDeltaSteps(); deadT+=dt;
        float hold=fallDeath?0.34f:0.8f; // JS tablet hold (fall 340ms)
        if(stateT>hold||deadT>0.5f){
          if(centre){screen=Screen::Title;stateT=0;titleAccum=0;angleValid=false;}
          else {retryAccum+=fabsf(crank); if(retryAccum>1.1f&&deadT>0.5f){resetRun();screen=Screen::Play;stateT=0;}}
        }
        break; }
    }
  }
  if(drew)present();
}
