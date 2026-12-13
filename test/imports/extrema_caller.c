#include <assert.h>
#include <stdint.h>
#include <string.h>
#ifdef COUNT32
typedef uint32_t Count;
#else
typedef uint64_t Count;
#endif
typedef struct{float v[4];}F4;typedef struct{int32_t v[4];}S4;typedef struct{uint32_t v[4];}U4;typedef struct{int32_t *data;}Buffer;extern float f_min(F4),f_max(F4),min_once(Buffer*,int64_t*),max_once(Buffer*,int64_t*);extern int32_t s_min(S4),s_max(S4);extern uint32_t u_min(U4),u_max(U4);
static uint32_t bits(float f){uint32_t b;memcpy(&b,&f,4);return b;}
static uint32_t pair(uint32_t a,uint32_t b,int maximum){uint32_t am=a&0x7fffffff,bm=b&0x7fffffff;if(bm>0x7f800000)return b;if(am>0x7f800000)return a;if(am==0 && bm==0){int negative=(b>>31)!=0;return (maximum?!negative:negative)?b:a;}float x,y;memcpy(&x,&a,4);memcpy(&y,&b,4);return (maximum?y>x:y<x)?b:a;}
int main(void){const uint32_t p[]={0,0x80000000,0x3f800000,0xbf800000,1,0x80000001,0x7f800000,0xff800000,0x7fc00011,0x7fc00022,0x7f800033,0xff800044,0x7fffffff,0xffffffff};for(unsigned a=0;a<14;a++)for(unsigned b=0;b<14;b++)for(unsigned c=0;c<14;c++)for(unsigned d=0;d<14;d++){uint32_t raw[4]={p[a],p[b],p[c],p[d]};F4 f;S4 s;U4 u;memcpy(&f,raw,16);memcpy(&s,raw,16);memcpy(&u,raw,16);assert(bits(f_min(f))==pair(pair(raw[0],raw[2],0),pair(raw[1],raw[3],0),0));assert(bits(f_max(f))==pair(pair(raw[0],raw[2],1),pair(raw[1],raw[3],1),1));int32_t sm=s.v[0],sx=s.v[0];uint32_t um=u.v[0],ux=u.v[0];for(unsigned i=1;i<4;i++){if(s.v[i]<sm)sm=s.v[i];if(s.v[i]>sx)sx=s.v[i];if(u.v[i]<um)um=u.v[i];if(u.v[i]>ux)ux=u.v[i];}assert(s_min(s)==sm && s_max(s)==sx && u_min(u)==um && u_max(u)==ux);}
int32_t count=0;Buffer trace={&count};int64_t error=0;assert(min_once(&trace,&error)==-7 && error==0 && count==1);assert(max_once(&trace,&error)==5 && error==0 && count==2);
return 0;}
