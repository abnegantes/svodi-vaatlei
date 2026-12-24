import subprocess as sp, os
from statistics import median
f=sp.Popen([os.environ.get('FFMPEG','ffmpeg'),'-loglevel','error','-i',os.environ.get('VT_LOOP',os.path.join(os.path.dirname(__file__),'..','kromka-wind-loop.mp4')),'-vf','scale=418:235,format=gray','-f','rawvideo','-'],stdout=sp.PIPE)
frames=[]
while True:
 v=f.stdout.read(418*235)
 if not v:break
 frames.append(v)
assert f.wait()==0 and len(frames)==600
for name,x,y,w,h in [('banner',188,45,24,52),('ribbons',367,35,50,100),('coat',239,144,31,40),('sky',288,105,14,54),('all',0,0,418,235)]:
 idx=[j*418+i for j in range(y,y+h,2) for i in range(x,x+w,2)]
 diff=[sum(abs(a[k]-b[k]) for k in idx)/len(idx) for a,b in zip(frames,frames[1:]+frames[:1])]
 assert median(diff)>0 and diff[-1]<=max(diff[:-1])*1.5, name
 print(name,'median, max, wrap',median(diff),max(diff),diff[-1])
