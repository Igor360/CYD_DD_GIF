"""Render three original clock loops using Pillow."""
from PIL import Image,ImageDraw,ImageFont
from math import sin,cos,pi
from pathlib import Path
out=Path(__file__).resolve().parents[1]/'examples'
bg='#080f24'; dark='#101c38'; steel='#476398'; aqua='#43ffe0'; snow='#e5faff'; gold='#ffb644'
def box(x,y,w,h,c,r=0):
 d.rounded_rectangle((x,y,x+w-1,y+h-1),radius=r,fill=c)
def oval(x,y,w,h,c):
 d.ellipse((x-w,y-h,x+w,y+h),fill=c)
def line(points,c,w=2):d.line(points,fill=c,width=w)
def star(x,y,s,c):
 line([(x-s,y),(x+s,y)],c,1);line([(x,y-s),(x,y+s)],c,1)
def robot(i,t):
 y=round(24+3*sin(t))
 oval(72,105,31,4,dark)
 for x,a in [(42,-1),(96,1)]:
  p=(x+a*8,y+56)
  q=(x+a*15,y+66) if a<0 else (127+round(7*sin(t*3)),y+34)
  line([(x+4,y+46),p,q],steel,7)
  oval(*p,5,5,'#92c5e6')
  oval(*q,8,8,snow)
  if a>0:
   for j in [-1,0,1]:box(q[0]+j*6-2,q[1]-13+abs(j)*3,5,11,snow,2)
   box(q[0]-11,q[1]-5,6,9,snow,2)
 for x in [60,81]:
  box(x,y+66,8,10,'#2894d6',4);box(x+2,y+68,4,6,aqua,2)
 box(48,y+39,52,32,steel,13);box(49,y+39,50,28,snow,11)
 box(58,y+50,32,10,dark,4)
 for j in range(5):box(62+j*5,y+53,3,4,aqua if j<=i//7 else steel)
 line([(73,y),(73,y-10)],steel,4);oval(73,y-11,5,5,gold if i<16 else '#ff6655')
 box(31,y+12,84,22,'#328cb6',7);box(37,y,72,46,'#83acd0',13);box(37,y,72,42,snow,13)
 box(43,y+6,60,32,dark,11)
 for x in (59,87):
  if i in (8,9):box(x-5,y+19,11,3,aqua,1)
  else:box(x-4,y+13,9,13,aqua,4);box(x-2,y+14,3,4,snow,1)
 d.arc((67,y+19,79,y+29),10,170,fill=aqua,width=2)
 for x,h in [(17,35),(137,80),(119,14)]:star(x,h,3+round(sin(t+h)),gold)
def cat(i,t):
 c='#ea8238'; p='#ffb957'; cream='#ffe2ac'; stripe='#b84828'
 oval(25,23,12,12,cream);oval(30,19,11,11,bg)
 for x,h in [(16,50),(47,15),(72,29),(136,18),(121,38)]:star(x,h,2+round(sin(t+x)),gold)
 oval(78,94,64,13,'#453485');oval(78,91,63,10,'#8872e6')
 y=68+round(2*sin(t))
 oval(91,y,42,26,c);oval(89,y-2,40,24,p)
 for x in [86,97,108]:
  d.polygon([(x,y-25),(x+7,y-24),(x+3,y-11)],stripe)
 oval(87,84,27,10,cream)
 h=round(sin(t))
 for x in [32,65]:
  s=-1 if x==32 else 1
  tip=(x+s*6,40+h)
  d.polygon([(x-10,65),tip,(x+11,62)],p)
  d.polygon([(x-6,60),(x+s*5,47+h),(x+6,58)],'#ef7972')
 oval(49,71+h,29,22,p)
 for x in [40,49,58]:d.polygon([(x-3,50+h),(x+3,50+h),(x,60+h)],stripe)
 for x in [37,61]:
  d.arc((x-6,63+h,x+6,73+h),5,175,fill=dark,width=2)
  oval(x,77+h,4,2,'#ff9266')
 oval(49,81+h,12,8,cream)
 d.polygon([(45,76+h),(53,76+h),(49,80+h)],stripe)
 for x in [46,52]:d.arc((x-3,78+h,x+3,83+h),0,180,fill=dark,width=1)
 for x in [33,62]:oval(x,91,10,5,cream)
 pts=[(119,66),(128,75),(126,85),(117,91),(102,93),(87,92),(79,88+round(3*sin(t)))]
 line(pts,c,13)
 for x,z in pts:oval(x,z,6,6,c)
 for x,z in pts[2:5]:line([(x-2,z-5),(x+1,z+5)],stripe,3)
 oval(*pts[-1],7,6,cream)
 for j in range(2):
  f=(i+16*j)%32
  if f<29:
   x=64+f;z=40-f;s=4+f//7
   line([(x,z),(x+s,z),(x,z+s),(x+s,z+s)],snow,2)
def keyboard(i,t):
 for k in range(3):box(63+k*10,113,6,2,aqua if i%3==k else steel,1)
 box(13,9,128,32,steel,7);box(15,11,124,28,dark,6)
 line([(22,19),(27,24),(22,29)],aqua,2)
 msg='HELLO WORLD!'
 n=min(12,i//2+1) if i<29 else 0
 for j,ch in enumerate(msg[:n]):d.text((34+8*j,17),ch,fill=snow,font=font)
 if i<24 or i>28:box(34+n*8,18,2,12,aqua)
 box(4,48,146,63,'#263758',7);box(4,45,146,62,steel,7)
 active=msg[i//2] if i<24 else ''
 for r,row in enumerate(['QWERTYUIOP','ASDFGHJKL','ZXCVBNM!',' ']):
  for j,ch in enumerate(row):
   w=12 if r<3 else 79
   x=(154-len(row)*14)//2+14*j+1 if r<3 else 37
   y=48+r*14;hit=ch==active;off=2 if hit and i%2==0 else 0
   box(x,y,w,13,dark,3);box(x,y+off,w,11,aqua if hit else '#bedaf5',3)
   if ch!=' ':d.text((x+3,y+off-1),ch,bg,font=small)
   else:box(x+19,y+off+6,40,1,steel)
 for x in [11,119]:box(x,90,23,11,'#fb8859',3)
 if active:
  x=32+8*n
  star(x,10,2+i%2,gold)
font=ImageFont.load_default(size=12);small=ImageFont.load_default(size=9)
for name,fn in [('robot',robot),('sleeping-cat',cat),('typing',keyboard)]:
 frames=[]
 for i in range(32):
  im=Image.new('RGB',(154,118),bg);d=ImageDraw.Draw(im);fn(i,i*pi/16);frames.append(im)
 frames[0].save(out/(name+'.gif'),save_all=True,append_images=frames[1:],duration=90,loop=0,disposal=1)
