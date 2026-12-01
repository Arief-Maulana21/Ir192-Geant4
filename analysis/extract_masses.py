import re,sys,math
names=['Tongue','OralCavity','Mandible','SpinalCord','SalivaryLeft','SalivaryRight','CTV']
values={}
for line in open(sys.argv[1]):
 m=re.search(r'\b('+'|'.join(names)+r') mass_g=([0-9.eE+-]+)',line)
 if m:
  name=m[1]; val=float(m[2]); assert math.isfinite(val) and val>0
  values[name]=val
if set(values)!=set(names): raise SystemExit('Missing mass rows: '+str(set(names)-set(values)))
with open(sys.argv[2],'w') as f:
 for name in names: f.write(f'{name},{values[name]:.12g}\n')
