#include "PluginSelection.h"
#include <cassert>
#include <cstring>
#include <cstdio>
using namespace SCPlugin;
static void check(const SavedSelections& a,const SavedSelections& b){
 for(unsigned i=0;i<SLOT_COUNT;++i){auto& x=a.slots[i];auto& y=b.slots[i];
 assert(!strcmp(x.id,y.id)&&x.legacyPin==y.legacyPin&&x.legacyProfile==y.legacyProfile);
 assert(x.config.version==y.config.version&&x.config.length==y.config.length&&!memcmp(x.config.data,y.config.data,x.config.length));}
}
int main(){
 SavedSelections a,b;initSelections(a);bool old=false;
 uint8_t buf[COMPACT_SELECTION_MAX],copy[COMPACT_SELECTION_MAX];
 assert(sizeof a==516);
 assert(decodeSelections(reinterpret_cast<uint8_t*>(&a),sizeof a,b,old)&&old);check(a,b);
 const char* names[]={"kemo_m240","robotdyn","gp8630n"};
 const uint8_t lengths[]={1,1,10};
 for(unsigned i=0;i<3;++i){strcpy(a.slots[i].id,names[i]);a.slots[i].legacyPin=25+i;a.slots[i].legacyProfile=i;a.slots[i].config.version=1;a.slots[i].config.length=lengths[i];memset(a.slots[i].config.data,i+25,lengths[i]);}
 sealSelections(a);const size_t n=encodeSelections(a,buf,sizeof buf);
 assert(n==67);assert(decodeSelections(buf,n,b,old)&&!old);check(a,b);
 assert(!encodeSelections(a,buf,n-1));
 for(size_t i=0;i<n;++i){memcpy(copy,buf,n);copy[i]^=1;assert(!decodeSelections(copy,n,b,old));}
 for(size_t i=0;i<n;++i)assert(!decodeSelections(buf,i,b,old));
 // The codec preserves an absent plugin's ID and config without a registry lookup.
 // Replacing a selection never serializes the former payload or unused bytes.
 SavedSelections switched=a;
 strcpy(switched.slots[2].id,"future_driver");
 switched.slots[2].config.version=9;switched.slots[2].config.length=1;
 switched.slots[2].config.data[0]=0x42;
 memset(switched.slots[2].config.data+1,0xa5,127);
 sealSelections(switched);
 const size_t replaced=encodeSelections(switched,copy,sizeof copy);
 assert(replaced==10+3*7+9+8+13+1+1+1);
 assert(decodeSelections(copy,replaced,b,old)&&!old);check(switched,b);
 for(unsigned j=1;j<CONFIG_BYTES;++j)assert(b.slots[2].config.data[j]==0);
 assert(!strcmp(b.slots[2].id,"future_driver"));
 puts("PASS missing plugin ID and declared bytes preserved; replaced slot has no unused payload or per-ID history");
 for(unsigned i=0;i<3;++i){memset(a.slots[i].id,'a'+i,32);a.slots[i].id[32]=0;a.slots[i].config.length=128;for(unsigned j=0;j<128;++j)a.slots[i].config.data[j]=i+j;}
 sealSelections(a);const size_t max=encodeSelections(a,buf,sizeof buf);
 assert(max==COMPACT_SELECTION_MAX);assert(decodeSelections(buf,max,b,old));check(a,b);
 a.checksum^=1;assert(!encodeSelections(a,buf,sizeof buf));assert(!decodeSelections(reinterpret_cast<uint8_t*>(&a),sizeof a,b,old));
 puts("PASS old 516-byte format, compact 67-byte mixed plugin data, full 128-byte capacity, truncation, corruption and invalid legacy");
}
