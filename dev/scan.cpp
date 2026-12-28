// scan <roms> <cmos> <frames> <every> <out prefix> <margin> [players] [first] [stage hook]: plays by itself, compares the
// display list with the real picture and writes wide pictures.
#include "play.hpp"
#include "SpriteStore.hpp"
#include <string>
static void Bmp(const std::vector<uint16_t>&c,const Frame&f,int w,int h,const std::string&n){ const int rb=(w*3+3)&~3; std::vector<uint8_t> o(size_t(54+rb*h)); auto p4=[&](int a,uint32_t v){memcpy(&o[size_t(a)],&v,4);}; o[0]='B';o[1]='M';p4(2,uint32_t(o.size()));p4(10,54);p4(14,40);p4(18,uint32_t(w));p4(22,uint32_t(h));o[26]=1;o[28]=24;
	for(int y=0;y<h;y++)for(int x=0;x<w;x++){const uint16_t v=f.pal[c[size_t(y*w+x)]];uint8_t*q=&o[size_t(54+(h-1-y)*rb+x*3)];q[0]=uint8_t((v&31)*255/31);q[1]=uint8_t((v>>5&31)*255/31);q[2]=uint8_t((v>>10&31)*255/31);} if(FILE*s=fopen(n.c_str(),"wb")){fwrite(o.data(),1,o.size(),s);fclose(s);} }
int main(int c,char**v){ Player p(v[1],v[2]); auto&m=*p.m; const int N=atoi(v[3]),every=atoi(v[4]),mg=atoi(v[6]); if(c>7)p.players=atoi(v[7]); const int first=c>8?atoi(v[8]):0; rx::SpriteStore st(m.gfx);
	p.start(); m.wide_margin=mg; m.on_vblank=[&](XUnit&x){ const uint32_t a=0x2001c860; const int w0=int16_t(x.peek16(a)),w2=int16_t(x.peek16(a+32)); if(w0==0&&w2==399){x.poke16(a,uint16_t(-mg));x.poke16(a+32,uint16_t(399+mg));} };
	uint64_t bad=0,tot=0; int badframes=0; for(int i=1;i<=N;i++){ p.step(); const auto&f=m.frame; auto w=rx::Compose(f,st,0); int n=0; for(int y=0;y<f.height;y++)for(int x=0;x<f.width;x++)n+=w[size_t(y*f.width+x)]!=f.pix[size_t(y*Frame::MaxW+x)]; bad+=uint64_t(n);tot+=uint64_t(f.width*f.height); if(n){badframes++;if(badframes<6||n>4000&&badframes<30)printf("frame %d: %d pixels differ, blits %zu\n",i,n,f.blits.size());}
		if(i>=first&&i%every==0){ char b[32];snprintf(b,32,"_%05d.bmp",i); Bmp(rx::Compose(f,st,mg),f,f.width+2*mg,f.height,v[5]+std::string(b)); } }
	printf("%d frames, %d with differences, %.5f%% of pixels\n",N,badframes,100.0*double(bad)/double(tot)); }