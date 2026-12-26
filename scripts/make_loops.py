"""Rebuild the four original pixel animations with Pillow."""
from PIL import Image,ImageDraw
from math import sin,cos,pi
from pathlib import Path
from random import Random
out=Path(__file__).resolve().parents[1]/'examples'
def dot(x,y,r,c):
 x,y=round(x),round(y)
 d.ellipse((x-r,y-r,x+r,y+r),fill=c)
def stars(t):
 rng=Random(29)
 for i in range(34):
  x,y=rng.randrange(154),rng.randrange(72)
  d.point((x,y),fill='#ffffff' if sin(i+t)>.5 else '#4070aa')
def peak(x,y,w):
 d.polygon([(x-w,118),(x,y),(x+w,118)],'#254476')
 d.polygon([(x,y),(x+w,118),(x+7,118)],'#152348')
 d.polygon([(x-w//4,y+(118-y)//4),(x,y),(x+w//4,y+(118-y)//4),(x+3,y+8),(x-3,y+12)],'#a5e9ff')
def sky(t):
 stars(t)
 dot(121,23,12,'#ffe29a');dot(126,19,11,'#08112b')
 for j in range(2):
  q=(t/(2*pi)+j*.5)%1
  x=int(183-232*q); y=int(6+q*63)+j*16
  for k in range(16):
   d.line((x+k*2,y-k*.55,x+k*2+2,y-(k+1)*.55),['#fff2bb','#ff9952','#b34471','#542860'][k//4],2)
  dot(x,y,2,'white')
 for p in [(19,63,51),(111,54,64),(66,73,53),(146,78,45)]:peak(*p)
 for x in range(0,166,9):
  h=9+int(10*(1+sin(x)))
  d.polygon([(x-9,118),(x,118-h),(x+9,118)],'#09132d')
def jelly(t):
 rng=Random(4)
 for i in range(17):
  x=rng.randrange(154);y=(rng.randrange(118)-t*118/(2*pi))%118
  d.ellipse((x,y,x+2,y+2),outline='#215890')
 x=77+6*sin(t);y=47+8*cos(t);r=29+4*sin(t)
 for k in range(-3,4):
  d.line([(x+k*7+sin(i*.15+t*2+k)*i*.14,y+i) for i in range(44-abs(k)*4)],'#ff86d5' if k%2 else '#9062ee',2)
 d.pieslice((x-r,y-27,x+r,y+27),180,360,fill='#a450ed',outline='#ffb2e9',width=2)
 for i in range(-3,4):dot(x+i*(r-4)/3,y,5,'#ec83ee')
 dot(x-11,y-16,4,'#ffdfff')
 for i in [-1,1]:dot(x+i*9,y-6,2,'#111838')
def sea(t):
 for i,c in enumerate(['#38236b','#73306d','#ba4570','#ff7853','#ffb64a']):
  d.rectangle((0,i*15,153,75),fill=c)
 dot(78,52,24,'#ffeb90')
 for y in range(54,76,5):d.line((50,y,105,y),'#ff9552',2)
 d.rectangle((0,73,153,117),fill='#20235b')
 for i in range(13):
  y=74+3*i
  x=78+7*sin(i+t*2)
  d.line((x-19+i,y,x+19-i,y),'#ff9a56' if i%2 else '#ffe599',2)
  for a in [18,120]:
   x=a+11*sin(i+t)
   d.line((x,y,x+15,y),'#4953ac')
 x=39+9*sin(t);y=83+2*cos(t*2)
 d.polygon([(x-15,y),(x+16,y),(x+10,y+6),(x-9,y+6)],'#090e27')
 d.line((x,y,x,y-30),'#101127',2)
 d.polygon([(x-2,y-29),(x-2,y-3),(x-15,y-3)],'#fff1c5')
 d.polygon([(x+2,y-23),(x+2,y-3),(x+13,y-3)],'#ffd17e')
def pulse(t):
 for i in range(23):
  x=10+6*i; h=4+int(33*(.5+.5*sin(i*.51+t*2))*(.7+.3*cos(i*.77-t*3)))
  for a in range(0,h,5):
   for s in [-1,1]:
    y=58+s*(a+2)
    d.rectangle((x,y,x+3,y+2),['#16eed0','#41bffc','#985aff','#ff5fca'][min(3,a//10)])
for name,fn in [('meteors',sky),('jellyfish',jelly),('sunset',sea),('pulse',pulse)]:
 frames=[]
 for i in range(32):
  im=Image.new('RGB',(154,118),'#08112b')
  d=ImageDraw.Draw(im)
  fn(2*pi*i/32)
  frames.append(im)
 frames[0].save(out/(name+'.gif'),save_all=True,append_images=frames[1:],duration=90,loop=0,disposal=1)
