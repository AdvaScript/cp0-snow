from PIL import Image,ImageDraw,ImageFont
import math,subprocess
chars=''.join(chr(i) for i in range(32,127))+'АБВГҐДЕЄЖЗИІЇЙКЛМНОПРСТУФХЦЧШЩЬЮЯабвгґдеєжзиіїйклмнопрстуфхцчшщьюя'
with open('font.h' ,'w') as out:
 print("static const unsigned short codes[]={"+",".join(str(ord(c)) for c in chars)+"};",file=out)
 for name,size in [('small',12),('bold',15)]:
  font=ImageFont.truetype(subprocess.check_output(['fc-match','-f','%{file}','DejaVu Sans:bold']).decode(),size)
  print('static const unsigned char '+name+'[][321]={',file=out)
  for ch in chars:
   im=Image.new('L',(16,20))
   ImageDraw.Draw(im).text((0,0),ch,255,font=font)
   print('{'+str(round(font.getlength(ch)))+','+','.join(map(str,im.tobytes()))+'},',file=out)
  print('};',file=out)
im=Image.new('RGBA',(256,256))
d=ImageDraw.Draw(im)
d.rounded_rectangle((4,4,251,251),58,'#102842',outline='#4fbfff',width=9)
for i in range(6):
 a=i*math.pi/3
 def p(x,y):return (128+x*math.sin(a)+y*math.cos(a),128-x*math.cos(a)+y*math.sin(a))
 d.line([p(0,0),p(96,0)],'#ecfbff',13)
 d.line([p(84,-27),p(56,0),p(84,27)],'#80e5ff',12)
 d.line([p(39,0),p(19.5,34)],'#ecfbff',11)
im.save("store-icon.png")
im.resize((64,64),Image.Resampling.LANCZOS).save('snow.png')
