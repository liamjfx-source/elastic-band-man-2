import math
def layout(w,h):
 s=max(.78,min(1,min(w/960,h/630)));small=w<730;cols=2 if small else 5; bw=(68 if small else 73)*s;bh=64*s;gap=5*s
 buttons=[(12+i%cols*(bw+gap),12+i//cols*(bh+gap),bw,bh) for i in range(5)]
 base=buttons[-1][1]+bh+7*s;pw=min(370*s,max(145,w-170) if small else w-24)
 guide=(12,base,pw,68*s);panel=(12,base,pw,min(300*s,max(110,h-base-60)))
 return buttons,guide,panel
for w,h in [(1440,900),(1920,1080),(1280,720),(960,540),(844,390),(390,844),(320,568),(412,915)]:
 b,g,p=layout(w,h)
 for i,(x,y,z,t) in enumerate(b+[g,p]):
  assert x>=0 and y>=0 and x+z<=w and y+t<=h,(w,h,i)
 for i,(x,y,z,t) in enumerate(b):
  for j,(a,c,d,e) in enumerate(b):
   if i<j:assert x+z<=a or a+d<=x or y+t<=c or c+e<=y
 assert all(q[1]+q[3]<=p[1] for q in b)
 print(w,h,'5 targets + guide + dropdown fit')
print('8 responsive layout cases passed')
