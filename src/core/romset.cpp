// Loads the Revolution X set from the player's own .zip or folder and checks every CRC.
#include "xunit.hpp"
#include "lang.hpp"
#include "miniz.h"
#include <filesystem>
#include <fstream>
namespace fs=std::filesystem;
namespace { struct Def{const char*chip;uint32_t size,crc;}; const Def defs[]={
 {"u51",0x80000,0x2c996003},{"u52",0x80000,0xf1d4d6fb},{"u53",0x80000,0x59ca7084},{"u54",0x80000,0x4f577dd9},
 {"u120",0x80000,0x523af1f0},{"u121",0x80000,0x78201d93},{"u122",0x80000,0x2cf36144},{"u123",0x80000,0x6912e1fb},
 {"u110",0x80000,0xe3f7f0af},{"u111",0x80000,0x49fe1a69},{"u112",0x80000,0x7e3ba175},{"u113",0x80000,0xc0817583},
 {"u101",0x80000,0x5a08272a},{"u102",0x80000,0x11d567d2},{"u103",0x80000,0xd338e63b},{"u104",0x80000,0xf7b701ee},
 {"u91",0x80000,0x52a63713},{"u92",0x80000,0xfae3621b},{"u93",0x80000,0x7065cf95},{"u94",0x80000,0x600d5b98},
 {"u81",0x80000,0x729eacb1},{"u82",0x80000,0x19acb904},{"u83",0x80000,0x0e223456},{"u84",0x80000,0xd3de0192},
 {"u71",0x80000,0x2b29fddb},{"u72",0x80000,0x2680281b},{"u73",0x80000,0x420bde4d},{"u74",0x80000,0x26627410},
 {"u63",0x80000,0x3066e3f3},{"u64",0x80000,0xc33f5309},{"u65",0x80000,0x6eee3e71},{"u66",0x80000,0xb43d6fff},
 {"u2",0x80000,0xd2ed9f5e},{"u3",0x80000,0xaf8f253b},{"u4",0x80000,0x3ccce59c},{"u5",0x80000,0xa0438006},{"u6",0x80000,0xb7b34f60},{"u7",0x80000,0x6795fd88},{"u8",0x80000,0x793a7eb5},{"u9",0x80000,0x14ddbea1},
 {"u444",0x2000,0x7df57330}}; constexpr int N=int(std::size(defs)); }
RomSet load_romset(const std::string& path,std::string& err){
	std::vector<uint8_t> f[N]; RomSet r; auto take=[&](std::vector<uint8_t>&& d){const uint32_t c=uint32_t(mz_crc32(0,d.data(),d.size()));for(int i=0;i<N;i++)if(defs[i].crc==c&&defs[i].size==d.size()){f[i]=std::move(d);return;}};
	const fs::path p=fs::u8path(path); std::error_code ec;
	if(fs::is_directory(p,ec)){ for(auto&e:fs::directory_iterator(p,ec)) if(e.is_regular_file()&&e.file_size()<=0x80000){std::ifstream s(e.path(),std::ios::binary);take({std::istreambuf_iterator<char>(s),{}});} }
	else { std::ifstream s(p,std::ios::binary); if(!s){err=rx::tr("ROM file not found: ","ROM-bestand niet gevonden: ")+path;return r;} std::vector<uint8_t> z{std::istreambuf_iterator<char>(s),{}};
		mz_zip_archive a{}; if(!mz_zip_reader_init_mem(&a,z.data(),z.size(),0)){err=rx::tr("Not a valid zip file: ","Geen geldig zip-bestand: ")+path;return r;}
		for(unsigned i=0;i<mz_zip_reader_get_num_files(&a);i++){mz_zip_archive_file_stat st;if(!mz_zip_reader_file_stat(&a,i,&st)||st.m_uncomp_size>0x80000)continue;std::vector<uint8_t> d(size_t(st.m_uncomp_size));if(mz_zip_reader_extract_to_mem(&a,i,d.data(),d.size(),0))take(std::move(d));} mz_zip_reader_end(&a); }
	for(int i=0;i<N;i++)if(f[i].empty())err+=(err.empty()?rx::tr("Missing or different ROM chips (revx, revision 2.0 needed): ","Ontbrekende of afwijkende ROM-chips (revx, revisie 2.0 nodig): "):std::string(", "))+defs[i].chip;
	if(!err.empty())return r;
	auto quad=[&](std::vector<uint8_t>& d,size_t at,int k){for(size_t i=0;i<0x80000;i++)for(int j=0;j<4;j++)d[at+i*4+size_t(j)]=f[k+j][i];};
	r.main.resize(0x200000);quad(r.main,0,0); r.gfx.resize(0x1000000);for(int b=0;b<7;b++)quad(r.gfx,size_t(b)*0x200000,4+b*4);quad(r.gfx,0xe00000,0);   // the program is also visible to the blitter
	r.sound.assign(0x800000,0xff);for(int b=0;b<8;b++)std::copy(f[32+b].begin(),f[32+b].end(),r.sound.begin()+b*0x100000);r.pic=std::move(f[40]);return r;
}