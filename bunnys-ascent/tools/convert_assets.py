from PIL import Image
import math,os
base='/home/hatch/workspace/projects/foolserrand'
out=base+'/firmware/bunnys-ascent/src/assets.h'
def pack(im): # im L 255=white
 w,h=im.size; stride=(w+7)//8; data=bytearray(stride*h)
 for y in range(h):
  for x in range(w):
   if im.getpixel((x,y))>127: data[y*stride+x//8]|=0x80>>(x&7)
 return bytes(data),stride
def emit(f,name,im,mask=None):
 w,h=im.size; d,s=pack(im)
 f.write(f'static const uint8_t {name}Bits[] PROGMEM = {{'+','.join(str(b) for b in d)+'};\n')
 if mask is not None:
  md,ms=pack(mask); f.write(f'static const uint8_t {name}Mask[] PROGMEM = {{'+','.join(str(b) for b in md)+'};\n')
  f.write(f'static const Bitmap {name} = {{{w},{h},{s},{name}Bits,{name}Mask}};\n')
 else: f.write(f'static const Bitmap {name} = {{{w},{h},{s},{name}Bits,nullptr}};\n')
# title
im=Image.open('/home/hatch/workspace/user/media_library/image/image-b846fca3.png').convert('L').resize((240,240),Image.LANCZOS)
t=Image.new('L',(240,240),0)
for y in range(240):
 for x in range(240):
  dark=im.getpixel((x,y))<150
  # erase crescent arc: band around centre (82,82), upper-left quadrant-ish, avoiding clouds/letters (letters start y~72 x>25; arc x<20 or y<38 mostly)
  d=math.hypot(x-82,y-82)
  if dark and ((x<28 and y<128) or (y<34 and x<128) or (x<72 and y<64)):
   dark=False
  t.putpixel((x,y),255 if dark else 0)
t.save('/tmp/title_preview.png')
# hero
heroes=[]
for i in range(4):
 im=Image.open(f'{base}/foolserrand-handoff/art/sprites6/raw_frame{i}.png').convert('L')
 # pad/crop to 62x64 aligning right? keep 62 width center
 canvas=Image.new('L',(62,64),0); canvas.paste(im,((62-im.width)//2,0)); im=canvas
 # flood bg black from border
 seen=set(); stack=[(x,0) for x in range(62)]+[(x,63) for x in range(62)]+[(0,y) for y in range(64)]+[(61,y) for y in range(64)]
 while stack:
  x,y=stack.pop()
  if (x,y) in seen or not(0<=x<62 and 0<=y<64) or im.getpixel((x,y))>127: continue
  seen.add((x,y)); stack += [(x+1,y),(x-1,y),(x,y+1),(x,y-1)]
 mask=Image.new('L',(62,64),255)
 for x,y in seen: mask.putpixel((x,y),0)
 heroes.append((im,mask))
barrels=[]
for i in range(4):
 im=Image.open(f'{base}/foolserrand-handoff/art/sprites8/barrel_3q{i}.png').convert('RGBA')
 bits=Image.new('L',im.size,0); mask=Image.new('L',im.size,0)
 for y in range(im.height):
  for x in range(im.width):
   r,g,b,a=im.getpixel((x,y))
   if a>127: mask.putpixel((x,y),255); bits.putpixel((x,y),255 if r>127 else 0)
 barrels.append((bits,mask))
with open(out,'w') as f:
 f.write('#pragma once\n#include <Arduino.h>\nnamespace ba_art {\nstruct Bitmap{int16_t w,h,stride; const uint8_t* bits; const uint8_t* mask;};\n')
 emit(f,'title',t)
 for i,(im,m) in enumerate(heroes): emit(f,f'hero{i}',im,m)
 f.write('static const Bitmap* heroFrames[4]={&hero0,&hero1,&hero2,&hero3};\n')
 for i,(im,m) in enumerate(barrels): emit(f,f'barrel{i}',im,m)
 f.write('static const Bitmap* barrelFrames[4]={&barrel0,&barrel1,&barrel2,&barrel3};\n}\n')
print(out,os.path.getsize(out))
