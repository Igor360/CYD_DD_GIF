"""Generate three opaque dashboard loops at native resolution."""
from math import sin,cos,pi
from pathlib import Path
from PIL import Image, ImageDraw
out=Path(__file__).resolve().parents[1]/'examples/light'
out.mkdir(exist_ok=True)
ink='#182c50'
red='#f04c38'
teal='#00867e'
snow='#c6eafa'
gold='#ffbc20'
for name in ['winter-cabin','sunny-cloud','celebration']:
    frames=[]
    for f in range(24):
        t=2*pi*f/24
        im=Image.new('RGB',(154,118),'white')
        d=ImageDraw.Draw(im)
        def disk(x,y,r,c):
            d.ellipse((x-r,y-r,x+r,y+r),fill=c)
        def star(x,y,r,c):
            d.polygon([(x+sin(j*pi/4)*r*(.35 if j%2 else 1),y+cos(j*pi/4)*r*(.35 if j%2 else 1)) for j in range(8)],fill=c)
        if name=='winter-cabin':
            disk(102,39,24,gold)
            d.ellipse((9,83,145,106),fill=snow)
            for x,y in [(30,90),(122,92),(17,94)]:
                d.rectangle((x-2,y-22,x+2,y),fill=ink)
                for k in (0,12,24):
                    d.polygon([(x-13,y-6-k),(x,y-31-k),(x+13,y-6-k)],fill=teal)
            d.rectangle((51,59,103,94),fill=red)
            d.rectangle((88,35,95,53),fill=ink)
            d.polygon([(41,62),(77,30),(113,62)],fill=ink)
            d.line([(42,59),(77,28),(112,59)],fill='white',width=5)
            d.rectangle((70,74,83,94),fill=ink)
            for x in (56,88):
                d.rectangle((x,70,x+10,81),fill=gold)
                d.line((x+5,70,x+5,81),fill=red)
            for i in range(4):
                a=(f+i*6)%24
                disk(91+int(4*sin(a/4)),32-a,2+a//6,snow)
            for i in range(24):
                disk(7+(i*47+int(3*sin(t+i)))%140,6+(i*37+4*f)%96,1,'white' if i%2 else '#76bbdb')
        elif name=='sunny-cloud':
            for i in range(12):
                a=i*pi/6+t/12
                d.line([(73+r*cos(a),49+r*sin(a)) for r in (31,39)],fill=gold,width=4)
            disk(73,49,26,gold)
            x=84+int(13*sin(t))
            for dx,y,r in [(-27,77,15),(-9,68,24),(15,72,20),(31,80,12)]:
                disk(x+dx,y,r,snow)
            d.rectangle((x-27,75,x+31,92),fill=snow)
            for dx in (-11,11):
                if f==12:d.line((x+dx-3,72,x+dx+3,72),fill=ink,width=2)
                else:disk(x+dx,72,2,ink)
                disk(x+dx*1.6,78,3,'#ff9484')
            d.arc((x-5,72,x+5,81),0,180,fill=ink,width=2)
        else:
            for x,y,offset,c in [(37,42,0,red),(111,39,9,teal),(75,27,16,gold)]:
                age=(f+offset)%24
                for j in range(10):
                    a=j*pi/5
                    star(x+age*1.25*cos(a),y+age*sin(a)+age**2/50,4-age//7,c)
            d.rounded_rectangle((53,75,101,107),4,fill=teal)
            d.rectangle((73,75,81,107),fill=gold)
            y=68-int(5*(1+sin(t)))
            for dx in (-8,8):d.ellipse((68+dx,y-11,86+dx,y+1),outline=red,width=4)
            d.rectangle((49,y,105,y+10),fill=red)
            d.rectangle((73,y,81,y+10),fill=gold)
        frames.append(im)
    frames[0].save(out/(name+'.gif'),save_all=True,append_images=frames[1:],duration=100,loop=0,disposal=1)
