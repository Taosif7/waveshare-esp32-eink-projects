
'use strict';
/* =====================================================================
   LAYER 1 — DISPLAY ENGINE (emulated hardware)
   A 240x240 1-bit framebuffer, bit-packed: 240*240/8 = 7200 bytes.
   API mirrors ESP32 / Adafruit-GFX firmware. The game draws ONLY here.
   ===================================================================== */
var BAYER=[[0,8,2,10],[12,4,14,6],[3,11,1,9],[15,7,13,5]];
var FONT_SRC={
'A':"01110 10001 10001 11111 10001 10001 10001",'B':"11110 10001 10001 11110 10001 10001 11110",
'C':"01110 10001 10000 10000 10000 10001 01110",'D':"11100 10010 10001 10001 10001 10010 11100",
'E':"11111 10000 10000 11110 10000 10000 11111",'F':"11111 10000 10000 11110 10000 10000 10000",
'G':"01110 10001 10000 10111 10001 10001 01111",'H':"10001 10001 10001 11111 10001 10001 10001",
'I':"01110 00100 00100 00100 00100 00100 01110",'J':"00111 00010 00010 00010 00010 10010 01100",
'K':"10001 10010 10100 11000 10100 10010 10001",'L':"10000 10000 10000 10000 10000 10000 11111",
'M':"10001 11011 10101 10101 10001 10001 10001",'N':"10001 11001 10101 10011 10001 10001 10001",
'O':"01110 10001 10001 10001 10001 10001 01110",'P':"11110 10001 10001 11110 10000 10000 10000",
'Q':"01110 10001 10001 10001 10101 10010 01101",'R':"11110 10001 10001 11110 10100 10010 10001",
'S':"01111 10000 10000 01110 00001 00001 11110",'T':"11111 00100 00100 00100 00100 00100 00100",
'U':"10001 10001 10001 10001 10001 10001 01110",'V':"10001 10001 10001 10001 10001 01010 00100",
'W':"10001 10001 10001 10101 10101 11011 10001",'X':"10001 01010 00100 00100 00100 01010 10001",
'Y':"10001 01010 00100 00100 00100 00100 00100",'Z':"11111 00001 00010 00100 01000 10000 11111",
'0':"01110 10001 10011 10101 11001 10001 01110",'1':"00100 01100 00100 00100 00100 00100 01110",
'2':"01110 10001 00001 00110 01000 10000 11111",'3':"11111 00010 00100 00010 00001 10001 01110",
'4':"00010 00110 01010 10010 11111 00010 00010",'5':"11111 10000 11110 00001 00001 10001 01110",
'6':"00110 01000 10000 11110 10001 10001 01110",'7':"11111 00001 00010 00100 01000 01000 01000",
'8':"01110 10001 10001 01110 10001 10001 01110",'9':"01110 10001 10001 01111 00001 00010 01100",
"'":"00100 00100 01000 00000 00000 00000 00000",'!':"00100 00100 00100 00100 00100 00000 00100",
'.':"00000 00000 00000 00000 00000 00000 00100",':':"00000 00100 00100 00000 00100 00100 00000",
'-':"00000 00000 00000 01110 00000 00000 00000",'/':"00001 00010 00010 00100 01000 01000 10000",
'%':"11001 11010 00010 00100 01000 01011 10011",'+':"00000 00100 00100 01110 00100 00100 00000",
'>':"01000 00100 00010 00001 00010 00100 01000",'<':"00010 00100 01000 10000 01000 00100 00010",
'a':"00000 00000 01110 00001 01111 10001 01111",'b':"10000 10000 10110 11001 10001 10001 11110",
'c':"00000 00000 01110 10000 10000 10001 01110",'d':"00001 00001 01101 10011 10001 10001 01111",
'e':"00000 00000 01110 10001 11111 10000 01110",'f':"00110 01001 01000 11110 01000 01000 01000",
'g':"00000 01111 10001 10001 01111 00001 01110",'h':"10000 10000 10110 11001 10001 10001 10001",
'i':"00100 00000 01100 00100 00100 00100 01110",'j':"00010 00000 00110 00010 00010 10010 01100",
'k':"10000 10000 10010 10100 11000 10100 10010",'l':"01100 00100 00100 00100 00100 00100 01110",
'm':"00000 00000 11010 10101 10101 10101 10101",'n':"00000 00000 10110 11001 10001 10001 10001",
'o':"00000 00000 01110 10001 10001 10001 01110",'p':"00000 00000 11110 10001 11110 10000 10000",
'q':"00000 00000 01101 10011 10001 01111 00001",'r':"00000 00000 10110 11001 10000 10000 10000",
's':"00000 00000 01111 10000 01110 00001 11110",'t':"01000 01000 11100 01000 01000 01001 00110",
'u':"00000 00000 10001 10001 10001 10011 01101",'v':"00000 00000 10001 10001 10001 01010 00100",
'w':"00000 00000 10001 10101 10101 10101 01010",'x':"00000 00000 10001 01010 00100 01010 10001",
'y':"00000 00000 10001 10001 01111 00001 01110",'z':"00000 00000 11111 00010 00100 01000 11111",
' ':"00000 00000 00000 00000 00000 00000 00000"};
var FONT={}; /* parsed once into byte rows, like a PROGMEM font table */
Object.keys(FONT_SRC).forEach(function(ch){
  FONT[ch]=FONT_SRC[ch].split(' ').map(function(row){return parseInt(row,2);});
});

function Display240(){
  this.W=240;this.H=240;this.STRIDE=30;      /* bytes per row */
  this.fb=new Uint8Array(7200);              /* 240*240/8 */
  this.drawCalls=0;this.pixelsPlotted=0;
}
Display240.prototype.beginFrame=function(){this.drawCalls=0;this.pixelsPlotted=0;};
Display240.prototype._plot=function(x,y,c){
  x|=0;y|=0;
  if(x<0||x>=240||y<0||y>=240)return;
  var i=y*30+(x>>3),m=0x80>>(x&7);
  if(c)this.fb[i]|=m;else this.fb[i]&=~m;
  this.pixelsPlotted++;
};
Display240.prototype._tone=function(x,y,c,tone){ /* Bayer-thresholded plot = fake grey */
  if(tone===undefined||tone>=1){this._plot(x,y,c);return;}
  if(tone*16>BAYER[y&3][x&3])this._plot(x,y,c);
};
Display240.prototype.setPixel=function(x,y,c){this.drawCalls++;this._plot(x,y,c);};
Display240.prototype.getPixel=function(x,y){
  if(x<0||x>=240||y<0||y>=240)return 0;
  return (this.fb[y*30+(x>>3)]>>(7-(x&7)))&1;
};
Display240.prototype.clear=function(c){this.drawCalls++;this.fb.fill(c?255:0);};
/* Invert the whole framebuffer in place: XOR 0xFF per byte.
   Black-on-white version of the exact same frame -- the death
   freeze. On ESP32 this is one loop over fb[7200]. */
Display240.prototype.invert=function(){
  this.drawCalls++;
  for(var i=0;i<7200;i++)this.fb[i]^=0xFF;
  this.pixelsPlotted+=7200;
};
Display240.prototype._hline=function(x,y,w,c,tone){
  for(var i=0;i<w;i++)this._tone(x+i,y,c,tone);
};
Display240.prototype.fillRect=function(x,y,w,h,c,tone){
  this.drawCalls++;x|=0;y|=0;w|=0;h|=0;
  for(var j=0;j<h;j++)this._hline(x,y+j,w,c,tone);
};
Display240.prototype.drawRect=function(x,y,w,h,c,tone){
  this.drawCalls++;
  this._hline(x,y,w,c,tone);this._hline(x,y+h-1,w,c,tone);
  for(var j=0;j<h;j++){this._tone(x,y+j,c,tone);this._tone(x+w-1,y+j,c,tone);}
};
/* Bayer dither fill: writes black where the threshold fails, so the
   rectangle reads as a solid grey tone made of pure black/white. */
Display240.prototype.ditherFillRect=function(x,y,w,h,tone){
  this.drawCalls++;x|=0;y|=0;w|=0;h|=0;
  for(var j=0;j<h;j++)for(var i=0;i<w;i++){
    var px=x+i,py=y+j;
    this._plot(px,py,(tone*16>BAYER[py&3][px&3])?1:0);
  }
};
Display240.prototype.drawLine=function(x0,y0,x1,y1,c,tone){ /* Bresenham */
  this.drawCalls++;
  x0|=0;y0|=0;x1|=0;y1|=0;
  var dx=Math.abs(x1-x0),sx=x0<x1?1:-1,dy=-Math.abs(y1-y0),sy=y0<y1?1:-1,err=dx+dy;
  for(;;){
    this._tone(x0,y0,c,tone);
    if(x0===x1&&y0===y1)break;
    var e2=2*err;
    if(e2>=dy){err+=dy;x0+=sx;}
    if(e2<=dx){err+=dx;y0+=sy;}
  }
};
Display240.prototype.drawThickLine=function(x0,y0,x1,y1,c,thick,tone){
  var r=Math.floor(thick/2);
  for(var o=-r;o<=r;o++)this.drawLine(x0,y0+o,x1,y1+o,c,tone);
};
Display240.prototype.drawCircle=function(cx,cy,r,c,tone){ /* midpoint */
  this.drawCalls++;cx|=0;cy|=0;r|=0;
  var x=r,y=0,err=1-r;
  while(x>=y){
    var pts=[[cx+x,cy+y],[cx+y,cy+x],[cx-y,cy+x],[cx-x,cy+y],
             [cx-x,cy-y],[cx-y,cy-x],[cx+y,cy-x],[cx+x,cy-y]];
    for(var i=0;i<8;i++)this._tone(pts[i][0],pts[i][1],c,tone);
    y++;if(err<0)err+=2*y+1;else{x--;err+=2*(y-x)+1;}
  }
};
Display240.prototype.fillCircle=function(cx,cy,r,c,tone){
  this.drawCalls++;cx|=0;cy|=0;r|=0;
  for(var y=-r;y<=r;y++){
    var w=Math.floor(Math.sqrt(r*r-y*y));
    this._hline(cx-w,cy+y,2*w+1,c,tone);
  }
};
Display240.prototype.ditherFillCircle=function(cx,cy,r,tone){
  this.drawCalls++;cx|=0;cy|=0;r|=0;
  for(var y=-r;y<=r;y++){
    var w=Math.floor(Math.sqrt(r*r-y*y));
    for(var x=-w;x<=w;x++){
      var px=cx+x,py=cy+y;
      this._plot(px,py,(tone*16>BAYER[py&3][px&3])?1:0);
    }
  }
};
Display240.prototype.ditherGradientCircle=function(cx,cy,r,maxTone){
  this.drawCalls++;cx|=0;cy|=0;r|=0;
  for(var y=-r;y<=r;y++)for(var x=-r;x<=r;x++){
    var d=Math.sqrt(x*x+y*y)/r;if(d>=1)continue;
    var tone=maxTone*(1-d)*(1-d);
    if(tone<0.05)continue;               /* fade out before the rim */
    var hn=Math.imul(cx+x,374761393)+Math.imul(cy+y,668265263);
    hn=Math.imul(hn^(hn>>>13),1274126177);
    var hash=(hn^(hn>>>16))>>>28;  /* break Bayer regularity */
    if(tone*16>hash)this._plot(cx+x,cy+y,1);
  }
};
/* 8x8 ordered dither: finer tone steps than the 4x4, so a large
   torch-lit wall gradient reads smooth instead of moire. */
var BAYER8=[[0,32,8,40,2,34,10,42],[48,16,56,24,50,18,58,26],
[12,44,4,36,14,46,6,38],[60,28,52,20,62,30,54,22],
[3,35,11,43,1,33,9,41],[51,19,59,27,49,17,57,25],
[15,47,7,39,13,45,5,37],[63,31,55,23,61,29,53,21]];
/* Solid dithered rectangle whose tone falls off with distance from
   a light point: tone = base + peak*(1-d/r)^1.35. Writes black
   where the threshold fails, so it fully replaces what is behind
   (wall mass, pillars, cornice). One call, pure black/white out. */
Display240.prototype.ditherGradientRect=function(x,y,w,h,cx,cy,r,base,peak){
  this.drawCalls++;x|=0;y|=0;w|=0;h|=0;
  var fb=this.fb;
  /* Large static gradients (the torch-lit wall) are cached as a
     packed pattern+mask and blitted byte-wise -- on ESP32 this is
     a precomputed PROGMEM table, not per-pixel maths per frame. */
  if(w*h>8000){
    var key=x+','+y+','+w+','+h+','+cx+','+cy+','+r+','+base+','+peak;
    this._gradCache=this._gradCache||{};
    var hit=this._gradCache[key];
    if(hit){for(var i=0;i<7200;i++)fb[i]=(fb[i]&~hit.mask[i])|hit.pat[i];return;}
    var pat=new Uint8Array(7200),msk=new Uint8Array(7200);
    this._gradCache[key]={pat:pat,mask:msk};
    for(var j=0;j<h;j++){
      var py=y+j;if(py<0||py>=240)continue;
      var dy=py-cy,dy2=dy*dy,row=py*30;
      for(var i2=0;i2<w;i2++){
        var px=x+i2;if(px<0||px>=240)continue;
        var dx=px-cx,d=Math.sqrt(dx*dx+dy2)/r;
        var fall=d>=1?0:(1-d),tone=base+peak*fall*fall*(1.7-0.7*fall);
        var idx=row+(px>>3),m=0x80>>(px&7);
        msk[idx]|=m;
        if(tone*64>BAYER8[py&7][px&7]){pat[idx]|=m;fb[idx]|=m;}else fb[idx]&=~m;
        this.pixelsPlotted++;
      }
    }
    return;
  }
  for(var j2=0;j2<h;j2++){
    var py2=y+j2;if(py2<0||py2>=240)continue;
    var dy3=py2-cy,dy22=dy3*dy3,row2=py2*30,brow=BAYER8[py2&7];
    for(var i3=0;i3<w;i3++){
      var px2=x+i3;if(px2<0||px2>=240)continue;
      var dx2=px2-cx,d2=Math.sqrt(dx2*dx2+dy22)/r;
      var fall2=d2>=1?0:(1-d2),tone2=base+peak*fall2*fall2*(1.7-0.7*fall2);
      var idx2=row2+(px2>>3),m2=0x80>>(px2&7);
      if(tone2*64>brow[px2&7])fb[idx2]|=m2;else fb[idx2]&=~m2;
      this.pixelsPlotted++;
    }
  }
};

/* Torch-lit stone pool: an irregular ellipse of masonry dissolving
   into black. Tone = torch falloff x pool-edge fade, modulated by
   stone courses (mortar joints + per-block tone) that scroll with
   the tower. Bayer8 thresholded, pure black/white out. On ESP32
   this is row spans + a falloff LUT, same maths. */
Display240.prototype.ditherStonePool=function(cx,cy,rx,ry,tx,ty,scrollX,scrollY){
  this.drawCalls++;
  var fb=this.fb,key=cx+','+cy+','+rx+','+ry+','+tx+','+ty;
  if(!this._poolBase||this._poolKey!==key){
    /* static light/edge falloff precomputed once (LUT on ESP32);
       per frame only the scrolling masonry modulation runs */
    this._poolKey=key;this._poolBase=new Float32Array(240*240);
    for(var y=0;y<240;y++)for(var x=0;x<240;x++){
      var dx=(x-cx)/rx,dy=(y-cy)/ry,d2=dx*dx+dy*dy,tone=-1;
      if(d2<=1.15){
        var hn=Math.imul((x>>4)+1,374761393)^Math.imul((y>>4)+1,668265263);
        hn=Math.imul(hn^(hn>>>13),1274126177);hn=(hn^(hn>>>16))>>>0;
        var edge=0.92+(hn%100)/100*0.16;
        if(d2<=edge*edge){
          var lx=x-tx,ly=y-ty,ld=Math.sqrt(lx*lx+ly*ly)/116;
          var light=ld>=1?0:(1-ld);light=light*light*(1.6-0.6*light);
          tone=(0.005+0.215*light)*Math.pow(Math.max(0,1.0-d2),0.55)*1.12;
          var ph=Math.imul(x+1,374761393)^Math.imul(y+1,668265263);
          ph=Math.imul(ph^(ph>>>13),1274126177);ph=(ph^(ph>>>16))>>>0;
          tone+=(ph%100)/100*0.025-0.012;
        }
      }
      this._poolBase[y*240+x]=tone;
    }
  }
  var base=this._poolBase;
  for(var y2=0;y2<240;y2++){
    var row=y2*30,brow=BAYER8[y2&7];
    var course=Math.floor((y2-scrollY)/22);
    var mortarY=((y2-scrollY)%22+22)%22<2;
    for(var x2=0;x2<240;x2++){
      var t=base[y2*240+x2];if(t<0)continue;
      var bx=x2-scrollX+((course&1)*22),block=Math.floor(bx/44);
      var bh=Math.imul(block+7,2246822519)^Math.imul(course+3,3266489917);
      bh=Math.imul(bh^(bh>>>13),668265263);bh=(bh^(bh>>>16))>>>0;
      t+=(bh%100)/100*0.16-0.07;
      if(mortarY||((bx%44)+44)%44<2)t*=0.06;
      var idx=row+(x2>>3),m=0x80>>(x2&7);
      if(t*64>brow[x2&7])fb[idx]|=m;else fb[idx]&=~m;
      this.pixelsPlotted++;
    }
  }
};
/* Thick limb: filled discs stepped along the segment, so diagonal
   legs/arms get a true round-capped stroke (firmware: same loop). */
Display240.prototype.drawLimb=function(x0,y0,x1,y1,width,c,tone){
  this.drawCalls++;
  var fb=this.fb,dist=Math.max(1,Math.hypot(x1-x0,y1-y0)),steps=Math.ceil(dist);
  var r=Math.max(1,Math.round(width/2)),solid=(tone===undefined||tone>=1);
  for(var i=0;i<=steps;i++){
    var x=Math.round(x0+(x1-x0)*i/steps),y=Math.round(y0+(y1-y0)*i/steps);
    for(var oy=-r;oy<=r;oy++){
      var py=y+oy;if(py<0||py>=240)continue;
      var w=Math.floor(Math.sqrt(Math.max(0,r*r-oy*oy))),row=py*30;
      for(var px=x-w;px<=x+w;px++){
        if(px<0||px>=240)continue;
        if(!solid&&tone*16<=BAYER[py&3][px&3])continue;
        var idx=row+(px>>3),m=0x80>>(px&7);
        if(c)fb[idx]|=m;else fb[idx]&=~m;
        this.pixelsPlotted++;
      }
    }
  }
};
/* Tapered limb: same disc-stepping, but the disc radius eases
   from w0 to w1 along the segment, so a leg can be slim at the
   ankle and only a little fuller at the thigh instead of one
   uniform chunky stroke. Float centres + a true radius test
   keep sub-pixel widths honest at 1-bit (firmware: same loop
   with a radius LUT). */
Display240.prototype.drawTaperedLimb=function(x0,y0,x1,y1,w0,w1,c,tone){
  this.drawCalls++;
  var fb=this.fb,dist=Math.max(1,Math.hypot(x1-x0,y1-y0));
  var steps=Math.ceil(dist*2),solid=(tone===undefined||tone>=1);
  for(var i=0;i<=steps;i++){
    var t=i/steps;
    var x=x0+(x1-x0)*t,y=y0+(y1-y0)*t,r=(w0+(w1-w0)*t)/2;
    var ri=Math.ceil(r);
    for(var py=Math.floor(y-ri);py<=Math.ceil(y+ri);py++){
      if(py<0||py>=240)continue;
      var dy=py-y,row=py*30;
      for(var px=Math.floor(x-ri);px<=Math.ceil(x+ri);px++){
        if(px<0||px>=240)continue;
        var dx=px-x;
        if(dx*dx+dy*dy>r*r+0.35)continue;
        if(!solid&&tone*16<=BAYER[py&3][px&3])continue;
        var idx=row+(px>>3),m=0x80>>(px&7);
        if(c)fb[idx]|=m;else fb[idx]&=~m;
        this.pixelsPlotted++;
      }
    }
  }
};
Display240.prototype.fillEllipse=function(cx,cy,rx,ry,c,tone){
  this.drawCalls++;
  for(var y=-ry;y<=ry;y++){
    var w=Math.floor(rx*Math.sqrt(Math.max(0,1-(y*y)/(ry*ry))));
    this._hline(cx-w,cy+y,2*w+1,c,tone);
  }
};
Display240.prototype.drawEllipseArc=function(cx,cy,rx,ry,a0,a1,c,thick,tone){
  this.drawCalls++;
  var steps=Math.max(24,Math.floor((rx+ry)*3)),r=Math.floor((thick||1)/2);
  for(var i=0;i<=steps;i++){
    var a=a0+(a1-a0)*i/steps;
    var x=Math.round(cx+rx*Math.cos(a)),y=Math.round(cy+ry*Math.sin(a));
    for(var oy=-r;oy<=r;oy++)for(var ox=-r;ox<=r;ox++)this._tone(x+ox,y+oy,c,tone);
  }
};
Display240.prototype.fillTriangle=function(x0,y0,x1,y1,x2,y2,c,tone){
  this.drawCalls++;
  var minY=Math.min(y0,y1,y2),maxY=Math.max(y0,y1,y2);
  function edge(ax,ay,bx,by,y){
    if(ay===by)return null;
    var t=(y-ay)/(by-ay);
    return (t<0||t>1)?null:ax+t*(bx-ax);
  }
  for(var y=minY;y<=maxY;y++){
    var xs=[edge(x0,y0,x1,y1,y),edge(x1,y1,x2,y2,y),edge(x2,y2,x0,y0,y)]
      .filter(function(v){return v!==null;});
    if(xs.length>=2)this._hline(Math.round(Math.min.apply(null,xs)),y,
      Math.round(Math.max.apply(null,xs))-Math.round(Math.min.apply(null,xs))+1,c,tone);
  }
};
/* 1-bit bitmap blit. bmp/mask are bit-packed MSB-first, row stride
   ceil(w/8) — identical layout to a PROGMEM array on ESP32.
   With a mask, mask=0 pixels are transparent; bitmap bit picks colour.
   tone<1 Bayer-skips white pixels (dim sprite, still pure B/W). */
Display240.prototype.drawBitmap=function(x,y,bmp,w,h,c,mask,tone){
  this.drawCalls++;x|=0;y|=0;
  var stride=(w+7)>>3;
  for(var j=0;j<h;j++)for(var i=0;i<w;i++){
    var byte=bmp[j*stride+(i>>3)],bit=(byte>>(7-(i&7)))&1;
    if(mask){
      var m=(mask[j*stride+(i>>3)]>>(7-(i&7)))&1;
      if(!m)continue;
      this._tone(x+i,y+j,bit?c:(c?0:1),bit?tone:undefined);
    }else if(bit)this._tone(x+i,y+j,c,tone);
  }
};
/* Blit a horizontal band of a bitmap (srcY..srcY+rows). Lets the
   hero's ears lag the torso by a pixel or two while stepping. */
Display240.prototype.drawBitmapRegion=function(x,y,bmp,w,h,srcY,rows,c,mask,tone){
  this.drawCalls++;x|=0;y|=0;
  var stride=(w+7)>>3,fb=this.fb,solid=(tone===undefined||tone>=1);
  for(var j=0;j<rows;j++){
    var sj=srcY+j,py=y+j;if(sj<0||sj>=h||py<0||py>=240)continue;
    var row=py*30,srow=sj*stride;
    for(var i=0;i<w;i++){
      var px=x+i;if(px<0||px>=240)continue;
      var bit=(bmp[srow+(i>>3)]>>(7-(i&7)))&1;
      if(mask&&!((mask[srow+(i>>3)]>>(7-(i&7)))&1))continue;
      if(!mask&&!bit)continue;
      var col=mask?(bit?c:(c?0:1)):c;
      if(bit&&!solid&&tone*16<=BAYER[py&3][px&3])continue;
      var idx=row+(px>>3),m=0x80>>(px&7);
      if(col)fb[idx]|=m;else fb[idx]&=~m;
      this.pixelsPlotted++;
    }
  }
};
Display240.prototype.drawBitmapScaled=function(x,y,bmp,w,h,dw,dh,c,mask,tone){
  this.drawCalls++;x|=0;y|=0;dw|=0;dh|=0;
  var stride=(w+7)>>3;
  for(var j=0;j<dh;j++){
    var sj=Math.floor(j*h/dh);
    for(var i=0;i<dw;i++){
      var si=Math.floor(i*w/dw);
      var bit=(bmp[sj*stride+(si>>3)]>>(7-(si&7)))&1;
      if(mask){
        var m=(mask[sj*stride+(si>>3)]>>(7-(si&7)))&1;
        if(!m)continue;
        this._tone(x+i,y+j,bit?c:(c?0:1),bit?tone:undefined);
      }else if(bit)this._tone(x+i,y+j,c,tone);
    }
  }
};
Display240.prototype.textWidth=function(str,scale){
  return str.length?str.length*6*(scale||1)-(scale||1):0;
};
Display240.prototype.drawText=function(x,y,str,c,scale,tone){
  this.drawCalls++;scale=scale||1;
  str=String(str); /* case preserved: lowercase glyphs exist */
  for(var n=0;n<str.length;n++){
    var glyph=FONT[str[n]]||FONT[' '];
    for(var row=0;row<7;row++)for(var col=0;col<5;col++){
      if((glyph[row]>>(4-col))&1){
        for(var oy=0;oy<scale;oy++)for(var ox=0;ox<scale;ox++)
          this._tone(x+n*6*scale+col*scale+ox,y+row*scale+oy,c,tone);
      }
    }
  }
};
Display240.prototype.drawCenteredText=function(cx,y,str,c,scale,tone){
  this.drawText(Math.round(cx-this.textWidth(str,scale)/2),y,str,c,scale,tone);
};
var POPCOUNT=new Uint8Array(256);
for(var _i=0;_i<256;_i++)POPCOUNT[_i]=(_i&1)+POPCOUNT[_i>>1];
Display240.prototype.whitePixels=function(){
  var n=0;for(var i=0;i<7200;i++)n+=POPCOUNT[this.fb[i]];return n;
};

/* =====================================================================
   LAYER 2 — PRESENTATION (ST7789 emulation)
   Blits the framebuffer via ImageData. Strictly black/white output,
   integer CSS scaling, optional scanline/tearing transfer simulation.
   ===================================================================== */
var cv=document.getElementById('c'),ctx=cv.getContext('2d');
ctx.imageSmoothingEnabled=false;
var img=ctx.createImageData(240,240);
var presenter={
  displayed:new Uint8Array(7200),  /* what the panel currently shows */
  prevFb:new Uint8Array(7200),     /* last frame, for dirty-row count */
  tearing:false,transfer:null,     /* {from,to,start,ms} */
  spiMHz:40,dirtyRows:240,scale:1,
  present:function(fb,now){
    var dirty=0;
    for(var y=0;y<240;y++){
      for(var i=0;i<30;i++)if(fb[y*30+i]!==this.prevFb[y*30+i]){dirty++;break;}
    }
    this.dirtyRows=dirty;
    this.prevFb.set(fb);
    if(this.tearing&&dirty>0){
      this.transfer={from:new Uint8Array(this.displayed),to:new Uint8Array(fb),
        start:now,ms:this.spiMs(115200)};
    }else{
      this.transfer=null;this.displayed.set(fb);this.blit();
    }
  },
  update:function(now){ /* called every rAF: advance the SPI scan */
    var scan=document.getElementById('scan');
    if(!this.transfer){scan.style.display='none';return;}
    var t=this.transfer;
    var rows=Math.min(240,Math.floor((now-t.start)/t.ms*240));
    for(var y=0;y<240;y++){
      var src=y<rows?t.to:t.from;
      this.displayed.set(src.subarray(y*30,y*30+30),y*30);
    }
    this.blit();
    if(rows>=240){this.transfer=null;scan.style.display='none';}
    else{scan.style.display='block';scan.style.top=(rows*this.scale)+'px';}
  },
  blit:function(){
    var d=img.data,fb=this.displayed;
    for(var y=0;y<240;y++)for(var x=0;x<240;x++){
      var v=((fb[y*30+(x>>3)]>>(7-(x&7)))&1)?255:0;
      var o=(y*240+x)*4;
      d[o]=v;d[o+1]=v;d[o+2]=v;d[o+3]=255;
    }
    ctx.putImageData(img,0,0);
  },
  spiMs:function(bytes){return bytes*8/(this.spiMHz*1000);} /* bytes -> ms */
};

/* =====================================================================
   SPRITES — PROGMEM-style 1-bit bitmaps
   Hero: approved v6 bitmaps + masks; IK legs/shorts/coat-tail animated below row 45.
   Barrel: generated once into bitmaps (3 tilts x 48 roll phases),
   exactly the tables you'd paste into firmware.
   ===================================================================== */
function makeBarrelSprite(tilt,roll){
  /* Side-on cylinder like the original: ringed end face at the
     left, stave body bulging right, two black hoops, baked
     dither shading on the lower third. Not solid white -- a
     solid ball reads as a beach ball at 1-bit.
     roll is a continuous angle (radians), driven by travel
     distance / radius in step(), so the barrel genuinely rolls
     as it falls: stave seams are projected around the cylinder
     (sin of their angle -- they travel down the front face,
     bunching toward the top/bottom edges and wrapping around
     the back), one stave carries sparse flecks so a shading
     band travels with it, the end-face plank seams and bolts
     rotate, and a rivet rides each hoop. Same silhouette and
     mask at every phase -- only the surface markings move. */
  var W=46,H=32,stride=(W+7)>>3;
  var bmp=new Uint8Array(stride*H),mask=new Uint8Array(stride*H);
  function set(x,y,v){
    if(x<0||x>=W||y<0||y>=H)return;
    mask[y*stride+(x>>3)]|=0x80>>(x&7);
    if(v)bmp[y*stride+(x>>3)]|=0x80>>(x&7);
    else bmp[y*stride+(x>>3)]&=~(0x80>>(x&7));
  }
  var cy=16,ex=Math.round(6+tilt*4),rx=Math.round(5+tilt*2.5),ry=12;
  function halfH(x){
    var t=Math.max(0,Math.min(1,(x-6)/38));
    return 11+4.2*Math.sin(Math.PI*t);
  }
  var seams=[];                       /* 8 staves; front ones visible */
  for(var sk=0;sk<8;sk++){
    var sth=roll+sk*Math.PI/4;
    if(Math.cos(sth)>0.18)seams.push(sth);
  }
  for(var y=0;y<H;y++)for(var x=0;x<W;x++){
    var inFace=Math.pow((x-ex)/rx,2)+Math.pow((y-cy)/ry,2)<=1;
    var inBody=x>=6&&x<=44&&Math.abs(y-cy)<=halfH(x);
    if(!inFace&&!inBody)continue;
    var v=1,dy=y-cy;
    if(inBody){
      if(Math.abs(dy)>halfH(x)-1.6)v=0;            /* curved outline */
      else if(dy>halfH(x)*0.45&&(x+y)%2===0)v=0;   /* lower-third dither */
      else if(dy>halfH(x)*0.05&&(x*2+y)%4===0)v=0; /* mid shading flecks */
      /* one flecked stave: a shading band that travels down the
         front face with the roll and wraps around the back */
      var sn=Math.max(-1,Math.min(1,dy/(halfH(x)-1)));
      var stave=Math.floor((Math.asin(sn)-roll)/(Math.PI/4));
      if(((stave%8)+8)%8===0&&(x+2*y)%5===0)v=0;
      var hoopCurve=Math.round(Math.pow(Math.abs(dy)/15,2)*2);
      if(Math.abs(x-(19+hoopCurve))<=1||Math.abs(x-(33+hoopCurve))<=1)v=0;
      if(x===21+hoopCurve||x===35+hoopCurve)v=1;   /* hoop highlight edge */
      for(var si=0;si<seams.length;si++){           /* stave seams */
        var sy=cy+Math.round(Math.sin(seams[si])*(halfH(x)-2.5));
        if(y===sy&&x>ex+rx-1)v=0;
      }
      if(x>=43-Math.round(Math.abs(dy)/5))v=0;      /* far rim curve */
    }
    if(inFace&&x<=ex+rx){
      var fe=Math.pow((x-ex)/rx,2)+Math.pow(dy/ry,2);
      v=1;
      if(fe>0.70)v=0;                              /* rim */
      else if(fe>0.44&&fe<=0.52&&(x+y)%2===0)v=0;  /* inner ring */
      else if(dy>4&&(x+y)%2===0)v=0;               /* face shading */
      if(fe<=0.44){                                /* plank seams rotate */
        var pp=((x-ex)/rx)*Math.cos(roll)+(dy/ry)*Math.sin(roll);
        if((Math.abs(pp)<0.07||Math.abs(Math.abs(pp)-0.45)<0.07)
           &&(x+y)%2===0)v=0;
      }
      if(fe<=0.06)v=0;                             /* hub */
    }
    set(x,y,v);
  }
  for(var k=0;k<4;k++){                            /* rotating plank bolts */
    var a=roll+k*Math.PI/2+0.4;
    var bx=Math.round(ex+Math.cos(a)*rx*0.55),by=Math.round(cy+Math.sin(a)*ry*0.55);
    set(bx,by,0);set(bx+1,by,0);set(bx,by+1,0);
  }
  [19,33].forEach(function(hx){                    /* hoop rivets ride round */
    for(var rk=0;rk<2;rk++){
      var rth=roll+1.1+rk*Math.PI;
      if(Math.cos(rth)<=0.15)continue;             /* on the back: hidden */
      var rdy=Math.round(Math.sin(rth)*11);
      var rcx=hx+Math.round(Math.pow(Math.abs(rdy)/15,2)*2);
      set(rcx,cy+rdy,1);set(rcx,cy+rdy+1,1);
    }
  });
  return{w:W,h:H,bmp:bmp,mask:mask};
}
/* 48 phases = 7.5 degrees a step: seams move ~1-2px per phase,
   a new phase every ~2-3 frames at normal barrel speed. */
var BARREL_PHASES=48;
var BARREL_SPRITES=[0.25,0.55,0.9].map(function(tilt){
  var phases=[];
  for(var i=0;i<BARREL_PHASES;i++)
    phases.push(makeBarrelSprite(tilt,i*2*Math.PI/BARREL_PHASES));
  return phases;
});

/* Hero: the APPROVED v6 bunny (art/sprites6/raw_frame0..3, user-
   approved design), embedded as 1-bit bitmaps + silhouette masks,
   hex-packed PROGMEM-style. Solid torso/head, two big black shade
   lenses, upright clean ears, muzzle, smooth black coat, teardrop
   torch flame. The bitmap carries rows 0..45 (upper body); legs,
   shorts and coat tail below that are animated per frame by the
   IK gait, so he walks instead of sliding as a sticker. Mask =
   white pixels + hand-filled black masses (coat/shades/shorts),
   which flood-fill alone cannot close at this size. */
function hexBytes(hex){
  var out=new Uint8Array(hex.length/2);
  for(var i=0;i<out.length;i++)out[i]=parseInt(hex.substr(i*2,2),16);
  return out;
}
var HERO_SPRITES=[
{w:59,h:64,bmp:hexBytes('00400000000000000060000000000000003000000000000000300007800000000060000d8000000000e000030000000003e0000f0c00000007e0001ec40000000fe000bdbc0000001fc001f8fc0000003fe00175f80000003fe0016ff00000007fe002dbe00000007fe002d7c0000000fff002f780000000fff802af00000000fff8032e00000000fff801dc000000007ff001dc000000007fe0003e000000003fe073f3000000001c00df7d800000000c410c1e800000000c63001f4000000004630000600000000623081c2000000002211c3fb00000000200ffff2000000000f0c3ff7000000001fc07fe0e00000001f807f80300000001fc07e38000000001ff803bc030000000ffe0a7e0180000004ffecff00c00000067fefff00300000001fefffc03000000007cfdfc00e000000000c7fe0070000000001ffe0018e00000000fff000fa00000000fff80002000000001e0400020000000000040002000000038004000600000007c00400060000000000000004000000000000000c0000000000000008000000000000001800000000000000100000000000000000000000000000004000000000000000c000000000000009800000000000000e00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000'),mask:hexBytes('00400000000000000060000000000000003000000000000000300007800000000060000f8000000000e000030000000003e0000f0c00000007e0001fc40000000fe000bffc0000001fc001fffc0000003fe001fff80000003fe001fff00000007fe003ffe00000007fe003ffc0000000fff003ff80000000fff803ff00000000fff803fe00000000fff801fc000000007ff001fc000000007fe0003e000000003fe0fffff00000001c00fffff00000000c41fffff00000000c63fffff00000000463fffff00000000623fffff00000000221fffff00000000200ffff2000000000f0c3ff7000000001fc07fe7e00000001f807f83b00000001fc07e3be00000001ff803bffb0000000ffe0bfffd80000004ffefffffc00000067fefffffb00000001feffffff000000007cffffffe000000000c7fffff0000000001ffffff8e00000000fffffffa0000001ffffffffe0000001ffffffffe0000001ffffffffe0000001ffffffffe0000001ffffffffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffc0000000000000ff80000000000000ff80000000000000ff00000000000000fe0000000000000080000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')},
{w:59,h:64,bmp:hexBytes('00600000000000000030000000000000003000000000000000300007800000000070000d8000000001f000030000000003f0000f0c00000003e0005ec400000007e000fdbc0000000fe001fbfc0000003fe00177f80000003fe0016ff00000007fe002cbe00000007fe002d7c0000000fff002f780000000fff802af00000000fff803ae00000000fff801de000000007ff001dc000000007ff0003e000000003fe073fb000000000c00df7f800000000c218c1e800000000461000f40000000046100006000000006210c1c3000000003218c3fb00000000200ffff300000000070c3ff7000000001fc03fe0e00000001fc07f80300000001fe03e18000000001ff803bc030000000fff0b7e0180000004ffecff00c00000077fefff80300000000fefefc03000000007cfdfc00e000000000c7fe0070000000000ffe0018e00000000fff000fa000000007ff80002000000001e0400020000000000040002000000038004000600000007c00400060000000000000004000000000000000c0000000000000008000000000000001800000000000000300000000000000020000000000000004000000000000000c000000000000009800000000000000e00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000'),mask:hexBytes('00600000000000000030000000000000003000000000000000300007800000000070000f8000000001f000030000000003f0000f0c00000003e0005fc400000007e000fffc0000000fe001fffc0000003fe001fff80000003fe001fff00000007fe003ffe00000007fe003ffc0000000fff003ff80000000fff803ff00000000fff803fe00000000fff801fe000000007ff001fc000000007ff0003e000000003fe0fffff00000000c00fffff00000000c21fffff00000000461fffff00000000461fffff00000000621fffff00000000321fffff00000000200ffff300000000070c3ff7000000001fc03fe7e00000001fc07f83b00000001fe03e1be00000001ff803bffb0000000fff0bfffd80000007ffefffffc00000077fefffffb00000000feffffff000000007cffffffe000000000c7fffff0000000000ffffff8e00000000fffffffa0000001ffffffffe0000001ffffffffe0000001ffffffffe0000001ffffffffe0000001ffffffffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffc0000000000000ff80000000000000ff80000000000000ff00000000000000fe0000000000000080000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')},
{w:59,h:64,bmp:hexBytes('00000000000000000020000000000000002000000000000000200007800000000060000d8000000000e0001b0000000003e0000f1c00000007e0005ec400000007e000fdbc0000001fc001fbfc0000003fe00176f80000003fe0016ff00000007fe002dbe00000007fe002d7c0000000fff002f780000000fff802af00000000fff803ae00000000fff801de000000007ff001dc000000007fe0003e000000003fe073fb000000000c00de7f800000000c010c1ec00000000c03001f4000000004030000600000000601081c2000000002019c3fb00000000200ffff2000000000f0c3ff7000000001fc37fe0e00000001f837f80300000001fc07e38000000001ff803bc030000000ffe0b7e0180000004ffccff00c00000067fdfff00300000001fcfffc03000000007dfdfc00e000000000c7fe0070400000001ffe0018e00000000fff000fa00000000fff80002000000001e0400020000000000040002000000078004000600000007800400060000000000000004000000000000000c0000000000000008000000000000001800000000000000100000000000000000000000000000004000000000000000c000000000000009800000000000000e00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000'),mask:hexBytes('00000000000000000020000000000000002000000000000000200007800000000060000f8000000000e0001f0000000003e0000f1c00000007e0005fc400000007e000fffc0000001fc001fffc0000003fe001fff80000003fe001fff00000007fe003ffe00000007fe003ffc0000000fff003ff80000000fff803ff00000000fff803fe00000000fff801fe000000007ff001fc000000007fe0003e000000003fe0fffff00000000c00fffff00000000c01fffff00000000c03fffff00000000403fffff00000000601fffff00000000201fffff00000000200ffff2000000000f0c3ff7000000001fc37fe7e00000001f837f83b00000001fc07e3be00000001ff803bffb0000000ffe0bfffd80000004ffcfffffc00000067fdfffffb00000001fcffffff000000007dffffffe000000000c7fffff0400000001ffffff8e00000000fffffffa0000001ffffffffe0000001ffffffffe0000001ffffffffe0000001ffffffffe0000001ffffffffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffc0000000000000ff80000000000000ff80000000000000ff00000000000000fe0000000000000080000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')},
{w:59,h:64,bmp:hexBytes('00600000000000000030000000000000003000000000000000300007800000000070000d8000000000f0001b0000000003f0000f0c00000007e0001ec40000000fe000bdbc0000001fe001fb7c0000003fe00177f80000003fe0016df00000007fe002cbe00000007fe002d7c0000000fff002f780000000fff802af00000000fff803ae00000000fff801de000000007ff001dc000000007fe0003e000000003fe073fb000000000c00df7f800000000c618c1ec00000000c63001f40000000046300002000000006210c1c3000000002210c3f900000000200ffff300000000070c3ff7800000001fc03fe0e00000001f807f80300000001fe03e18000000001ff801bc030000000fff0b7e0180000004ffecff00c00000077fefff80300000000fefefc03000000007cfdfc00e000000000c7fe0070400000000ffe0018e00000000fff000fa00000000fff80002000000001e0400020000000000040002000000038004000600000007c00400060000000000000004000000000000000c0000000000000008000000000000001800000000000000100000000000000000000000000000004000000000000000c000000000000009800000000000000e00000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000'),mask:hexBytes('00600000000000000030000000000000003000000000000000300007800000000070000f8000000000f0001f0000000003f0000f0c00000007e0001fc40000000fe000bffc0000001fe001fffc0000003fe001fff80000003fe001fff00000007fe003ffe00000007fe003ffc0000000fff003ff80000000fff803ff00000000fff803fe00000000fff801fe000000007ff001fc000000007fe0003e000000003fe0fffff00000000c00fffff00000000c61fffff00000000c63fffff00000000463fffff00000000621fffff00000000221fffff00000000200ffff300000000070c3ff7800000001fc03fe7e00000001f807f83b00000001fe03e1be00000001ff801bffb0000000fff0bfffd80000007ffefffffc00000077fefffffb00000000feffffff000000007cffffffe000000000c7fffff0400000000ffffff8e00000000fffffffa0000001ffffffffe0000001ffffffffe0000001ffffffffe0000001ffffffffe0000001ffffffffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffe0000000000000ffc0000000000000ff80000000000000ff80000000000000ff00000000000000fe0000000000000080000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000')}
];
/* Fall variants of the hero bitmaps: the torch (flame/cup/handle,
   sprite x<15) and the holding arm (diagonal band below it) are
   removed from the MASK, so those pixels are never drawn at all
   and the wall/stairs show through where they were. The old code
   erased them after blitting with a solid black fillRect -- that
   was the black rectangle glitch beside the falling bunny.
   On ESP32 these are just four more PROGMEM tables. */
var FALL_HERO_SPRITES=HERO_SPRITES.map(function(spr){
  var stride=(spr.w+7)>>3;
  var bmp=new Uint8Array(spr.bmp),mask=new Uint8Array(spr.mask);
  for(var y=0;y<spr.h;y++)for(var x=0;x<spr.w;x++){
    var torch=x<15&&y<36;
    var arm=y>=26&&y<=38&&x<14+(y-26)*1.15;
    if(torch||arm){
      mask[y*stride+(x>>3)]&=~(0x80>>(x&7));
      bmp[y*stride+(x>>3)]&=~(0x80>>(x&7));
    }
  }
  return{w:spr.w,h:spr.h,bmp:bmp,mask:mask};
});
/* Animated variants: the FLAME (sprite x<16, rows 0..20) and the
   COAT/CAPE mass (x>=44, rows 33+) are cut out of the mask, so
   those regions are redrawn procedurally every frame -- a
   volumetric flickering flame and a rippling cape -- while the
   approved face, ears, shades, torso, arm and torch handle in
   the bitmap stay pixel-for-pixel untouched. The fall variant
   keeps the torch/arm cut-out and only frees the cape. */
function animHeroSprite(spr,cutFlame){
  var stride=(spr.w+7)>>3;
  var bmp=new Uint8Array(spr.bmp),mask=new Uint8Array(spr.mask);
  for(var y=0;y<spr.h;y++)for(var x=0;x<spr.w;x++){
    var flame=cutFlame&&x<16&&y<21;
    var cape=y>=33&&x>=44;
    if(flame||cape){
      mask[y*stride+(x>>3)]&=~(0x80>>(x&7));
      bmp[y*stride+(x>>3)]&=~(0x80>>(x&7));
    }
  }
  return{w:spr.w,h:spr.h,bmp:bmp,mask:mask};
}
var ANIM_HERO_SPRITES=HERO_SPRITES.map(function(s){return animHeroSprite(s,true);});
var ANIM_FALL_SPRITES=FALL_HERO_SPRITES.map(function(s){return animHeroSprite(s,false);});

/* =====================================================================
   LAYER 3 — GAME (logic unchanged; rendering only via engine API)
   Hero stands on step j=0, fixed on screen. World step n sits at
   relative index j=n-h. Higher steps wrap around the tower.
   ===================================================================== */
var disp=new Display240();
var CX=161,R=106,STEP_A=0.20,STEP_H=15,HERO_A=0.10,FEET_Y=192;
var state='intro',h=0,height=0,best=0,barrels=[],spawnT=3.2;
var introStart=null,INTRO_DUR=11.55,introSkipAt=0; /* once per load;
   resolve into the title framing ends 11.25, then a short held
   settle on the title frame itself before the state flips */
var holdDir=0,keys={},prevH=0,lastDh=0,deadT=0,retryAccum=0,titleAccum=0,warned=false,nowMs=0;
var lastRenderMs=0,lastDrawCalls=0,lastPlotted=0;
/* gait: walkW blends idle stance <-> stepping; velSm is signed
   climb speed in steps/sec, smoothed, for flame lag / settle. */
var walkW=0,velSm=0,duckSm=0,frozen=false;
var particles=[],nearMissT=-9999,earBendT=-9999,floorBannerT=-9999,lastFloor=0,lastStepI=0,deathCause='A ROLLING BARREL';
var deathFb=null; /* exact impact frame, captured at contact, shown inverted */

function setStatus(s){document.getElementById('status').textContent=s;}
function reset(){
  if(typeof lab!=='undefined'&&lab.active){resetLabDemo();return;}
  h=0;prevH=0;height=0;barrels=[];spawnT=2.6;resetTraps();warned=false;walkW=0;velSm=0;duckSm=0;particles=[];lastFloor=0;lastStepI=0;deathFb=null;earBendT=-9999;
  state='play';setStatus('Climbing…');}
function die(cause){state='dead';deadT=nowMs;retryAccum=0;fallDeath=false;deathCause=cause||'A ROLLING BARREL';
  deathFb=null; /* render() this same tick draws the contact frame,
                   captures it into deathFb and inverts it -- no
                   knockback, no barrel rolling past, no delay */
  setStatus(typeof lab!=='undefined'&&lab.active
    ?'Dead by '+deathCause.toLowerCase()+'. Circle or tap to retry this trap; centre button or Esc for the title screen.'
    :'Dead by '+deathCause.toLowerCase()+' at '+Math.floor(height)+'m. Circle or tap to retry; centre button or Esc for the title screen.');}
/* Back to the full-screen title/start screen. Only reachable
   from game over (pad centre tap / Esc while dead), so it can
   never interrupt a run. Best score is kept; the next start
   begins a fresh run from the bottom. In the Lab it exits
   the Lab as well. */
function goToTitle(){
  if(typeof lab!=='undefined'&&lab.active){exitLab();return;}
  h=0;prevH=0;height=0;barrels=[];spawnT=3.2;resetTraps();warned=false;
  walkW=0;velSm=0;duckSm=0;particles=[];lastFloor=0;lastStepI=0;
  deathFb=null;fallDeath=false;heroFallY=0;retryAccum=0;titleAccum=0;
  titleStart=null;state='title';
  setStatus('Circle clockwise to start. Centre tap replays the intro.');
}
/* ---- TITLE SCREEN: full-frame 240x240 composition from the
   supplied square reference, white-on-black, no game scene
   behind it. Adapted at final size (artwork 240x208, prompt
   below) and split into layered 1-bit bitmaps so each element
   animates in the framebuffer: dithered
   clouds drifting in opposite layers, tower halo ring bobbing
   with rotating gaps, blackletter lettering rising in with a
   periodic shine sweep, caped bunny bobbing on its ruined
   bridge (cape fluttering in bands, ear twitch), twinkling
   stars, rising embers, pulsing prompt. Cloud interiors are
   re-dithered from the reference coverage so they stay
   dithered grey instead of solid blobs. All layers are
   bit-packed PROGMEM-style bitmaps like the hero sprites. */
var TITLE_LAYERS={
  topCloud:{x:36,y:41,w:83,h:29,bmp:hexBytes('00000200000000000000000000000000000000000000000000000000000000000000000003f80000000000000000001fff0000000000000000003b4bc00000000000000000eeb5e0000000000000001cd14a70000000000000087faab4b000000000000011e294085bc0000000000023ad6a88aff0000000000005801000403c00000000000e42082a022e0000000000100000040007000000000028000008000980000000000000000000038000000000400000200021ff00000000000000000002edc000000800000000000492e00000000000000000020434000000000000000000025e0000000000000000000003800000000000008002280580000000000003f0000000400000000000063c000000a60000000000090c0000000a0080000000228bc00000882000000000014020000000000000000028a40800000000')},
  botCloud:{x:72,y:159,w:164,h:37,bmp:hexBytes('000000000000000000003e0000000000000000000000000000000000000001ff803c001ffe000000000000000000000000000007ffe1ff80fe27e0000000000000000000000000000f11f3ffe3e000f0000000000000000000000000003eaabfaaff80003c000000000000000000000000007d555f557c00000e000000000000000000000000006aaaaaaff8000003000000000000000000000007f8f111113ff000040180000000000000000000003ffffaaaaafe60004b618000000000000000000001f807fd4545e0c00024a0c000000000000000000003c0001eaaab8180024b7bffc00000000000000000060000079117070010049dfff800000000000000001c000a4beaae0f000aa8afe07e000000000000000030004124f5fe1c0040402e000780000000000000006000b2207bfe3e01a4a0980001c000000000000000c00240483780300042012000006000000000000000c0008924be00e00224004000297000000000000001800012527c03e0000000000000b00000000000000380126927e80e000240000000296800000000000003000492930018000400000000009a00800fe00000030012492c006000080000001000a58000fff8000ffe0004801000c000000000000000024083f4be003ebe00002020008000000000000000022007490b80e0000010010001000000000000000000208c2493c1800000249280000000000000000000001010000cc300000000000000000000000000000000008200927f0000000000000000000000000000000000012410378000000000000000000000000000000000008a6880c000000000000000000000000000000000000400002000000000000000000000000000000000822220000000000000000000000000000000000000010000000000000000000000000000000000000000000000000000080000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000200000000000000000000000000000')},
  tower:{x:142,y:24,w:98,h:96,bmp:hexBytes('000000000000040000000000000000000000000c0000000000000000000000400c0000000000000000000000600c0000000000000000000000600e0000000000000000000000601e0000000000000000000000603e0000000000000000000000703e0000000000000000000000707e0000000000000000000000707e0000000000000000000000f07e0000000000000000000038fc7e00000000000000000003e0fe7e3000000000000000000600fffe1fc0000000000000000000fffe00f8000000000000000000fffe0000000000000000000000fffe0000000000000000000000fffe0000000000000000000000fffe0000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000000e0000000000000000008000ffc0000000000000000000ffff8000000000000000000018fffe0000000000000000000018fffe0000000000000000000018fffe0000000000000000000038fffe0800000000000000000038fffe180000000000000000003cfffe1c0000000000000000003cfffe1c0000000000000000003cfffe3c0000000000000000007cfffe3c0000000000000000007cfffe3c0000000000000000007cf1ff3c0000000000000000007cf1ffbc0000000000000000007ff1fffc0000000000000000007ff1fffc0000000000000000c07ff19ffc0000000000000000c07ff19ffc0000000000000001e07ff19ffc0000000000000001e07ff19ffc0000000000000001e3fff01ffc0000000000000001e3fff01ffc0000000000000003e7fff01ffc00000000000007fbe7fff01ffc0000000000001e1fffffe01ffc1000000000007007ffffc01ffc300000000000c03fffffc03ffc30000000000180f07fe1c03ffc30000000000101c01fc0403ffc38000000000703000f80003f3c78000000001e00004700003f3c78000000007000002600003f3e7800000000c000000000003f3ff8000000000000000000003f3ff8000000000000000000003e3ff8000000000000000000001e3ff800000000000000000000003ff8000000000000000000000007fc000000000000000000000003fc000000000000000000000003fc000000000000000000000007fc00000000000000000000000ffc00000000000000000000001ffc00000000000000000000003ffc00000000000000000000007ffc00000000000000000000007ffe0000000000000000000000ffffc000000000000000000001ffe0f000000000000000000000ff0038000000000000000000003e000c000000000000000000001c000c0000000000000000000018000600000000000000000000000f9600000000000000000000007fee0000000000000000000000f077fc00000000000000000001c01faf00000000000000000007000c03c0000000000000000006002004e000000000000000000800000070000000000000000008000080b00000000000000000000000001c0000000000000000000000400f00000000000000003000048001800000000000000020000a480080000000000000009200040000400000000000000125200000008000000000000000420000000000000000000000030400000000000000000000001fc8000000000000000000000038e00000000000000000000001e000000000000000000000000200000000000000')},
  halo:{x:164,y:31,w:56,h:18,bmp:hexBytes('0000200000000000002000000000000020000000000000000000000000000000000000010000000000000e0000000000003c000000000000f80000000003c0f80000000000f8fc00000000003e3f80000000001f0ff00fff80003f01ff803f80007e001fff3f8001fc00007ff0001ff000003f0007fc0000001fffc00000')},
  letters:{x:14,y:68,w:218,h:107,bmp:hexBytes('00000000001e0000000000000000000000000000000000000000000000000000ffff0000000000000000000000000000000000000000000000001fffffff800000000000000000000000000000000000000000000001ffffffffc00000000000000000000000000000000000000000000007ffffffffe0000000000000000000000000000000000000000000000ffffffffff8000000000000000000000000000000000000000000000ffffffffffc000000000000000000000000000000000000000000001fffffc7fffe000000000000000000000000000000000000000000003ff803c0ffff000000000000000000000000000000000000000000007c000fc07fff800000000000000000000000000c0000000000000000f0001fc03fff800000000000000000000000001f0000000000000001e0003fc01fff800000000000000000000000003f0000000000000001c000ffc00fff000000000000000000000000007f80000000000000030001ffc00ffe00000000300000000000000000ff80000000000000060007ffc00ffc00000c00f808000c0000000000ff800000000000000c000fffc01ff803801e01f83c001e06000000007f8000000000000018000fffc03fe007c03f03f87f007f0f800700183f80000000000000100003ffc07fc00fe07f87f8ffc0ff1fe00f803c1f07800000000000200003ffc0ff803ff0ff9ff9ffe1ff3ff03fc07f0f0ffc0000000000000003ffc1fe007ff1ff87fbfff3ff7ffc7fe1ff0e1fffe000000000000003ffc7fe007ff0ff83fffff1fffffcffc3ff1c3fffc000000000000003ffcfffc01ff07f83fffff0fffffc7fc3ff38ffff8000000000000003fffffff00ff03f83fe1ff0ffcffc3fc0ff01ffff0000000000000003fffffff80ff03f83fc0ff0ff87fc1fc0ff03f3ff0000000000000003fffffffe0ff03f83fc0ff0ff03fc1fc0ff07f07e0000000000000003ffc3ffff0ff03f83fc0ff0ff03fc1fc0ff0ff01c0000000000000003ffc07fff0ff03f83fc0ff0ff03fc1fc0ff0ff0080000000000000003ffc01fff8ff03f83fc0ff0ff03fc1fc0ff0ffc000000000000000003ffc00fff8ff03f83fc0ff0ff03fc1fc0ff0fff800000000000000003ffc007ff8ff03f83fc0ff0ff03fc1fc0ff07fff80000000000000003ffc007ff8ff03f83fc0ff0ff03fc1fc0ff07fffe0000000000000003ff8007ff8ff03f83fc0ff0ff03fc1fc0ff03ffff8000000000000003fe0007ff8ff03f83fc0ff0ff03fc1fc0ff01ffff8000000000000003f80007ff8ff03f83fc0ff0ff03fc1fe0ff003fffc000000000000003e00007ff8ff07f83fc0ff0ff03fc1ff1ff0007ffc000000000000007c00007ff8ff8ffc3fc0ff8ff03fc1fffff00007fc00000000000001f000007ff8ffdfffbfc0ffeff03fe1fffff00003fc00000000000003e1fe007ff8ffffffbfc0ffcff03ff8fff7f00c03fc00000000000007fffff07ff0ffffff3fc0ff8ff83ff07fe7f01f83f80000000000001ffffffe7fe07ff3fc3f80fe0ff03fe01fc7f03ff7f80000000000003fffffffff801fe3f83f00fc0fe03fc00f87f07fffe00000000000007fffffffff000fc1f03e00f80fc03f800307f0ffffc0000000000000fffffffffc000380e03800f00f801f000007f1ffff80000400000001fffffffff8000100003000e00f001e000007f3ffff00000c00000007fffffffff0000000002000c00c000c000007e7fffe00000c00000007e001ffffc0000000000000800c000003ff8fc7c7fc00001c0000001f80003fff800007ff000000000000003fffff8e003800003c0000003e000007ff00007ffff8000000000000ffffff18000000007c00000078000003fe0003ffffff000000000003fffffe3000000000fc000000f0000000fc000fffffffe0000000000ffffffc6000000001fc000001c0000000f8003ffffffffc000000001ffffff80000000003fc000001800000007000ffffffffffc00000007f01fff00000000007fc000003000000006001fe0007fffff0000000f00007e0000000000ffc000004000000004003e00001ffffc0000001c0000000000000001ffffffc0800000000000f800003ffffc000000300000000000000003ffffff80000000000001e000007ffff8000000000000000000600007ffffff00000000000003800000fffff800780000700001c001f0781ffffffc00000000000007000000ff7ff800ff0000fc0007e003f0fe3ffffff80000000000000c000001ff7ff801ffff81ffc00ff007f9ff83ffffe000000000000008000003fe7ff803ffff07fffc1ffc1ffbffc07fc7c000000000000000000003fc7ff80ffffe0ffff83ffe3fffffe07fc78000000000000000000007f87ff81ffffc1ffff07fff0fffffe07fc30000000000000000000007f87ff83f7ff83fbfe1fdffc7feffe07fc2000000000000000000000ff07ff8ff0ff0ff1fc3f8ffe7fc3fe07fc0000000000000000000001fe07ff9fe01e1ff0787f87fe7f81fe07fc0000000000000000000001fe07ff9fe00c1ff0707f83fe7f81fe07fc0000000000000000000003fc07ff9ff00c1ff0607f81fc7f81fe07fc0000000000000000000007f807ff9ffc001ff0407f81f07f81fe07fc0000000000000000000007f807ff9fff001ff0007f83e07f81fe07fc000000000000000000000ff007ff8fffe01ff0007f8fc07f81fe07fc000000000000000000000fe007ff8ffff81ff0007f9f007f81fe07fc000000000000000000001fffffff87fffe1ff0007fbe007f81fe07fc000000000000000000003fffffff83ffff1ff0007ffc007f81fe07fc000000000000000000003fffffff807fff9ff0007ff0007f81fe07fc000000000000000000007fffffff801fff9ff0007fe0007f81fe07fc00000000000000000000ff0007ff8007ff9ff0007fc0067f81fe07fc00000000000000000000ff0007ff8001ffdff0027f800e7f81fe07fc00180000000000000001fe0007ff80007fdff0067f800e7f81fe07fc00300000000000000003fe0007ff80c07fdff0067f801e7f81fe07fc00600000000000000003fc0007ff81c03fdff80f7f803e7f81fe07fc00e00000000000000007ffe007ff83f03fdffe1f7fc0fc7f81ff07fc03c0000000000000000fff8007ff83f87f9fff3e7fe1f87f81ffe7fc0780000000000000000ffe0007ff87fe7f1ffffcfffff07fc1ffc7fe1f00000000000000001ff80007ff8ffffe1ffff8ffffe07f81ff87ffff00000000000000003fe00007ff9ffffc0ffff07fffc07f01fe07fffe00000000000000003f800007ff9ffff003ffe03fff807c01fc07fffc00000000000000007e000007ff8fffe001ffc01fff007801f807fff80000000000000000fc000007ff83ffc000ff8007fc007001f007fff00000000000000000f000000fffc1ff00003f0003f8006001e007fff00000000000000001c000001fffe0fe00001e0000f0004001c007ffe0000000000000000380000007fff83c00000c0000600000018007ffc0000000000000000200000003fffc180000000000000000000007ff80000000000000000000000001fff8080000000000000000000004ff80000000000000000000000000fff00000000000000000000000003f000000000000000000000000007fe00000000000000000000000003e000000000000000000000000007fc00000000000000000000000003e000000000000000000000000007f800000000000000000000000001c000000000000000000000000007f0000000000000000000000000018000000000000000000000000007e0000000000000000000000000010000000000000000000000000007e0000000000000000000000000010000000000000000000000000007c000000000000000000000000000000000000000000000000000000780000000000000000000000000000000000000000000000000000007000000000000000000000000000000000000000000000000000000070000000000000000000000000000000000000000000000000000000600000000000000000000000000000000000000000000000000000004000000000000000000000000000000000000000000000000000000040000000000000000000000000000000000')},
  cape:{x:6,y:135,w:37,h:22,bmp:hexBytes('000000001800000000380000000038000000003800000000380000000038000000003800000000180000000008000fe00000007ffe007800fffffff803fffffff807fffffff807ffffffe00fffffff801f87ffff08fe03fffe183801fff8380001fff0780003ff80f80003c000f8')},
  bunny:{x:20,y:119,w:43,h:45,bmp:hexBytes('0000e00000000000f80000000000fe0000000000ff00000000007f80000007e03fc000000ffc1fc0000007ff0fe0000007ffc7e0000003ffe1f0000000fff0f00000007ff8f80000000ffc7800000000fe7fc00000001ffff000000007fff800000001fffc00000001fffc00000001fffe00000001fffe00000001ffff00000001fffe00000001fffe00000001fffc00000001fff8000000007ff000000001fff000000001fff000000001fff0000000007ff000000000fff800000001fff800000001fffc00000001fffe00000001fffe00000001ffff00000001ffff00000001ffff00c0001ffff800800001fff800000001fff800000001f8f800000001f0f800000003e07c20000003c07fe0')},
  bridge:{x:2,y:160,w:83,h:46,bmp:hexBytes('000000000000000000ff0000000000000000003fffc00000000000000007f803e00000000000000007003fe00000000000f1ffe00fffe00000000001fffc000fffe0000000003ffc00003fffe0000000ffff80040cffffe000000ffe00007ffeffffc000007ff800007ffefffcc00001fe000703fffffffcc0000780007fffffffffccc0001e00007fffffffff88c0001e40200fffffffff8000001fe1e00fffffffff8000001fe3e00ffff07fff8000003fe3e03fffe03fff8000007fe3e0ffffc01fff000000ffe3c0ffff800ffe000000ffc3c3ffff800ffc000000cf83cfffff000ffc000000cf8fffffff000ffc000000cf8fffffff000ffc0000000f9fffffff000ffc0000000f9fffffff000ffc0000000fffffcfff000ffc0000000fffff07ff000ffc0000000ffffe03ff000ffc0000000ffffe01ff300ffce000001ffffc01ff300ffcf00000fffffc01ff300ffef80001fffffc01ff300ffffc0003fffffc01ff300ffffe000ffffffc01ff300fffff801ff07ffc01ff300fffffc01fc00ffc01fff007ffffe03f8007fc01fff00000000078007ffc01ff00000000006000fffc01fc0000000000c00000fc000000000000008000003f000000000000000000000fc000000000000000000001e00000000000000000000030000000000000000000001c0000000000000000000004000000000000')},
  rule:{x:51,y:197,w:171,h:3,bmp:hexBytes('000000007fffffff80001fffffffffff8000000000007fffffffffffffffc0003fffffffffffffffffffffe0ffffffffffffffffc0003ffffffffffffff000000000')},
  diamond:{x:119,y:191,w:12,h:13,bmp:hexBytes('0200060006000f000f803fe0fff03fc01f000f00060006000600')},
  starTower:{x:179,y:7,w:20,h:21,bmp:hexBytes('00400000400000600000600000e00000f00001f00001f80007fe001fffc0fffff03fff0007fc0003f80001f00000f00000e000006000006000004000004000')},
  starBig:{x:135,y:38,w:15,h:15,bmp:hexBytes('01800180018003c003c007f01ffefffe1ff007c003c00180018001800180')},
  starSmall:{x:123,y:55,w:10,h:10,bmp:hexBytes('040004000e001f003fc0ff801e000e000c000400')},
  starLeft:{x:19,y:91,w:9,h:11,bmp:hexBytes('080008000c001e003f00ff807e001c000c0008000800')}
};

var titleStart=null; /* entry-animation clock; reset off-title */
function titleLayer(name,dx,dy,tone){
  var L=TITLE_LAYERS[name];
  disp.drawBitmap(L.x+(dx||0),L.y+(dy||0),L.bmp,L.w,L.h,1,null,tone);
}
function titleLayerScaled(name,scale,tone,dy){
  var L=TITLE_LAYERS[name];
  var dw=Math.max(1,Math.round(L.w*scale)),dh=Math.max(1,Math.round(L.h*scale));
  disp.drawBitmapScaled(Math.round(L.x+L.w/2-dw/2),
    Math.round(L.y+L.h/2-dh/2)+(dy||0),L.bmp,L.w,L.h,dw,dh,1,null,tone);
}
function clamp01(v){return v<0?0:v>1?1:v;}
function easeOut(k){return 1-Math.pow(1-k,3);}
/* Caped title bunny at an arbitrary top-left (title screen and
   intro share it). The cape/bunny bitmaps split along the back
   of the head (cape's right edge is the head's back curve), so
   shifting cape bands alone opened a black vertical cut down
   the head and torso, crossed by the neck-row gap. Fix: draw
   the cape anchored at rest first, then the flutter bands over
   it (union -- the free edge still wobbles, the seam never
   opens), the neck row is filled in the bunny bitmap, and the
   ear twitch is an ears-only overlay on the solid bunny. */
function drawTitleBunnyAt(x,y,t,tone,twitch,scale){
  scale=scale||1;
  var cape=TITLE_LAYERS.cape,bun=TITLE_LAYERS.bunny;
  var capeX=Math.round(x+(cape.x-bun.x)*scale);
  var capeY=Math.round(y+(cape.y-bun.y)*scale);
  function blit(bx,by,L){
    disp.drawBitmapScaled(bx,by,L.bmp,L.w,L.h,
      Math.max(1,Math.round(L.w*scale)),
      Math.max(1,Math.round(L.h*scale)),1,null,tone);
  }
  if(scale>1.05){ /* scaled blits can leave a 1px seam where
                     cape meets head: dilate the union first */
    [[-1,0],[1,0],[0,-1],[0,1]].forEach(function(o){
      blit(capeX+o[0],capeY+o[1],cape);blit(x+o[0],y+o[1],bun);
    });
  }
  blit(capeX,capeY,cape);                 /* anchored cape first */
  if(scale<=1.05){
    for(var srcY=0;srcY<cape.h;srcY+=6){
      var rows=Math.min(6,cape.h-srcY);
      var cdx=Math.round(Math.sin(t*5.4-srcY*0.34)*(0.5+srcY/cape.h))-1;
      disp.drawBitmapRegion(capeX+cdx,capeY+srcY,cape.bmp,
        cape.w,cape.h,srcY,rows,1,null,tone);
    }
  }else{                                  /* close-up flutter copy */
    var fdx=Math.round((Math.sin(t*5.4)-1)*scale);
    blit(capeX+fdx,capeY+Math.round(Math.sin(t*4.1)*scale*0.5),cape);
  }
  blit(x,y,bun);
  if(twitch&&scale<=1.05)
    disp.drawBitmapRegion(x+1,y,bun.bmp,bun.w,bun.h,0,14,1,null,tone);
  else if(twitch){                        /* ears-only overlay, scaled */
    var stride=(bun.w+7)>>3,bs=Math.max(1,Math.ceil(scale));
    for(var sy=0;sy<14;sy++)for(var sx=0;sx<bun.w;sx++){
      if(!((bun.bmp[sy*stride+(sx>>3)]>>(7-(sx&7)))&1))continue;
      disp.fillRect(Math.round(x+scale+sx*scale),
        Math.round(y+sy*scale),bs,bs,1,tone);
    }
  }
}
function drawTitleScreen(){
  if(titleStart===null&&nowMs>0)titleStart=nowMs; /* not on the sync first render */
  var t=titleStart===null?0:(nowMs-titleStart)/1000;
  disp.clear(0);
  var fade=clamp01(t/0.45);
  /* rising embers/sparkles, drawn first so art occludes them */
  for(var i=0;i<12;i++){
    var rise=(t*(6+(i%5)*1.7)+i*47)%196;
    var ex=10+((i*61)%220)+Math.round(Math.sin(t*0.9+i*2.1)*3);
    var ey=Math.round(206-rise);
    var etone=fade*Math.min(1,rise/18)*Math.min(1,(196-rise)/26);
    if(etone>0.05)disp.fillRect(ex,ey,1,1,1,0.25+0.75*etone);
  }
  /* no moon on the title still, and no crescent anywhere:
     the cinematic moon shrinks whole into the ember */
  /* top cloud drifts one way... */
  titleLayer('topCloud',
    Math.round(-7*(1-easeOut(clamp01(t/0.8)))+2*Math.sin(t*0.32)),0,fade);
  /* tower rises in; halo ring bobs, shimmers, and two dark
     gaps travel around the ellipse = rotation illusion */
  titleLayer('tower',0,Math.round(4*(1-easeOut(clamp01(t/0.7)))),fade);
  var haloDy=Math.round(Math.sin(t*1.7)+3*(1-easeOut(clamp01(t/0.7))));
  titleLayer('halo',0,haloDy,
    fade*(0.82+0.18*(0.5+0.5*Math.sin(t*2.6))));
  for(var k=0;k<2;k++){
    var a=t*1.9+k*Math.PI;
    var gx=Math.round(190+33*Math.cos(a)),gy=Math.round(39+8*Math.sin(a))+haloDy;
    disp.fillRect(gx-1,gy-1,3,2,0);
    var sa=a+0.55;
    disp.setPixel(Math.round(190+33*Math.cos(sa)),
      Math.round(39+8*Math.sin(sa))+haloDy,1);
  }
  /* ...bottom cloud bank drifts the other way */
  titleLayer('botCloud',
    Math.round(7*(1-easeOut(clamp01((t-0.1)/0.8)))-2*Math.sin(t*0.26+1.2)),
    0,fade);
  titleLayer('bridge',0,
    Math.round(3*(1-easeOut(clamp01((t-0.15)/0.7)))),fade);
  /* bunny: rises in, gentle bob, ear twitch every few seconds */
  var bunDy=Math.round(6*(1-easeOut(clamp01((t-0.25)/0.75))))
    +Math.round(Math.sin(t*2.3)*0.8);
  drawTitleBunnyAt(TITLE_LAYERS.bunny.x,TITLE_LAYERS.bunny.y+bunDy,
    t,fade,t>1.4&&(t%3.7)>3.42);
  /* lettering rises and settles; shine sweep every ~5s erases
     a checkerboard diagonal band out of the letter pixels */
  var letDy=Math.round(8*(1-easeOut(clamp01(t/0.95))));
  titleLayer('letters',0,letDy,clamp01(t/0.32));
  var cycle=t%5.2;
  if(t>1.4&&cycle>3.4){
    var bandX=-30+((cycle-3.4)/1.3)*340,L=TITLE_LAYERS.letters;
    var stride=(L.w+7)>>3;
    for(var j=0;j<L.h;j++)for(var q=0;q<L.w;q++){
      if(!((L.bmp[j*stride+(q>>3)]>>(7-(q&7)))&1))continue;
      if(Math.abs((L.x+q)+0.45*(L.y+j+letDy)-bandX)<6&&((q+j)&1))
        disp._plot(L.x+q,L.y+j+letDy,0);
    }
  }
  /* tiny torch in his forward paw, drawn over the lettering
     so the ember he carries home reads on the splash still:
     stick + cup + flickering teardrop, ~11px grip-to-tip,
     following the bob. Same geometry, scale and flicker
     phase the cinematic resolve settles into. */
  var cupX=TITLE_LAYERS.bunny.x+44,
      cupY=TITLE_LAYERS.bunny.y+bunDy+30;
  var torchS=TORCH_SETTLE*(0.94+0.06*Math.sin(t*9));
  drawIntroFlame(cupX,cupY,torchS,t,'back',fade);
  drawTorchStick(cupX-3.5,cupY+3.5,1,fade);
  drawIntroFlame(cupX,cupY,torchS,t,'front',fade);
  /* stars pop in staggered, then twinkle out of phase */
  [['starTower',0.35,2.2,0],['starBig',0.5,1.7,2.1],
   ['starSmall',0.65,1.4,4.0],['starLeft',0.8,1.9,1.2]
  ].forEach(function(s){
    var pop=0.25+0.75*easeOut(clamp01((t-s[1])/0.45));
    var tw=1+0.15*Math.sin(t*2*Math.PI/s[2]+s[3]);
    titleLayerScaled(s[0],pop*tw,fade);
  });
  /* diamond rule; centre diamond breathes */
  titleLayer('rule',0,0,fade);
  titleLayerScaled('diamond',1+0.12*Math.sin(t*2.6),fade);
  /* best score, small in the corner above the prompt */
  if(best>=1&&t>0.9){
    var bl='BEST '+Math.floor(best)+'M';
    disp.drawText(236-disp.textWidth(bl,1),206,bl,1,1,0.85*fade);
  }
  /* prompt at the bottom, soft pulse, diamond markers */
  if(t>0.6){
    var pa=clamp01((t-0.6)/0.35);
    var pulse=pa*(0.78+0.22*(0.5+0.5*Math.sin(t*3.4)));
    disp.drawCenteredText(120,219,'Circle to start',1,2,pulse);
    [18,222].forEach(function(dx){
      disp.fillTriangle(dx,221,dx+4,226,dx,231,1,pulse);
      disp.fillTriangle(dx,221,dx-4,226,dx,231,1,pulse);
    });
  }
}
/* ---- INTRO CINEMATIC: "The moon went dark."
   ~11.6s of film language in the 240x240 framebuffer, reusing
   the title layers as a world the camera moves through:
   slow push-in on the full moon; it shrinks whole into
   the ember as its light drains (never a crescent);
   fade to black; the ember falls and the camera pans down
   tracking it to the ruined bridge; push into a close-up of
   the caped bunny against the ember glow, a held pause, then
   he takes it up -- flame bloom flash, settle; black dip;
   slow tilt/pan up the tower to the dark beacon ring as a
   tiny Reaper passes on the stairs; "Carry its last ember
   home." letter-spaced; then the RESOLVE (9.0-11.25s): the
   camera pulls back to the exact title framing (centre
   120,120, scale 1) while every shared layer -- clouds,
   tower, halo, stars, bridge, bunny -- eases into
   its title-screen coordinates, tone and idle-animation
   phase, the cinematic-only layers (stone base, stairs,
   door, far stars) fade away, the flame settles to the
   tiny torch the title bunny keeps in his paw, and the
   lettering, diamond rule and "Circle to start" fade/slide
   in, prompt last. The final cinematic frame IS the title
   frame: the handoff keeps one shared clock
   (titleStart=introStart), so cloud drift, halo bob, cape
   flutter and prompt pulse carry straight through with no
   cut, fade or positional jump. The title screen's final
   state is untouched; only a user skip still cuts to its
   entry animation. Parallax cloud/star layers, eased camera
   with holds, no UI but a tiny skip hint. Plays once on
   load; any input skips to the title; centre tap on the
   title replays it. */
function seg(t,a,b){return clamp01((t-a)/(b-a));}
function smooth(k){return k*k*(3-2*k);}
function lerp(a,b,k){return a+(b-a)*k;}
/* camera keyframes: [t, centreX, centreY, scale] in world
   (title-composition) coordinates; smoothstep between keys,
   repeated values are holds */
var INTRO_CAM=[
  [0.0,120,118,1.02],[1.7,92,92,1.22],   /* push-in on the moon */
  [2.75,88,90,1.28],                      /* hold: the drain */
  [4.0,80,132,1.35],                      /* pan down, tracking ember */
  [4.7,52,138,1.60],                      /* push to bunny close-up */
  [6.7,50,136,1.62],                      /* hold: pause, pickup, bloom */
  [8.6,168,86,1.28],                      /* tilt/pan up the tower */
  [9.0,168,86,1.28],                      /* hold: dark beacon ring */
  [10.1,104,114,1.07],                    /* pull-back wide two-shot */
  [11.25,120,120,1.0]                     /* resolve: exact title
                                             framing, scale 1 */
];
function introCam(t){
  var K=INTRO_CAM;
  if(t<=K[0][0])return{cx:K[0][1],cy:K[0][2],s:K[0][3]};
  for(var i=1;i<K.length;i++){
    if(t<=K[i][0]){
      var k=smooth((t-K[i-1][0])/(K[i][0]-K[i-1][0]));
      return{cx:lerp(K[i-1][1],K[i][1],k),
             cy:lerp(K[i-1][2],K[i][2],k),
             s:lerp(K[i-1][3],K[i][3],k)};
    }
  }
  var L=K[K.length-1];return{cx:L[1],cy:L[2],s:L[3]};
}
function introLayerCam(name,wx,wy,scale,tone,cam,par){
  var L=TITLE_LAYERS[name],sc=scale*cam.s;
  var x=120+(wx-cam.cx)*cam.s+(120-cam.cx)*(par||0);
  var y=120+(wy-cam.cy)*cam.s+(120-cam.cy)*(par||0)*0.6;
  disp.drawBitmapScaled(Math.round(x),Math.round(y),L.bmp,L.w,L.h,
    Math.max(1,Math.round(L.w*sc)),Math.max(1,Math.round(L.h*sc)),
    1,null,tone);
}
/* Same, but scale grows about the bitmap centre -- matching
   titleLayerScaled, so twinkling stars and the breathing
   diamond land pixel-exact when the camera reaches identity. */
function introLayerCamC(name,wx,wy,scale,tone,cam,par){
  var L=TITLE_LAYERS[name],sc=scale*cam.s;
  var dw=Math.max(1,Math.round(L.w*sc)),dh=Math.max(1,Math.round(L.h*sc));
  var x=120+(wx+L.w/2-cam.cx)*cam.s+(120-cam.cx)*(par||0)-dw/2;
  var y=120+(wy+L.h/2-cam.cy)*cam.s+(120-cam.cy)*(par||0)*0.6-dh/2;
  disp.drawBitmapScaled(Math.round(x),Math.round(y),L.bmp,L.w,L.h,
    dw,dh,1,null,tone);
}
/* Story text: letter-spaced 5x7 at 2x, letters staggering in
   with prog, thick black halo so it reads over cloud/stone. */
function introText(str,cx,y,tone,prog){
  if(tone<=0.03)return;
  var adv=12,w=(str.length-1)*adv+10,x0=Math.round(cx-w/2);
  function draw(col,dx,dy){
    for(var n=0;n<str.length;n++){
      var lt=tone*clamp01(prog*(str.length+4)-n);
      if(lt<=0.03)continue;
      lt=lt>=0.55?1:lt*1.5;
      var glyph=FONT[str[n]]||FONT[' '];
      for(var row=0;row<7;row++)for(var col2=0;col2<5;col2++){
        if(!((glyph[row]>>(4-col2))&1))continue;
        for(var oy=0;oy<2;oy++)for(var ox=0;ox<2;ox++)
          disp._tone(x0+n*adv+col2*2+ox+dx,y+row*2+oy+dy,col,lt);
      }
    }
  }
  [[-1,0],[1,0],[0,-1],[0,1],[-1,-1],[1,1],[-1,1],[1,-1]]
    .forEach(function(o){draw(0,o[0],o[1]);});
  draw(1,0,0);
}
/* The moon stays a WHOLE disc at every instant: as the dark
   takes it, the caller shrinks it toward the ember point and
   fades it out uniformly (Bayer dither) -- never a half-cut
   crescent sliver, in the drain or anywhere else. */
function drawIntroMoon(cx,cy,r,drain,alpha){
  if(alpha<=0.03||r<1)return;
  disp.ditherGradientCircle(Math.round(cx),Math.round(cy),
    Math.round(r+24*(1-drain)),0.13*(1-drain)*alpha);
  var cs=r/40;
  var craters=[[-14,-10,4],[10,4,3],[-4,16,3],[16,-16,2],[-22,8,2]];
  for(var y=Math.floor(cy-r);y<=cy+r;y++)
    for(var x=Math.floor(cx-r);x<=cx+r;x++){
    var dx=x-cx,dy=y-cy,d=Math.sqrt(dx*dx+dy*dy);
    if(d>r)continue;
    var tone=alpha*(1-0.35*drain);        /* uniform fade, whole disc */
    if(d>r-2)tone*=0.75;
    var crater=false;
    for(var i=0;i<craters.length;i++)
      if(Math.hypot(x-(cx+craters[i][0]*cs),
                    y-(cy+craters[i][1]*cs))<craters[i][2]*cs)
        crater=true;
    if(crater)disp._tone(x,y,0,alpha*0.18*(1-drain));
    else disp._tone(x,y,1,tone);
  }
}
function drawIntroReaper(x,y,op,t,s){
  if(op<=0.03)return;
  s=s||1;
  var bob=-Math.abs(Math.sin(t*7))*1.6*s;
  var robe=[[x-7*s,y],[x-5*s,y-15*s+bob],[x-2*s,y-23*s+bob],
            [x+3*s,y-24*s+bob],[x+6*s,y-16*s+bob],[x+8*s,y],
            [x+3*s,y-2*s],[x-2*s,y]];
  polyFill(robe,0,op);
  polyEdge(robe,1,1.2*s,0.8*op);
  disp.fillEllipse(Math.round(x),Math.round(y-19*s+bob),
    Math.max(1,Math.round(4.5*s)),Math.max(1,Math.round(5.5*s)),0,op);
  disp.setPixel(Math.round(x-2*s),Math.round(y-19*s+bob),1,op);
  disp.setPixel(Math.round(x+2*s),Math.round(y-19*s+bob),1,op);
  disp.drawTaperedLimb(x+9*s,y-29*s+bob,x-7*s,y-3*s,
    2.2*s,1.8*s,1,0.9*op);                /* scythe */
  disp.drawEllipseArc(Math.round(x+9*s),Math.round(y-27*s+bob),
    Math.round(8*s),Math.round(5*s),-0.4,1.5,1,1.6*s,0.9*op);
}
/* part 'back': halo + outer flame, drawn BEFORE the bunny so
   the black halo can never cut a line through his head in
   close-up; part 'front': inner flame + core over him. The
   same flame, settled to TORCH_SETTLE scale, is the tiny
   torch flame the title bunny keeps in his paw -- one
   flicker formula on the shared clock, so the resolve hands
   it to the title screen with no phase jump. */
var TORCH_SETTLE=0.30; /* settled flame scale: ~7px tall at
                          title size, ~11px grip-to-tip */
function drawIntroFlame(bx,by,s,t,part,tone){
  if(s<=0.03)return;
  tone=tone===undefined?1:tone;
  /* at tiny-torch scale the layered teardrop collapses into
     speckle, so the flame widens, stretches a little and
     leans harder, and its black inner almond shrinks,
     leaving a bold white teardrop with a dark core */
  var tiny=clamp01((0.55-s)/0.25);
  var H=24*s*(1+0.12*tiny)*(1+0.07*Math.sin(t*11));
  var W=15*s*(1+0.35*tiny);
  var curl=Math.sin(t*6.3)*(1.6*s+0.9*tiny);
  if(part!=='front'){
    polyFill(tearPts(bx,by+1,H+2,W+3,curl),0,tone);
    polyFill(tearPts(bx,by,H,W,curl),1,tone);
  }
  if(part!=='back'){
    polyFill(tearPts(bx+curl*0.16,by-1,H*lerp(0.62,0.40,tiny),
      W*lerp(0.58,0.38,tiny),curl*0.55),0,tone);
    polyFill(tearPts(bx,by-1,H*lerp(0.37,0.26,tiny),
      W*lerp(0.34,0.24,tiny),curl*0.3),1,tone);
    disp.fillEllipse(Math.round(bx),Math.round(by-2),
      Math.max(1,Math.round(W*0.32)),Math.max(1,Math.round(3*s)),1,tone);
  }
}
/* Tiny torch stick + cup + paw, grip at (gx,gy), angled
   forward so the cup lands at (gx+3.5s, gy-3.5s) -- the
   flame base. Black outline with a white core, so it reads
   against black sky, white coat and white lettering alike;
   the white paw disc wraps the grip. s is the camera scale
   (1 on the title screen), tone fades it in at the pickup. */
function drawTorchStick(gx,gy,s,tone){
  if(tone<=0.03)return;
  var cx=gx+3.5*s,cy=gy-3.5*s;
  disp.drawTaperedLimb(gx-0.8*s,gy+0.8*s,cx,cy,3.0*s,2.4*s,0,tone);
  disp.drawTaperedLimb(gx-0.8*s,gy+0.8*s,cx,cy,1.3*s,1.1*s,1,tone);
  disp.fillEllipse(Math.round(cx),Math.round(cy),
    Math.max(1,Math.round(1.8*s)),Math.max(1,Math.round(1.1*s)),0,tone);
  disp.drawLine(Math.round(cx-1.6*s),Math.round(cy-0.8*s),
    Math.round(cx+1.6*s),Math.round(cy-0.8*s),1,tone);
  disp.fillEllipse(Math.round(gx),Math.round(gy),
    Math.max(1,Math.round(1.6*s)),Math.max(1,Math.round(1.3*s)),1,tone);
  disp.drawEllipseArc(Math.round(gx),Math.round(gy),
    Math.max(1,Math.round(1.6*s)),Math.max(1,Math.round(1.3*s)),
    0,Math.PI,0,Math.max(1,Math.round(s)),tone);
}
function drawIntroScreen(){
  if(introStart===null&&nowMs>0)introStart=nowMs;
  var t=introStart===null?0:(nowMs-introStart)/1000;
  if(t>=INTRO_DUR){ /* resolve complete: hand off to the title
                       on the SAME clock (titleStart=introStart),
                       so every idle phase -- cloud drift, halo
                       bob and gaps, cape flutter, star twinkle,
                       prompt pulse -- carries straight through.
                       No cut, no fade, no positional jump. */
    state='title';titleStart=introStart;introStart=null;titleAccum=0;
    setStatus('Circle clockwise to start. Centre tap replays the intro.');
    drawTitleScreen();return;
  }
  if(t>=11.25){ /* settled: this frame IS the title frame, drawn
                  by the title code on the shared clock; the
                  state flip at INTRO_DUR is invisible */
    titleStart=introStart;drawTitleScreen();return;
  }
  disp.clear(0);
  var cam=introCam(t);
  function X(wx){return 120+(wx-cam.cx)*cam.s;}
  function Y(wy){return 120+(wy-cam.cy)*cam.s;}
  var entry=smooth(seg(t,0,0.7));
  var drain=smooth(seg(t,1.55,2.75));
  var reveal=smooth(seg(t,6.9,8.2));
  var bloom=smooth(seg(t,5.75,6.3));
  /* after the bloom the flame settles to the tiny torch he
     keeps in his paw -- through the tower tilt and the
     resolve, and on into the title screen. It never
     dissolves away. */
  var settle=lerp(1,TORCH_SETTLE,smooth(seg(t,6.35,7.0)));
  /* resolve into the intro/title screen: k drives every shared
     layer to its title coordinates/tone/phase and fades the
     cinematic-only layers out; lettering, rule and prompt
     arrive on their own staggered curves, prompt last */
  var k=smooth(seg(t,9.0,11.25));
  var kLet=smooth(seg(t,9.35,11.05));
  var kRule=smooth(seg(t,10.1,11.2));
  var kPrompt=smooth(seg(t,10.7,11.25));
  /* stars: far parallax layer, dimming as the dark falls */
  for(var i=0;i<42;i++){
    var sx2=((i*67+((i*31)%23))%240+(120-cam.cx)*0.22+240)%240;
    var sy2=((i*43+((i*17)%19))%170+(120-cam.cy)*0.13+170)%170;
    var tw=0.35+0.65*(0.5+0.5*Math.sin(t*2.2+i*2.4));
    disp._tone(Math.round(sx2),Math.round(sy2),1,
      entry*tw*(1-0.55*drain+0.25*reveal)*(1-k));
  }
  /* the title's rising embers fade in as the resolve begins,
     same formula and clock as the title screen, drawn first
     so the art occludes them exactly as it does there */
  if(k>0.02)for(var ei=0;ei<12;ei++){
    var rise=(t*(6+(ei%5)*1.7)+ei*47)%196;
    var eex=10+((ei*61)%220)+Math.round(Math.sin(t*0.9+ei*2.1)*3);
    var eey=Math.round(206-rise);
    var eetone=k*Math.min(1,rise/18)*Math.min(1,(196-rise)/26);
    if(eetone>0.05)disp.fillRect(eex,eey,1,1,1,0.25+0.75*eetone);
  }
  /* the moon goes dark WHOLE: the full disc shrinks toward
     the ember's start point (98,88) while fading out
     uniformly, gone under the black dip before the ember
     falls. No crescent at any point -- not in the drain, not
     in the resolve; the title still is moonless and nothing
     moon-shaped is drawn after ~2.9s. */
  var moonK=drain*drain;
  drawIntroMoon(X(lerp(72,98,moonK)),Y(lerp(66,88,moonK)),
    40*cam.s*(1-0.85*drain),drain,
    entry*(1-smooth(seg(t,2.45,2.9))));
  introLayerCam('topCloud',36+2*Math.sin(t*0.32),41,1,
    lerp(entry*(1-0.35*drain),1,k),cam,0.10); /* mid parallax */
  /* tower base: hash-dithered stone mass in world space;
     cinematic-only, so it dissolves during the resolve */
  var baseTone=entry*(0.06+0.13*reveal)*(1-k);
  var byTop=Math.round(Y(106)),byBot=Math.round(Y(198));
  for(var by2=byTop;by2<=byBot;by2++){
    var wy=cam.cy+(by2-120)/cam.s;
    if(wy<106||wy>198)continue;
    var bk=(wy-106)/92;
    var bx0=Math.round(X(158-18*bk)),bx1=Math.round(X(220+12*bk));
    for(var bx2=bx0;bx2<=bx1;bx2++){
      var wx=cam.cx+(bx2-120)/cam.s;
      var hn=Math.imul(Math.round(wx)+1,374761393)^
             Math.imul(Math.round(wy)+1,668265263);
      hn=Math.imul(hn^(hn>>>13),1274126177);hn=(hn^(hn>>>16))>>>0;
      if((hn%1000)/1000<baseTone)disp._plot(bx2,by2,1);
    }
  }
  polyEdge([[X(158),Y(106)],[X(220),Y(106)],[X(232),Y(198)],
            [X(140),Y(198)]],1,1.4*cam.s,
    entry*(0.35+0.4*reveal)*(1-k));
  var stairTone=entry*reveal*(1-k);
  for(var st=0;st<9;st++){
    var stx=94+st*8,sty=174-st*6;
    disp.drawLine(Math.round(X(stx)),Math.round(Y(sty)),
      Math.round(X(stx+11)),Math.round(Y(sty)),1,0.75*stairTone);
    disp.drawLine(Math.round(X(stx+11)),Math.round(Y(sty)),
      Math.round(X(stx+11)),Math.round(Y(sty+6)),1,0.45*stairTone);
  }
  /* the tower; its beacon ring stays dark -- that is what
     the ember is for. During the resolve the tower eases from
     its looming offset back to its exact title position/scale,
     the ring brightens to its title shimmer, and the star
     above it relights. Halo bob is rounded like the title's,
     and the travelling gaps use the title's ellipse centre
     (190,39) so they match pixel-for-pixel at identity. */
  var twScale=1+0.06*reveal*(1-k);
  var twX=142-5*reveal*(1-k),twY=24+3*reveal*(1-k);
  introLayerCam('tower',twX,twY,twScale,Math.min(1,entry*1.5),cam,0);
  var haloWX=twX+22*twScale;
  var haloWY=twY+7*twScale+Math.round(Math.sin(t*1.7));
  introLayerCam('halo',haloWX,haloWY,twScale,
    lerp(entry*(0.24+0.22*reveal),
      0.82+0.18*(0.5+0.5*Math.sin(t*2.6)),k),cam,0);
  for(var gk=0;gk<2;gk++){                /* gaps travel the ring */
    var a=t*1.9+gk*Math.PI;
    disp.fillRect(Math.round(X(haloWX+26*twScale+
      33*twScale*Math.cos(a)))-1,
      Math.round(Y(haloWY+8*twScale+8*twScale*Math.sin(a)))-1,3,2,0);
    var sa=a+0.55;                        /* title's sparkle pixel */
    disp._tone(Math.round(X(haloWX+26*twScale+
      33*twScale*Math.cos(sa))),
      Math.round(Y(haloWY+8*twScale+8*twScale*Math.sin(sa))),1,
      lerp(0.55,1,k));
  }
  /* stars: title coordinates throughout; tone and twinkle
     scale (title periods/phases) arrive with the resolve */
  introLayerCamC('starTower',179+(twX-142),7+(twY-24),
    lerp(1,1+0.15*Math.sin(t*2*Math.PI/2.2),k),
    lerp(entry*(1-0.85*reveal),1,k),cam,0.05);
  introLayerCamC('starBig',135,38,
    lerp(1,1+0.15*Math.sin(t*2*Math.PI/1.7+2.1),k),
    lerp(entry*(1-0.45*drain),1,k),cam,0.05);
  introLayerCamC('starSmall',123,55,
    lerp(1,1+0.15*Math.sin(t*2*Math.PI/1.4+4.0),k),
    lerp(entry*(1-0.45*drain),1,k),cam,0.05);
  introLayerCamC('starLeft',19,91,
    lerp(1,1+0.15*Math.sin(t*2*Math.PI/1.9+1.2),k),
    lerp(entry*(1-0.45*drain),1,k),cam,0.05);
  /* a tiny Reaper passes on the stairs during the tower tilt */
  var reapK=seg(t,7.4,8.8);
  if(reapK>0&&reapK<1){
    var reapOp=Math.sin(reapK*Math.PI)*entry;
    drawIntroReaper(X(lerp(166,124,smooth(reapK))),
      Y(lerp(126,158,smooth(reapK))),reapOp,t,cam.s);
  }
  introLayerCam('botCloud',72-2*Math.sin(t*0.26+1.2),159,1,
    lerp(entry*(0.92-0.32*drain+0.18*bloom),1,k),cam,0.20);
  introLayerCam('bridge',2,160,1,Math.min(1,entry*1.5),cam,0.06);
  /* tower door over the cloud bank, one arch shape;
     cinematic-only: its black fill stops erasing as k rises,
     so the title cloud bank closes over it */
  {
    disp.fillRect(Math.round(X(181)),Math.round(Y(150)),
      Math.round(20*cam.s),Math.round(48*cam.s),0,1-k);
    disp.fillCircle(Math.round(X(191)),Math.round(Y(150)),
      Math.round(10*cam.s),0,1-k);
    disp.drawEllipseArc(Math.round(X(191)),Math.round(Y(150)),
      Math.round(11*cam.s),Math.round(11*cam.s),Math.PI,2*Math.PI,1,
      Math.max(1,Math.round(2*cam.s)),
      entry*(0.35+0.65*reveal)*(1-k));
  }
  /* bunny: hops in during the close-up push, held pause,
     pickup dip, later steps towerward on the pull-back */
  var hopIn=smooth(seg(t,4.0,4.9));
  var bunX=lerp(-52,20,hopIn);
  var bunY=119-Math.abs(Math.sin(hopIn*Math.PI*2))*10*(1-hopIn*0.35);
  bunY+=Math.sin(seg(t,5.5,5.95)*Math.PI)*3;       /* pickup dip */
  var stepK=smooth(seg(t,8.9,9.8));
  bunX+=22*stepK;
  bunY-=3*stepK+Math.abs(Math.sin(stepK*Math.PI*3))*4*(stepK<1?1:0);
  if(k>0){ /* resolve: he hops back onto his title mark on the
              bridge -- same position, pose and bob phase the
              title screen idles with */
    bunX=lerp(bunX,20,k);
    bunY=lerp(bunY,119+Math.round(Math.sin(t*2.3)*0.8),k)
      -Math.sin(k*Math.PI)*5*stepK;
  }
  var flameWX=bunX+44,flameWY=bunY+30;
  var flameX=X(flameWX),flameY=Y(flameWY);
  if(bloom>0.02)                          /* torchlight pool:
     shrinks with the settling flame, recedes as the camera
     pulls back -- the torch itself stays lit */
    disp.ditherGradientCircle(Math.round(flameX),
      Math.round(flameY-10*cam.s*settle),
      Math.round((8+34*bloom*settle)*cam.s),
      0.20*bloom*(0.4+0.6*settle)*(1-k));
  /* the ember: detaches as the black beat lifts, falls to
     the bridge under the tracking camera, then is his */
  var drop=smooth(seg(t,2.9,4.0));
  if(drain>0.85&&bloom<0.98){
    var ex,ey;
    if(drop<1){
      var u=1-drop;
      ex=u*u*98+2*u*drop*92+drop*drop*64;
      ey=u*u*88+2*u*drop*128+drop*drop*156;
      for(var tr=1;tr<=9;tr++){           /* trail */
        var tu=Math.max(0,drop-tr*0.04),tv=1-tu;
        disp.setPixel(
          Math.round(X(tv*tv*98+2*tv*tu*92+tu*tu*64)),
          Math.round(Y(tv*tv*88+2*tv*tu*128+tu*tu*156)),1,
          entry*(1-tr/10)*0.9);
      }
    }else{ex=lerp(64,flameWX,bloom);ey=lerp(156,flameWY-3,bloom);}
    /* held pause: the ember pulses harder as he watches it */
    var pausePulse=1+0.5*seg(t,4.9,5.5)*(1-bloom);
    var pulse=(0.75+0.25*Math.sin(t*7))*pausePulse;
    disp.ditherGradientCircle(Math.round(X(ex)),Math.round(Y(ey)),
      Math.round((13*pulse+7*bloom)*cam.s),0.34*entry);
    disp.fillCircle(Math.round(X(ex)),Math.round(Y(ey)),
      Math.max(1,Math.round(2*cam.s)),1,entry);
    disp.setPixel(Math.round(X(ex)),
      Math.round(Y(ey)-4*cam.s),1,entry*0.8);
    disp.setPixel(Math.round(X(ex)-4*cam.s),
      Math.round(Y(ey)),1,entry*0.6);
    disp.setPixel(Math.round(X(ex)+4*cam.s),
      Math.round(Y(ey)),1,entry*0.6);
  }
  /* flame bloom: overshoot, then settle to the tiny torch
     in his paw (stick + cup drawn over him, flame front
     over that) and keep it -- tower tilt, resolve and the
     title screen all carry the same lit torch */
  var overshoot=t>5.8?0.45*Math.exp(-(t-5.8)*4):0;
  var flameScale=bloom*(1+overshoot)*(0.94+0.06*Math.sin(t*9))*cam.s
    *settle;
  drawIntroFlame(flameX,flameY,flameScale,t,'back');
  if(hopIn>0)
    drawTitleBunnyAt(Math.round(X(bunX)),Math.round(Y(bunY)),t,entry,
      (t>4.9&&t<5.6&&(t%1.7)>1.45)||(t>=8.9&&(t%3.7)>3.42),cam.s);
  if(bloom>0.02)
    drawTorchStick(X(bunX+40.5),Y(bunY+33.5),cam.s,bloom);
  drawIntroFlame(flameX,flameY,flameScale,t,'front');
  /* title-only layers materialise in world space, so they
     ride the same pull-back and settle into place: lettering
     rises the last few pixels as it fades in, then the
     diamond rule, then BEST and the prompt, prompt last */
  if(kLet>0.02)
    introLayerCam('letters',14,68+8*(1-kLet),1,kLet,cam,0);
  if(kRule>0.02){
    introLayerCam('rule',51,197,1,kRule,cam,0);
    introLayerCamC('diamond',119,191,
      (1+0.12*Math.sin(t*2.6))*(0.55+0.45*kRule),kRule,cam,0);
  }
  /* the tiny torch redrawn over the arriving lettering, so
     it stays readable against the white letterforms exactly
     as the title screen draws it -- same position, scale and
     flicker phase, so the handoff frame matches pixel for
     pixel and the flame never goes out */
  if(kLet>0.02&&bloom>0.02){
    drawIntroFlame(flameX,flameY,flameScale,t,'back');
    drawTorchStick(X(bunX+40.5),Y(bunY+33.5),cam.s,bloom);
    drawIntroFlame(flameX,flameY,flameScale,t,'front');
  }
  if(kPrompt>0.02){
    if(best>=1){
      var bl='BEST '+Math.floor(best)+'M';
      disp.drawText(Math.round(X(236-disp.textWidth(bl,1))),
        Math.round(Y(206)),bl,1,1,0.85*kPrompt);
    }
    var pulse=(0.78+0.22*(0.5+0.5*Math.sin(t*3.4)))*kPrompt;
    disp.drawCenteredText(Math.round(X(120)),Math.round(Y(219)),
      'Circle to start',1,2,pulse);
    [18,222].forEach(function(dx){
      var sxp=Math.round(X(dx));
      disp.fillTriangle(sxp,Math.round(Y(221)),sxp+4,Math.round(Y(226)),
        sxp,Math.round(Y(231)),1,pulse);
      disp.fillTriangle(sxp,Math.round(Y(221)),sxp-4,Math.round(Y(226)),
        sxp,Math.round(Y(231)),1,pulse);
    });
  }
  /* story text, screen-space, letter-spaced */
  var moonTxt=seg(t,0.5,1.0)*(1-seg(t,2.2,2.65));
  if(moonTxt>0.03)
    disp.fillRect(8,188,224,24,0,0.9*moonTxt); /* subtitle plate */
  introText('The moon went dark.',120,194,moonTxt,seg(t,0.5,1.5));
  var carry=(1-seg(t,9.55,10.0));
  if(carry>0.03&&t>8.3)
    disp.fillRect(28,192,184,40,0,0.9*carry);
  introText('Carry its last',120,198,carry,seg(t,8.3,9.0));
  introText('ember home.',120,216,carry,seg(t,8.5,9.2));
  /* film beats: fade in, black dip after the drain, dip
     before the tower tilt; NO final fade -- the resolve
     carries the frame into the title instead;
     plus the white bloom flash at pickup */
  var veil=0.55*(1-seg(t,0,0.7))
    +0.82*seg(t,2.62,2.88)*(1-seg(t,2.98,3.25))
    +0.55*seg(t,6.65,6.9)*(1-seg(t,7.05,7.35));
  if(veil>0.02)disp.fillRect(0,0,240,240,0,Math.min(0.92,veil));
  if(t>5.8){
    var flash=0.32*Math.exp(-(t-5.8)*6);
    if(flash>0.02)disp.fillRect(0,0,240,240,1,flash);
  }
  disp.drawText(8,7,'TAP / CIRCLE TO SKIP',1,1,
    entry*(1-seg(t,8.8,9.4)));
}
function skipIntro(){
  if(state!=='intro')return false;
  /* skipping before the resolve cuts to the title entry
     animation; skipping once settled keeps the shared clock,
     since the frame already IS the title frame */
  var settled=introStart!==null&&(nowMs-introStart)/1000>=11.25;
  state='title';titleStart=settled?introStart:null;
  introStart=null;titleAccum=0;
  introSkipAt=performance.now();
  setStatus('Circle clockwise to start. Centre tap replays the intro.');
  render();presenter.present(disp.fb,nowMs);
  return true;
}
function replayIntro(){
  if(typeof lab!=='undefined'&&lab.active)return;
  state='intro';introStart=nowMs>0?nowMs:null;
  titleStart=null;titleAccum=0;
  setStatus('The moon went dark… tap or circle to skip the intro.');
  render();presenter.present(disp.fb,nowMs);
}
/* Ornamental divider: stepped rune/circuit traces running into
   a centre diamond with a black core, diamond nodes at the
   ends -- the same pointed language as the letterforms. */
function drawLogoDivider(cx,y,halfW,c,s){
  s=s||1;
  var x0=cx-halfW,x1=cx+halfW;
  function diamond(dx,dy,rx,ry,col){
    disp.fillTriangle(dx,dy-ry,dx+rx,dy,dx,dy+ry,col);
    disp.fillTriangle(dx,dy-ry,dx-rx,dy,dx,dy+ry,col);
  }
  disp.drawLine(x0+10,y,x1-10,y,c);
  disp.drawLine(x0+10,y+3*s,cx-14,y+3*s,c,0.55);
  disp.drawLine(cx+14,y+3*s,x1-10,y+3*s,c,0.55);
  /* stepped ends: trace turns down, then out to a node */
  disp.drawLine(x0+10,y,x0+10,y+5*s,c);
  disp.drawLine(x0+10,y+5*s,x0+2,y+5*s,c);
  disp.drawLine(x1-10,y,x1-10,y+5*s,c);
  disp.drawLine(x1-10,y+5*s,x1-2,y+5*s,c);
  diamond(x0+2,y+5*s,4,4*s,c);
  diamond(x1-2,y+5*s,4,4*s,c);
  /* centre diamond, black core, small satellite diamonds */
  diamond(cx,y,8,7*s,c);
  diamond(cx,y,4,3*s,c?0:1);
  diamond(cx-22,y,4,3*s,c);
  diamond(cx+22,y,4,3*s,c);
}
/* Death info over the frozen white frame: held back ~800ms so the
   impact moment reads first, then a black tablet slides down into
   the top of the frame. It stops well above the hero/barrel
   (ears ~y129, barrel top ~y101 at worst), so the frozen contact
   stays visible below and around it. */
function drawDeathOverlay(deadAge){
  var HOLD=fallDeath?340:800,SLIDE=360; /* fall: flash first, tablet soon after */
  if(deadAge<HOLD)return;
  var k=Math.min(1,(deadAge-HOLD)/SLIDE);
  var ease=1-Math.pow(1-k,3);                 /* ease-out cubic */
  var tw=192,th=80,tx=24;
  var ty=Math.round(14-(th+20)*(1-ease));     /* slides in from off-frame */
  disp.fillRect(tx,ty,tw,th,0);
  disp.drawRect(tx+3,ty+3,tw-6,th-6,1);
  disp.drawCenteredText(120,ty+9,'YOU DIED',1,2);
  disp.drawCenteredText(120,ty+29,'BY '+deathCause,1,1);
  drawLogoDivider(120,ty+41,62,1,0.5); /* rune divider echoing the logo rules */
  disp.drawCenteredText(120,ty+46,(typeof lab!=='undefined'&&lab.active)
    ?'TRAP LAB - '+trapDef().name
    :Math.floor(height)+'M / BEST '+Math.floor(best)+'M',1,1);
  disp.drawCenteredText(120,ty+62,'CIRCLE: RETRY - CENTRE: TITLE',1,1);
}
function heroFootX(){return Math.round(proj(0).x)-4;}
function proj(j){var a=HERO_A+j*STEP_A,d=Math.cos(a);
  /* x decreases as j rises: the staircase climbs up-left, the way
     the bunny faces and holds its torch. Barrels come down-right. */
  return{a:a,x:CX-R*Math.sin(a),y:FEET_Y-j*STEP_H+5*(1-d),d:d,
         sc:0.80+0.28*(d*0.5+0.5)};}
/* ---- barrel physics ------------------------------------------------
   A barrel lives at an absolute step position b.pos and bounces
   DOWN the tower in tall arcs, landing ON treads:
   normal/heavy hop 2 steps, fast hops 3 (longer, flatter).
   Hop height is ~88px at the hero -- the barrel's bottom clears
   his ears (63px) at apex. THE DODGE IS MOVING UNDER THE ARC:
   position yourself so the apex crosses over your head and it
   sails over you, lands on the tread behind, and keeps bouncing
   down the same lane. Mistime it and it lands on you.
   FRONT-ONLY LETHALITY: geometric overlap of the barrel body
   with the hero body (barrelTouchesHero) kills only when first
   contact is on his FRONT half -- the hazard centre at or ahead
   of his tread along the stair axis (r >= -0.25; he faces
   up-left, ahead is higher steps). First contact from BEHIND
   (r < -0.25: coat/back side, catching him from below-right,
   or him descending rear-first into it) is a non-lethal bump:
   feedback, and the barrel passes through/continues, with the
   rear classification sticking until they separate. Climbing
   into it, standing where it lands on his head/front, or being
   caught from ahead/above all still kill. The EARS are exempt: the hitbox top starts at head
   level, so a barrel can brush through the tall ear zone --
   bending the ears, CLOSE! -- and sail on. Survival is the
   barrel clearing over his head at apex (ears may graze) or
   missing his body entirely. The check is swept in
   substeps across the whole tick (step()), including hero
   movement from circling between ticks, so fast descending
   cannot tunnel through the barrel between sampled frames.
   Hero movement changes r, never the bounce phase -- the phase
   comes from b.pos alone. */
function barrelGeom(b,pos,hVal){
  var bPos=(pos===undefined?b.pos:pos);
  var heroH=(hVal===undefined?h:hVal);
  var r=bPos-heroH;
  var span=b.type==='fast'?3:2;
  var hopH=b.type==='normal'?88:80;      /* fast: flatter over 3 steps;
                                            heavy: lower, harder to duck under */
  var upper=Math.ceil(bPos/span-1e-9)*span;   /* tread it bounced from */
  var s=(upper-bPos)/span;                    /* 0=landed, 0.5=apex, 1=next tread */
  if(s<0)s=0;if(s>0.999)s=0.999;
  var p=proj(r);
  var bsDepth=0.70+0.24*Math.max(0,p.d);
  var bs=bsDepth*(b.type==='fast'?0.80:(b.type==='heavy'?1.14:1));
  var heightPx=hopH*bsDepth*Math.pow(Math.sin(Math.PI*s),0.8);         /* air under the barrel;
                                                  type size must not raise it */
  var surfY=p.y,botY=surfY+2-heightPx;
  var contact=s<0.045;
  var sx=1,sy=1;
  if(contact){var cq=s/0.045;                  /* impact squash -> launch */
    var sq=b.type==='heavy'?0.74:0.82;
    sy=sq+(1.05-sq)*Math.sin(cq*Math.PI/2);sx=1.16-0.18*cq;}
  else if(s<0.22){var rq=s/0.22;sy=1.05-0.05*rq;sx=0.97+0.03*rq;}   /* rising stretch */
  else if(s>0.78){var fq=(s-0.78)/0.22;sy=1+0.08*fq;sx=1-0.05*fq;}   /* falling stretch */
  var dw=Math.round(46*bs*sx),dh=Math.round(32*bs*sy);
  return{r:r,span:span,s:s,p:p,bs:bs,heightPx:heightPx,surfY:surfY,botY:botY,
         contact:contact,dw:dw,dh:dh,cx:p.x,x:Math.round(p.x-dw/2),
         y:Math.round(botY-dh),landingR:(upper-span)-heroH,
         frac:heightPx/(hopH*bsDepth)};
}
/* Geometric body overlap, nothing else: the barrel's core ellipse
   (sprite body minus its sparse rim) against the hero's core body
   box in screen space -- the hero is fixed on screen, sprX=112,
   so sprite cols 21..45 are x133..157. The box top is at HEAD
   level (sprite row 20, FEET_Y-43), NOT ear-tip level: rows
   0..19 are ears and flame, entirely outside the hitbox, so a
   barrel brushing or clipping through the ears never kills --
   it bends them (earGraze below) and reads as a close call.
   Flame, torch arm and coat-tail tip are outside the box too; a
   barrel two treads away does not reach it, and a barrel landing
   on the next tread does. Ducking lowers the box top with his
   head. No direction, velocity, barrel-phase or state condition
   anywhere in here: body overlap = death, clearance over the
   head at apex -- ears grazing or not, with room to keep
   climbing out from under the falling barrel at button speed --
   = life. */
function ellipseHitsBox(g,x0,x1,y0,y1){
  var rx=g.dw*0.34,ry=g.dh*0.38,cy=g.botY-g.dh/2;
  var qx=Math.max(x0,Math.min(x1,g.cx));
  var qy=Math.max(y0,Math.min(y1,cy));
  var dx=(g.cx-qx)/rx,dy=(cy-qy)/ry;
  return dx*dx+dy*dy<=1;
}
function barrelTouchesHero(g){
  return ellipseHitsBox(g,133,157,FEET_Y-43+6*duckSm,FEET_Y+1);
}
/* Ear zone only (sprite cols 26..40, rows 0..19): overlap here is
   a graze, never death -- feedback is bent ears + CLOSE!. */
function barrelGrazesEars(g){
  return ellipseHitsBox(g,138,152,FEET_Y-63+6*duckSm,FEET_Y-44+6*duckSm);
}
function drawBarrelShadow(b){
  /* Shadow on the tread under the barrel: wide and solid at
     landing, shrinking and fading as it rises to apex -- plus a
     landing chevron on the tread it will hit next, brightening
     as it falls. Together they telegraph where NOT to stand. */
  var g=barrelGeom(b);
  if(g.p.d<-0.30)return;
  if(g.r<6.5&&g.s>0.12&&g.landingR>-2.6&&g.landingR<6.5){
    var lp=proj(g.landingR),lx=Math.round(lp.x),ly=Math.round(lp.y);
    var lt=0.22+0.6*g.s;
    disp.drawLine(lx-8,ly-7,lx,ly-2,1,lt);
    disp.drawLine(lx,ly-2,lx+8,ly-7,1,lt);
    disp.drawLine(lx-8,ly-11,lx,ly-6,1,lt*0.55);
    disp.drawLine(lx,ly-6,lx+8,ly-11,1,lt*0.55);
  }
  var shRx=Math.max(4,Math.round(g.dw*(0.54-0.36*g.frac)));
  disp.fillEllipse(Math.round(g.cx),Math.round(g.surfY+3),shRx,2,0,
    g.contact?1:Math.max(0.16,0.92-0.72*g.frac));
}
function drawBarrel(b){
  var g=barrelGeom(b);
  if(g.p.d<-0.30)return;
  var tilt=Math.max(0.08,Math.min(1,0.55-0.45*Math.sin(g.p.a)));
  var ti=tilt<0.4?0:(tilt<0.72?1:2);
  var phase=Math.floor(((b.roll%(2*Math.PI))+2*Math.PI)
              /(2*Math.PI)*BARREL_PHASES)%BARREL_PHASES;
  var spr=BARREL_SPRITES[ti][phase];
  disp.drawBitmapScaled(g.x-2,g.y-2,spr.mask,spr.w,spr.h,g.dw+4,g.dh+4,0,spr.mask); /* halo */
  disp.drawBitmapScaled(g.x,g.y,spr.bmp,spr.w,spr.h,g.dw,g.dh,1,spr.mask,
    g.p.d<0.15?0.45:1);
  if(g.contact&&g.p.d>0.1){                    /* landing dust kicked sideways */
    var dd=Math.round(3+(g.s/0.045)*9),dy2=Math.round(g.botY);
    [[-g.dw/2-dd,0],[g.dw/2+dd,0],[-g.dw/2-dd+3,-3],[g.dw/2+dd-3,-3],
     [-g.dw/2-dd-2,-1],[g.dw/2+dd+2,-1]].forEach(function(o){
      disp.setPixel(Math.round(g.cx+o[0]),dy2+o[1]-1,1);});
  }
  if(state==='play'&&g.r<3.8&&g.r>1.1&&g.y>18){
    var blink=Math.floor(nowMs/240)%2===0,wx2=Math.round(g.p.x);
    if(blink){disp.drawLine(wx2-8,g.y-6,wx2-11,g.y-11,1);disp.drawLine(wx2,g.y-8,wx2,g.y-14,1);
      disp.drawLine(wx2+8,g.y-6,wx2+11,g.y-11,1);}
  }
}

/* ---- stair-climb gait ------------------------------------------------
   Phase is climb distance h itself: one footfall per step travelled,
   feet alternate, full cycle = 2 steps. A stance foot is LOCKED to
   its tread: its relative index j falls exactly as fast as h rises,
   so it travels down-right with that tread and never slides. The
   swing foot lifts, knee bent, and plants on the tread ahead.
   Reversing runs the same cycle backwards (steps back down).
   walkW blends the cycle into a planted idle stance on stopping,
   so he settles instead of freezing mid-step. */
function footPose(k){ /* k=0 near leg, k=1 far leg */
  var u=((h/2+k*0.5)%1+1)%1,stance,s,j,lift=0,toe=0;
  if(u<0.5){stance=true;s=u*2;j=0.65-s;            /* stance: j +0.65 -> -0.35 */
    toe=s>0.75?(s-0.75)/0.25:0;}                   /* heel rises, toe push-off */
  else{stance=false;s=(u-0.5)*2;                   /* swing: j -0.35 -> +0.65 */
    var e=s*s*(3-2*s);j=-0.35+e;
    lift=Math.sin(Math.PI*s)*11;                   /* clears the step edge */
    toe=Math.sin(Math.PI*Math.min(1,s*1.2));}      /* toe points, then flattens */
  var gp=proj(j),gx=gp.x+(k?2:-6),gy=gp.y-lift;
  var ip=proj(k?-0.15:0.45),ix=ip.x+(k?2:-6),iy=ip.y;  /* idle stance feet */
  var w=walkW,dist=Math.hypot(gx-ix,gy-iy);
  return{x:ix+(gx-ix)*w,
         y:iy+(gy-iy)*w-Math.sin(Math.PI*w)*Math.min(7,dist*0.3),
         groundY:iy+(gp.y-iy)*w,lift:lift*w,toe:toe*w,stance:stance};
}
function kneeIK(hip,foot,L1,L2){
  var dx=foot.x-hip.x,dy=foot.y-3-hip.y;
  var d=Math.max(4,Math.min(L1+L2-0.5,Math.hypot(dx,dy)));
  var ux=dx/Math.hypot(dx,dy),uy=dy/Math.hypot(dx,dy);
  var a=(L1*L1-L2*L2+d*d)/(2*d),hh=Math.sqrt(Math.max(0,L1*L1-a*a));
  return{x:hip.x+ux*a-uy*hh,y:hip.y+uy*a+ux*hh};   /* knee forward (facing left) */
}
function drawLeg(hip,foot,near){
  var knee=kneeIK(hip,foot,14,14);
  /* slim tapered legs (~1/3 narrower than the old uniform
     9px strokes): thigh eases hip->knee, shin knee->ankle.
     Far leg a touch thinner and dimmer so the pair never
     merges into one blob. Black under-stroke is only ~1px
     a side now -- an outline, not extra bulk. */
  var tw0=near?5.4:4.8,tw1=near?4.6:4.0;   /* thigh widths */
  var sw0=near?4.6:4.0,sw1=near?3.6:3.2;   /* shin widths */
  var tone=near?1:0.88,halo=2.2;   /* far: dimmer, not speckled */
  disp.drawTaperedLimb(hip.x,hip.y,knee.x,knee.y,tw0+halo,tw1+halo,0);
  disp.drawTaperedLimb(knee.x,knee.y,foot.x,foot.y-3,sw0+halo,sw1+halo,0);
  disp.drawTaperedLimb(hip.x,hip.y,knee.x,knee.y,tw0,tw1,1,tone);
  disp.drawTaperedLimb(knee.x,knee.y,foot.x,foot.y-3,sw0,sw1,1,tone);
  /* smaller bunny foot: shorter heel->toe, tapering to the
     toes, flat when planted, toe-down in swing / push-off,
     black sole line grounding it on the tread */
  var heelX=foot.x+3,toeX=foot.x-7;
  var heelY=foot.y-3-foot.toe*3,toeY=foot.y-3+foot.toe*2;
  disp.drawTaperedLimb(heelX,heelY,toeX,toeY,4.6+halo,3.8+halo,0);
  disp.drawTaperedLimb(heelX,heelY,toeX,toeY,4.6,3.8,1,tone);
  /* toe separation: two short black slits in from the toe tip,
     following the foot's angle so they survive push-off */
  var fdx=toeX-heelX,fdy=toeY-heelY,flen=Math.hypot(fdx,fdy);
  var ux=fdx/flen,uy=fdy/flen,px=-uy,py=ux;
  [-0.9,0.9].forEach(function(off){
    disp.drawLine(Math.round(toeX-ux*0.2+px*off),Math.round(toeY-uy*0.2+py*off),
                  Math.round(toeX-ux*2.8+px*off),Math.round(toeY-uy*2.8+py*off),0);
  });
  /* sole line only when planted -- across a toe-down swing
     foot it would comb the toes apart */
  if(foot.toe<0.35)disp.drawLine(toeX,foot.y+1,heelX,foot.y+1,0);
  return knee;
}

/* =====================================================================
   TRAP LAB — the five traps from the original game, now live in
   real runs (see TRAPS IN THE REAL RUN below) and still
   practisable here, each isolated on the real staircase with the
   real bunny and controls. Auto mode loops a safe
   scripted dodge at speeds the buttons can match (<=2.3 steps/s);
   manual mode hands the circling to the player. Grabbing the pad /
   arrows / climb buttons during auto takes manual control in place.
   Death is the instant freeze + white invert + tablet, except the
   crumbling step: the bunny visibly falls, then the screen flashes.
   All art is original, drawn through the 1-bit engine API.
   ===================================================================== */
var lab={active:false,type:'spear',def:null,anchor:0,rearPass:false,
  mode:'auto',slow:false,t:0,tPrev:0,
  base:10,successT:0,passed:false,crumbleT:0,stepped:false,
  collapsed:false,collapseAge:0,phaseLabel:'',
  crumbleGroup:2,crumbleSteps:[], /* group of 2-3, per-step timers */
  brickPatch:0,brickScars:[]}; /* fallen patches: scarred for good */
var heroFallY=0; /* crumbling-step drop: hero's fall offset in px */
var fallTorchInfo=null; /* detached torch pos/separation while falling */
var fallT=0,fallDeath=false; /* lethal-fall sequence clock / flash flag */
var TRAPS={
spear:{name:'SPEAR',cause:'A PIERCING SPEAR',initR:4,triggerAt:0.8,autoDur:4.4,
  phases:[['IDLE',0.8],['TELEGRAPH',0.6],['THRUST',0.12],['HOLD',0.35],
          ['RETRACT',0.35],['COOLDOWN',0.9]],
  auto:[[0,0],[0.8,0.7],[2.0,0.7],[4.15,4.8],[4.4,4.8]],
  spec:[['Telegraph','0.60s — a crack splits the inside of the step ahead and breaks out through its riser face (the vertical face dropping to the tread below), no taller than the stair itself, its chipped edges merged into the stone. It rumbles, dust puffs out of the riser, the spear tip glints as it pokes from the crack, and a dashed hint line starts at the crack in the step and shows the exact horizontal thrust path'],
        ['Active','Thrust 0.12s + hold 0.35s. The spear shoots left-to-right, horizontally OUT OF THE FOOTSTEP through the crack in its riser face, over the tread below, toward your front. The part still inside the step stays hidden in the stone. Lethal only in thrust/hold; retract is safe to cross'],
        ['Safe window','3.15s from retract start to next thrust (retract 0.35 + cooldown 0.90 + idle 0.80 + telegraph 0.60)'],
        ['Dodge','Stop or reverse below the cracked step while the hint line is up — do not climb into the spear line — then cross while it retracts back into the step'],
        ['Death','Front/body in the horizontal spear line during thrust/hold — A Piercing Spear. Already past the cracked step, a thrust into your back is a harmless bump'],
        ['In the climb','From ~6m (the first trap of every run, after a gentle barrel-only start), then throughout; anchor spacing tightens from 15-19 steps to 11-16 past 50m. Its clock starts when you are close enough to see the crack, and barrel spawns pause while it is imminent, so waiting below the spear line is always safe']]},
spikes:{name:'SPIKES',cause:'STONE SPIKES',initR:2.4,triggerAt:0.7,autoDur:4.6,
  phases:[['IDLE',0.7],['TELEGRAPH',0.5],['RISE',0.12],['HOLD',0.8],
          ['RETRACT',0.3],['COOLDOWN',0.9]],
  auto:[[0,0],[1.2,1.2],[2.42,1.2],[4.2,4.4],[4.6,4.4]],
  spec:[['Telegraph','0.50s — holes and scratches are always visible on the two spiked treads; tips peek, dust puffs, tick marks'],
        ['Active','Rise 0.12s + hold 0.80s, 5 spikes then 3 spikes on consecutive steps. Lethal above 35% raised'],
        ['Safe window','3.10s from retract start to next rise (retract 0.30 + cooldown 0.90 + idle 0.70 + telegraph 0.50); crossing 2 steps needs ~1.4s'],
        ['Dodge','Wait below the first spiked tread, cross both steps while down. Do not camp on a spiked tread'],
        ['Death','Stepping on raised spikes, or spikes rising under your feet — Stone Spikes'],
        ['In the climb','10m+, the second trap you meet. Holes are visible before the clock starts; barrel spawns pause while the spiked treads are imminent']]},
reaper:{name:'GRIM REAPER',cause:'THE GRIM REAPER',initR:2.6,triggerAt:0.8,autoDur:5.95,
  phases:[['FADE IN',0.8],['CHARGE',1.5],['TURN',0.35],['RUN AWAY',1.8],
          ['FADE OUT',0.6],['HIDDEN',0.9]],
  auto:[[0,0],[0.8,-0.15],[2.3,-1.35],[2.65,-1.35],[4.45,2.45],[5.05,3.7],[5.95,4.7]],
  spec:[['Telegraph','Fades in ahead over 0.80s \u2014 black hooded robe, white skull face, scythe raised. Solid above 55% opacity; while hidden, two faint eye-dots mark where he will reappear'],
        ['Active','CHARGE 1.50s: he RUNS TOWARD you down the stairs, scythe raised, skull facing you. Head-on contact while he charges, solid, on your front is death. Ears excluded, same as barrels'],
        ['Pass window','TURN 0.35s (skid, back turns, scythe swings round and slings across his back \u2014 shaft diagonal, blade up over his shoulder, strap across the robe, bouncing as he runs), then RUN AWAY 1.80s back up the stairs: chase and PASS him while his back is turned \u2014 contact then is safe, even while solid. Fade-out + hidden after'],
        ['Dodge','Slow or reverse while he charges so he turns short of you, then climb straight through him as he runs away. Do not meet him head-on'],
        ['Death','Charging reaper touching your front \u2014 The Grim Reaper. From behind, or while he runs away, he passes harmlessly (front-only rule)'],
        ['In the climb','40m+ (guaranteed by 54m). He never fades in while a barrel is in the lane and no barrel spawns during his cycle, so reversing away from the charge is always open']]},
crumble:{name:'CRUMBLING STEPS',cause:'A LETHAL FALL',initR:2.0,triggerAt:0,autoDur:4.4,
  phases:[['CRACKED',1],['CRACKING',1],['COLLAPSED',1]],
  /* wait just below the group, then cross at one steady climb
     (~2.1 steps/s, button speed): each step is stood on ~0.44s,
     well inside its 0.90s. Linear, not eased -- see autoOffset */
  auto:[[0,0],[0.85,1.5],[1.15,1.5],[2.85,5.0],[4.4,5.0]],
  spec:[['Group','ALWAYS a group of 2 or 3 consecutive crumbling steps together \u2014 minimum 2, maximum 3, never a single step, never 4+. The Lab alternates a group of 2 and a group of 3 each cycle so both can be validated'],
        ['Telegraph','Cracks are visible on every tread in the group before you step on it. Stepping on one: its cracks widen, dust falls, that step shakes'],
        ['Active','Each step collapses individually after 0.90s cumulative stood-on time. The timer is per step and cumulative \u2014 stepping off pauses it, cracks stay. A collapsed step leaves a gap in the flight'],
        ['Safe window','0.90s on each step total. Crossing the whole group at a steady button-speed climb uses ~0.44s per step'],
        ['Dodge','Keep moving across the entire group without stopping. Camping on any one step, or reversing back onto it, spends its remaining time'],
        ['Death','Still on a step at its collapse: it gives way and the bunny falls past the stairs into darkness (~0.9s, arms flailing, torch torn from his hand and tumbling away, chunks dropping with him), then the screen flashes white and the tablet lands \u2014 A Lethal Fall'],
        ['In the climb','20m+ (guaranteed by 34m), anti-camping. Groups of 2-3 only, never adjacent to another trap; barrel spawns pause while you approach and cross, so keeping moving is always possible']]},
bricks:{name:'FALLING BRICKS',cause:'A LOOSE BRICK',initR:2.2,triggerAt:0.5,autoDur:4.4,
  phases:[['IDLE',0.5],['TELEGRAPH',1.1],['DROP',0.42],['SHATTER',0.55],
          ['COOLDOWN',1.0]],
  auto:[[0,0],[2.3,0.4],[3.9,3.4],[4.4,3.4]],
  spec:[['Telegraph','Proximity-triggered: in a real run the patch is plain tower wall from a distance \u2014 same tone and courses as the rest of the wall, no outline, crack, shadow or shake to spot early. Only when you are about 5 steps from the drop tread does it stir: 0.50s of faint cracks and grit, then 1.10s escalating \u2014 mortar cracks widen around the bricks in their courses, they shift and protrude from the wall face shaking harder and harder, dust and grit trickle from the joints, a pebble drops, and the shadow grows on the tread below. Retreat before it detaches and the loosening pauses, then settles back into the wall. (The Lab shows the patch clearly from the start so you can practise)'],
        ['Active','The main brick detaches and falls (0.42s), tumbling slightly, leaving a dark recessed hole in the wall; it shatters on the tread into shards and rubble. On some patches a smaller brick from the course above follows staggered during the shatter, one step further up. Once fallen, a brick NEVER revives in the same place: its hole/scar and rubble persist, and the next cycle a NEW patch elsewhere in the wall (different position and course) loosens instead. Only the explicit Replay button resets the whole wall; after every patch has fallen the wall is spent until then'],
        ['Safe window','Shatter 0.55s + cooldown 1.00s, then the next patch elsewhere needs idle 0.50s + telegraph 1.10s before it falls; cross while they are down'],
        ['Dodge','Watch the bricks shake and protrude and the shadow grow: slow or reverse so the main brick lands ahead of you, or advance past the shadow before it detaches. The shake is your warning \u2014 nothing falls without it'],
        ['Death','Front/head hit only \u2014 A Loose Brick. A brick landing behind you, or bumping your coat, is safe (front-only rule)'],
        ['In the climb','15m+, the third trap you meet. The patch only reveals itself when you are close, so it cannot be read from down the tower. Each patch loosens once, falls, and leaves its scar and rubble on the tower as you pass; the next bricks are a different patch further up \u2014 never the same holes. Barrel spawns pause while the patch is shaking']]}
};
function trapDef(){return TRAPS[lab.type];}
/* A trap CONTEXT is one trap instance: {type,def,t,tPrev,anchor,
   crumbleSteps,crumbleGroup,brickPatch,brickScars,rearPass}.
   The Lab's single trap is the lab object itself; a real run
   carries an array of contexts placed ahead on the tower. All
   shared geometry/drawing/collision reads the current context
   TC, so Lab-validated art and rules run unchanged in the game.
   anchor is the absolute step position of the trap origin
   (lab: base+initR; run: the generated placement). */
var TC=null;
var runTraps=[],trapLog=[],trapCounts={},trapCursor=10,rngState=1,seenTrapTypes={};
var nextTrapForce=null; /* 50m+ compatible pair: forced next type */
function syncLabCtx(){lab.def=trapDef();lab.anchor=lab.base+lab.def.initR;TC=lab;return lab;}
function trapR(ctx,hVal){return ctx.anchor-(hVal===undefined?h:hVal);}
/* CRUMBLING GROUP: always 2 or 3 consecutive steps together --
   never a single crumbling step, never 4+. Each step in the
   group carries its own cumulative stood-on timer and collapses
   individually, leaving a gap; crossing means keep moving.
   The Lab alternates group sizes 2 -> 3 -> 2 each cycle. */
function initCrumbleSteps(){
  lab.crumbleGroup=(lab.crumbleGroup===3)?3:2;   /* clamp to 2..3 */
  lab.crumbleSteps=[];
  for(var i=0;i<lab.crumbleGroup;i++)
    lab.crumbleSteps.push({off:i,t:0,stepped:false,
                           collapsed:false,age:0});
  syncCrumble();
}
function syncCrumble(){ /* aggregates for phase line / debug */
  lab.stepped=lab.crumbleSteps.some(function(s){return s.stepped;});
  lab.collapsed=lab.crumbleSteps.some(function(s){return s.collapsed;});
  lab.crumbleT=lab.crumbleSteps.reduce(function(m,s){
    return Math.max(m,s.t);},0);
  var ages=lab.crumbleSteps.filter(function(s){return s.collapsed;})
    .map(function(s){return s.age;});
  lab.collapseAge=ages.length?Math.max.apply(null,ages):0;
}
function crumbleStepForN(n){ /* group step owning world step n */
  var list=(lab.active&&lab.type==='crumble')?[lab]
    :runTraps.filter(function(t){return t.type==='crumble';});
  for(var i=0;i<list.length;i++){
    var off=n-Math.round(list[i].anchor);
    if(off>=0&&off<list[i].crumbleSteps.length)
      return list[i].crumbleSteps[off];
  }
  return null;
}
function trapCycle(def){var s=0;def.phases.forEach(function(p){s+=p[1];});return s;}
function phaseAt(def,t){
  var cyc=trapCycle(def),tt=((t%cyc)+cyc)%cyc,acc=0;
  /* Falling bricks never wrap around: once they are down they
     stay down (cooldown holds) until the lab relocates to a new
     patch. Wrapping here was bricks reviving in the same holes. */
  if(def===TRAPS.bricks&&t>=cyc)tt=cyc-0.001;
  for(var i=0;i<def.phases.length;i++){
    if(tt<acc+def.phases[i][1])
      return{name:def.phases[i][0],k:(tt-acc)/def.phases[i][1],index:i,tt:tt};
    acc+=def.phases[i][1];
  }
  return{name:def.phases[0][0],k:0,index:0,tt:0};
}
function labTrapR(hVal){return lab.base+trapDef().initR-(hVal===undefined?h:hVal);}
function autoOffset(def,t){
  var keys=def.auto;
  if(t<=keys[0][0])return keys[0][1];
  for(var i=1;i<keys.length;i++){
    if(t<=keys[i][0]){
      var f=(t-keys[i-1][0])/(keys[i][0]-keys[i-1][0]);
      /* crumbling group is crossed at one steady climb, no
         easing dwell on any step; other demos ease in/out */
      if(def!==TRAPS.crumble)f=f*f*(3-2*f);
      return keys[i-1][1]+(keys[i][1]-keys[i-1][1])*f;
    }
  }
  return keys[keys.length-1][1];
}
/* ---- trap geometry (shared by drawing and collision) ---- */
/* HORIZONTAL spear, left-to-right, OUT OF THE FOOTSTEP:
   initR is a whole number of steps, so the trap is anchored
   to one real drawn step block ahead (never floating in the
   gap between two footsteps), and crack + spear move locked
   to that block as the tower moves. The crack is INSIDE that
   step, breaking out through its RISER face -- the vertical
   face at the block's right (downhill) edge, dropping to the
   tread below, as in the sketch: crack scribble inside the
   step, spear arrow exiting horizontally through the riser
   over the lower tread toward the bunny's front. Crack
   centre sits 9px inside the riser edge, 10px below the
   tread; total crack height (slit + chips + branch cracks,
   topY+4..topY+15) stays inside the 17px step block, never
   taller than the stair itself. Only the part of the spear
   past the riser edge is drawn -- the rear stays hidden
   inside the stone, so it visibly comes OUT OF the step.
   Waiting below the cracked step is safe: at the auto wait
   (r=3.3) the tip stops ~3px short of his front; climbing
   ~0.2 steps closer during thrust/hold puts his front in
   the line, at chest height by then. Telegraph shows a
   dashed hint line from the crack in the step along the
   exact thrust path to full reach. */
function spearGeom(ph,r){
  var ext=0;
  if(ph.name==='TELEGRAPH')ext=13;                /* tip poking from riser */
  else if(ph.name==='THRUST')ext=13+19*ph.k;
  else if(ph.name==='HOLD')ext=32;
  else if(ph.name==='RETRACT')ext=32*(1-ph.k);
  var p=proj(r);
  /* trap step block exactly as drawScene draws it */
  var w=41*p.sc*(0.55+0.45*Math.max(0,p.d));
  var edgeX=p.x-w*0.58,topY=p.y;                  /* block left edge / top */
  var riserX=edgeX+w;                             /* downhill riser face */
  var crackX=riserX-9,crackY=topY+10;             /* crack centre, inside step */
  return{crackX:crackX,crackY:crackY,edgeX:edgeX,riserX:riserX,topY:topY,
         stepW:w,stepH:STEP_H+2,ext:ext,dirX:1,dirY:0,
         tipX:crackX+ext,tipY:crackY,p:p,r:r};
}
function spikesAmount(ph){
  if(ph.name==='TELEGRAPH')return 0.16;
  if(ph.name==='RISE')return ph.k;
  if(ph.name==='HOLD')return 1;
  if(ph.name==='RETRACT')return 1-ph.k;
  return 0;
}
/* Falling bricks: NO platform, ledge or stand. A patch of the
   tower wall above and ahead holds bricks in their masonry
   courses (course height ~18px, matching the wall pool blocks).
   IDLE they sit flush and intact. TELEGRAPH (1.10s) mortar
   cracks widen, the bricks shift and protrude from the wall
   face (lit top/left side faces grow), shaking harder, dust
   and grit trickling from the joints, a pebble dropping, the
   shadow growing on the tread below. DROP the main brick
   detaches and falls onto that shadow, tumbling slightly,
   leaving a dark recessed hole/scar in the wall. SHATTER it
   breaks into shards on the tread while, on some patches, a
   smaller companion brick from the course above detaches and
   falls one step further up. COOLDOWN the holes and rubble
   remain -- nothing rolls back in, ever: the next cycle a NEW
   patch elsewhere in the wall loosens (BRICK_PATCHES, offsets
   from the original patch origin, each patch's holes clear of
   every earlier scar), and the old scars + rubble stay drawn.
   Only the explicit Replay button resets the whole wall; when
   every patch has fallen the wall is spent until then.
   Neighbour bricks loosen and stay cracked beside the patch.
   Only mode 'fall' is lethal. */
var BRICK_PATCHES=[
  {dx:0,  dy:0,  comp:[-20,-18], nb:[[33,0,26,17],[18,-18,34,15]]},
  {dx:22, dy:-18,comp:[-2,-36],  nb:[[55,-18,26,17],[40,-36,34,15]]},
  {dx:-16,dy:18, comp:[-36,0],   nb:[[17,18,26,17],[-52,18,34,15]]},
  {dx:38, dy:0,  comp:null,      nb:[[71,0,26,17],[60,-18,34,15]]},
  {dx:34, dy:-36,comp:null,      nb:[[67,-36,26,17]]},
  {dx:-38,dy:-36,comp:null,      nb:[[-71,-36,26,17],[-56,-18,34,15]]},
  {dx:22, dy:18, comp:null,      nb:[[55,18,26,17]]},
  {dx:-20,dy:36, comp:null,      nb:[[-53,36,26,17],[-56,18,34,15]]}
];
function brickPatch(){return BRICK_PATCHES[TC?TC.brickPatch:lab.brickPatch]||null;}
function bricksFallen(){
  return lab.type==='bricks'&&!!BRICK_PATCHES[lab.brickPatch]&&
    phaseAt(TRAPS.bricks,lab.t).index>=2;   /* DROP or later */
}
function archiveBrickPatch(){
  if(lab.type!=='bricks'||!BRICK_PATCHES[lab.brickPatch])return;
  if(lab.brickScars.indexOf(lab.brickPatch)<0)
    lab.brickScars.push(lab.brickPatch);
  lab.brickPatch++;                          /* next patch elsewhere */
}
function brickGeom(ph,r,second){
  var patch=brickPatch();
  if(!patch||(second&&!patch.comp))return null;
  var rr=r+(second?1:0),gp=proj(rr);
  var w=second?30:38,hh=second?15:17;
  var mp=proj(r);                          /* main landing tread */
  var Mx=mp.x-14,My=mp.y-76;               /* patch origin */
  var odx=second?patch.comp[0]:patch.dx;
  var ody=second?patch.comp[1]:patch.dy;
  var homeX=Mx+odx,homeY=My+ody;
  /* rubble lands offset toward the patch side of the tread
     (never toward the hero), so the fall stays near-vertical */
  var landX=gp.x+Math.min(0,odx*0.6);
  var base={r:rr,second:!!second,w:w,h:hh,homeX:homeX,homeY:homeY,
            Mx:Mx,My:My,shadowY:gp.y,landX:landX,angle:0,shake:0,
            shadowK:0,protrude:0,loosen:0,mode:'wall',landed:true};
  function at(cx,cy,angle,mode,shake,shadowK,protrude,loosen){
    base.cx=cx;base.cy=cy;base.angle=angle;base.mode=mode;
    base.shake=shake;base.shadowK=shadowK;base.protrude=protrude;
    base.loosen=loosen;base.landed=(mode!=='fall');
    return base;
  }
  function wallAt(protrude,loosen,shake,shadowK,tilt){
    /* protruding = face shifts down-right out of the wall */
    return at(homeX+3.5*protrude,homeY+2.5*protrude,
              (second?-0.05:0.07)*protrude+(tilt||0),
              'wall',shake,shadowK,protrude,loosen);
  }
  function fallAt(d,startP){
    var sx=homeX+3.5*startP,sy=homeY+2.5*startP;
    var ex=landX,ey=gp.y-hh/2+1;
    var ex2=d*d*(3-2*d);                  /* drops, then drifts */
    return at(sx+(ex-sx)*ex2,sy+(ey-sy)*d*d,
              second?-0.11-0.34*d:0.07+0.43*d,
              'fall',0,1,0,1);
  }
  function landedAt(){
    return at(landX,gp.y-hh/2+1,second?-0.45:0.5,'landed',0,1,0,1);
  }
  if(second){
    /* IDLE is the subtle stir: faint loosening + a whisper of
       shadow, no shake, no protrusion yet */
    if(ph.name==='IDLE')return wallAt(0,0.10*ph.k,0,0.06*ph.k);
    if(ph.name==='TELEGRAPH'){             /* loosens with the main brick */
      var sk=ph.k,se=sk*sk*(3-2*sk);       /* eased: slow, then obvious */
      return wallAt(0.7*se,se,0.10+1.8*sk*sk*sk,0.55*se);
    }
    if(ph.name==='DROP'){                  /* protrudes further, starts to tilt out */
      var tk=ph.k;
      return wallAt(0.7+0.45*tk,1,0.4+1.6*(1-tk),0.55+0.45*tk,-0.06*tk);
    }
    if(ph.name==='SHATTER'){               /* staggered fall */
      var dk=Math.min(1,ph.k/0.66);
      return dk<1?fallAt(dk,1.15):landedAt();
    }
    return landedAt();                     /* COOLDOWN: rubble + scar remain */
  }
  if(ph.name==='IDLE')return wallAt(0,0.16*ph.k,0,0.10*ph.k);
  if(ph.name==='TELEGRAPH'){
    var k=ph.k,e=k*k*(3-2*k);              /* eased escalation */
    return wallAt(e,e,0.12+2.4*k*k*k,e);
  }
  if(ph.name==='DROP')return fallAt(ph.k,1);
  return landedAt();                       /* SHATTER / COOLDOWN */
}
/* FRONT-ONLY RULE, shared by every hazard: lethal only if the
   hazard centre is at/ahead of the hero's tread along the stair
   axis at first contact (rel >= -0.25). Behind = bump, pass. */
function frontLethal(rel){return rel>=-0.25;}
/* Grim Reaper cycle: fade in ahead -> CHARGE running toward
   the hero down the stairs (skull + raised scythe facing him,
   lethal head-on while solid) -> TURN (skid, back turns,
   scythe lowers) -> RUN AWAY back up the stairs (back turned,
   safe to chase and pass through him even while solid) ->
   fade out -> hidden. delta is his step offset from the trap
   origin; facing 'toward' shows the skull, 'away' the hood's
   back -- the pass cue is readable at a glance. */
function reaperState(ph){
  if(ph.name==='FADE IN')
    return{delta:0.5,opacity:ph.k,mode:'fadein',facing:'toward'};
  if(ph.name==='CHARGE'){
    return{delta:0.5-2.85*(ph.k*ph.k*0.35+ph.k*0.65),opacity:1,
           mode:'charge',facing:'toward'};
  }
  if(ph.name==='TURN')
    return{delta:-2.35-0.10*ph.k,opacity:1,mode:'turn',
           facing:ph.k<0.5?'toward':'away'};
  if(ph.name==='RUN AWAY')
    return{delta:-2.45+2.35*ph.k,opacity:1,mode:'flee',facing:'away'};
  if(ph.name==='FADE OUT')
    return{delta:-0.10+0.60*ph.k,opacity:1-ph.k,mode:'fadeout',facing:'away'};
  return{delta:0.5,opacity:0,mode:'hidden',facing:'toward'};
}
/* Segment vs axis-aligned box (slab method). */
function segHitsBox(x0,y0,x1,y1,minX,maxX,minY,maxY){
  var t0=0,t1=1,dx=x1-x0,dy=y1-y0,p,q,tt;
  var checks=[[-dx,x0-minX],[dx,maxX-x0],[-dy,y0-minY],[dy,maxY-y0]];
  for(var i=0;i<4;i++){p=checks[i][0];q=checks[i][1];
    if(p===0){if(q<0)return false;}
    else{tt=q/p;
      if(p<0){if(tt>t1)return false;if(tt>t0)t0=tt;}
      else{if(tt<t0)return false;if(tt<t1)t1=tt;}}}
  return true;
}
/* Pure contact test at a given lab time / hero height.
   Hero body box is the barrel one: x133..157, head level down,
   ears excluded. Returns {cause,rel} on any body contact --
   rel is the hazard centre along the stair axis relative to
   the hero (ahead positive); frontLethal(rel) decides death.
   labCollisionAt is the lethal-only view (debug checks). */
function trapContactAt(ctx,tVal,hVal){
  TC=ctx;
  var def=ctx.def,ph=phaseAt(def,tVal),r=ctx.anchor-hVal;
  if(ctx.type==='spear'){
    if(ph.name!=='THRUST'&&ph.name!=='HOLD')return null;
    var g=spearGeom(ph,r);
    /* horizontal shaft segment vs hero body box (ears excluded,
       box padded 3px for shaft/head width) */
    if(segHitsBox(g.crackX,g.crackY,g.tipX,g.tipY,130,160,FEET_Y-46,FEET_Y+4))
      return{cause:def.cause,rel:r};
  }else if(ctx.type==='spikes'){
    if(spikesAmount(ph)<=0.35)return null;
    if(Math.abs(r)<0.42)return{cause:def.cause,rel:r};
    if(Math.abs(r+1)<0.42)return{cause:def.cause,rel:r+1};
  }else if(ctx.type==='reaper'){
    var gs=reaperState(ph);
    /* lethal ONLY head-on: solid and running toward the hero.
       Turning / running away / fading = safe to pass through */
    if(gs.mode!=='charge'||gs.opacity<=0.55)return null;
    var gp=proj(r+gs.delta);
    var gg={dw:30,dh:44,botY:gp.y+2,cx:gp.x}; /* robe body ~30x44, feet on tread */
    if(ellipseHitsBox(gg,133,157,FEET_Y-43,FEET_Y+1))
      return{cause:def.cause,rel:r+gs.delta};
  }else if(ctx.type==='bricks'){
    var bricks=[brickGeom(ph,r,false),brickGeom(ph,r,true)];
    for(var ri=0;ri<bricks.length;ri++){
      var rk=bricks[ri];if(!rk||rk.landed)continue;
      var rg={dw:rk.w,dh:rk.h,botY:rk.cy+rk.h/2,cx:rk.cx};
      if(ellipseHitsBox(rg,133,157,FEET_Y-43,FEET_Y+1))
        return{cause:def.cause,rel:rk.r};
    }
  }
  return null;
}
function labContactAt(tVal,hVal){return trapContactAt(syncLabCtx(),tVal,hVal);}
function labCollisionAt(tVal,hVal){
  var c=labContactAt(tVal,hVal);
  return(c&&frontLethal(c.rel))?c.cause:null;
}
function labDanger(){
  if(lab.type==='crumble')return state==='falling'||
    lab.crumbleSteps.some(function(s){return s.stepped&&!s.collapsed;});
  var ph=phaseAt(trapDef(),lab.t);
  if(lab.type==='spear')return ph.name==='THRUST'||ph.name==='HOLD';
  if(lab.type==='spikes')return spikesAmount(ph)>0.35;
  if(lab.type==='reaper'){var rs=reaperState(ph);
    return rs.mode==='charge'&&rs.opacity>0.55;}
  if(lab.type==='bricks')return !!BRICK_PATCHES[lab.brickPatch]&&
    (ph.name==='DROP'||ph.name==='SHATTER');
  return false;
}
function labPhaseName(){
  if(lab.type==='bricks'&&!BRICK_PATCHES[lab.brickPatch])return 'WALL SPENT';
  if(lab.type==='crumble'){
    if(state==='falling')return 'FALLING';
    var live=lab.crumbleSteps.filter(function(s){
      return s.stepped&&!s.collapsed;});
    if(live.length){
      var worst=Math.max.apply(null,live.map(function(s){return s.t;}));
      return 'CRACKING '+(Math.max(0,0.9-worst)).toFixed(2)+'S LEFT';
    }
    var gone=lab.crumbleSteps.filter(function(s){return s.collapsed;}).length;
    if(gone)return 'COLLAPSED '+gone+'/'+lab.crumbleGroup;
    return 'CRACKED \u00d7'+lab.crumbleGroup+' \u2014 KEEP MOVING';
  }
  return phaseAt(trapDef(),lab.t).name;
}
function updateLabPanel(){
  var def=trapDef();
  document.getElementById('labSpecTitle').textContent=
    'TRAP SPEC \u2014 '+def.name+'  \u00b7  DEATH: '+def.cause;
  document.getElementById('labSpecGrid').innerHTML=def.spec.map(function(row){
    return '<span>'+row[0].toUpperCase()+'</span><div>'+row[1]+'</div>';
  }).join('');
  document.querySelectorAll('.trapBtn').forEach(function(b){
    b.setAttribute('aria-pressed',b.getAttribute('data-trap')===lab.type?'true':'false');
  });
  document.getElementById('labAutoBtn').setAttribute('aria-pressed',lab.mode==='auto'?'true':'false');
  document.getElementById('labManualBtn').setAttribute('aria-pressed',lab.mode==='manual'?'true':'false');
  document.getElementById('labSlowBtn').setAttribute('aria-pressed',lab.slow?'true':'false');
  lab.phaseLabel='';
}
function updateLabPhaseLine(){
  var label=labPhaseName()+'|'+(labDanger()?'D':'S')+'|'+lab.mode+'|'+(lab.slow?'slow':'');
  if(label===lab.phaseLabel)return;
  lab.phaseLabel=label;
  document.getElementById('labPhase').innerHTML=
    '<b>'+trapDef().name+'</b> \u00b7 phase <b>'+labPhaseName()+'</b> \u00b7 '+
    (labDanger()?'<span class="danger">DANGER \u2014 lethal now</span>'
                :'<span class="safe">SAFE window</span>')+
    ' \u00b7 '+(lab.mode==='auto'?'auto demo looping \u2014 hold ASCEND / DESCEND or grab the pad to take control'
                            :'manual \u2014 hold ASCEND / DESCEND or circle to dodge')+
    (lab.slow?' \u00b7 slow-mo 0.35\u00d7':'');
}
/* full=true is the explicit Replay / fresh-scene reset: the
   only way fallen bricks ever come back. Every other reset
   (auto-loop, clean pass, death retry, mode switch) archives a
   fallen brick patch as a permanent scar and relocates to a
   new patch elsewhere -- never bricks in the same holes. */
function resetLabDemo(full,advanceCrumble){
  syncLabCtx();
  var def=trapDef();
  if(lab.type==='bricks'){
    if(full){lab.brickPatch=0;lab.brickScars=[];}
    else if(bricksFallen())archiveBrickPatch();
  }
  if(lab.type==='crumble'){
    /* full reset (Replay / fresh trap) starts at a group of 2;
       each completed cycle alternates 2 -> 3 -> 2 so both group
       sizes get validated. Death retry keeps the same group. */
    if(full)lab.crumbleGroup=2;
    else if(advanceCrumble)
      lab.crumbleGroup=(lab.crumbleGroup===2)?3:2;
  }
  lab.t=0;lab.tPrev=0;lab.successT=0;lab.passed=false;lab.rearPass=false;
  initCrumbleSteps();
  heroFallY=0;fallT=0;fallDeath=false;deathFb=null;barrels=[];particles=[];
  h=lab.base+autoOffset(def,0);prevH=h;height=0;
  walkW=0;velSm=0;duckSm=0;state='play';
  if(lab.type==='bricks'&&!BRICK_PATCHES[lab.brickPatch])
    setStatus('Trap Lab: FALLING BRICKS \u2014 every patch has fallen; '+
      'the scars and rubble stay. Press Replay to reset the wall.');
  else
    setStatus('Trap Lab: '+def.name+' \u2014 '+
      (lab.mode==='auto'?'watch the safe dodge, or hold ASCEND / DESCEND to take control.'
                        :'hold ASCEND / DESCEND or circle to dodge. Death retries this trap.'));
  updateLabPanel();updateLabPhaseLine();
}
function enterLab(){
  lab.active=true;
  document.getElementById('labBar').hidden=false;
  document.getElementById('labSpec').hidden=false;
  document.getElementById('labBtn').setAttribute('aria-pressed','true');
  document.getElementById('labBtn').textContent='Trap Lab \u2014 on (exit below)';
  resetLabDemo(true);
}
function exitLab(){
  lab.active=false;heroFallY=0;fallT=0;fallDeath=false;
  document.getElementById('labBar').hidden=true;
  document.getElementById('labSpec').hidden=true;
  document.getElementById('labBtn').setAttribute('aria-pressed','false');
  document.getElementById('labBtn').textContent='Trap Lab \u2014 practice the five traps';
  h=0;prevH=0;height=0;barrels=[];deathFb=null;resetTraps();state='title';
  setStatus('Circle clockwise to start.');
}
function selectTrap(id){lab.type=id;resetLabDemo(true);}
function setLabMode(m){
  if(lab.mode===m)return;
  lab.mode=m;
  if(m==='manual')setStatus('Manual control \u2014 hold ASCEND / DESCEND or circle to dodge the '+trapDef().name+'.');
  updateLabPanel();updateLabPhaseLine();
}
function triggerLab(){
  syncLabCtx();
  if(lab.type==='crumble'){
    var on=lab.crumbleSteps.filter(function(s){
      return s.stepped&&!s.collapsed;});
    if(on.length){
      on.forEach(function(s){s.t=Math.max(s.t,0.45);});
      syncCrumble();
    }else setStatus('Step onto a cracked tread first \u2014 then it starts cracking. Keep moving across the group of '+lab.crumbleGroup+'.');
    return;
  }
  if(lab.mode==='auto')setLabMode('manual');
  if(lab.type==='bricks'){
    if(!BRICK_PATCHES[lab.brickPatch]){
      setStatus('The wall is spent \u2014 every patch has fallen. '+
        'Press Replay to reset the wall.');
      return;
    }
    if(bricksFallen()){
      /* already down: triggering loosens a NEW patch elsewhere,
         the scar and rubble stay -- never the same bricks back */
      archiveBrickPatch();
      if(!BRICK_PATCHES[lab.brickPatch]){
        lab.t=0;lab.tPrev=0;updateLabPhaseLine();
        setStatus('That was the last patch \u2014 the wall is spent. '+
          'Press Replay to reset the wall.');
        return;
      }
      lab.t=trapDef().triggerAt;lab.tPrev=lab.t;
      setStatus('A new patch loosens elsewhere in the wall \u2014 react!');
      updateLabPhaseLine();
      return;
    }
  }
  lab.t=trapDef().triggerAt;lab.tPrev=lab.t;
  setStatus(trapDef().name+' triggered \u2014 react!');
}
/* Lab time + hero placement, before gait/velocity are computed. */
function labPreStep(dt){
  lab.tPrev=lab.t;
  lab.t+=dt*(lab.slow?0.35:1);
  if(lab.mode==='auto')h=lab.base+autoOffset(trapDef(),lab.t);
  else h=Math.max(lab.base-2.2,Math.min(lab.base+6,h));
}
/* Collision, crumble timer, pass detection, loop reset. */
function labPostStep(dt,hFrom){
  var def=trapDef();
  lab.crumbleSteps.forEach(function(s){if(s.collapsed)s.age+=dt;});
  syncCrumble();
  var cause=null,anyContact=false,rearBump=false;
  [0,0.5,1].forEach(function(f){
    var c=labContactAt(lab.tPrev+(lab.t-lab.tPrev)*f,
                       hFrom+(h-hFrom)*f);
    if(!c||cause)return;
    anyContact=true;
    if(lab.rearPass)return;          /* rear-first: passes through */
    if(frontLethal(c.rel))cause=c.cause;
    else{lab.rearPass=true;rearBump=true;}
  });
  if(!anyContact)lab.rearPass=false; /* separated: next contact is fresh */
  if(rearBump){
    nearMissT=nowMs;earBendT=nowMs;
    setStatus('It bumps your coat from behind \u2014 no harm. Front hits are the deadly ones.');
  }
  if(cause){die(cause);return;}
  if(lab.type==='crumble'){
    /* each group step: own cumulative stood-on timer, pauses
       when stepped off, collapses individually at 0.90s and
       leaves a gap. Standing on it at collapse = the fall. */
    var r0=labTrapR(),fell=false;
    lab.crumbleSteps.forEach(function(s){
      if(s.collapsed||fell)return;
      var r=r0+s.off;
      if(Math.abs(r)<0.55){
        if(!s.stepped){s.stepped=true;
          setStatus('Cracking under you \u2014 keep moving across all '+
            lab.crumbleGroup+' steps!');}
        s.t+=dt*(lab.slow?0.35:1);
        if(Math.random()<0.6){var cp=proj(r);
          particles.push({x:cp.x+(Math.random()-0.5)*24,y:cp.y+2,
            vx:(Math.random()-0.5)*10,vy:Math.random()*14+4,life:0.5});}
        if(s.t>=0.9){
          s.collapsed=true;s.age=0;syncCrumble();
          if(Math.abs(r)<0.6){fell=true;startFallDeath(def.cause);}
        }
      }
    });
    syncCrumble();
    if(fell)return;
  }
  var offset=h-lab.base;
  var passAt=def.initR+(lab.type==='spikes'?1.9:
    lab.type==='crumble'?lab.crumbleGroup-1+0.8:0.8);
  if(lab.mode==='auto'){
    if(offset>=passAt&&!lab.passed){lab.passed=true;
      setStatus('Clean pass \u2014 '+def.name+' dodge works. Replaying\u2026');}
    if(lab.t>=def.autoDur)resetLabDemo(false,true);
  }else{
    if(lab.successT>0){
      lab.successT-=dt;
      if(lab.successT<=0)resetLabDemo(false,true);
    }else if(offset>=passAt&&(lab.type!=='crumble'||lab.stepped)){
      lab.successT=1.4;
      setStatus('Clean pass! Replaying the '+def.name+'\u2026');
    }else if(lab.type==='crumble'&&lab.collapsed&&offset<def.initR-0.6){
      lab.successT=1.2;
      setStatus('A step is gone \u2014 no way up. Replaying\u2026');
    }
  }
  updateLabPhaseLine();
}
/* CRUMBLING DEATH: not an instant freeze. The step gives way and
   the bunny falls with the chunks -- arms flailing in panic, the
   torch torn from his hand and tumbling away, ears/coat trailing
   up, legs kicking -- accelerating past the stairs into darkness
   for ~0.9s. Only then does the screen flash white and the
   tablet land. step() drives the clock; render() poses the fall. */
function startFallDeath(cause){
  state='falling';fallT=0;fallDeath=true;heroFallY=0;retryAccum=0;
  deathCause=cause;deathFb=null;walkW=0;duckSm=0;
  setStatus('The step gives way \u2014 he is falling!');
}
function stepGone(n){
  var s=crumbleStepForN(n);
  return!!s&&s.collapsed;   /* collapsed group step: gap in flight */
}
/* ---- trap drawing: base layer (behind hero) + front layer ---- */
function polyFill(pts,c,tone){
  for(var i=1;i<pts.length-1;i++)
    disp.fillTriangle(pts[0][0],pts[0][1],pts[i][0],pts[i][1],
                      pts[i+1][0],pts[i+1][1],c,tone);
}
function polyEdge(pts,c,w,tone){
  for(var i=0;i<pts.length;i++){
    var a=pts[i],b=pts[(i+1)%pts.length];
    disp.drawTaperedLimb(a[0],a[1],b[0],b[1],w,w,c,tone);
  }
}
/* A wall brick: rectangular stone block, bevelled corners,
   dithered face, lit top facet, shaded right/bottom, cracks
   and speckles, strong black outline. While it protrudes from
   the wall (protrude 0..1) its lit top and left side faces are
   drawn reaching back up-left into the mortar gap, growing as
   it works loose -- the face itself has already shifted
   down-right in brickGeom. Falling, protrude is 0 and the
   whole block tumbles slightly. Clearly a brick, at wall
   masonry scale, never a ball. */
function drawBrick(cx,cy,w,h,angle,protrude,seed,inWall,reveal){
  var cosA=Math.cos(angle),sinA=Math.sin(angle),b=2.5;
  function pt(x,y){return[cx+x*cosA-y*sinA,cy+x*sinA+y*cosA];}
  var local=[[-w/2+b,-h/2],[w/2-b,-h/2],[w/2,-h/2+b],[w/2,h/2-b],
             [w/2-b,h/2],[-w/2+b,h/2],[-w/2,h/2-b],[-w/2,-h/2+b]];
  var pts=local.map(function(q){return pt(q[0],q[1]);});
  /* flush in the wall it nearly matches the surrounding
     masonry; it brightens as it protrudes and catches light,
     and is brightest falling free in the torch lane */
  if(reveal===undefined)reveal=1;
  /* dormant (reveal 0) the face sits at plain-wall tone; it
     brightens toward the loosened look only as reveal grows */
  var faceTone=inWall?0.13+(0.17+0.26*protrude)*reveal:0.46;
  /* side faces reaching back into the wall while protruding */
  if(inWall&&protrude>0.03){
    var ox=-3.5*protrude,oy=-2.5*protrude;
    polyFill([pt(-w/2+b,-h/2),pt(w/2-b,-h/2),
              pt(w/2-b+ox,-h/2+oy),pt(-w/2+b+ox,-h/2+oy)],1,0.85*(0.25+0.75*reveal)); /* lit top side */
    polyFill([pt(-w/2,-h/2+b),pt(-w/2,h/2-b),
              pt(-w/2+ox,h/2-b+oy),pt(-w/2+ox,-h/2+b+oy)],1,0.45*(0.25+0.75*reveal)); /* left side */
  }
  polyFill(pts.map(function(q){
    return[cx+(q[0]-cx)*1.07,cy+(q[1]-cy)*1.12];}),0,
    inWall?0.20+0.80*reveal:1);                          /* outline mass */
  polyFill(pts,1,faceTone);                              /* stone face */
  polyFill([pt(-w/2+b,-h/2),pt(w/2-b,-h/2),
            pt(w/2-b,-h/2+4),pt(-w/2+b,-h/2+4)],1,faceTone+0.30*reveal); /* lit top facet */
  polyFill([pt(w/2-5,-h/2+b),pt(w/2,-h/2+b),
            pt(w/2,h/2-b),pt(w/2-5,h/2-b)],0,0.5*(0.4+0.6*reveal)); /* shaded right */
  polyFill([pt(-w/2+b,h/2-4),pt(w/2-b,h/2-4),
            pt(w/2-b,h/2),pt(-w/2+b,h/2)],0,0.65*(0.4+0.6*reveal)); /* dark underside */
  /* cracks appear as it loosens, pattern varies per brick */
  if(reveal>0.3){
  var cOff=((seed*13)%9)-4;
  var c1=pt(-w/4+cOff,-h/2+2),c2=pt(-w/8+cOff,-1),c3=pt(-w/4+cOff+2,h/2-3);
  disp.drawTaperedLimb(c1[0],c1[1],c2[0],c2[1],1.6,1.3,0);
  disp.drawTaperedLimb(c2[0],c2[1],c3[0],c3[1],1.3,1.1,0);
  var c4=pt(w/4-cOff,-h/2+3),c5=pt(w/4-cOff-3,1);
  disp.drawTaperedLimb(c4[0],c4[1],c5[0],c5[1],1.4,1.1,0,0.9);
  /* speckles + a chipped corner notch */
  [[-0.32,-0.18],[0.05,-0.30],[0.30,0.12],[-0.12,0.22]].forEach(function(q){
    var sp=pt(q[0]*w+((seed*7)%5)-2,q[1]*h);
    disp.setPixel(Math.round(sp[0]),Math.round(sp[1]),0);
  });
  var chip=pt(w/2-1,h/2-1);
  disp.fillCircle(Math.round(chip[0]),Math.round(chip[1]),1.8,0);
  }
  polyEdge(pts,0,inWall?1.1+1.3*protrude:2.2,
           inWall?Math.max(0.12,reveal):1);              /* outline */
  /* lit top edge, thickening as the brick protrudes */
  var t1=pt(-w/2+b+1,-h/2+0.5),t2=pt(w/2-b-1,-h/2+0.5);
  disp.drawTaperedLimb(t1[0],t1[1],t2[0],t2[1],
    1.3+1.3*protrude,1.3+1.3*protrude,1,
    inWall?(0.55+0.4*protrude)*Math.max(0.15,reveal):0.9);
}
/* The loose wall patch, drawn in the WALL layer (right after
   the stone pool, before arch/steps/hero) so the stairs and
   rail pass in front of it. Surrounding masonry courses with
   mortar joints and per-block tones, irregular broken extents
   so it reads as part of the tower wall, not a board. The
   current patch's bricks loosen in it (main, sometimes a
   companion, plus neighbours that stay cracked), wherever in
   the wall that patch sits. Mortar gaps open behind
   protruding faces, cracks radiate and widen, dust/grit
   trickles from the joints, a pebble drops mid-telegraph.
   Once a brick detaches its recessed hole/scar stays for
   good -- later patches loosen elsewhere around the scars. */
function drawBrickWall(){
  var def=TC.def,ph=phaseAt(def,TC.t),r=trapR(TC);
  var patch=brickPatch();
  /* PROXIMITY REVEAL: in a real run a dormant patch draws
     NOTHING -- it is plain tower wall, same tone and courses
     as everywhere else, with no outline, crack, shadow or
     shake to read from down the tower. The patch only
     emerges once the hero is close enough to trigger it
     (reveal grows through the subtle stir and the escalating
     telegraph), and settles back if he retreats. The Lab
     always shows it clearly, for practice. Scars of bricks
     already fallen stay drawn for good. */
  var reveal=1;
  if(!lab.active){
    if(!TC.activated&&TC.brickScars.length===0)return;
    if(ph.name==='IDLE')reveal=0.30*ph.k;
    else if(ph.name==='TELEGRAPH')
      reveal=0.30+0.70*(ph.k*ph.k*(3-2*ph.k));
  }
  var main=brickGeom(ph,r,false),comp=brickGeom(ph,r,true);
  var mp0=proj(r),Mx=mp0.x-14,My=mp0.y-76;   /* patch origin */
  var Px=Mx+(patch?patch.dx:0),Py=My+(patch?patch.dy:0);
  var loosen=!patch?0:(ph.name==='IDLE'?0.16*ph.k
    :(ph.name==='TELEGRAPH'?ph.k*ph.k*(3-2*ph.k):1));
  var shaking=!!patch&&(ph.name==='TELEGRAPH'||ph.name==='DROP');
  var neighbours=patch?patch.nb.map(function(nb,i){
    return{cx:Mx+nb[0],cy:My+nb[1],w:nb[2],h:nb[3],
           p:(i?0.35:0.45)*loosen,seed:3+i};
  }):[];
  /* surrounding courses around the CURRENT patch: block tones
     + mortar joints, so the loosening patch reads as part of
     the wall wherever it has relocated to */
  var rows=[
    {y:Py-36,h:16,x0:Px-52,x1:Px+46,off:10},
    {y:Py-18,h:16,x0:Px-60,x1:Px+52,off:0},
    {y:Py,h:18,x0:Px-56,x1:Px+58,off:16},
    {y:Py+18,h:16,x0:Px-48,x1:Px+42,off:6}];
  var panelK=lab.active?1:Math.max(0,(reveal-0.45)/0.55);
  if(panelK>0)rows.forEach(function(row,ri){
    var joints=[],jx=row.x0+row.off;
    while(jx<row.x1){joints.push(jx);jx+=40;}
    var edges=[row.x0].concat(joints,[row.x1]);
    for(var bi=0;bi<edges.length-1;bi++){
      var bx0=edges[bi],bx1=edges[bi+1];
      if(bx1-bx0<8)continue;
      var hash=((bi*37+ri*17)%10)/10;
      var edgeFade=(bi===0||bi===edges.length-2)?0.6:1;
      var rowFade=(ri===0||ri===3)?0.72:1;
      disp.ditherFillRect(Math.round(bx0)+2,Math.round(row.y-row.h/2)+2,
        Math.round(bx1-bx0)-4,row.h-4,
        (0.19+hash*0.10)*edgeFade*rowFade*panelK);
    }
    disp.drawLine(Math.round(row.x0),Math.round(row.y-row.h/2),
                  Math.round(row.x1),Math.round(row.y-row.h/2),0,0.8*panelK);
    disp.drawLine(Math.round(row.x0),Math.round(row.y+row.h/2),
                  Math.round(row.x1),Math.round(row.y+row.h/2),0,0.8*panelK);
    joints.forEach(function(jxx){
      disp.drawLine(Math.round(jxx),Math.round(row.y-row.h/2),
                    Math.round(jxx),Math.round(row.y+row.h/2),0,0.75*panelK);
    });
  });
  function cracksAround(bx,by,w,h,k){
    if(k<=0.03)return;
    var L=5+15*k;
    [[-1,-1],[1,-1],[-1,1],[1,1]].forEach(function(cn){
      var sx=bx+cn[0]*(w/2+1),sy=by+cn[1]*(h/2);
      var ct=0.30+0.70*reveal;
      disp.drawLine(Math.round(sx),Math.round(sy),
        Math.round(sx+cn[0]*L),Math.round(sy+cn[1]*L*0.45),0,0.9*ct);
      disp.drawLine(Math.round(sx+cn[0]*L*0.55),Math.round(sy+cn[1]*L*0.25),
        Math.round(sx+cn[0]*L*0.8),Math.round(sy+cn[1]*L*0.75),0,0.75*ct);
      disp.drawLine(Math.round(sx),Math.round(sy+1),
        Math.round(sx+cn[0]*L*0.7),Math.round(sy+cn[1]*L*0.3+1),1,0.35*ct);
    });
    /* mortar joint splitting open along the top */
    disp.drawThickLine(Math.round(bx-w/2-3),Math.round(by-h/2-1),
      Math.round(bx+w/2+3),Math.round(by-h/2-1),0,1+Math.round(2*k));
  }
  function mortarGap(bx,by,w,h,p){
    if(p<=0.03)return;
    disp.fillRect(Math.round(bx-w/2-1),Math.round(by-h/2-1),
                  Math.round(w+2),Math.round(h+2),0,0.30+0.70*reveal);
  }
  function brickHoleAt(hx,hy,w,h){
    disp.fillRect(Math.round(hx-w/2-2),Math.round(hy-h/2-2),
                  Math.round(w+4),Math.round(h+4),0);      /* dark recess */
    disp.ditherFillRect(Math.round(hx-w/2+2),Math.round(hy-h/2+3),
                        Math.round(w-4),Math.round(h-5),0.10); /* back wall */
    disp.fillRect(Math.round(hx-w/2-2),Math.round(hy-h/2-2),
                  Math.round(w+4),3,0);                    /* top inner shadow */
    disp.fillRect(Math.round(hx+w/2-2),Math.round(hy-h/2),
                  4,Math.round(h),0,0.85);                 /* right inner shade */
    disp.drawLine(Math.round(hx-w/2-2),Math.round(hy+h/2+2),
                  Math.round(hx+w/2+2),Math.round(hy+h/2+2),1,0.8); /* lit sill */
    disp.drawLine(Math.round(hx-w/2-2),Math.round(hy-h/2-2),
                  Math.round(hx-w/2-2),Math.round(hy+h/2+2),1,0.4); /* lit jamb */
    /* jagged broken edges: chips of masonry left in the hole */
    [[-0.42,-0.5,5,3],[0.1,-0.5,7,2],[0.44,0.2,3,5],
     [-0.46,0.28,3,4],[0.28,0.5,6,2]].forEach(function(q){
      disp.fillRect(Math.round(hx+q[0]*w),Math.round(hy+q[1]*h),
                    q[2],q[3],1,0.5);
    });
    cracksAround(hx,hy,w,h,1);
  }
  /* permanent scars from every patch that already fell --
     drawn over the current masonry, never refilled */
  TC.brickScars.forEach(function(pi){
    var v=BRICK_PATCHES[pi];if(!v)return;
    brickHoleAt(Mx+v.dx,My+v.dy,38,17);
    if(v.comp)brickHoleAt(Mx+v.comp[0],My+v.comp[1],30,15);
  });
  /* gaps + cracks behind every loosening brick */
  if(main)mortarGap(main.homeX,main.homeY,main.w,main.h,main.protrude);
  if(comp)mortarGap(comp.homeX,comp.homeY,comp.w,comp.h,comp.protrude);
  neighbours.forEach(function(nb){mortarGap(nb.cx,nb.cy,nb.w,nb.h,nb.p);});
  if(main)cracksAround(main.homeX,main.homeY,main.w,main.h,loosen);
  if(comp)cracksAround(comp.homeX,comp.homeY,comp.w,comp.h,loosen*0.85);
  neighbours.forEach(function(nb){
    cracksAround(nb.cx,nb.cy,nb.w,nb.h,loosen*0.55);});
  /* scars where this patch's bricks have already detached */
  if(main&&main.mode!=='wall')brickHoleAt(main.homeX,main.homeY,main.w,main.h);
  if(comp&&comp.mode!=='wall')brickHoleAt(comp.homeX,comp.homeY,comp.w,comp.h);
  /* bricks still in the wall, shaking as they loosen */
  function wallBrick(bk,seed){
    var jx=bk.shake?Math.sin(nowMs/27+seed*2)*bk.shake:0;
    var jy=bk.shake?Math.abs(Math.sin(nowMs/34+seed))*bk.shake*0.45:0;
    var jr=bk.shake?Math.sin(nowMs/31+seed)*bk.shake*0.02:0;
    drawBrick(bk.cx+jx,bk.cy-jy,bk.w,bk.h,bk.angle+jr,bk.protrude,seed,true,reveal);
  }
  neighbours.forEach(function(nb){
    var sh=shaking?loosen*0.8:0;
    wallBrick({cx:nb.cx+3.5*nb.p,cy:nb.cy+2.5*nb.p,w:nb.w,h:nb.h,
      angle:0.05*nb.p,shake:sh,protrude:nb.p},nb.seed);
  });
  if(comp&&comp.mode==='wall')wallBrick(comp,2);
  if(main&&main.mode==='wall')wallBrick(main,1);
  /* dust + grit trickling from the joints: a few grains
     during the subtle stir, a stream once they shake */
  var stirring=ph.name==='IDLE'&&ph.k>0.35&&!!patch;
  if((shaking&&loosen>0.12)||stirring){
    [main,comp].forEach(function(bk,bi2){
      if(!bk||bk.mode!=='wall')return;
      for(var gi=0;gi<(stirring?3:7);gi++){
        var fall=((nowMs/6+gi*17+bi2*29)%36);
        disp.setPixel(Math.round(bk.homeX-bk.w/2+4+gi*(bk.w-8)/6
                        +Math.sin(gi*3+bi2)*1.5),
                      Math.round(bk.homeY+bk.h/2+2+fall),1);
        if(gi%2)disp.setPixel(Math.round(bk.homeX-bk.w/2+6+gi*(bk.w-8)/6),
                              Math.round(bk.homeY+bk.h/2+4+fall*0.7),1);
      }
    });
  }
  /* a pebble works free and drops mid-telegraph, then a second */
  if(main&&ph.name==='TELEGRAPH'&&ph.k>0.5){
    var pk=(ph.k-0.5)/0.5;
    var px=Math.round(main.homeX+12),py=Math.round(main.homeY+11+40*pk*pk);
    disp.fillCircle(px,py,2,1,0.85);
    disp.setPixel(px,py-4,1);disp.setPixel(px+1,py-7,1);
    if(comp&&ph.k>0.78){
      var pk2=(ph.k-0.78)/0.22;
      var px2=Math.round(comp.homeX+8),py2=Math.round(comp.homeY+10+34*pk2*pk2);
      disp.fillCircle(px2,py2,1.6,1,0.8);
      disp.setPixel(px2,py2-4,1);
    }
  }
}
/* Spear crack: INSIDE the step block, breaking out through
   its RISER face -- the vertical face at the block's right
   (downhill) edge dropping to the tread below, per the
   sketch. Merged into the stone the way the crumbling step
   and spike holes are -- no ellipse, no rim ring, no socket
   plate. The jagged slit runs from deep inside the step
   (riserX-21) to a broken mouth in the riser edge itself;
   branch cracks scribble left into the step stone. Total
   crack height (slit + chips + branches, crackY-6..crackY+5
   = topY+4..topY+15) stays inside the 17px step block, never
   taller than the stair itself, and every crack pixel sits
   within the block's left..riser bounds. Inner darkness
   grades from a dithered back wall to a black core, chips in
   step tone cling to the edges -- the crumble crack language.
   The spear is drawn only past the riser edge (drawTrapBody
   clips it there), so its rear is occluded by the step stone
   and it visibly comes OUT OF the footstep. */
function drawSpearCrack(g,ph){
  var rx=Math.round(g.riserX),cy=Math.round(g.crackY);
  var topY=Math.round(g.topY);
  var rumble=(ph&&ph.name==='TELEGRAPH')?(Math.floor(nowMs/45)%2?1:0):0;
  rx+=rumble;
  /* the riser face itself: a lit vertical strip of stone at
     the block's downhill edge, tread to lower tread, so the
     face the spear breaks through reads as a face */
  var toneS=Math.max(0.03,0.30-Math.abs(g.r-0.6)*0.055)*
            (0.45+0.55*Math.max(0,g.p.d)); /* same tone as the block */
  /* shrink the crack scribble with the block when the step is
     far up the tower, so no crack pixel leaves the footstep */
  var ks=Math.min(1,(g.stepW-3)/28);
  disp.ditherFillRect(rx-3,topY+3,3,12,Math.min(0.6,toneS+0.24));
  disp.fillRect(rx-1,topY+3,1,12,1,0.55);              /* riser edge light */
  /* branch cracks scribbling left into the step stone, each
     with a 1px lit edge under it; all inside the block */
  function crack(x0,y0,x1,y1,tone){
    disp.drawLine(rx+x0*ks,cy+y0+1,rx+x1*ks,cy+y1+1,1,0.42); /* lit edge */
    disp.drawLine(rx+x0*ks,cy+y0,rx+x1*ks,cy+y1,0,tone);
  }
  crack(-15,-2,-22,-5,0.9);crack(-22,-5,-27,-6,0.65);  /* up-left */
  crack(-15,2,-21,5,0.9);crack(-21,5,-26,5,0.65);      /* down-left */
  crack(-8,-3,-11,-6,0.7);crack(-9,3,-12,5,0.7);       /* short branches */
  crack(-17,0,-24,-1,0.6);                             /* into the step */
  /* the slit itself: jagged horizontal opening from inside
     the step to the broken mouth in the riser edge, back
     wall dithered in step tone, grading to black core */
  var slit=[[1,-1],[-3,-3],[-9,-2],[-15,-3],[-20,-1],[-21,0],
            [-19,2],[-13,3],[-7,2],[-2,3],[1,1]];
  polyFill(slit.map(function(q){return[rx+q[0]*ks,cy+q[1]];}),1,0.24);
  polyFill(slit.map(function(q){
    return[rx-1+q[0]*0.88*ks,cy+0.8+q[1]*0.72];}),0,0.85);
  polyFill(slit.map(function(q){
    return[rx-2+q[0]*0.78*ks,cy+0.6+q[1]*0.45];}),0);   /* black core */
  /* broken stone chips still attached along the slit edges,
     in step tone, protruding irregularly into the opening */
  [[-19,-5,4,2],[-12,-5,5,2],[-5,-5,4,2],[-17,3,4,2],[-10,3,5,2],[-4,3,3,2]
  ].forEach(function(q){
    disp.fillRect(rx+q[0]*ks,cy+q[1],Math.max(2,q[2]*ks),q[3],1,0.58);
    disp.setPixel(rx+q[0]*ks,cy+q[1],1);
  });
  /* black notches knocked out of the riser edge around the
     mouth, and stone pits/grit in the step around the crack */
  [[0,-4],[0,4],[-14,-6],[-7,5]].forEach(function(q){
    disp.setPixel(rx+q[0]*ks,cy+q[1],0);
    disp.setPixel(rx+q[0]*ks-1,cy+q[1],0);
  });
  [[-24,-3],[-23,3],[-16,5],[-25,1]].forEach(function(q){
    disp.setPixel(rx+q[0]*ks,cy+q[1],0);
  });
  [[-22,-1],[-10,-6],[-18,4]].forEach(function(q){
    disp.setPixel(rx+q[0]*ks,cy+q[1],1,0.7);
  });
}
/* Broken mouth of the crack redrawn over the spear's base at
   the riser edge: dark core plus edge chips, so the shaft
   passes behind the crack's broken lip and reads as emerging
   horizontally out of the footstep rather than lying on top
   of it. Skipped once the riser has travelled into the hero's
   lane, where the crack is behind him and the lip would only
   erase his leg. */
function drawSpearCrackLip(g){
  if(g.riserX>134)return;
  var rx=Math.round(g.riserX),cy=Math.round(g.crackY);
  polyFill([[rx-7,cy-2],[rx-3,cy-3],[rx+1,cy-2],[rx+1,cy+2],
            [rx-3,cy+3],[rx-7,cy+2]],0);
  [[-6,-5,4,2],[-5,3,4,2]].forEach(function(q){
    disp.fillRect(rx+q[0],cy+q[1],q[2],q[3],1,0.58);
    disp.setPixel(rx+q[0]+1,cy+q[1]-1,1,0.8);
  });
}
/* Rubble pile resting on a tread: broken brick chunks. Used
   for the current patch's shatter and for every earlier
   patch's rubble, which stays on the steps for good. */
function drawRubblePile(x,y,w,dim){
  disp.fillEllipse(Math.round(x),Math.round(y)+1,
    Math.round(w*0.40),2,1,dim?0.45:0.65);
  [[-9,0,9,4],[1,-2,11,5],[9,0,7,3]].forEach(function(q,qi){
    var rx2=x+q[0]*(w/38),ry2=y+q[1];
    disp.fillRect(Math.round(rx2-q[2]/2)-1,Math.round(ry2-q[3])-1,
                  q[2]+2,q[3]+2,0);
    disp.fillRect(Math.round(rx2-q[2]/2),Math.round(ry2-q[3]),
                  q[2],q[3],1,(dim?0.42:0.55)+qi*0.12);
    disp.drawLine(Math.round(rx2-q[2]/2),Math.round(ry2-q[3]),
                  Math.round(rx2+q[2]/2),Math.round(ry2-q[3]),1,0.9);
  });
}
/* Z-ORDER vs the bunny (real run, Trap Lab and the death
   freeze frame all share this render path):
   BEHIND the bunny (drawn before him, he occludes them):
     spear incl. crack + hint line, spikes, Grim Reaper
     incl. scythe, and brick DEBRIS once landed -- shattering
     shards, dust and rubble piles rest on the treads, so
     his feet pass in front of them.
   IN FRONT of the bunny (drawn after him, they occlude him):
     barrels (in render) and the airborne falling brick
     itself (with its dust trail). The brick wall patch/scar
     and telegraph grit stay in the wall layer behind the
     stairs; tread shadows stay on the treads behind him.
     Crumbling steps are stairs and keep their existing
     layering. Collision is unchanged -- draw order only.
   drawTrapBase = tread-level base art (always behind),
     including landed brick debris via drawBrickDebris().
   drawTrapBody = the trap's moving body; the caller places
   it behind or in front by type via trapBehindHero(). */
function trapBehindHero(type){
  return type==='spear'||type==='spikes'||type==='reaper';
}
/* Landed brick debris, BEHIND the bunny on the treads:
   rubble from every patch that already fell, plus the
   current patch's shattering shards, dust and rubble pile
   once a brick has landed (staying through cooldown).
   Only the airborne brick draws in front (drawTrapBody). */
function drawBrickDebris(ph,r){
  TC.brickScars.forEach(function(pi){
    var v=BRICK_PATCHES[pi];if(!v)return;
    var pA=proj(r),pB=proj(r+1);
    drawRubblePile(pA.x+Math.min(0,v.dx*0.6),pA.y,38,true);
    if(v.comp)drawRubblePile(pB.x+Math.min(0,v.comp[0]*0.6),pB.y,30,true);
  });
  [brickGeom(ph,r,false),brickGeom(ph,r,true)].forEach(function(rk,idx){
    if(!rk||rk.mode!=='landed')return;
    var sk;
    if(ph.name==='COOLDOWN')sk=1;
    else if(idx===0)sk=Math.min(1,ph.k*1.7);
    else sk=Math.max(0,(ph.k-0.66)/0.34);
    for(var fi3=0;fi3<7;fi3++){
      var fa=fi3*0.9+0.4,fd=sk*(11+fi3*2.2);
      var fx3=rk.landX+Math.cos(fa)*fd;
      var fy3=rk.shadowY-2-Math.sin(Math.min(1,sk)*Math.PI)*(6+fi3%3*3)
              +sk*sk*5;
      var fw=(rk.w*0.30)-(fi3%3)*2.2,fh2=fw*0.45;
      var fang=fi3*0.7+sk*1.2,fc=Math.cos(fang),fs3=Math.sin(fang);
      var shard=[[-fw/2,-fh2/2],[fw/2,-fh2/2],[fw/2,fh2/2],[-fw/2,fh2/2]]
        .map(function(q){return[fx3+q[0]*fc-q[1]*fs3,
                                 fy3+q[0]*fs3+q[1]*fc];});
      polyFill(shard.map(function(q){
        return[fx3+(q[0]-fx3)*1.25,fy3+(q[1]-fy3)*1.35];}),0);
      polyFill(shard,1,0.55+((fi3*37)%40)/100);
      disp.drawLine(Math.round(shard[0][0]),Math.round(shard[0][1]),
                    Math.round(shard[1][0]),Math.round(shard[1][1]),1);
    }
    if(sk>0&&sk<0.7)for(var du=0;du<6;du++)
      disp.setPixel(Math.round(rk.landX-14+du*5.5+sk*8*(du%2?1:-1)),
                    Math.round(rk.shadowY-4-((du*7)%9)-sk*6),1);
    drawRubblePile(rk.landX,rk.shadowY,rk.w,false);
  });
}
function drawTrapBase(){
  var def=TC.def,ph=phaseAt(def,TC.t),r=trapR(TC);
  if(TC.type==='spear'){
    var g=spearGeom(ph,r);
    drawSpearCrack(g,ph);
    if(ph.name==='TELEGRAPH'){
      /* HINT LINE: dashed horizontal line starting at the
         crack INSIDE the step, crossing the riser edge along
         the exact thrust path, out to full spear reach, with
         an end tick at the tip's furthest point */
      var hintY=Math.round(g.crackY),hintEnd=Math.round(g.crackX+32);
      var hintStart=Math.round(g.crackX);
      /* black halo first, so the dashes read over the dithered
         step stone instead of dissolving into it */
      disp.drawThickLine(hintStart,hintY,hintEnd,hintY,0,3);
      disp.drawThickLine(hintEnd,hintY-3,hintEnd,hintY+3,0,3);
      for(var hx3=hintStart;hx3<hintEnd;hx3+=9)
        disp.drawThickLine(hx3,hintY,Math.min(hx3+5,hintEnd),hintY,1,2);
      disp.drawLine(hintEnd,hintY-3,hintEnd,hintY+3,1);
      /* dust puffs drifting out of the riser mouth as the step
         rumbles, grit trickling down the riser below the slit */
      for(var di=0;di<7;di++){
        var drift=((nowMs/7+di*11)%24);
        disp.setPixel(Math.round(g.riserX+2+drift*0.7),
                      Math.round(g.crackY-2+Math.sin(di*3+nowMs/120)*2.5),1);
        if(di%2)disp.setPixel(Math.round(g.riserX-16+di*2),
                              Math.round(g.crackY+4+drift*0.45),1);
      }
    }
  }else if(TC.type==='spikes'){
    [0,1].forEach(function(off){
      var p=proj(r+off),count=off?3:5;
      for(var i=0;i<count;i++){
        var hx=Math.round(p.x-16+i*(32/(count-1||1)));
        disp.fillEllipse(hx,Math.round(p.y)+2,4,2,0);               /* hole */
        disp.drawLine(hx-5,Math.round(p.y)+4,hx+5,Math.round(p.y)+4,0,0.8);
      }
      if(ph.name==='TELEGRAPH'&&Math.floor(nowMs/160)%2===0){        /* tick marks */
        disp.drawLine(Math.round(p.x)-14,Math.round(p.y)-16,Math.round(p.x)-17,Math.round(p.y)-21,1);
        disp.drawLine(Math.round(p.x),Math.round(p.y)-18,Math.round(p.x),Math.round(p.y)-24,1);
        disp.drawLine(Math.round(p.x)+14,Math.round(p.y)-16,Math.round(p.x)+17,Math.round(p.y)-21,1);
      }
    });
  }else if(TC.type==='bricks'){
    /* tread shadow + landed debris (shards/rubble) stay here,
       behind the bunny; only the airborne brick is front */
    /* Shadow on the landing tread, growing as the brick loosens
       in the wall and protrudes -- it tracks the brick, settling
       on the landing spot as it detaches. No shadow while the
       wall is intact. */
    [brickGeom(ph,r,false),brickGeom(ph,r,true)].forEach(function(rk){
      if(!rk||rk.shadowK<=0.02)return;
      var k=rk.shadowK;
      var shX=rk.cx+(rk.landX-rk.cx)*k*0.75;
      var srw=Math.round((4+rk.w*0.42)*k);
      disp.fillEllipse(Math.round(shX),Math.round(rk.shadowY)+3,
        Math.max(2,srw),2,0,0.3+0.7*k);
      disp.fillEllipse(Math.round(shX),Math.round(rk.shadowY)+3,
        Math.max(1,Math.round(srw*0.55)),1,0);
      disp.drawEllipseArc(Math.round(shX),Math.round(rk.shadowY)+3,
        Math.max(2,srw),3,0.15*Math.PI,0.85*Math.PI,1,1,0.5);
    });
    drawBrickDebris(ph,r);   /* shards + rubble, behind bunny */
  }else if(TC.type==='crumble'){
    /* every step in the group shows its own cracks; the one
       being stood on widens/shakes by its own timer */
    TC.crumbleSteps.forEach(function(s){
      if(s.collapsed)return;
      var p2=proj(r+s.off),cx2=Math.round(p2.x),cy2=Math.round(p2.y);
      var reach=8+Math.min(1,s.t/0.9)*15;
      var onIt=s.stepped&&Math.abs(r+s.off)<0.45;
      var wob=onIt?(Math.floor(nowMs/60)%2?1:0):0;
      disp.drawThickLine(cx2-reach,cy2+2+wob,cx2+reach,cy2+3-wob,1,1); /* lit crack edge */
      disp.drawThickLine(cx2-reach,cy2+1+wob,cx2-3,cy2+3,0,3);         /* tread cracks */
      disp.drawThickLine(cx2-3,cy2+3,cx2+5,cy2+1-wob,0,3);
      disp.drawThickLine(cx2+5,cy2+1,cx2+reach,cy2+4+wob,0,3);
      disp.fillTriangle(cx2-4,cy2,cx2+4,cy2,cx2,cy2+5+reach*0.3,0);    /* notch */
      disp.drawLine(cx2-3,cy2+3,cx2-7,cy2+3+reach*0.5,0);              /* riser cracks */
      disp.drawLine(cx2+5,cy2+1,cx2+9,cy2+1+reach*0.45,0);
      disp.drawLine(cx2+1,cy2+2,cx2+1,cy2+2+reach*0.6,0);
      if(onIt)for(var ci=0;ci<4;ci++)
        disp.setPixel(cx2-12+ci*8,cy2+6+((nowMs/7+ci*11)%14),1);       /* dust */
    });
  }
}
/* GRIM REAPER sprite (~30x44 body, original 1-bit pixels,
   inspired by the reference): black hooded robe with white
   rim light so it reads on the dark wall, white skull face
   with black eye sockets / nose / teeth grin, skeletal hands
   gripping a long scythe held diagonally with a curved blade,
   tattered robe hem. Running: bob, hem points kicking in
   alternation, robe trailing against the direction of travel,
   skeletal feet striding under the hem.
   Facing TOWARD (fade in + charge): skull visible, scythe
   raised in both hands, toes pointing at the hero.
   Facing AWAY (turn + run away + fade out): a proper BACK
   view -- no skull, the hood's draped back with fold lines
   radiating from the crown and its peak flopped backward,
   a shoulder mantle, robe-back folds, and the SCYTHE SLUNG
   HANGING ON HIS BACK: shaft diagonal across the robe,
   curved blade up over his right shoulder, a strap band
   running the opposite diagonal under the shaft, the whole
   scythe bouncing/swaying a beat behind the run bob.
   Skeletal hands pump at his sides, toes point away.
   TURN swings the scythe from raised-in-front round to
   slung-on-back as the hood squashes through profile --
   the safe-pass cue is readable at a glance. Fading: robe
   black dithers in/out with opacity, rim/skull/scythe
   white tones follow opacity, firming up as he turns solid. */
function drawReaper(r,ph){
  var gs=reaperState(ph),gp=proj(r+gs.delta);
  var gx=Math.round(gp.x),feetY=Math.round(gp.y)+2;
  if(gs.mode==='hidden'||gs.opacity<=0.03){
    /* faint eye-dots where he will reappear */
    disp.fillEllipse(gx-4,feetY-36,1.6,2.4,1,0.45);
    disp.fillEllipse(gx+4,feetY-36,1.6,2.4,1,0.45);
    return;
  }
  var op=gs.opacity,toward=gs.facing==='toward';
  var turning=gs.mode==='turn';
  var running=gs.mode==='charge'||gs.mode==='flee';
  var runPh=nowMs/88;
  var bob=running?-Math.abs(Math.sin(runPh))*3
    :(turning?2:Math.sin(nowMs/420)*1.2);
  var topY=feetY-44+bob;                       /* hood top */
  var trail=gs.mode==='charge'?-4:(gs.mode==='flee'?4:0);
  var sway=Math.sin(nowMs/(running?150:360))*1.6;
  /* ---- scythe geometry: raised in front vs slung on back ---- */
  var raised={top:[gx-17,topY-9],bot:[gx+14,feetY-5+bob*0.4],
              tip:[gx-31,topY+13],inn:[gx-20,topY+3]};
  /* slung: shaft diagonal across the back, blade up over the
     right shoulder; bounces/sways lagging the run bob */
  var bAng=running?0.055*Math.sin(runPh-0.85)
                   :0.02*Math.sin(nowMs/360);
  var bX=running?Math.sin(runPh-0.85)*1.7:Math.sin(nowMs/360)*0.8;
  var bY=running?-Math.abs(Math.sin(runPh-0.6))*1.7:0;
  function slungPt(q){
    var cx=gx,cy=topY+20,dx=q[0]-cx,dy=q[1]-cy;
    var ca=Math.cos(bAng),sa=Math.sin(bAng);
    return[cx+dx*ca-dy*sa+bX,cy+dx*sa+dy*ca+bY];
  }
  var slung={top:slungPt([gx+13,topY-7]),
             bot:slungPt([gx-16,feetY-6+bob*0.3]),
             tip:slungPt([gx+30,topY+15]),
             inn:slungPt([gx+18,topY+3])};
  var sc;
  if(turning){                                 /* swing front -> back */
    var tk=ph.k;tk=tk*tk*(3-2*tk);
    sc={};
    ['top','bot','tip','inn'].forEach(function(k){
      sc[k]=[raised[k][0]+(slung[k][0]-raised[k][0])*tk,
             raised[k][1]+(slung[k][1]-raised[k][1])*tk];
    });
  }else sc=toward?raised:slung;
  function drawScythe(){
    var sgn=sc.tip[0]>=sc.top[0]?1:-1;         /* blade curve side */
    var blade=[sc.top,
      [(sc.top[0]+sc.tip[0])/2+sgn*6,(sc.top[1]+sc.tip[1])/2-3],
      sc.tip,
      [(sc.tip[0]+sc.inn[0])/2+sgn*1,(sc.tip[1]+sc.inn[1])/2+1],
      sc.inn,
      [(sc.inn[0]+sc.top[0])/2+sgn*1.5,(sc.inn[1]+sc.top[1])/2+2]];
    polyFill(blade.map(function(q){
      return[gx+(q[0]-gx)*1.10,q[1]-1];}),0,op);        /* blade halo */
    polyFill(blade,1,op);                               /* blade */
    disp.drawTaperedLimb(sc.top[0],sc.top[1],sc.bot[0],sc.bot[1],
      5.6,4.8,0,op);                                    /* shaft outline */
    disp.drawTaperedLimb(sc.top[0],sc.top[1],sc.bot[0],sc.bot[1],
      3.2,2.7,1,op);                                    /* shaft */
  }
  function drawStrap(a){ /* band opposite diagonal, under shaft */
    if(a<=0.03)return;
    var x0=gx-11+sway*0.3,y0=topY+14,x1=gx+12,y1=feetY-13;
    disp.drawTaperedLimb(x0,y0,x1,y1,4.6,4.6,0,op*a);
    disp.drawTaperedLimb(x0,y0,x1,y1,3.0,3.0,1,0.30*op*a);
    disp.drawTaperedLimb(x0,y0-1.8,x1,y1-1.8,1.1,1.1,1,0.55*op*a);
    /* buckle where the shaft crosses the strap */
    var bx=(x0+x1)/2+1,by=(y0+y1)/2;
    disp.fillRect(Math.round(bx-2),Math.round(by-2),4,4,0,op*a);
    disp.drawRect(Math.round(bx-2),Math.round(by-2),4,4,1,0.8*op*a);
  }
  var scytheOnBack=!toward;                    /* turn 2nd half too */
  if(!scytheOnBack)drawScythe();               /* raised, behind robe */
  /* ---- robe: hooded silhouette, tattered kicking hem ---- */
  var hem=[];
  for(var hi=0;hi<=5;hi++){
    var hx2=gx-15+hi*6+trail+sway*(hi/5);
    var kick=running?Math.sin(runPh+hi*1.25)*2.6:Math.sin(nowMs/330+hi)*1.1;
    hem.push([hx2,feetY-2-Math.abs(kick)-(hi%2?2.5:0)]);
  }
  var shW=toward?14:15;                        /* back: broader shoulders */
  var robe=[[gx-8+sway*0.3,topY+2],[gx+2,topY-1],[gx+10+sway*0.3,topY+3],
            [gx+shW,topY+13],[gx+15+trail*0.5,topY+26]]
    .concat(hem.slice().reverse())
    .concat([[gx-15+trail*0.5,topY+26],[gx-shW,topY+13]]);
  polyFill(robe.map(function(q){
    return[gx+(q[0]-gx)*1.09,q[1]-0.8];}),1,0.85*op);  /* rim-light mass */
  polyFill(robe,0,op);                                  /* black robe */
  if(toward&&!turning){
    /* robe folds: dim white seams drifting with the run */
    [-7,0,7].forEach(function(fo,fi){
      var drift=Math.sin(runPh*0.7+fi*1.8)*(running?2:0.8);
      disp.drawTaperedLimb(gx+fo*0.7,topY+17,
        gx+fo+trail+drift,feetY-7,1.4,1.8,1,0.34*op);
    });
  }else{
    /* BACK: shoulder mantle drape + curved fold lines running
       from the shoulders down to the hem, centre back seam */
    disp.drawEllipseArc(gx,topY+13,13.5,7,0.08*Math.PI,0.92*Math.PI,
      1,1.5,0.40*op);
    disp.drawEllipseArc(gx,topY+15,11,6,0.12*Math.PI,0.88*Math.PI,
      1,1.2,0.22*op);
    [-10,-5,0,5,10].forEach(function(fo,fi){
      var drift=Math.sin(runPh*0.7+fi*1.5)*(running?2.2:0.9);
      var mx=gx+fo*0.82+drift*0.5,my=(topY+19+feetY-8)/2;
      disp.drawTaperedLimb(gx+fo*0.62,topY+19,mx,my,
        1.3,1.5,1,(fo===0?0.42:0.26)*op);
      disp.drawTaperedLimb(mx,my,gx+fo+trail+drift,feetY-8,
        1.5,1.9,1,(fo===0?0.42:0.26)*op);
    });
  }
  if(scytheOnBack){
    drawStrap(turning?Math.min(1,(ph.k-0.5)*2.4):1);
    drawScythe();                              /* hanging on his back */
  }
  /* skeletal feet striding under the hem, toes pointing the
     way he runs: at the hero charging, away fleeing */
  if(running||turning){
    var toeDir=toward?1:-1;
    [-1,1].forEach(function(sd){
      var stride=Math.sin(runPh+(sd>0?Math.PI:0));
      var fx=gx+sd*6+stride*(gs.mode==='charge'?6:-6);
      var fy=feetY-1-Math.max(0,Math.cos(runPh+(sd>0?Math.PI:0)))*3;
      disp.drawTaperedLimb(fx-toeDir*3,fy,fx+toeDir*4,fy,3.4,2.6,0,op);
      disp.drawTaperedLimb(fx-toeDir*3,fy,fx+toeDir*4,fy,2,1.6,1,op);
      disp.setPixel(Math.round(fx+toeDir*5),Math.round(fy),1,op);
      disp.setPixel(Math.round(fx+toeDir*5),Math.round(fy-2),1,op);
    });
  }
  /* ---- hood + skull (toward) or draped hood back (away) ---- */
  var headX=gx+(toward?1:-1),headY=topY+10;
  /* through the turn the hood squashes through profile */
  var squash=turning?0.55+0.45*Math.abs(2*ph.k-1):1;
  if(toward){
    disp.fillEllipse(headX,headY,10.5*squash,12,0,op);  /* hood void */
    disp.drawEllipseArc(headX,headY,10.5*squash,12,
      Math.PI*0.95,Math.PI*2.05,1,2,0.9*op);           /* hood rim */
    disp.fillEllipse(headX,headY-1,7*squash,8.2,1,op);  /* skull cranium */
    disp.fillRect(Math.round(headX-4.5*squash),Math.round(headY+5),
      Math.max(2,Math.round(9*squash)),5,1,op);
    disp.fillEllipse(headX-3.4*squash,headY-1,2.2,3.1,0,op);
    disp.fillEllipse(headX+3.4*squash,headY-1,2.2,3.1,0,op);
    disp.fillTriangle(headX,headY+1.5,headX-1.6,headY+4.6,
      headX+1.6,headY+4.6,0,op);                        /* nose */
    disp.drawLine(Math.round(headX-4*squash),Math.round(headY+7),
      Math.round(headX+4*squash),Math.round(headY+7),0,op); /* grin */
    [-3,-1,1,3].forEach(function(tx){                   /* teeth ticks */
      disp.drawLine(Math.round(headX+tx*squash),Math.round(headY+5.6),
        Math.round(headX+tx*squash),Math.round(headY+8.6),0,op);
    });
  }else{
    /* hood back: draped mass, peak flopped backward (toward
       the hero), fold lines radiating from the crown down
       into the mantle -- no face anywhere */
    var hw2=10.5*squash;
    var hood=[[headX-hw2,headY+9],[headX-hw2-1,headY-1],
      [headX-hw2*0.62,headY-9],[headX+1,headY-12.5],
      [headX+hw2*0.72,headY-10],
      [headX+hw2+3.5,headY-5+trail*0.4],                /* flopped peak */
      [headX+hw2,headY+3],[headX+hw2*0.6,headY+11],
      [headX-hw2*0.55,headY+11]];
    polyFill(hood.map(function(q){
      return[headX+(q[0]-headX)*1.10,q[1]-0.8];}),1,0.60*op);
    polyFill(hood,0,op);
    /* rim light along the crown and the flopped peak */
    for(var ri=1;ri<5;ri++)
      disp.drawTaperedLimb(hood[ri][0],hood[ri][1],
        hood[ri+1][0],hood[ri+1][1],1.5,1.5,1,0.8*op);
    /* drape folds radiating from the crown */
    [-0.72,-0.3,0.18,0.62].forEach(function(ff,fi){
      var drift=Math.sin(runPh*0.7+fi*1.7)*(running?1.4:0.6);
      disp.drawTaperedLimb(headX+1,headY-10,
        headX+ff*hw2+drift*0.4,headY-1,1.2,1.4,1,0.30*op);
      disp.drawTaperedLimb(headX+ff*hw2+drift*0.4,headY-1,
        headX+ff*hw2*1.05+drift,headY+10,1.4,1.6,1,0.24*op);
    });
    /* lower drape edge where hood meets the mantle */
    disp.drawEllipseArc(headX,headY+4,hw2*0.92,8,
      0.15*Math.PI,0.85*Math.PI,1,1.3,0.38*op);
  }
  if(toward){
    /* skeletal hands gripping the raised shaft */
    [0.42,0.74].forEach(function(hf){
      var hx3=sc.top[0]+(sc.bot[0]-sc.top[0])*hf;
      var hy3=sc.top[1]+(sc.bot[1]-sc.top[1])*hf;
      disp.fillCircle(Math.round(hx3),Math.round(hy3),3.4,0,op);
      disp.fillCircle(Math.round(hx3),Math.round(hy3),2.3,1,op);
      for(var fi2=-1;fi2<=1;fi2++)
        disp.drawLine(Math.round(hx3),Math.round(hy3),
          Math.round(hx3+fi2*3),Math.round(hy3+4),1,op);
    });
  }else{
    /* scythe is slung, so both arms pump as he runs: tattered
       sleeves at his sides, skeletal hands swinging opposite
       the feet */
    [-1,1].forEach(function(sd){
      var swing=Math.sin(runPh+(sd>0?0:Math.PI))*(running?4.5:1.2);
      var shx=gx+sd*13,shy=topY+16;
      var hdx=gx+sd*16+swing*0.5,hdy=topY+29+Math.abs(swing)*0.35;
      polyFill([[shx,shy],[hdx+sd*3,hdy-2],[hdx+sd*1,hdy+4],
                [gx+sd*11,topY+27]],0,op);              /* sleeve */
      disp.drawTaperedLimb(shx,shy,hdx+sd*2,hdy-1,1.4,1.4,1,0.40*op);
      disp.fillCircle(Math.round(hdx),Math.round(hdy),2.9,0,op);
      disp.fillCircle(Math.round(hdx),Math.round(hdy),1.9,1,op);
      for(var fi3=-1;fi3<=1;fi3++)                      /* finger bones */
        disp.drawLine(Math.round(hdx),Math.round(hdy),
          Math.round(hdx+fi3*2.4),Math.round(hdy+4),1,op);
    });
  }
  /* skid dust at the turn */
  if(turning)for(var di=0;di<6;di++)
    disp.setPixel(Math.round(gx-12+di*5+Math.sin(di*3)*2),
      Math.round(feetY-1-((nowMs/7+di*9)%8)),1,0.8);
}
function drawTrapBody(){
  var def=TC.def,ph=phaseAt(def,TC.t),r=trapR(TC);
  if(TC.type==='spear'){
    var g=spearGeom(ph,r);
    if(g.ext>1){
      /* Simple spear, readable at 1x, thrusting horizontally
         left-to-right OUT OF THE FOOTSTEP through the crack
         in its riser face: straight 3px shaft with one shade
         line, small collar, solid triangular tip with a single
         centre ridge. CLIPPED AT THE RISER EDGE: shaft, collar
         and head are drawn only past riserX+1, so the rear of
         the spear stays occluded inside the step stone and it
         visibly emerges from the crack, crossing the riser
         edge over the tread below. While the tip is still
         inside the step (early retract) nothing shows at all. */
      var sy2=g.crackY;
      var mouthX=g.riserX+1;                     /* riser edge: clip here */
      var headBaseX=g.tipX-12;
      if(g.tipX>mouthX){
        if(headBaseX>mouthX-3){                  /* shaft, from the mouth */
          var shaftX=Math.max(mouthX-3,headBaseX-24);
          disp.drawTaperedLimb(shaftX,sy2,headBaseX,sy2,5,5,0); /* outline */
          disp.drawTaperedLimb(shaftX,sy2,headBaseX,sy2,3,3,1); /* shaft */
          disp.drawLine(Math.round(shaftX),Math.round(sy2+1),
                        Math.round(headBaseX),Math.round(sy2+1),0,0.75);
          /* collar band across the shaft, behind the head --
             only once it has itself exited the riser */
          var colX=headBaseX-2;
          if(colX>=mouthX+1){
            disp.drawTaperedLimb(colX,sy2-5,colX,sy2+5,4.5,4.5,0);
            disp.drawTaperedLimb(colX,sy2-4,colX,sy2+4,2.2,2.2,1);
          }
        }
        /* triangular tip pointing right, along the thrust;
           truncated at the riser edge while it is emerging */
        var clipX=Math.max(headBaseX,mouthX);
        var hOut=7*(g.tipX+1.5-clipX)/13.5,hIn=5.2*(g.tipX-clipX)/12;
        disp.fillTriangle(g.tipX+1.5,sy2,clipX,sy2-hOut,clipX,sy2+hOut,0);
        disp.fillTriangle(g.tipX,sy2,clipX,sy2-hIn,clipX,sy2+hIn,1);
        disp.drawLine(Math.round(g.tipX-2),Math.round(sy2),
                      Math.round(clipX),Math.round(sy2),0); /* ridge */
      }
      drawSpearCrackLip(g);                      /* emerges from the crack */
      if(ph.name==='THRUST'||(ph.name==='HOLD'&&ph.k<0.4)){ /* dust burst */
        for(var di2=0;di2<7;di2++){
          var da2=di2*2.4+Math.floor(nowMs/60);
          var dr2=5+((di2*7+Math.floor(nowMs/40))%9);
          disp.setPixel(Math.round(g.riserX+3+Math.cos(da2)*dr2),
                        Math.round(sy2+Math.sin(da2)*dr2*0.55),1);
        }
      }
      if(ph.name==='TELEGRAPH'){                 /* tip glint at the mouth */
        var gl=3+Math.round(2*(0.5+0.5*Math.sin(nowMs/90)));
        var glx=Math.round(g.tipX),gly=Math.round(sy2);
        disp.drawLine(glx-gl,gly,glx+gl,gly,1);
        disp.drawLine(glx,gly-gl,glx,gly+gl,1);
      }
    }else{
      drawSpearCrackLip(g);                      /* crack stays readable */
    }
  }else if(TC.type==='spikes'){
    var amt=spikesAmount(ph);
    if(amt>0.02)[0,1].forEach(function(off){
      var p=proj(r+off),count=off?3:5;
      var shake=ph.name==='TELEGRAPH'?(Math.floor(nowMs/50)%2?1:-1):0;
      for(var i=0;i<count;i++){
        var hx=Math.round(p.x-16+i*(32/(count-1||1)))+shake;
        var hh=Math.round(19*amt),by=Math.round(p.y)+2;
        disp.fillTriangle(hx-5,by,hx+5,by,hx,by-hh,0);               /* halo */
        disp.fillTriangle(hx-3,by,hx+3,by,hx,by-hh,1);
        if(amt>0.5)disp.drawLine(hx,by-hh+3,hx,by-3,0,0.7);         /* facet */
      }
    });
  }else if(TC.type==='reaper'){
    drawReaper(r,ph);
  }else if(TC.type==='bricks'){
    /* Bricks still in the wall are drawn in the wall layer
       (drawBrickWall, behind the stairs); landed shards and
       rubble draw behind the bunny (drawBrickDebris, in the
       base pass). Here, IN FRONT of the bunny: only the
       airborne falling brick in his lane + its dust trail. */
    [brickGeom(ph,r,false),brickGeom(ph,r,true)].forEach(function(rk,idx){
      if(!rk||rk.mode!=='fall')return;
      /* falling brick, dust trailing from the hole above it */
      for(var di3=0;di3<5;di3++)
        disp.setPixel(Math.round(rk.cx-rk.w/2+4+di3*(rk.w-8)/4),
                      Math.round(rk.cy-rk.h/2-3-di3*5),1);
      drawBrick(rk.cx,rk.cy,rk.w,rk.h,rk.angle,0,idx+1,false);
    });
  }else if(TC.type==='crumble'&&TC.crumbleSteps.some(function(cs){return cs.collapsed;})){
    /* chunks drop from EACH collapsed group step, with the
       bunny when he is on it: same gravity curve, spread and
       tumbling, dust trailing above them into the dark */
    TC.crumbleSteps.forEach(function(cs){
    if(!cs.collapsed)return;
    var p3=proj(r+cs.off),age=cs.age;
    for(var chi=0;chi<7;chi++){
      var cf=0.82+chi*0.07;
      var fall=2+190*Math.pow(Math.max(0,age-0.07),2)*cf+chi*2;
      var chx=Math.round(p3.x-22+chi*7+Math.sin(age*3+chi)*2);
      var chy=Math.round(p3.y+3+fall);
      if(chy>246)continue;
      var cw=8-(chi%3)*2,chh=5+(chi%2)*2;
      var tumble=Math.floor(age*9+chi)%2;
      /* angular stone chunk, polygon outline -- no black rect */
      var chunk=[[chx,chy+1],[chx+2,chy-1],[chx+cw-1,chy],
                 [chx+cw,chy+chh-1],[chx+cw-3,chy+chh],[chx+1,chy+chh-1]];
      polyFill(chunk.map(function(q){
        return[chx+cw/2+(q[0]-chx-cw/2)*1.3,chy+chh/2+(q[1]-chy-chh/2)*1.35];}),0);
      polyFill(chunk,1,tumble?0.72:0.92);
      disp.drawLine(chx+2,chy-1,chx+cw-1,chy,1);        /* lit top edge */
      disp.drawLine(chx+2,chy+2,chx+cw-3,chy+chh-1,0,0.8); /* crack */
      if(age>0.12&&age<0.8)
        disp.setPixel(chx+2,chy-4-chi,1);            /* dust trail */
    }
    });
  }
}
/* =====================================================================
   TRAPS IN THE REAL RUN — the five Lab traps, placed procedurally
   ahead on the tower. Each instance is a trap context (see TC)
   anchored to a generated step; the Lab's art, geometry, phase
   timings and collision run unchanged. Placement is random per
   run (seeded RNG, reseeded every reset) with height unlocks:
     spear from the start (first trap ~6m, after a gentle first
     5m with barrels only), spikes 10m+, falling bricks 15m+,
     crumbling groups of 2-3 20m+, Grim Reaper 40m+.
   The first three traps teach in order (spear, spikes, bricks);
   after that types are weighted-random, never three in a row,
   with crumbling guaranteed by 34m and the Reaper by 54m.
   Anchor spacing starts at 15-19 steps and tightens to 11-16
   steps past 50m, so trap zones (spear line reaches ~3 steps
   below its anchor, Reaper charge ~2.4, crumbling group ends
   ~2 above) never overlap or sit adjacent to a crumbling group.
   Past 50m, occasionally (~1 in 5) two compatible traps pair up
   at 8-step spacing -- spear/spikes/bricks only, never a
   crumbling group or the Reaper, never chained -- with at
   least ~3 clear steps between the first trap's danger zone
   and the second's wait point, so a safe standing position
   between them is guaranteed.
   A timed trap's clock starts only when the hero is close
   enough to see its telegraph (activation radius), and every
   cycle begins non-lethal (idle/fade-in + telegraph), so no
   trap can kill unseen. Coordination with barrels: a trap will
   not activate while a barrel is in the lane (past 50m a spear
   or bricks may start with a barrel still 3+ steps out — the
   escape below the trap line stays open), and no new barrel
   spawns while a Reaper/crumbling encounter is engaged or a
   timed trap is imminent, so there is always a safe position:
   wait below the trap, or descend. Instances despawn 9 steps
   behind the hero; until then a fallen brick's scar/rubble and
   a collapsed crumbling gap persist exactly as in the Lab, and
   a brick patch never revives in the same place. Front-only
   lethality and the ear graze rule are the shared ones.
   ===================================================================== */
var TRAP_UNLOCK_M={spear:0,spikes:10,bricks:15,crumble:20,reaper:40};
var TRAP_ACTIVATE_R={spear:7.5,spikes:6.5,bricks:4.8,crumble:99,reaper:7};
var TRAP_HINT={
  spear:'Spear trap! The dashed line is its path \u2014 wait below, cross as it retracts.',
  spikes:'Spiked treads! Holes in the stone \u2014 cross while the spikes are down.',
  bricks:'The wall stirs above! Loose bricks \u2014 do not stand in the shadow.',
  crumble:'Crumbling steps! Keep moving \u2014 do not stop on them.',
  reaper:'The Grim Reaper! Back off as he charges, then chase him as he runs away.'};
function runRand(){ /* mulberry32: one seeded stream per run */
  rngState|=0;rngState=rngState+0x6D2B79F5|0;
  var t=Math.imul(rngState^rngState>>>15,1|rngState);
  t=t+Math.imul(t^t>>>7,61|t)^t;
  return((t^t>>>14)>>>0)/4294967296;
}
function trapGapSteps(anchorM){ /* anchor-to-anchor spacing, steps */
  var lo,hi;
  if(anchorM<10){lo=15;hi=19;}
  else if(anchorM<25){lo=14;hi=20;}
  else if(anchorM<50){lo=12;hi=18;}
  else{lo=11;hi=16;}
  return lo+Math.floor(runRand()*(hi-lo+1));
}
function pickTrapType(anchorM){
  if(nextTrapForce){var f=nextTrapForce;nextTrapForce=null;return f;}
  if(trapLog.length===0)return'spear';       /* teach in order first */
  if(trapLog.length===1)return'spikes';
  if(trapLog.length===2)return'bricks';
  if(anchorM>=34&&!trapCounts.crumble)return'crumble';
  if(anchorM>=54&&!trapCounts.reaper)return'reaper';
  var weights={spear:anchorM<40?3:2.2,spikes:2.6,bricks:2.2,
               crumble:2.2,reaper:1.7};
  var last=trapLog[trapLog.length-1].type;
  var prev=trapLog[trapLog.length-2].type;
  var pool=[],total=0;
  Object.keys(weights).forEach(function(k){
    if(anchorM<TRAP_UNLOCK_M[k])return;      /* not unlocked yet */
    if(k===last&&k===prev)return;            /* never 3 in a row */
    pool.push(k);total+=weights[k];
  });
  var roll=runRand()*total;
  for(var i=0;i<pool.length;i++){
    roll-=weights[pool[i]];
    if(roll<=0)return pool[i];
  }
  return pool[pool.length-1];
}
function makeTrap(type,stepN){
  /* anchor offsets match the Lab geometry exactly (initR
     fractions): spear/crumbling locked to a whole step block,
     spikes/bricks/reaper offset as validated. */
  var anchor=stepN+(type==='spikes'?0.4:type==='bricks'?0.2:
                    type==='reaper'?0.6:0);
  var ctx={type:type,def:TRAPS[type],t:0,tPrev:0,anchor:anchor,step:stepN,
    activated:type==='crumble',passed:false,rearPass:false,paired:false,
    crumbleGroup:0,crumbleSteps:[],brickPatch:0,brickScars:[]};
  if(type==='crumble'){                      /* always a group of 2-3 */
    ctx.crumbleGroup=runRand()<0.5?2:3;
    for(var i=0;i<ctx.crumbleGroup;i++)
      ctx.crumbleSteps.push({off:i,t:0,stepped:false,collapsed:false,age:0});
  }
  if(type==='bricks')
    ctx.brickPatch=Math.floor(runRand()*BRICK_PATCHES.length);
  return ctx;
}
function genTraps(){ /* keep placements generated well ahead */
  while(trapCursor<h+28){
    var anchorM=trapCursor*0.6;
    var wasForced=!!nextTrapForce;
    var type=pickTrapType(anchorM);
    var ctx=makeTrap(type,trapCursor);
    ctx.paired=wasForced;
    runTraps.push(ctx);
    trapCounts[type]=(trapCounts[type]||0)+1;
    trapLog.push({type:type,step:trapCursor,anchor:ctx.anchor,
                  group:ctx.crumbleGroup||0});
    /* the log is only a recent-history/debug view: trim it so
       an endless climb never grows memory without bound
       (lifetime counts live in trapCounts) */
    if(trapLog.length>128)trapLog.splice(0,trapLog.length-128);
    var gap=trapGapSteps(anchorM);
    /* 50m+ compatible pair: a second spear/spikes/bricks 8 steps
       on. Danger zones stay >=~3 steps apart (first zone ends by
       anchor+1.6, second wait point starts at anchor+4.5), and
       pairs never chain or involve crumbling/Reaper. */
    if(anchorM>=50&&!ctx.paired&&runRand()<0.22&&
       (type==='spear'||type==='spikes'||type==='bricks')){
      gap=8;
      nextTrapForce=type==='spear'?(runRand()<0.5?'spikes':'bricks'):'spear';
    }
    trapCursor+=gap;
  }
}
function resetTraps(seed){
  rngState=(seed===undefined?Math.floor(Math.random()*4294967296):seed)|0;
  runTraps=[];trapLog=[];trapCounts={};seenTrapTypes={};nextTrapForce=null;
  trapCursor=10; /* first ~5m gentle */
  genTraps();
}
function hintOnce(type){
  if(seenTrapTypes[type])return;
  seenTrapTypes[type]=true;
  setStatus(TRAP_HINT[type]);
}
function trapEngaged(ctx){
  var r=ctx.anchor-h;
  return ctx.activated&&!ctx.passed&&r>-1&&r<9;
}
function anyTrapEngaged(){
  return runTraps.some(trapEngaged);
}
/* No new barrel while it could force an impossible overlap:
   never during a Reaper charge cycle or a crumbling crossing,
   and not while a timed trap is imminent (tighter past 50m,
   where spear/bricks + a distant barrel is a fair combo). */
function barrelSpawnBlocked(){
  for(var i=0;i<runTraps.length;i++){
    var ctx=runTraps[i];
    if(!trapEngaged(ctx))continue;
    if(ctx.type==='reaper'||ctx.type==='crumble')return true;
    var r=ctx.anchor-h;
    if(height<50&&r<5.5)return true;
    if(height>=50&&r<3)return true;
  }
  return false;
}
function updateTraps(dt,hFrom){
  genTraps();
  for(var i=runTraps.length-1;i>=0;i--){
    var ctx=runTraps[i],r=ctx.anchor-h;
    if(r<-9){runTraps.splice(i,1);continue;}  /* despawn behind */
    if(ctx.type==='crumble'){
      ctx.tPrev=ctx.t;ctx.t+=dt;
      if(r<5&&r>-1)hintOnce('crumble');
      var fell=false;
      ctx.crumbleSteps.forEach(function(s){
        if(s.collapsed){s.age+=dt;return;}
        var rs=ctx.anchor+s.off-h;
        if(Math.abs(rs)<0.55){               /* stood on: its own timer
           (0.55 so camping on the boundary between two group
           steps still spends both timers; a steady crossing
           uses ~0.48s of the 0.90s per step) */
          s.stepped=true;s.t+=dt;
          if(Math.random()<0.6){var cp=proj(rs);
            particles.push({x:cp.x+(Math.random()-0.5)*24,y:cp.y+2,
              vx:(Math.random()-0.5)*10,vy:Math.random()*14+4,life:0.5});}
          if(s.t>=0.9){s.collapsed=true;s.age=0;
            if(Math.abs(rs)<0.6)fell=true;}
        }
      });
      if(ctx.anchor+ctx.crumbleGroup-1-h<-1)ctx.passed=true;
      if(fell){startFallDeath(ctx.def.cause);return;}
      continue;
    }
    if(r<-2)ctx.passed=true;
    if(!ctx.activated){
      if(r>TRAP_ACTIVATE_R[ctx.type]||r<-2)continue;
      /* hold the clock while a barrel is in the lane, so the
         telegraph never competes with a landing barrel; past
         50m spear/bricks may start with the barrel 3+ steps
         out (descending below the trap line stays safe) */
      var barrelNear=barrels.some(function(b){
        var br=b.pos-h;return br>-0.5&&br<4.5;});
      var comboOk=height>=50&&(ctx.type==='spear'||ctx.type==='bricks')&&
        barrels.every(function(b){var br=b.pos-h;return br>3||br<-0.5;});
      if(barrelNear&&!comboOk)continue;
      ctx.activated=true;
      hintOnce(ctx.type);
    }
    /* Falling bricks are proximity-triggered: if the hero
       retreats before the brick detaches, the loosening
       pauses (r>5.4) and then settles back into the wall
       (r>6.4 rewinds the clock and deactivates), so it can
       never drop pointlessly far ahead or be read from a
       distance. Once detached, gravity owns it. */
    var dtEff=dt;
    if(ctx.type==='bricks'&&ctx.t<1.6){
      if(r>6.4)dtEff=-dt*1.6;
      else if(r>5.4)dtEff=0;
    }
    ctx.tPrev=ctx.t;ctx.t=Math.max(0,ctx.t+dtEff);
    if(ctx.type==='bricks'&&ctx.t===0&&r>6.4)ctx.activated=false;
    var cause=null,anyContact=false,rearBump=false;
    [0,0.5,1].forEach(function(f){           /* swept, like barrels */
      var c=trapContactAt(ctx,ctx.tPrev+(ctx.t-ctx.tPrev)*f,
                          hFrom+(h-hFrom)*f);
      if(!c||cause)return;
      anyContact=true;
      if(ctx.rearPass)return;                /* rear-first: passes */
      if(frontLethal(c.rel))cause=c.cause;
      else{ctx.rearPass=true;rearBump=true;}
    });
    if(!anyContact)ctx.rearPass=false;
    if(rearBump){
      nearMissT=nowMs;earBendT=nowMs;
      setStatus('It bumps your coat from behind \u2014 no harm. Front hits are the deadly ones.');
    }
    if(cause){die(cause);return;}
  }
}
function drawRunTrapLayer(front){
  runTraps.filter(function(ctx){
      var r=ctx.anchor-h;return r>-8.5&&r<9.5;})
    .sort(function(a,b){return b.anchor-a.anchor;})
    .forEach(function(ctx){
      TC=ctx;
      if(front){ if(!trapBehindHero(ctx.type))drawTrapBody(); }
      else{ drawTrapBase();
            if(trapBehindHero(ctx.type))drawTrapBody(); }
    });
}
/* VOLUMETRIC FLAME, redrawn every frame over the bitmap torch
   (the flat bitmap flame is masked out). Layered teardrops --
   white outer flame, black inner almond offset so a bright
   crescent wraps one side, white core at the wide bright
   base -- so it has volume at 1-bit instead of reading as a
   flat sticker. Flicker steps at ~10fps through an irregular
   shape table (height/width/tip curl all change), the tip
   curls and leans back against the climb (wind from the
   front), stretches taller while moving either way, splits
   into a side lick on some flicker beats, and sheds rising
   embers. Idle: gentle sway. Climbing: stronger lean/stretch. */
var FLAME_FLICKER=[ /* height, width, curl per ~95ms beat */
  [1.00,1.00,0.0],[1.13,0.92,1.7],[0.93,1.07,-1.5],[1.19,0.87,2.5],
  [1.03,0.98,-0.7],[1.15,0.93,-2.1],[0.95,1.05,0.9],[1.09,0.90,1.3]];
function flameBeat(){return Math.floor(nowMs/95)%8;}
function tearPts(cx,baseY,h,w,curl){
  return[[cx-w/2,baseY-2],[cx-w/2-1,baseY-h*0.34],
         [cx-w*0.32+curl*0.4,baseY-h*0.72],[cx+curl,baseY-h],
         [cx+w*0.30+curl*0.55,baseY-h*0.68],[cx+w/2,baseY-h*0.32],
         [cx+w/2-1,baseY-2],[cx,baseY+1]];
}
function drawFlame(bx,by){
  var f=FLAME_FLICKER[flameBeat()];
  var speed=Math.min(1,Math.abs(velSm)/2.3);
  var H=23*f[0]*(1+0.15*walkW+0.10*speed);
  var W=14.5*f[1]*(1+0.07*walkW);
  var curl=f[2]+Math.sin(nowMs/310)*1.3+velSm*2.7; /* leans back */
  if(curl>9)curl=9;if(curl<-8)curl=-8;
  /* side lick splitting off the tip on some beats */
  var beat=flameBeat();
  if(beat===1||beat===3||beat===5){
    var side=beat===5?-1:1;
    var lx=bx+side*W*0.36,ly=by-H*0.40;
    polyFill(tearPts(lx,ly,H*0.46,7,curl*0.7+side*2.4),0);
    polyFill(tearPts(lx,ly,H*0.42,5.2,curl*0.7+side*2.4),1);
    polyFill(tearPts(lx,ly-1,H*0.20,2.6,curl*0.4+side*1.2),0);
  }
  polyFill(tearPts(bx,by+1,H+2,W+3.2,curl),0);        /* halo */
  polyFill(tearPts(bx,by,H,W,curl),1);                /* outer flame */
  polyFill(tearPts(bx+curl*0.16,by-1,H*0.62,W*0.58,curl*0.55),0);
  polyFill(tearPts(bx-curl*0.04,by-1,H*0.37,W*0.34,curl*0.30),1);
  disp.fillEllipse(Math.round(bx),Math.round(by-2),
    Math.round(W*0.32),3,1);                          /* bright base */
  disp.drawTaperedLimb(bx-W*0.36,by-4,bx-W*0.30+curl*0.4,by-H*0.62,
    1.7,1.1,1);                                       /* lit edge */
  /* embers rising off the tip, drifting with the lean */
  for(var ei=0;ei<3;ei++){
    var cyc=((nowMs/1000)+ei*0.77)%2.3;
    if(cyc>0.85)continue;
    var k=cyc/0.85;
    var ex=Math.round(bx+curl+Math.sin(k*9+ei*2.1)*3+velSm*k*2);
    var ey=Math.round(by-H-2-k*17);
    disp.setPixel(ex,ey,1,1-k*0.75);
    if(k<0.35)disp.setPixel(ex+1,ey,1,0.8);
  }
}
/* RIPPLING CAPE, redrawn every frame (bitmap coat masked out):
   a wave travels down the back, the trailing edge and hem
   flutter and lift with movement, the whole cape lags/sways
   against the direction of travel, and fold lines drift
   across the dithered cloth. Idle: a gentle breathing ripple.
   Climbing: bigger wave, hem lifted and trailing. Falling:
   streams upward, fluttering hard. */
function drawCape(sprX,sprY,falling,fallK,cyc){
  var A=falling?5:1.7+3.4*walkW;
  var phase=nowMs/(falling?95:175);
  function wave(y){
    return Math.sin(phase-(y-38)*0.42+cyc*0.55)*A*(0.35+0.65*(y-38)/20);
  }
  var sway=falling?4+Math.sin(nowMs/80)*2.2
    :velSm*2.1+Math.sin(nowMs/260+1)*A*0.65;    /* lag vs motion */
  var lift=falling?16*fallK
    :walkW*3.2+Math.sin(nowMs/230)*(0.8+1.8*walkW);
  var rel=[[43,34],[50,36+wave(38)*0.3],[56+wave(40),40],
           [58+wave(42),42],[58.5+wave(46),46],[57+wave(50),50],
           [54+wave(54)*1.1,54-(falling?6*fallK:0)],
           [50+sway,59-lift],[43,53],[41,46],[42,39]];
  var pts=rel.map(function(q){return[sprX+q[0],sprY+q[1]];});
  polyFill(pts,0);                              /* cloth mass */
  var cxp=sprX+50,cyp=sprY+46;
  polyFill(pts.map(function(q){
    return[cxp+(q[0]-cxp)*0.90,cyp+(q[1]-cyp)*0.92];}),1,0.15);
  /* fold lines drifting across the cloth + shadow folds */
  [-4,1,6].forEach(function(fo,fi){
    var drift=Math.sin(phase*0.8+fi*1.7)*1.8;
    var x0=sprX+46+fo*0.4,y0=sprY+38+Math.abs(fo)*0.5;
    var x1=sprX+52+fo+wave(48)*0.7+drift,y1=sprY+48-(falling?4*fallK:0);
    var x2=sprX+50+sway+fo*0.8,y2=sprY+57-lift;
    disp.drawTaperedLimb(x0+2,y0,x1+2,y1,1.2,1.2,0,0.8);
    disp.drawTaperedLimb(x1+2,y1,x2+2,y2,1.2,1,0,0.8);
    disp.drawTaperedLimb(x0,y0,x1,y1,1.5,1.4,1,0.5);
    disp.drawTaperedLimb(x1,y1,x2,y2,1.4,1.1,1,0.5);
  });
  /* white rim along the trailing edge and hem, following the
     wave -- the line that makes the motion readable */
  for(var i=1;i<8;i++)
    disp.drawTaperedLimb(pts[i][0],pts[i][1],pts[i+1][0],pts[i+1][1],
      2,2,1,i<3?0.75:0.95);
  disp.drawTaperedLimb(pts[0][0],pts[0][1],pts[1][0],pts[1][1],1.6,1.6,1,0.7);
}
function render(){
  var t0=performance.now();
  disp.beginFrame();
  if(state==='dead'&&deathFb){
    if(fallDeath&&nowMs-deadT<150){
      disp.clear(1);        /* THE FLASH: full white after the fall */
    }else{
      disp.fb.set(deathFb); /* frozen frame, untouched */
      disp.invert();        /* white screen: same frame, black on white */
      drawDeathOverlay(nowMs-deadT);
    }
    lastDrawCalls=disp.drawCalls;lastPlotted=disp.pixelsPlotted;
    lastRenderMs=performance.now()-t0;
    return;
  }
  if(state==='intro'){
    drawIntroScreen(); /* opening cinematic, then the title */
    lastDrawCalls=disp.drawCalls;lastPlotted=disp.pixelsPlotted;
    lastRenderMs=performance.now()-t0;
    return;
  }
  if(state==='title'&&!(typeof lab!=='undefined'&&lab.active)){
    drawTitleScreen(); /* full-screen animated title, no scene behind */
    lastDrawCalls=disp.drawCalls;lastPlotted=disp.pixelsPlotted;
    lastRenderMs=performance.now()-t0;
    return;
  }
  if(state!=='title')titleStart=null; /* re-entry replays the intro */
  disp.clear(0);
  var i,j,n,p,s,steps=[],tops={};
  var hp=proj(0),heroX=Math.round(hp.x);
  var torchX=heroX-32,torchY=FEET_Y-50;   /* approved flame centre */
  /* TONE LADDER, darkest to brightest:
     wall mass (torch-falloff dither, ~0.34 at the flame dissolving
     to black at the edges) < pillars/cornice (mid-dark dither)
     < arch rim / window rim < stair posts+rail+treads (solid)
     < hero (solid white in a black halo). The previous pass made
     the wall pure black and the tower vanished; this one keeps the
     architecture unmistakable without burying the bunny. */
  var flick=128+((Math.floor(nowMs/140)%3)-1)*3;
  /* WALL PARALLAX -- diagonal, opposite the climb. The hero climbs
     up-left along the stair diagonal (tread run ~20.7px, rise
     STEP_H=15px per step), so everything attached to the tower
     wall travels down-right as he climbs and up-left as he
     descends, at the stair slope dy/dx = 15/20.7 ~= 0.72, scaled
     by ~0.82 because the wall sits behind the stairs: 17px right
     and 12.3px down per step climbed. Windows, the arched
     doorway, the stone courses and even the dust all share this
     one velocity vector, so the wall reads as part of the tower
     he is circling, not a backdrop sliding sideways. */
  var WALL_DX=17,WALL_DY=12.3;
  /* sparse dust motes in the black, slow diagonal parallax */
  for(i=0;i<22;i++){
    var mx=((i*67+((i*31)%17))+Math.round(h*2))%240;if(mx<0)mx+=240;
    var my=((i*97+((i*13)%29))+Math.round(h*1.45))%240;if(my<0)my+=240;
    if((i*7)%5<2)disp.setPixel(mx,my,1);
  }
  /* THE POOL: masonry lit by the torch, dissolving into darkness.
     No rectangle, no wallpaper: irregular rim, stone courses
     scrolling diagonally with the tower at the wall velocity,
     ~90% of the frame stays black. */
  disp.ditherStonePool(112,146,98,106,torchX,torchY,
    Math.round(h*WALL_DX),Math.round(h*WALL_DY));
  /* loose wall patch (falling-bricks trap): part of the wall,
     so it draws here -- arch, stairs, rail and hero all pass
     in front of it; only the detached falling brick is front */
  if(state!=='title'){
    if(lab.active){syncLabCtx();if(lab.type==='bricks')drawBrickWall();}
    else runTraps.forEach(function(ctx){
      if(ctx.type!=='bricks')return;
      var br2=ctx.anchor-h;
      if(br2>-8.5&&br2<9.5){TC=ctx;drawBrickWall();}
    });
  }
  /* rotating architecture: one arched doorway per floor (17 steps
     ~ 10m), passing behind the hero; a small window midway. Most
     of the climb is plain torch-lit stone, like the original.
     da = steps the feature sits AHEAD of the hero (up-left), so
     screen pos = centre - da*(WALL_DX,WALL_DY): climbing shrinks
     da and the feature travels down-right past him; descending
     reverses it up-left. */
  var floorPhase=((h%17)+17)%17, archDa=state==='title'?-1.2:8.5-floorPhase;
  [-8.5,8.5].forEach(function(off){
    var da=archDa+off;if(Math.abs(da)>6.4)return;      /* window */
    if(150-da*WALL_DX<18||150-da*WALL_DX>222)return;
    var wx=Math.round(150-da*WALL_DX),ww=Math.round(24*(1-Math.abs(da)*0.05));
    var whw=Math.round(ww/2),wTop=Math.round(74-da*WALL_DY),wBot=wTop+44,wCy=wTop+whw;
    disp.fillRect(wx-whw,wCy,ww,wBot-wCy,0);
    disp.fillCircle(wx,wCy,whw,0);
    disp.drawEllipseArc(wx,wCy,whw+2,whw+2,Math.PI,2*Math.PI,1,2,0.35);
    disp.fillRect(wx-whw-1,wCy,2,wBot-wCy,1,0.35);
    disp.fillRect(wx+whw-1,wCy,2,wBot-wCy,1,0.22);
    disp.drawLine(wx,wTop+3,wx,wBot,1,0.35);
    disp.drawLine(wx-whw+2,wCy+11,wx+whw-2,wCy+11,1,0.35);
    disp.fillRect(wx-whw-3,wBot,ww+6,3,1,0.3);
  });
  if(Math.abs(archDa)<3.6){
    var ax=Math.round(150-archDa*WALL_DX);
    var aw=Math.round(46*(1-Math.abs(archDa)*0.045)),hw=Math.round(aw/2);
    /* title offsets keep the doorway where it sat in the title
       composition; in play it rides the diagonal with the wall */
    var archTop=Math.round((state==='title'?77:76)-archDa*WALL_DY),
        ay=Math.round((state==='title'?205:220)-archDa*WALL_DY),arcCy=archTop+hw;
    /* doorway: black interior, dithered plank door, stone rim */
    disp.fillRect(ax-hw,arcCy,aw,ay-arcCy,0);
    disp.fillCircle(ax,arcCy,hw,0);
    disp.ditherFillRect(ax-hw+3,arcCy-4,aw-6,ay-arcCy+4,0.018);
    for(var plx=ax-hw+9;plx<ax+hw-3;plx+=9)
      disp.drawLine(plx,arcCy-8,plx,ay,0,0.9);
    disp.drawLine(ax-hw+3,arcCy+34,ax+hw-3,arcCy+34,1,0.13);
    disp.drawLine(ax-hw+3,arcCy+80,ax+hw-3,arcCy+80,1,0.13);
    disp.fillCircle(ax+hw-9,arcCy+58,2,1,0.45);         /* ring handle */
    disp.drawCircle(ax+hw-9,arcCy+62,3,1,0.45);
    /* voussoir ticks around the arch rim */
    for(var va=0;va<=8;va++){
      var ang=Math.PI+va*Math.PI/8;
      disp.drawLine(ax+Math.round(Math.cos(ang)*(hw+1)),arcCy+Math.round(Math.sin(ang)*(hw+1)),
                    ax+Math.round(Math.cos(ang)*(hw+4)),arcCy+Math.round(Math.sin(ang)*(hw+4)),1,0.22);
    }
    disp.drawEllipseArc(ax,arcCy,hw,hw,Math.PI,2*Math.PI,1,2,0.38);
    disp.fillRect(ax-hw-2,arcCy,3,ay-arcCy,1,0.30);     /* lit jamb */
    disp.fillRect(ax+hw-1,arcCy,2,ay-arcCy,1,0.22);
    disp.fillRect(ax-3,archTop-2,7,8,1,0.35);           /* keystone */
    disp.fillRect(ax-hw-6,ay,aw+12,3,1,0.28);           /* threshold */
    /* floor plaque beside the door */
    var floorNo=Math.floor(h/17)+1;
    var plaqueW=Math.max(17,disp.textWidth(String(floorNo),1)+6);
    disp.fillRect(ax+hw+7,arcCy+44,plaqueW,13,0);
    disp.drawRect(ax+hw+7,arcCy+44,plaqueW,13,1,0.45);
    disp.drawCenteredText(ax+hw+7+plaqueW/2,arcCy+47,String(floorNo),1,1,0.7);
  }
  /* collect visible steps, back to front */
  for(n=Math.floor(h)-4;n<=Math.floor(h)+9;n++){
    j=n-h;p=proj(j);if(p.d<-0.12||p.y<46||p.y>234||j<-2.6||j>7.6)continue;
    steps.push({n:n,j:j,x:p.x,y:p.y,d:p.d,sc:p.sc,
      w:41*p.sc*(0.55+0.45*Math.max(0,p.d))});
  }
  steps.sort(function(m,q){return m.d-q.d;});
  /* solid stringer beam under the flight, fading with depth */
  for(i=0;i<steps.length-1;i++){s=steps[i];var s2=steps[i+1];
    if(s2.n===s.n+1)
      disp.drawLimb(s.x-6,s.y+14,s2.x-6,s2.y+14,15,1,
        Math.max(0.06,0.30-Math.abs(s.j)*0.04));
  }
  /* balusters: pointed posts on the RIGHT ENDING EDGE of each
     step -- the back corner of the tread, behind the hero's lane,
     never mid-tread. Drawn BEFORE the step blocks so each post
     base is occluded by its own tread and the body rises from
     behind the step's right end. Capital + finial sit on that
     same back-edge line, and the rail joins the post tops along
     it at waist height (~20px over the tread). NO gap at the
     hero: his own post is drawn complete and the rail runs
     continuously post to post behind him -- the hero, drawn
     later, occludes the middle with his body/coat, and the rail
     segments on both sides stay on the one diagonal so the eye
     completes it. (The old hero gap skipped his post and cut
     two rail segments, which read as a snapped handle.) */
  for(i=0;i<steps.length;i++){s=steps[i];if(s.j>5.2||stepGone(s.n))continue;
    var psx=Math.round(s.x-s.w*0.58),psw=Math.round(s.w);
    var px=psx+psw-3,                                   /* right ending edge */
        ptop=Math.round(s.y-24*s.sc),sy=Math.round(s.y);
    /* shaft runs 6px INTO the step block; the block is drawn over
       it next, so the base is occluded and the post emerges from
       behind the tread's right end corner */
    disp.fillRect(px-3,ptop+5,7,sy-ptop+1,1,0.42);      /* shaft */
    disp.fillRect(px-3,ptop+5,2,sy-ptop+1,1,Math.max(0.35,1-Math.abs(s.j)*0.14)); /* lit edge */
    disp.fillCircle(px,ptop+2,2,1,0.85);               /* finial ball */
    disp.fillRect(px-4,ptop+6,9,2,1,0.8);               /* capital */
    tops[s.n]={j:s.j,d:s.d,x:px,y:ptop+4};
  }
  var ns=Object.keys(tops).map(Number).sort(function(m,q){return m-q;});
  for(i=0;i<ns.length-1;i++){
    var A=tops[ns[i]],B=tops[ns[i+1]];
    /* continuous rail, including the segments behind the hero:
       drawn before him, so his silhouette covers the middle and
       both visible ends align on the same back-edge diagonal */
    if(ns[i+1]===ns[i]+1&&A.d>-0.05&&B.d>-0.05){
      disp.drawThickLine(A.x,A.y+4,B.x,B.y+4,0,3);      /* rail shadow */
      disp.drawThickLine(A.x,A.y,B.x,B.y,1,5,Math.max(0.4,1-Math.abs(A.j)*0.12)); /* chunky rail */
    }
  }
  /* steps: chunky stone blocks, dithered mass, white tread,
     lit riser edge, black underside. Bright near the torch,
     dissolving into the dark above and below. */
  for(i=0;i<steps.length;i++){s=steps[i];
    if(stepGone(s.n))continue;                 /* collapsed: gap in the flight */
    var sx=Math.round(s.x-s.w*0.58),sw=Math.round(s.w),syy=Math.round(s.y);
    var cs=crumbleStepForN(s.n);
    if(cs&&cs.stepped&&!cs.collapsed&&Math.abs(s.j)<0.45)
      syy+=(Math.floor(nowMs/60)%2?1:0)*Math.min(2,1+cs.t*2); /* shaking */
    var toneS=Math.max(0.03,0.30-Math.abs(s.j-0.6)*0.055)*(0.45+0.55*Math.max(0,s.d));
    disp.ditherFillRect(sx,syy,sw,STEP_H+2,toneS);
    disp.fillRect(sx,syy+STEP_H-1,sw,3,0);              /* underside shadow */
    disp.ditherFillRect(sx,syy+3,6,STEP_H-3,Math.min(0.55,toneS+0.22)); /* lit riser face */
    disp.fillRect(sx,syy,sw,3,1,Math.max(0.35,1-Math.abs(s.j)*0.13)); /* tread */
    if(s.j>-0.65&&s.j<=0.35)disp.fillRect(heroX-9,syy,22,2,0); /* body shadow */
    disp.fillRect(sx,syy,3,STEP_H,1,Math.max(0.3,1-Math.abs(s.j)*0.15)); /* riser edge */
    disp.fillRect(sx+sw-2,syy+3,2,STEP_H-3,0,0.8);      /* far edge shade */
    for(var sp=0;sp<3;sp++){                            /* sparse stone pits */
      var hx2=sx+3+((s.n*37+sp*13)%Math.max(4,sw-6));
      var hy2=syy+5+((s.n*17+sp*7)%(STEP_H-6));
      disp.setPixel(hx2,hy2,0);
    }
  }
  /* barrel shadows + landing chevrons on the treads, behind the
     bunny; the barrels themselves ALL draw after him (front
     layer below), in his lane, so a barrel always occludes
     him as it crosses -- never the other way round */
  for(i=0;i<barrels.length;i++)drawBarrelShadow(barrels[i]);
  /* behind-bunny traps: spear/hint, spikes, Grim Reaper,
     landed brick shards/rubble (base pass) */
  if(lab.active){syncLabCtx();drawTrapBase();
    if(trapBehindHero(lab.type))drawTrapBody();}
  else if(state!=='title')drawRunTrapLayer(false);
  /* HERO — approved v6 bitmap upper body + IK lower body.
     Sprite is 59x64; planted foot (sprite x~40) sits on the hero
     tread, flame at heroX-32. Bob/lean move the whole sprite,
     the ear+flame band (rows 0..19) lags a pixel behind the
     torso while stepping, frames cycle with gait phase (flame
     flicker when idle). Legs/shorts/coat-tail below row 45 are
     drawn per frame: stance foot locked to its tread, swing
     foot lifts with bent knee — a walk, not a sticker. */
  var cyc=2*Math.PI*h;
  var falling=state==='falling';
  var fallK=falling?Math.min(1,fallT/0.85):0;
  var bobY=falling?0:Math.round(-2*(0.5-0.5*Math.cos(cyc))*walkW
             +(state==='title'?Math.sin(nowMs/700)*0.6:0));
  var leanX=falling?Math.round(3*fallK)
                   :Math.round((-1+1*Math.sin(cyc-0.6))*walkW);
  var earLag=falling?-2:Math.round(1.6*Math.sin(cyc-1.2)*walkW);
  var sprX=heroX-38+leanX;
  var sprY=FEET_Y-63+bobY+Math.round(6*duckSm)+heroFallY; /* duck / fall drop */
  var hipY=sprY+45,hip={x:sprX+33,y:hipY},farHip={x:sprX+37,y:hipY-1};
  var feet=[footPose(0),footPose(1)];
  if(falling){
    /* legs kick in the air, splayed, toes pointed down */
    var kick=fallT*26;
    feet=[{x:heroX-15+Math.sin(kick)*6,
           y:FEET_Y+heroFallY-7+Math.cos(kick)*6,
           groundY:FEET_Y+heroFallY,lift:12,toe:1,stance:false},
          {x:heroX+3+Math.sin(kick+Math.PI)*6,
           y:FEET_Y+heroFallY-13+Math.cos(kick+Math.PI)*6,
           groundY:FEET_Y+heroFallY,lift:12,toe:1,stance:false}];
  }else if(heroFallY)feet.forEach(function(f){
    f.y+=heroFallY;f.groundY+=heroFallY;});
  if(!falling)feet.forEach(function(f){   /* no ground, no shadow */
    disp.fillEllipse(Math.round(f.x-2),Math.round(f.groundY+3),
      f.lift>3?5:7,2,0,f.lift>3?0.45:1);
  });
  /* Detached torch (fall only): torn from his hand at collapse,
     tossed up-left, tumbling, falling slower than the bunny so
     the separation keeps growing as both drop. */
  var torchPos=null;
  if(falling){
    var tdx=-6*fallK-30*fallK*fallK;
    var tdy=-14*Math.sin(Math.min(1,fallT/0.35)*Math.PI*0.5)-heroFallY*0.38;
    torchPos={x:sprX+10+tdx,y:sprY+26+tdy,angle:fallT*9.5,
      sep:Math.hypot(tdx,tdy)};
    fallTorchInfo=torchPos;
  }else fallTorchInfo=null;
  /* torch glow: breathing with the flame flicker, or on the
     detached torch while falling */
  if(torchPos)disp.ditherGradientCircle(Math.round(torchPos.x),
    Math.round(torchPos.y-12),20,0.16);
  else disp.ditherGradientCircle(sprX+6,sprY+11,
    Math.round(23+FLAME_FLICKER[flameBeat()][0]*3),0.16);
  /* IK legs first (bitmap coat/shorts will overlap the hips) */
  var farKnee=drawLeg(farHip,feet[1],false);
  var nearKnee=drawLeg(hip,feet[0],true);
  /* shorts: black mass over the hips, white hem over each thigh */
  [[farHip,farKnee],[hip,nearKnee]].forEach(function(pr){
    var mx=pr[0].x+(pr[1].x-pr[0].x)*0.36,my=pr[0].y+(pr[1].y-pr[0].y)*0.36;
    /* hem sized to the slimmer thigh it wraps, same design */
    disp.drawTaperedLimb(pr[0].x,pr[0].y-1,mx,my,9.7,8.7,1);
    disp.drawTaperedLimb(pr[0].x,pr[0].y-1,mx,my,7.5,6.5,0);
    disp.drawLine(mx-4,my+3,mx+4,my-3,1);
  });
  disp.fillTriangle(sprX+26,hipY-4,sprX+44,hipY-4,sprX+41,hipY+6,0);
  disp.fillTriangle(sprX+26,hipY-4,sprX+41,hipY+6,sprX+29,hipY+6,0);
  disp.drawLine(sprX+26,hipY-4,sprX+29,hipY+6,1,0.85);
  disp.drawLine(sprX+29,hipY+6,sprX+41,hipY+6,1,0.85);
  /* cape + flame are procedural (drawCape/drawFlame after the
     bitmap): their bitmap regions are masked out in the ANIM
     variants, so only they move -- face/torso/ears/shades and
     the torch handle stay the approved pixels. */
  /* approved bitmap: 1px black halo (dilated mask) separates coat
     and shades from the wall, then the sprite itself. Kept to
     1px so it outlines the silhouette without erasing chunks of
     the rail running behind him -- the rail ends meet his body,
     not a black moat around it. Ear band drawn with lag offset;
     torso band steady. */
  var frameI=walkW>0.3?Math.abs(Math.floor(h*2))%4
                       :Math.floor(nowMs/240)%4;
  var hs=falling?ANIM_FALL_SPRITES[frameI]:ANIM_HERO_SPRITES[frameI];
  /* a barrel brushing the ears bends the ear band right/down for
     a beat -- the graze is felt, not fatal */
  var earBend=(nowMs-earBendT<240)?1:0;
  var earX=sprX+earLag+Math.round(2*duckSm)+3*earBend
           +(falling?Math.round(2*fallK):0),
      earY=sprY+Math.round(2*duckSm)+2*earBend
           -(falling?Math.round(7*fallK):0); /* ears stream upward */
  [[-1,0],[1,0],[0,-1],[0,1],[-1,-1],[1,-1],[-1,1],[1,1]
  ].forEach(function(o){
    disp.drawBitmap(earX+o[0],earY+o[1],hs.mask,hs.w,20,0,hs.mask);
    disp.drawBitmapRegion(sprX+o[0],sprY+20+o[1],hs.mask,hs.w,hs.h,20,44,0,hs.mask);
  });
  disp.drawBitmapRegion(earX,earY,hs.bmp,hs.w,hs.h,0,20,1,hs.mask);
  disp.drawBitmapRegion(sprX,sprY+20,hs.bmp,hs.w,hs.h,20,44,1,hs.mask);
  drawCape(sprX,sprY,falling,fallK,cyc);
  if(!falling)drawFlame(sprX+6,sprY+21);
  if(falling){
    /* No erase pass: FALL_HERO_SPRITES already has the torch +
       holding arm cut out of its mask, so the wall shows through
       and both arms are free to flail. (The old black fillRect
       erase was the rectangular glitch beside the falling bunny.) */
    /* PANIC FLAIL: both arms windmill rapidly in opposite phase,
       hands open and visible -- pure reflex, grabbing at air. */
    var flailA=fallT*22;
    [[sprX+25,sprY+35,flailA,1],[sprX+34,sprY+33,flailA+Math.PI,0.85]
    ].forEach(function(arm){
      var shx=arm[0],shy=arm[1],a=arm[2],tone=arm[3];
      var hx4=shx+Math.cos(a)*19-5,hy4=shy+Math.sin(a)*17-9;
      var ex4=(shx+hx4)/2-Math.sin(a)*5,ey4=(shy+hy4)/2+Math.cos(a)*5;
      disp.drawTaperedLimb(shx,shy,ex4,ey4,8,6.5,0);
      disp.drawTaperedLimb(ex4,ey4,hx4,hy4,6.5,5,0);
      disp.drawTaperedLimb(shx,shy,ex4,ey4,5.4,4.2,1,tone);
      disp.drawTaperedLimb(ex4,ey4,hx4,hy4,4.2,3.4,1,tone);
      disp.fillCircle(Math.round(hx4),Math.round(hy4),4,0);   /* hand */
      disp.fillCircle(Math.round(hx4),Math.round(hy4),2.8,1,tone);
      for(var fi2=-1;fi2<=1;fi2++)                             /* fingers */
        disp.drawLine(Math.round(hx4),Math.round(hy4),
          Math.round(hx4+Math.cos(a+fi2*0.55)*6),
          Math.round(hy4+Math.sin(a+fi2*0.55)*6),1,tone);
    });
    /* DETACHED TORCH: handle + cup + flame as one tumbling object,
       flame trailing/flickering, sparks shedding upward. */
    if(torchPos){
      var ta=torchPos.angle,ux2=Math.cos(ta),uy2=Math.sin(ta);
      var cupX=torchPos.x+ux2*4,cupY=torchPos.y+uy2*4;
      var endX=torchPos.x-ux2*13,endY=torchPos.y-uy2*13;
      disp.drawTaperedLimb(endX,endY,cupX,cupY,6.5,5,0);       /* handle */
      disp.drawTaperedLimb(endX,endY,cupX,cupY,3.6,2.8,1);
      disp.fillCircle(Math.round(cupX),Math.round(cupY),4.5,0);/* cup */
      disp.fillCircle(Math.round(cupX),Math.round(cupY),3.2,1);
      var flick2=1+0.25*Math.sin(nowMs/55);
      var flX=cupX+ux2*16*flick2,flY=cupY+uy2*16*flick2-6;    /* flame tip */
      disp.drawTaperedLimb(cupX,cupY,flX,flY,11,1.2,0);
      disp.drawTaperedLimb(cupX,cupY,flX,flY,7.5,0.8,1);
      disp.drawTaperedLimb(cupX,cupY,cupX+(flX-cupX)*0.62,
        cupY+(flY-cupY)*0.62,3.4,1,0);                         /* inner almond */
      disp.drawTaperedLimb(cupX,cupY,cupX+(flX-cupX)*0.34,
        cupY+(flY-cupY)*0.34,1.7,0.8,1);                       /* bright core */
      for(var spi=0;spi<5;spi++)                               /* sparks */
        disp.setPixel(Math.round(flX+((spi*7)%9)-4),
                      Math.round(flY-spi*6-fallK*10),1);
    }
    /* speed lines stream past as he accelerates into the dark */
    [[sprX-10,18],[sprX+64,26],[sprX+56,44],[sprX-4,52]].forEach(function(sl2){
      var sll=14+22*fallK,sly=sprY+sl2[1]-((nowMs/6)%18);
      disp.drawLine(sl2[0],Math.round(sly),sl2[0],
                    Math.round(sly+sll),1,0.65);
    });
  }
  /* front-of-bunny layer: every barrel, then falling bricks
     (and crumbling chunks, unchanged) */
  for(i=0;i<barrels.length;i++)drawBarrel(barrels[i]);
  if(lab.active){syncLabCtx();
    if(!trapBehindHero(lab.type))drawTrapBody();}
  else if(state!=='title')drawRunTrapLayer(true);
  if(lab.active&&lab.mode==='auto'&&lab.t<0.25&&state==='play')
    disp.fillRect(0,0,240,240,0,(1-lab.t/0.25)*0.65); /* loop fade-in */
  /* dust particles */
  particles.forEach(function(q){disp.setPixel(Math.round(q.x),Math.round(q.y),1);});
  /* near-miss + floor banner */
  if(state!=='title'&&nowMs-nearMissT<900){
    disp.fillRect(heroX-52,FEET_Y-108,64,13,0);
    disp.drawCenteredText(heroX-20,FEET_Y-105,'CLOSE!',1,1);
    disp.drawLine(heroX-46,FEET_Y-92,heroX-30,FEET_Y-92,1,0.7);
    disp.drawLine(heroX-50,FEET_Y-88,heroX-34,FEET_Y-88,1,0.5);
  }
  if(state!=='title'&&!lab.active&&nowMs-floorBannerT<1700&&lastFloor>0){
    var fb2='FLOOR '+(lastFloor+1),fw=disp.textWidth(fb2,1)+26;
    var fx=Math.round(120-fw/2);
    disp.fillRect(fx,34,fw,16,1);
    disp.fillTriangle(fx,34,fx,50,fx+6,42,0);
    disp.fillTriangle(fx+fw,34,fx+fw,50,fx+fw-6,42,0);
    disp.drawCenteredText(120,38,fb2,0,1);
  }
  /* HUD: small shield, score ribbon with paw dots */
  if(state!=='title'){
    disp.fillRect(11,10,12,10,1);
    disp.fillTriangle(11,20,22,20,16,27,1);
    disp.fillRect(15,13,3,7,0);disp.fillRect(13,15,7,3,0);
    var label=lab.active?'LAB':String(Math.floor(height)),tw=disp.textWidth(label,1);
    var rx=228-tw-26;
    disp.fillRect(rx,9,tw+26,15,1);
    disp.fillTriangle(rx,9,rx,24,rx+6,16,0);
    disp.drawText(rx+9,13,label,0,1);
    var pawX=rx+tw+16;                                   /* footprint */
    disp.fillEllipse(pawX,18,3,4,0);
    disp.fillCircle(pawX-4,12,1,0);disp.fillCircle(pawX,11,1,0);
    disp.fillCircle(pawX+4,12,1,0);
  }
  if(lab.active&&state!=='title'){
    var labLabel='LAB: '+(lab.type==='crumble'?'CRUMBLE':trapDef().name)+
      ' - '+labPhaseName().split(' ')[0];
    var lw=disp.textWidth(labLabel,1)+16;
    disp.fillRect(Math.round(120-lw/2),30,lw,14,0);
    disp.drawRect(Math.round(120-lw/2),30,lw,14,1,labDanger()?1:0.45);
    disp.drawCenteredText(120,34,labLabel,1,1);
  }
  if(state==='dead'&&!deathFb){
    /* THE FREEZE: this render is the exact contact frame -- barrel
       overlapping the bunny, hero mid-pose, HUD and all. Capture it
       byte-for-byte, then invert it to the white screen. Every
       later dead render restores these bytes and inverts again,
       so nothing in the scene can move, settle or roll past. */
    deathFb=new Uint8Array(disp.fb);
    if(fallDeath&&nowMs-deadT<150)disp.clear(1); /* white flash */
    else disp.invert();
  }
  lastDrawCalls=disp.drawCalls;lastPlotted=disp.pixelsPlotted;
  lastRenderMs=performance.now()-t0;
}

/* ---- input: circling drives the tower directly ---- */
function applyCircle(da){
  if(state==='intro'){skipIntro();return;}
  if(state==='falling')return;   /* no steering the fall */
  if(state==='title'){titleAccum+=Math.abs(da);
    if(titleAccum>0.3){state='play';setStatus('Climbing…');}return;}
  if(state==='dead'){
    if(nowMs-deadT>500){retryAccum+=Math.abs(da);
      if(retryAccum>1.1)reset();}
    return;}
  if(lab.active&&lab.mode==='auto')return;   /* pad grab switches to manual */
  var dh=da*0.68*(lab.active&&lab.slow?0.5:1); /* one full circle ≈ 4.3 steps */
  if(dh>0.35)dh=0.35;if(dh<-0.35)dh=-0.35;
  h=Math.max(0,h+dh);
}
function circleInput(el,knob,isPad){
  var lastA=null,activeId=null;
  /* CENTRE BUTTON (pad only): a tap that starts within the
     centre ring and barely moves is a centre click, distinct
     from circling -- dragging out of the centre cancels it
     and becomes an ordinary circle. It only acts on game
     over (back to title); during play/title it never resets
     anything. */
  var centreTap=false,downV=null,skipGesture=false;
  function rel(e){var r=el.getBoundingClientRect();
    return{x:e.clientX-r.left-r.width/2,y:e.clientY-r.top-r.height/2};}
  function cancelCentre(){
    centreTap=false;
    if(isPad)el.classList.remove('centrePressed');
  }
  el.addEventListener('pointerdown',function(e){
    activeId=e.pointerId;
    try{el.setPointerCapture(e.pointerId);}catch(err){}
    var v=rel(e);
    downV=v;
    centreTap=!!isPad&&Math.hypot(v.x,v.y)<=28;
    if(centreTap)el.classList.add('centrePressed');
    lastA=Math.hypot(v.x,v.y)<16?null:Math.atan2(v.y,v.x);
    skipGesture=false;
    if(state==='intro'){skipGesture=true;skipIntro();}
    else if(state==='title'&&!lab.active&&!centreTap){
      state='play';setStatus('Climbing…');}
    else if(state==='dead'&&nowMs-deadT>700&&!centreTap)reset();
    else if(lab.active&&lab.mode==='auto'&&state==='play')setLabMode('manual');
    e.preventDefault();
  });
  el.addEventListener('pointermove',function(e){
    if(e.pointerId!==activeId)return;
    var v=rel(e),dist=Math.hypot(v.x,v.y);
    if(skipGesture){ /* the gesture that skipped cannot also start */
      if(knob&&dist>=16){var ka=Math.atan2(v.y,v.x),kr2=Math.min(dist,58);
        knob.style.transform='translate('+(Math.cos(ka)*kr2)+'px,'+
          (Math.sin(ka)*kr2)+'px)';}
      e.preventDefault();return;
    }
    if(centreTap&&downV&&
       (Math.hypot(v.x-downV.x,v.y-downV.y)>12||dist>34))
      cancelCentre();                    /* it is a circle, not a click */
    if(dist<16){lastA=null;return;}
    var a=Math.atan2(v.y,v.x);
    if(knob){var kr=Math.min(dist,58);
      knob.style.transform='translate('+(Math.cos(a)*kr)+'px,'+(Math.sin(a)*kr)+'px)';}
    if(lastA!==null){
      var da=a-lastA;
      while(da>Math.PI)da-=2*Math.PI;
      while(da<-Math.PI)da+=2*Math.PI;
      if(Math.abs(da)<1.2)applyCircle(da);
    }
    lastA=a;e.preventDefault();
  });
  function end(e,isUp){
    if(e.pointerId!==activeId)return;
    var wasCentre=centreTap,wasSkip=skipGesture;
    activeId=null;lastA=null;downV=null;skipGesture=false;
    cancelCentre();
    if(knob)knob.style.transform='';
    /* centre click on game over -> title screen. The 500ms
       guard matches retry, so the tap that was already
       landing as you died cannot skip the death tablet.
       Centre click on the title -> replay the intro. A tap
       that merely skipped the intro does neither. */
    if(isUp&&wasCentre&&!wasSkip&&state==='dead'&&nowMs-deadT>500)goToTitle();
    else if(isUp&&wasCentre&&!wasSkip&&state==='title'&&!lab.active)
      replayIntro();
  }
  el.addEventListener('pointerup',function(e){end(e,true);});
  el.addEventListener('pointercancel',function(e){end(e,false);});
}
circleInput(document.getElementById('pad'),document.getElementById('knob'),true);
circleInput(cv,null,false);

var introSkipKeys={}; /* held key that skipped cannot also start */
addEventListener('keydown',function(e){
  keys[e.key]=true;
  if(state==='intro'){
    introSkipKeys[e.key]=true;skipIntro();
    if(['ArrowRight','ArrowLeft','ArrowUp','ArrowDown',' '].indexOf(e.key)>=0)
      e.preventDefault();
    return;
  }
  if(introSkipKeys[e.key])return; /* key-repeat of the skipping key */
  if(lab.active&&lab.mode==='auto'&&state==='play'&&
     ['ArrowRight','ArrowLeft','ArrowUp','ArrowDown'].indexOf(e.key)>=0)
    setLabMode('manual');
  if(state==='title'&&!lab.active&&(e.key==='Escape'||e.key==='i'||e.key==='I')){
    replayIntro(); /* keyboard twin of the centre-tap replay */
  }else if(state==='title'&&!lab.active&&['ArrowRight','ArrowLeft','ArrowUp','ArrowDown',' ','Enter'].indexOf(e.key)>=0){
    state='play';setStatus('Climbing…');
  }else if((e.key===' '||e.key==='Enter')&&state==='dead'&&nowMs-deadT>500){
    reset();
  }else if(e.key==='Escape'&&state==='dead'&&nowMs-deadT>500){
    goToTitle();   /* keyboard twin of the pad centre button */
  }
  if(['ArrowRight','ArrowLeft','ArrowUp','ArrowDown',' '].indexOf(e.key)>=0)e.preventDefault();
});
addEventListener('keyup',function(e){
  keys[e.key]=false;delete introSkipKeys[e.key];
});

/* Press-and-hold ASCEND / DESCEND under the screen. Pointer capture
   keeps the hold (and its release) on the button even if the thumb
   slides off it; a small stack means the most recent press wins and
   releasing it falls back to the other button if still held. Same
   start / retry / take-manual-control behaviour as the pad. */
var heldMoveDirs=[];
function holdButton(id,dir){
  var el=document.getElementById(id),activePointer=null;
  function release(e){
    if(activePointer===null||e.pointerId!==activePointer)return;
    activePointer=null;
    heldMoveDirs=heldMoveDirs.filter(function(d){return d!==dir;});
    holdDir=heldMoveDirs.length?heldMoveDirs[heldMoveDirs.length-1]:0;
    el.classList.remove('held');
  }
  el.addEventListener('pointerdown',function(e){
    e.preventDefault();
    if(activePointer!==null)return;
    activePointer=e.pointerId;
    try{el.setPointerCapture(e.pointerId);}catch(err){}
    if(state==='intro'){skipIntro();return;} /* skip only, no hold */
    if(state==='title'&&!lab.active){state='play';setStatus('Climbing…');}
    else if(state==='dead'&&nowMs-deadT>500)reset();
    else if(lab.active&&lab.mode==='auto'&&state==='play')setLabMode('manual');
    heldMoveDirs=heldMoveDirs.filter(function(d){return d!==dir;});
    heldMoveDirs.push(dir);
    holdDir=dir;
    el.classList.add('held');
  });
  ['pointerup','pointercancel','lostpointercapture'].forEach(function(ev){
    el.addEventListener(ev,release);
  });
  el.addEventListener('contextmenu',function(e){e.preventDefault();});
}
holdButton('ascendBtn',1);holdButton('descendBtn',-1);
/* Any other tap skips the intro too; button/summary clicks
   during it are swallowed (skip only, the button does not act).
   Pad/canvas/move-button gestures are handled above and have
   already skipped by the time this bubble listener runs. */
document.addEventListener('pointerdown',function(e){
  if(state!=='intro')return;
  if(e.target.closest&&e.target.closest('button,summary'))return;
  skipIntro();
});
document.addEventListener('click',function(e){
  var btn=e.target.closest&&e.target.closest('button,summary');
  if(!btn)return;
  if(state==='intro'||(e.detail===0&&performance.now()-introSkipAt<350)){
    if(state==='intro')skipIntro();
    e.preventDefault();e.stopPropagation();
  }
},true);
addEventListener('blur',function(){
  heldMoveDirs=[];holdDir=0;
  document.querySelectorAll('.moveBtn.held').forEach(function(b){
    b.classList.remove('held');});
});
document.getElementById('restartBtn').addEventListener('click',reset);

/* ---- trap lab controls ---- */
document.getElementById('labBtn').addEventListener('click',function(){
  if(lab.active)exitLab();else enterLab();
});
document.querySelectorAll('.trapBtn').forEach(function(b){
  b.addEventListener('click',function(){selectTrap(b.getAttribute('data-trap'));});
});
document.getElementById('labAutoBtn').addEventListener('click',function(){
  lab.mode='auto';resetLabDemo();
});
document.getElementById('labManualBtn').addEventListener('click',function(){
  lab.mode='manual';resetLabDemo();
});
document.getElementById('labSlowBtn').addEventListener('click',function(){
  lab.slow=!lab.slow;updateLabPanel();updateLabPhaseLine();
  setStatus('Slow-mo '+(lab.slow?'on — trap and bunny at 0.35×.':'off — full speed.'));
});
document.getElementById('labTriggerBtn').addEventListener('click',triggerLab);
document.getElementById('labReplayBtn').addEventListener('click',
  function(){resetLabDemo(true);}); /* explicit Replay: fresh wall */
document.getElementById('labExitBtn').addEventListener('click',exitLab);

/* ---- emulator controls ---- */
var userScale=false;
function fitScale(){return Math.max(1,Math.floor((innerWidth-64)/240));}
function fitWidth(){return Math.max(240,Math.min(480,innerWidth-56));}
function setScale(s){
  presenter.scale=s;
  cv.style.width=(240*s)+'px';cv.style.height=(240*s)+'px';
  var grid=document.getElementById('grid');
  grid.style.backgroundSize=s+'px '+s+'px';
  document.querySelectorAll('.scaleBtn').forEach(function(b){
    var bs=+b.getAttribute('data-scale');
    b.setAttribute('aria-pressed',bs===s?'true':'false');
    b.disabled=bs>fitScale();
    b.title=bs>fitScale()?'Does not fit this screen width':'';
  });
}
document.querySelectorAll('.scaleBtn').forEach(function(b){
  b.addEventListener('click',function(){userScale=true;setScale(+b.getAttribute('data-scale'));});
});
document.querySelectorAll('.spiBtn').forEach(function(b){
  b.addEventListener('click',function(){
    presenter.spiMHz=+b.getAttribute('data-mhz');
    document.querySelectorAll('.spiBtn').forEach(function(o){
      o.setAttribute('aria-pressed',o===b?'true':'false');});
    updateStats();
  });
});
document.getElementById('gridBtn').addEventListener('click',function(){
  var on=this.getAttribute('aria-pressed')!=='true';
  this.setAttribute('aria-pressed',on?'true':'false');
  document.getElementById('grid').style.display=on?'block':'none';
});
document.getElementById('tearBtn').addEventListener('click',function(){
  presenter.tearing=!presenter.tearing;
  this.setAttribute('aria-pressed',presenter.tearing?'true':'false');
  if(!presenter.tearing){presenter.transfer=null;presenter.displayed.set(disp.fb);presenter.blit();}
});
function setFit(){ /* default: display fills the phone width */
  var w=fitWidth();presenter.scale=w/240;
  cv.style.width=w+'px';cv.style.height=w+'px';
  var grid=document.getElementById('grid');
  grid.style.backgroundSize=(w/240)+'px '+(w/240)+'px';
  document.querySelectorAll('.scaleBtn').forEach(function(b){
    b.setAttribute('aria-pressed','false');
    b.disabled=+b.getAttribute('data-scale')>fitScale();
  });
}
addEventListener('resize',function(){
  if(!userScale)setFit();
  else if(presenter.scale>fitScale()){userScale=false;setFit();}
  else setScale(presenter.scale);
});
setFit();

function fmt(n){return n.toLocaleString('en-US');}
function updateStats(){
  var white=disp.whitePixels();
  document.getElementById('stWhite').textContent=
    fmt(white)+' ('+(white/576).toFixed(1)+'%)';
  document.getElementById('stCalls').textContent=fmt(lastDrawCalls);
  document.getElementById('stPlotted').textContent=fmt(lastPlotted);
  document.getElementById('stRender').textContent=lastRenderMs.toFixed(2)+' ms';
  document.getElementById('stFull').textContent=
    '115,200 B · '+presenter.spiMs(115200).toFixed(1)+' ms';
  document.getElementById('stDirty').textContent=presenter.dirtyRows+' / 240';
  var dirtyBytes=presenter.dirtyRows*480;
  document.getElementById('stDirtySpi').textContent=
    fmt(dirtyBytes)+' B · '+presenter.spiMs(dirtyBytes).toFixed(1)+' ms';
  document.getElementById('stPacked').textContent=
    '7,200 B · '+presenter.spiMs(7200).toFixed(2)+' ms';
}

/* ---- firmware loop: fixed 30 fps update + render + present ---- */
var last=performance.now(),accum=0,statT=0;
var FRAME_MS=1000/30;
function step(){
  var dt=1/30;
  if(frozen){render();presenter.present(disp.fb,nowMs);return;}
  if(state==='intro'){render();presenter.present(disp.fb,nowMs);return;}
  if(state==='dead'){render();presenter.present(disp.fb,nowMs);return;}
  if(state==='falling'){
    /* ~0.9s of falling: a beat of hang, then gravity takes him
       past the stairs and out of the torchlight. Then the flash. */
    var fdt=dt*(lab.active&&lab.slow?0.45:1);
    fallT+=fdt;lab.collapseAge+=fdt;
    lab.crumbleSteps.forEach(function(s){if(s.collapsed)s.age+=fdt;});
    runTraps.forEach(function(ctx){ctx.crumbleSteps.forEach(
      function(s){if(s.collapsed)s.age+=fdt;});});
    heroFallY=fallT<0.07?fallT*30:2+190*Math.pow(fallT-0.07,2);
    if(Math.random()<0.7)particles.push({
      x:heroFootX()+(Math.random()-0.5)*30,y:FEET_Y+heroFallY-40,
      vx:(Math.random()-0.5)*8,vy:-30-Math.random()*30,life:0.4});
    for(var fqi=particles.length-1;fqi>=0;fqi--){var fq=particles[fqi];
      fq.life-=fdt;fq.x+=fq.vx*fdt;fq.y+=fq.vy*fdt;
      if(fq.life<=0)particles.splice(fqi,1);}
    if(fallT>=0.88){
      state='dead';deadT=nowMs;retryAccum=0;deathFb=null;
      setStatus(lab.active?'Dead by a lethal fall. Circle or tap to retry this trap.'
        :'Dead by a lethal fall at '+Math.floor(height)+'m. Circle or tap to retry.');
    }
    render();presenter.present(disp.fb,nowMs);return;
  }
  var dir=holdDir+((keys['ArrowLeft']||keys['ArrowUp'])?1:0)
                 -((keys['ArrowRight']||keys['ArrowDown'])?1:0);
  /* hFrom is where the hero stood at the end of last tick. Circling
     input moves h between ticks (applyCircle), so the barrel sweep
     below interpolates hFrom -> h: a fast descend that jumps clean
     over a barrel in one tick still passes through it on the way. */
  var hFrom=prevH,bestFrom=best;
  if(state==='play'&&dir!==0)
    h=Math.max(0,h+dir*2.3*dt*(lab.active&&lab.slow?0.45:1));
  if(state==='play'&&lab.active)labPreStep(dt);
  var dhFrame=h-prevH;prevH=h;lastDh=dhFrame;
  velSm+=(dhFrame*30-velSm)*(dhFrame===0?0.45:0.22);
  var wTarget=(state==='play'&&Math.abs(velSm)>0.14)?1:0;
  walkW+=Math.max(-dt*4.5,Math.min(dt*4.5,wTarget-walkW));
  height=lab.active?0:h*0.6;if(!lab.active&&height>best)best=height;
  /* footfall dust + floor milestones */
  if(state==='play'){
    var stepI=Math.floor(h);
    if(stepI!==lastStepI){lastStepI=stepI;
      if(walkW>0.4)for(var pi=0;pi<5;pi++)
        particles.push({x:heroFootX(),y:FEET_Y+1,vx:(Math.random()-0.3)*14,
          vy:-Math.random()*10-2,life:0.45});
    }
    var fl2=Math.floor(h/17);
    if(!lab.active&&fl2>lastFloor){lastFloor=fl2;floorBannerT=nowMs;
      setStatus('Floor '+(fl2+1)+' — the tower darkens.');}
  }
  for(var qi=particles.length-1;qi>=0;qi--){var q=particles[qi];
    q.life-=dt;q.x+=q.vx*dt;q.y+=q.vy*dt;q.vy+=26*dt;
    if(q.life<=0)particles.splice(qi,1);}
  if(state==='play'&&lab.active){
    duckSm=Math.max(0,duckSm-dt*3);
    labPostStep(dt,hFrom);
  }else if(state==='play'){
    spawnT-=dt;
    var blocked=barrels.some(function(b){return b.pos-h>4.8;});
    if(spawnT<=0&&barrels.length<3&&!blocked&&!barrelSpawnBlocked()){
      var rollT=Math.random(),type='normal';
      if(height>14&&rollT<0.25)type='fast';
      else if(height>22&&rollT>0.80)type='heavy';
      barrels.push({pos:h+7.6,roll:Math.random()*2*Math.PI,type:type,prevR:7.6});
      if(height>30&&barrels.length<3&&!anyTrapEngaged()&&Math.random()<0.30)
        /* double barrel, staggered phase: reposition between arcs */
        barrels.push({pos:h+11.2,roll:Math.random()*2*Math.PI,prevR:11.2,
          type:Math.random()<0.3?'fast':'normal'});
      spawnT=Math.max(2.0,4.4-height*0.035)+Math.random()*0.9;
    }else if(spawnT<=0)spawnT=0.4;
    var baseSpeed=1.12+Math.min(0.75,height*0.009);
    var danger=false,duckTarget=0;
    /* SWEPT COLLISION -- front touch is death, rear is a bump.
       Hero (hFrom -> h, including circling input between ticks)
       and every barrel (posFrom -> posTo) move together in
       substeps of at most 0.02 steps of relative travel, testing
       pure body overlap at each. Descending fast into a barrel
       below, descending away from one landing on you, being
       caught from behind/above while descending slowly, climbing
       into it, standing still -- all pass through the same test.
       On contact, h and the barrels stay at the contact instant,
       so render() freezes that exact frame and inverts it. */
    var hTo=h,maxRel=0;
    barrels.forEach(function(b){
      var speed=baseSpeed*(b.type==='fast'?1.38:(b.type==='heavy'?0.78:1));
      b._speed=speed;b._posFrom=b.pos;b._rollFrom=b.roll;
      b._posTo=b.pos-speed*dt;         /* absolute: hero motion never
                                          touches the bounce phase */
      b.prevR=b._posFrom-hFrom;
      maxRel=Math.max(maxRel,
        Math.abs((b._posTo-hTo)-(b._posFrom-hFrom)));
    });
    var subSteps=Math.max(1,Math.min(900,Math.ceil(maxRel/0.02)));
    var hitBarrel=null;
    for(var si=0;si<=subSteps&&!hitBarrel;si++){
      var f=si/subSteps;
      h=hFrom+(hTo-hFrom)*f;
      for(var bi=0;bi<barrels.length;bi++){
        var bb=barrels[bi];
        bb.pos=bb._posFrom+(bb._posTo-bb._posFrom)*f;
        /* Rolling, not sliding: roll angle = horizontal travel /
           barrel radius. One step of travel is R*STEP_A px across
           the screen; radius ~16px, so a normal 2-step hop turns
           ~0.42 of a revolution. The angle only ever accumulates
           with distance travelled -- in the air it keeps turning
           at the same rate (angular momentum), and landing never
           snaps the phase. Direction: pos falls, screen x grows,
           seams travel down the front face, bolts turn clockwise. */
        bb.roll=bb._rollFrom+bb._speed*dt*f*(R*STEP_A)/16;
        var bg2=barrelGeom(bb);
        if(barrelTouchesHero(bg2)){
          if(bb._rearPass){/* rear-first encounter: passes through */}
          else if(frontLethal(bg2.r)){hitBarrel=bb;break;}
          else{bb._rearPass=true;bb._rearBump=true;}
        }
      }
    }
    if(hitBarrel){
      height=h*0.6;best=Math.max(bestFrom,height);prevH=h;
      die(hitBarrel.type==='fast'?'A FAST BARREL':
          hitBarrel.type==='heavy'?'A HEAVY BARREL':'A ROLLING BARREL');
    }else{
      h=hTo;prevH=h;
      for(var i=barrels.length-1;i>=0;i--){
        var b=barrels[i];
        var g=barrelGeom(b);
        if(g.r<-3.2||g.r>9.5){barrels.splice(i,1);continue;}
        if(b._rearBump){b._rearBump=false;nearMissT=nowMs;earBendT=nowMs;
          setStatus('It bumps your coat from behind \u2014 no harm. Front hits are the deadly ones.');}
        if(b._rearPass&&!barrelTouchesHero(g)&&Math.abs(g.r)>1.1)
          b._rearPass=false; /* separated: next contact is fresh */
        if(g.r>0.35&&g.r<4.6)danger=true;
        /* ear graze: barrel through the ear zone, body untouched.
           Ears bend away from it, CLOSE! shows, no death. */
        if(barrelGrazesEars(g)){
          if(nowMs-earBendT>700)setStatus('It grazes your ears!');
          earBendT=nowMs;nearMissT=nowMs;
        }
        /* flinch/duck as a high barrel crosses overhead */
        var dk=Math.min(1,Math.max(0,1.15-Math.abs(g.r))*Math.min(1,g.heightPx/62));
        if(dk>duckTarget)duckTarget=dk;
        /* crossed over him alive: near-miss if it grazed his ears.
           Clearance is measured at the crossing instant, not the
           end of the tick, so fast movement cannot fake a graze. */
        if(b.prevR>0&&g.r<=0){
          var fc=b.prevR/(b.prevR-g.r);
          var gc=barrelGeom(b,b._posFrom+(b._posTo-b._posFrom)*fc,
                               hFrom+(hTo-hFrom)*fc);
          /* clearance over the HEAD (ear tips are 20px higher and
             may be clipped freely); negative = it brushed the ears */
          var clearance=(FEET_Y-43+6*duckSm)-gc.botY;
          warned=false;
          if(clearance<8){nearMissT=nowMs;
            setStatus(clearance<0?'It grazes your ears!':'Close! Over your head.');}
          else setStatus('It sails over you!');
        }
      }
    }
    if(state==='play')updateTraps(dt,hFrom);
    if(state==='play')duckSm+=(duckTarget-duckSm)*Math.min(1,dt*(duckTarget>duckSm?9:3.5));
    if(state==='play'){
      if(danger&&!warned){warned=true;setStatus('Barrel! Move under its arc!');}
      if(!danger&&warned){warned=false;setStatus('Climbing…');}
    }
  }else if(state==='title'){duckSm=Math.max(0,duckSm-dt*3);}
  render();
  presenter.present(disp.fb,nowMs);
}
function tick(now){
  nowMs=now;
  accum+=Math.min(250,now-last);last=now;
  var steps=0;
  while(accum>=FRAME_MS&&steps<4){step();accum-=FRAME_MS;steps++;}
  if(steps===4)accum=0;
  presenter.update(now);
  if(now-statT>250){statT=now;updateStats();}
  requestAnimationFrame(tick);
}
setStatus('The moon went dark… tap or circle to skip the intro.');
resetTraps();
render();presenter.present(disp.fb,performance.now());updateStats();
requestAnimationFrame(tick);

/* exposed for emulation checks / ESP32 port parity */
window.__bunnyEmu={display:disp,presenter:presenter,
  state:function(){return{state:state,h:h,height:height,best:best,duck:duckSm,
    introT:state==='intro'&&introStart!==null?
      +((nowMs-introStart)/1000).toFixed(2):null,
    barrels:barrels.map(function(b){var g=barrelGeom(b);
      return{type:b.type,pos:b.pos,r:g.r,s:g.s,heightPx:g.heightPx,roll:b.roll,
             botY:g.botY,landingR:g.landingR};}),
    white:disp.whitePixels(),deathFrozen:!!deathFb,deathCause:deathCause,
    lab:lab.active?{trap:lab.type,mode:lab.mode,slow:lab.slow,t:lab.t,
      phase:labPhaseName(),danger:labDanger(),offset:h-lab.base,
      trapR:labTrapR(),crumbleT:lab.crumbleT,collapsed:lab.collapsed,
      crumbleGroup:lab.crumbleGroup,
      crumbleSteps:lab.crumbleSteps.map(function(s){
        return{off:s.off,t:+s.t.toFixed(3),stepped:s.stepped,
               collapsed:s.collapsed};}),
      brickPatch:lab.brickPatch,brickScars:lab.brickScars.slice(),
      fallT:fallT,heroFallY:heroFallY,
      torch:fallTorchInfo?{x:Math.round(fallTorchInfo.x),y:Math.round(fallTorchInfo.y),sep:Math.round(fallTorchInfo.sep),angle:+fallTorchInfo.angle.toFixed(2)}:null}:null,
    traps:runTraps.map(function(ctx){return{type:ctx.type,step:ctx.step,
      anchor:ctx.anchor,r:+(ctx.anchor-h).toFixed(2),t:+ctx.t.toFixed(2),
      activated:ctx.activated,passed:ctx.passed,
      phase:phaseAt(ctx.def,ctx.t).name,group:ctx.crumbleGroup,
      crumbleSteps:ctx.crumbleSteps.map(function(cs){
        return{off:cs.off,t:+cs.t.toFixed(2),collapsed:cs.collapsed};})};}),
    trapLog:trapLog.slice(),
    drawCalls:lastDrawCalls,dirtyRows:presenter.dirtyRows};},
  debug:{
    freeze:function(v){frozen=!!v;},
    setH:function(v){h=v;prevH=v;state='play';deathFb=null;},
    spawnAt:function(type,rOff){barrels=[{pos:h+rOff,roll:0,type:type||'normal',prevR:rOff}];},
    clear:function(){barrels=[];},
    enterLab:function(trap,mode){enterLab();
      if(trap)selectTrap(trap);
      if(mode){lab.mode=mode;resetLabDemo();}},
    exitLab:function(){exitLab();},
    goToTitle:function(){goToTitle();},
    replayIntro:function(){replayIntro();},
    skipIntro:function(){skipIntro();},
    setIntroT:function(v){state='intro';titleStart=null;titleAccum=0;
      introStart=nowMs-v*1000;render();presenter.present(disp.fb,nowMs);},
    setLabT:function(v){lab.t=v;lab.tPrev=v;},
    setBrickPatch:function(i,scars){lab.brickPatch=i;
      lab.brickScars=scars?scars.slice():[];},
    setLabOffset:function(v){h=lab.base+v;prevH=h;},
    labCollisionAt:function(t,offset){return labCollisionAt(t,lab.base+offset);},
    setSeed:function(seed){resetTraps(seed);},
    stepOnce:function(){nowMs+=1000/30;step();}
  }};
