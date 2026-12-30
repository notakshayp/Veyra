from pathlib import Path
with open('build/packed.h','w') as f:
 for p in Path('shaders').iterdir():
  if p.suffix in ('.glsl','.frag','.vert'):
   print('static const char* '+p.name.replace('.','_')+'=R"GLSL('+p.read_text()+')GLSL";',file=f)
 data=Path('assets/text.bin').read_bytes()
 # A string literal compiles far faster than a million separate integers.
 print('static unsigned char glyphData[]=',file=f)
 octal=['\\%03o'%v for v in range(256)]
 for i in range(0,len(data),4096):print('"'+''.join(octal[v] for v in data[i:i+4096])+'"',file=f)
 print(';',file=f)
