// SPDX-License-Identifier: GPL-3.0-only
/* Ordinary synthetic type-14 tests. Actual read functions are generated from
 * compress.c by the test target; non-target codecs and file storage are stubs. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "apfs/lzbitmap_decode.h"
#define CHUNK 65536
#define DECMPFS_MAGIC 0x636d7066u
#define DECMPFS_EA_NAME "decmpfs"
#define RESOURCEFORK_EA_NAME "resource"
#define DECMPFS_TYPE_ZLIB_XATTR 3
#define DECMPFS_TYPE_ZLIB_RSRC 4
#define DECMPFS_TYPE_LZVN_XATTR 7
#define DECMPFS_TYPE_LZVN_RSRC 8
#define DECMPFS_TYPE_PLAIN_XATTR 9
#define DECMPFS_TYPE_PLAIN_RSRC 10
#define DECMPFS_TYPE_LZFSE_XATTR 11
#define DECMPFS_TYPE_LZFSE_RSRC 12
#define DECMPFS_TYPE_LZBITMAP_RSRC 14
#define APFS_OK 0
#define APFS_ECORRUPT -1
#define APFS_ENOENT -2
#define APFS_EUNSUPP -3
#define APFS_ERANGE -4
#define XATTR_DATA_STREAM 1
#define APFS_ERR(...) ((void)0)
typedef struct { uint8_t hdr[16]; uint8_t *fork; size_t fork_len; int embedded; } apfs_vol_t;
typedef struct { uint64_t ino; } apfs_inode_t;
typedef struct { uint8_t data[48]; } j_xattr_dstream_t;
static void *apfs_malloc(size_t n){void *p=malloc(n);assert(p);return p;}
static uint32_t apfs_get32(const uint8_t *a){return (uint32_t)a[0]|((uint32_t)a[1]<<8)|((uint32_t)a[2]<<16)|((uint32_t)a[3]<<24);}
static uint64_t apfs_get64(const uint8_t *a){return apfs_get32(a)|((uint64_t)apfs_get32(a+4)<<32);}
static void put24(uint8_t*p,uint32_t n){p[0]=n;p[1]=n>>8;p[2]=n>>16;}
static void put32(uint8_t*p,uint32_t n){put24(p,n);p[3]=n>>24;}
static void put64(uint8_t*p,uint64_t n){put32(p,(uint32_t)n);put32(p+4,n>>32);}
static int apfs_xattr_get(apfs_vol_t*v,uint64_t ino,const char*name,uint8_t**out,size_t*n){
 (void)ino;if(strcmp(name,DECMPFS_EA_NAME))return APFS_ENOENT;*n=16;*out=apfs_malloc(16);memcpy(*out,v->hdr,16);return 0;}
static int apfs_xattr_raw(apfs_vol_t*v,uint64_t ino,const char*name,uint16_t*flags,uint8_t**out,uint16_t*n){
 (void)ino;if(strcmp(name,RESOURCEFORK_EA_NAME))return APFS_ENOENT;
 if(v->embedded){assert(v->fork_len<=UINT16_MAX);*flags=0;*n=(uint16_t)v->fork_len;*out=apfs_malloc(*n);memcpy(*out,v->fork,*n);}
 else {*flags=XATTR_DATA_STREAM;*n=48;*out=calloc(1,*n);assert(*out);put64(*out,1);put64(*out+8,v->fork_len);}
 return 0;}
static int apfs_dstream_read(apfs_vol_t*v,uint64_t id,uint64_t size,uint64_t off,void*buf,size_t len){
 if(id!=1||size!=v->fork_len||off>size||len>size-off)return APFS_ECORRUPT;
 memcpy(buf,v->fork+off,len);return 0;}
/* Non-target codecs are deliberately not part of this synthetic test. */
static size_t zlib_decode(uint8_t*d,size_t n,const uint8_t*s,size_t z){(void)d;(void)n;(void)s;(void)z;return 0;}
static size_t lzvn_decode_mem(uint8_t*d,size_t n,const uint8_t*s,size_t z){return zlib_decode(d,n,s,z);}
static size_t lzfse_decode_mem(uint8_t*d,size_t n,const uint8_t*s,size_t z){return zlib_decode(d,n,s,z);}
#include "ordinary_type14_read.inc"
static size_t frame_repeat(uint8_t *out) {
 /* Ordinary 64-byte repeating ABCDEFGH payload: one literal bitmap, then seven matches. */
 const size_t clen=52;memcpy(out,"ZBM\x09",4);
 uint8_t *p=out+4;memset(p,0,clen+6);
 put24(p,clen);put24(p+3,64);put24(p+6,23);put24(p+9,23);put24(p+12,31);
 memcpy(p+15,"ABCDEFGH",8);p[23]=0xff; /* six trailing bitmap-table bytes remain zero as synthetic metadata */
 put24(p+clen,6);return 4+clen+6;
}
static size_t frame_literal(uint8_t *out) {
 memcpy(out,"ZBM\x09",4);put24(out+4,9);put24(out+7,3);memcpy(out+10,"cat",3);
 put24(out+13,6);put24(out+16,0);return 19;
}
static apfs_vol_t volume(uint8_t *fork,size_t len,uint64_t size,int embedded){
 apfs_vol_t v={.fork=fork,.fork_len=len,.embedded=embedded};put32(v.hdr,DECMPFS_MAGIC);
 put32(v.hdr+4,14);put64(v.hdr+8,size);return v;
}
int main(void){
 uint8_t frame[128],dst[256];size_t n=frame_repeat(frame),got;
 assert(n==62);assert(apfs_lzbitmap_decode(dst,64,frame,n)==64);
 for(size_t i=0;i<64;i++) { assert(dst[i]=="ABCDEFGH"[i%8]); }
puts("PASS real compressed bitmap/match fixture");
 uint8_t raw[]={0xff,'a','b','c'};assert(apfs_lzbitmap_decode(dst,3,raw,4)==3&&!memcmp(dst,"abc",3));puts("PASS stored marker");
 assert(apfs_lzbitmap_decode(dst,2,raw,4)==(size_t)-1);puts("PASS stored block overflow rejected");
 size_t literal_n=frame_literal(frame);assert(apfs_lzbitmap_decode(dst,3,frame,literal_n)==3&&!memcmp(dst,"cat",3));puts("PASS LZBITMAP literal chunk");
 n=frame_repeat(frame);assert(apfs_lzbitmap_decode(dst,63,frame,n)==(size_t)-1);puts("PASS decoded-length limit");
 assert(apfs_lzbitmap_decode(dst,64,frame,n-1)==(size_t)-1);puts("PASS truncated frame");
 frame[n]=1;assert(apfs_lzbitmap_decode(dst,64,frame,n+1)==(size_t)-1);puts("PASS trailing data rejected");
 frame[0]=0x5a;frame[1]='X';assert(apfs_lzbitmap_decode(dst,64,frame,n)==(size_t)-1);puts("PASS invalid magic rejected");
 n=frame_repeat(frame);put24(frame+4+6,1000);assert(apfs_lzbitmap_decode(dst,64,frame,n)==(size_t)-1);puts("PASS invalid metadata offset");
 n=frame_repeat(frame);
 uint8_t small[136];put32(small,8);put32(small+4,8+n);memcpy(small+8,frame,n);
 apfs_vol_t v=volume(small,8+n,64,1);apfs_inode_t inode={.ino=1};
 assert(apfs_decmpfs_read(&v,&inode,0,dst,64,&got)==0&&got==64);
 for(size_t i=0;i<64;i++) { assert(dst[i]=="ABCDEFGH"[i%8]); }
puts("PASS embedded type-14 fork end-to-end");
 put32(small,4);assert(apfs_decmpfs_read(&v,&inode,0,dst,64,&got)==APFS_ECORRUPT);puts("PASS table overlap rejected");
 put32(small,8);put32(small+4,9+n);assert(apfs_decmpfs_read(&v,&inode,0,dst,64,&got)==APFS_ECORRUPT);puts("PASS offset past end rejected");
 put32(small+4,8);assert(apfs_decmpfs_read(&v,&inode,0,dst,64,&got)==APFS_ECORRUPT);puts("PASS empty span rejected");
 put32(small+4,8+n);put64(v.hdr+8,63);assert(apfs_decmpfs_read(&v,&inode,0,dst,63,&got)==APFS_ECORRUPT);puts("PASS mismatched file length rejected");
 size_t total=12+CHUNK+1+n;uint8_t *big=malloc(total),*plaintext=malloc(CHUNK+64);assert(big&&plaintext);
 put32(big,12);put32(big+4,12+CHUNK+1);put32(big+8,total);big[12]=0xff;for(size_t i=0;i<CHUNK;i++)big[13+i]=i%251;
 memcpy(big+13+CHUNK,frame,n);v=volume(big,total,CHUNK+64,0);
 assert(apfs_decmpfs_read(&v,&inode,0,plaintext,CHUNK+64,&got)==0&&got==CHUNK+64);
 for(size_t i=0;i<CHUNK;i++) { assert(plaintext[i]==i%251); }
for(size_t i=0;i<64;i++) { assert(plaintext[CHUNK+i]=="ABCDEFGH"[i%8]); }
puts("PASS multiblock streamed fork exact bytes");
 assert(apfs_decmpfs_read(&v,&inode,CHUNK-5,dst,10,&got)==0&&got==10&&!memcmp(dst,plaintext+CHUNK-5,10));puts("PASS partial read crossing block boundary");
 put64(v.hdr+8,UINT64_MAX);assert(apfs_decmpfs_read(&v,&inode,0,dst,1,&got)==APFS_ECORRUPT);puts("PASS table arithmetic overflow rejected");
 free(big);free(plaintext);puts("17 synthetic cases passed");return 0;
}
