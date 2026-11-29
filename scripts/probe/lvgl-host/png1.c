/* 1bit グレースケールの PNG を書く(zlib の無圧縮ブロック。外部ライブラリなし)。scale は最近傍の拡大 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
static uint32_t crc_table[256];
static void crc_init(void){for(uint32_t n=0;n<256;n++){uint32_t c=n;for(int k=0;k<8;k++)c=c&1?0xedb88320u^(c>>1):c>>1;crc_table[n]=c;}}
static uint32_t crc(uint32_t c,const uint8_t*b,size_t n){c^=0xffffffffu;for(size_t i=0;i<n;i++)c=crc_table[(c^b[i])&0xff]^(c>>8);return c^0xffffffffu;}
static void be32(uint8_t*p,uint32_t v){p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v;}
static void chunk(FILE*f,const char*t,const uint8_t*d,uint32_t n){
  uint8_t h[8]; be32(h,n); memcpy(h+4,t,4); fwrite(h,1,8,f); if(n) fwrite(d,1,n,f);
  uint8_t*tmp=malloc(n+4); memcpy(tmp,t,4); if(n) memcpy(tmp+4,d,n);
  uint8_t e[4]; be32(e,crc(0,tmp,n+4)); free(tmp); fwrite(e,1,4,f);}
/* bits: 行ごとに (w+7)/8 バイト、MSB が左。1 = 白 */
int png1_write(const char*path,const uint8_t*bits,int w,int h,int scale){
  crc_init(); int W=w*scale,H=h*scale,stride=(W+7)/8; size_t raw_n=(size_t)H*(stride+1);
  uint8_t*raw=calloc(raw_n,1);
  for(int y=0;y<H;y++){uint8_t*row=raw+(size_t)y*(stride+1)+1;for(int x=0;x<W;x++){int sx=x/scale,sy=y/scale;int v=(bits[sy*((w+7)/8)+sx/8]>>(7-sx%8))&1;if(v)row[x/8]|=0x80>>(x%8);}}
  size_t nblk=(raw_n+65534)/65535; size_t z_n=2+raw_n+nblk*5+4; uint8_t*z=malloc(z_n),*p=z; *p++=0x78;*p++=0x01;
  uint32_t a=1,b=0; for(size_t i=0;i<raw_n;i++){a=(a+raw[i])%65521;b=(b+a)%65521;}
  for(size_t off=0;off<raw_n;off+=65535){size_t n=raw_n-off<65535?raw_n-off:65535;*p++=(off+n==raw_n);*p++=n&0xff;*p++=n>>8;*p++=~n&0xff;*p++=(~n>>8)&0xff;memcpy(p,raw+off,n);p+=n;}
  be32(p,(b<<16)|a); p+=4;
  FILE*f=fopen(path,"wb"); if(!f){free(raw);free(z);return -1;}
  static const uint8_t sig[8]={0x89,'P','N','G','\r','\n',0x1a,'\n'}; fwrite(sig,1,8,f);
  uint8_t ihdr[13]; be32(ihdr,W); be32(ihdr+4,H); ihdr[8]=1; ihdr[9]=0; ihdr[10]=0; ihdr[11]=0; ihdr[12]=0;
  chunk(f,"IHDR",ihdr,13); chunk(f,"IDAT",z,(uint32_t)(p-z)); chunk(f,"IEND",NULL,0); fclose(f); free(raw); free(z); return 0;}
