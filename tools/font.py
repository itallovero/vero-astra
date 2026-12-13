from PIL import Image,ImageDraw,ImageFont
import itertools
im=Image.new('L',(768,560))
font=ImageFont.truetype('tools/OpenSans-Bold.ttf',34,layout_engine=ImageFont.Layout.BASIC)
d=ImageDraw.Draw(im)
width=[]
for i in range(224):
 c=chr(i+32)
 d.text((i%16*48+3,i//16*40+31),c,255,font=font,anchor='ls')
 width.append(round(font.getlength(c)))
with open('src/atlas.inc','w') as f:
 print('const int advances[]={'+','.join(map(str,width))+'};',file=f)
 print('const unsigned char glyphs[]={',file=f)
 for k,it in itertools.groupby(im.tobytes()):
  n=len(list(it))
  while n>0:
   print(min(n,255),k,sep=',',end=',',file=f)
   n-=255
 print('};',file=f)
