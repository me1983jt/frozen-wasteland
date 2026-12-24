from PIL import Image
import zipfile,io,sys
from pathlib import Path
z=zipfile.ZipFile(sys.argv[1]); out=Path(__file__).resolve().parents[1]/'engine/src/maine/original-floor.h'
with out.open('w') as f:
 f.write('#pragma once\n#include <cstddef>\n#include <string_view>\nnamespace maine::original_floor {\n')
 names=['grass_snow_002','grass_snow_047','dirt_mud_gravel_014','dirt_mud_gravel_040','snow_ice_010']
 for i,n in enumerate(names):
  im=Image.open(io.BytesIO(z.read('tiles/'+n+'.png'))).convert('RGBA'); assert im.size==(80,36)
  f.write('inline constexpr unsigned char tile%d[] = {\n'%i)
  for y in range(36): f.write(','.join(str(v) for x in range(80) for v in im.getpixel((x,y)))+',\n')
  f.write('};\n')
 f.write('''inline const unsigned char* select(std::string_view n) {
 if(n=="grass01.frm") return tile0;
 if(n=="grass02.frm") return tile1;
 if(n=="brn1000.frm") return tile2;
 if(n=="brn1001.frm") return tile3;
 if(n=="capb000.frm") return tile4;
 return nullptr;
}
inline bool apply(std::string_view n,unsigned char* p,std::size_t size,int w,int h,const unsigned char* pal,const unsigned char* mapped) {
 auto src=select(n); if(!src||!p||!pal||!mapped||w!=80||h!=36||size!=2880) return false;
 // Require exact original coverage: never change geometry or leave partial replacements.
 for(std::size_t i=0;i<size;++i) if((p[i]!=0)!=(src[4*i+3]!=0)) return false;
 bool valid=false; for(int j=1;j<229;++j) if(mapped[j]) valid=true; if(!valid) return false;
 for(std::size_t i=0;i<size;++i) { if(!p[i]) continue; int best=0,dist=1000000;
 for(int j=1;j<229;++j) { if(!mapped[j]) continue; int d=0; for(int c=0;c<3;++c) {int a=int(src[4*i+c])-int(pal[3*j+c])*4; d+=a*a;} if(d<dist){dist=d;best=j;} } p[i]=static_cast<unsigned char>(best); }
 return true;
}
}
''')
