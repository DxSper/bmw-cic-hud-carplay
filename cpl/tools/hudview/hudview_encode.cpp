/* CarPlay picture (UYVY 1280x480) in, gateway messages for the head-up display out. For a PC (tools/hudview/README.md) or QNX SH4. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "hud_view.h"
#ifndef REACH
#define REACH 3
#define LEAST 18
#endif
static HudQueue q; static HvWork k; static unsigned char pic[1280*480*2]; static FILE* out; static unsigned long bytes; static int msgs;
static void flush(){ for(;q.n;q.at=(q.at+1)%HUD_MAX_CMD,--q.n){const HudCmd&c=q.c[q.at];unsigned char m[HUD_GATE_BYTES];
  unsigned n=hud_is_drawing(0x82,c.fkt,6)?hud_gate_message(m,0x0102,0x82,0,c.fkt,6,c.b,c.len):0; if(!n){printf("BAD\n");exit(2);} fwrite(m,1,n,out);bytes+=n;++msgs;}}
int main(int c,char**v){ /* in out most x y w h ... */
  if(c<8)return 1; FILE*f=fopen(v[1],"rb"); if(!f||fread(pic,1,sizeof pic,f)!=sizeof pic){printf("no picture\n");return 1;} fclose(f); out=fopen(v[2],"wb");
  HudAreas a={1,3,7,4,5,4,63,63,0,31,2,0,0,6,1}; g_hud_at=a; unsigned shown=5; HvInk ink={7,8}; hud_begin(&q); flush(); hv_palette(&q,5,4); shown=4; flush();
  for(int i=4;i+3<c;i+=4){HvCrop r={atoi(v[i]),atoi(v[i+1]),atoi(v[i+2]),atoi(v[i+3])};
    struct timespec t0,t1; clock_gettime(CLOCK_REALTIME,&t0); hv_scale(&k,pic,2560,r); hv_lit(&k,REACH,LEAST); hv_cut(&k,atoi(v[3])); clock_gettime(CLOCK_REALTIME,&t1);
    unsigned next=shown==4?5:4; int step=0; unsigned long b0=bytes; int m0=msgs; while(hv_send(&q,&k,ink,shown,next,&step,14))flush(); flush(); shown=next;
    printf("view %d,%d %dx%d -> %dx%d rects %d dropped %d messages %d bytes %lu cpu_ms %ld\n",r.x,r.y,r.w,r.h,k.w,k.h,k.n,k.lost,msgs-m0,bytes-b0,(t1.tv_sec-t0.tv_sec)*1000L+(t1.tv_nsec-t0.tv_nsec)/1000000L);}
  fclose(out); return 0;}
