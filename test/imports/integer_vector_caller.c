#include <assert.h>
#include <stdint.h>
#include <string.h>
#ifdef COUNT32
typedef uint32_t Count;
#else
typedef uint64_t Count;
#endif
typedef struct{int32_t v[4];}S4;typedef struct{uint32_t v[4];}U4;typedef struct{uint8_t v[4];}M4;typedef struct{float v[4];}F4;typedef struct{void *data;}Buffer;typedef struct{const void *data;Count len;}Slice;
extern S4 s_add(S4, S4);
extern S4 s_sub(S4, S4);
extern S4 s_mul(S4, S4);
extern S4 s_div(S4, S4);
extern S4 s_band(S4, S4);
extern S4 s_bor(S4, S4);
extern S4 s_bxor(S4, S4);
extern M4 s_eq(S4, S4);
extern M4 s_neq(S4, S4);
extern M4 s_lt(S4, S4);
extern M4 s_lte(S4, S4);
extern M4 s_gt(S4, S4);
extern M4 s_gte(S4, S4);
extern S4 s_new(int32_t, int32_t, int32_t, int32_t);
extern S4 s_splat(int32_t);
extern S4 s_zero(void);
extern S4 s_bnot(S4);
extern int32_t s_sum(S4);
extern S4 s_select(M4, S4, S4);
extern S4 s_forward(S4, S4);
extern S4 s_three(S4, S4, S4);
extern S4 s_mixed(int32_t, S4, uint8_t, S4);
extern S4 s_float_mix(S4, F4, S4);
extern int32_t s_lane(S4, Count, int64_t*);
extern S4 s_set(S4, Count, int32_t);
extern int64_t s_read(Buffer*, Count, int64_t*);
extern void s_write(Buffer*, Count, int32_t, int64_t*);
extern U4 u_add(U4, U4);
extern U4 u_sub(U4, U4);
extern U4 u_mul(U4, U4);
extern U4 u_div(U4, U4);
extern U4 u_band(U4, U4);
extern U4 u_bor(U4, U4);
extern U4 u_bxor(U4, U4);
extern M4 u_eq(U4, U4);
extern M4 u_neq(U4, U4);
extern M4 u_lt(U4, U4);
extern M4 u_lte(U4, U4);
extern M4 u_gt(U4, U4);
extern M4 u_gte(U4, U4);
extern U4 u_new(uint32_t, uint32_t, uint32_t, uint32_t);
extern U4 u_splat(uint32_t);
extern U4 u_zero(void);
extern U4 u_bnot(U4);
extern uint32_t u_sum(U4);
extern U4 u_select(M4, U4, U4);
extern U4 u_forward(U4, U4);
extern U4 u_three(U4, U4, U4);
extern U4 u_mixed(uint32_t, U4, uint8_t, U4);
extern U4 u_float_mix(U4, F4, U4);
extern uint32_t u_lane(U4, Count, int64_t*);
extern U4 u_set(U4, Count, uint32_t);
extern int64_t u_read(Buffer*, Count, int64_t*);
extern void u_write(Buffer*, Count, uint32_t, int64_t*);
static void bits(S4 s,U4 u){assert(memcmp(&s,&u,16)==0);}
int main(void){const uint32_t p[]={0,1,0xffffffff,0x80000000,0x7fffffff,0x80000001,0xfffffff0,65537,0xa5a5a5a5};for(unsigned i=0;i<9;i++)for(unsigned j=0;j<9;j++){U4 a,b;for(unsigned k=0;k<4;k++){a.v[k]=p[(i+k)%9];b.v[k]=p[(j+k*2)%9];}S4 sa,sb;memcpy(&sa,&a,16);memcpy(&sb,&b,16);U4 add=u_add(a,b),sub=u_sub(a,b),mul=u_mul(a,b),div=u_div(a,b),and=u_band(a,b),or=u_bor(a,b),xor=u_bxor(a,b),not=u_bnot(a),sd;S4 signed_div=s_div(sa,sb);memcpy(&sd,&signed_div,16);uint32_t sum=0;for(unsigned k=0;k<4;k++){assert(add.v[k]==a.v[k]+b.v[k]);assert(sub.v[k]==a.v[k]-b.v[k]);assert(mul.v[k]==(uint32_t)((uint64_t)a.v[k]*b.v[k]));assert(div.v[k]==(b.v[k]?a.v[k]/b.v[k]:0));assert(sd.v[k]==(sb.v[k]?(uint32_t)((int64_t)sa.v[k]/sb.v[k]):0));assert(and.v[k]==(a.v[k]&b.v[k]) && or.v[k]==(a.v[k]|b.v[k]) && xor.v[k]==(a.v[k]^b.v[k]) && not.v[k]==~a.v[k]);sum+=a.v[k];}bits(s_add(sa,sb),add);bits(s_sub(sa,sb),sub);bits(s_mul(sa,sb),mul);bits(s_band(sa,sb),and);bits(s_bor(sa,sb),or);bits(s_bxor(sa,sb),xor);bits(s_bnot(sa),not);assert(u_sum(a)==sum && (uint32_t)s_sum(sa)==sum);bits(s_forward(sa,sb),a);U4 uf=u_forward(a,b);assert(memcmp(&uf,&a,16)==0);
M4 se=s_eq(sa,sb),sn=s_neq(sa,sb),sl=s_lt(sa,sb),sle=s_lte(sa,sb),sg=s_gt(sa,sb),sge=s_gte(sa,sb),ue=u_eq(a,b),un=u_neq(a,b),ul=u_lt(a,b),ule=u_lte(a,b),ug=u_gt(a,b),uge=u_gte(a,b);for(unsigned k=0;k<4;k++){assert(se.v[k]==(sa.v[k]==sb.v[k]) && sn.v[k]==(sa.v[k]!=sb.v[k]) && sl.v[k]==(sa.v[k]<sb.v[k]) && sle.v[k]==(sa.v[k]<=sb.v[k]) && sg.v[k]==(sa.v[k]>sb.v[k]) && sge.v[k]==(sa.v[k]>=sb.v[k]));assert(ue.v[k]==(a.v[k]==b.v[k]) && un.v[k]==(a.v[k]!=b.v[k]) && ul.v[k]==(a.v[k]<b.v[k]) && ule.v[k]==(a.v[k]<=b.v[k]) && ug.v[k]==(a.v[k]>b.v[k]) && uge.v[k]==(a.v[k]>=b.v[k]));}
for(unsigned pattern=0;pattern<16;pattern++){M4 m;for(unsigned k=0;k<4;k++)m.v[k]=(pattern>>k)&1;U4 r=u_select(m,a,b);for(unsigned k=0;k<4;k++)assert(r.v[k]==(m.v[k]?a.v[k]:b.v[k]));bits(s_select(m,sa,sb),r);}U4 three=u_three(a,b,a);for(unsigned k=0;k<4;k++)assert(three.v[k]==a.v[k]+b.v[k]+a.v[k]);bits(s_three(sa,sb,sa),three);for(unsigned pick=0;pick<2;pick++){U4 mixed=u_mixed(0x80000000,a,pick,b);assert(mixed.v[0]==0x80000000);for(unsigned k=1;k<4;k++)assert(mixed.v[k]==(pick?a.v[k]:b.v[k]));bits(s_mixed(INT32_MIN,sa,pick,sb),mixed);F4 f={{(float)pick,0,0,0}};U4 r=u_float_mix(a,f,b);assert(memcmp(&r,pick?&add:&sub,16)==0);bits(s_float_mix(sa,f,sb),r);}
U4 made=u_new(a.v[0],a.v[1],a.v[2],a.v[3]);assert(memcmp(&made,&a,16)==0);bits(s_new(sa.v[0],sa.v[1],sa.v[2],sa.v[3]),a);U4 spl=u_splat(a.v[0]);bits(s_splat(sa.v[0]),spl);for(unsigned k=0;k<4;k++)assert(spl.v[k]==a.v[0]);const Count indices[]={0,1,2,3,4,(Count)-1};for(unsigned q=0;q<6;q++){Count k=indices[q];int64_t err=0;uint32_t lane=u_lane(a,k,&err);assert(err==(k>=4));if(k<4)assert(lane==a.v[k]);err=0;int32_t si=s_lane(sa,k,&err);assert(err==(k>=4));if(k<4)assert(si==sa.v[k]);U4 r=u_set(a,k,0xffffffff);bits(s_set(sa,k,-1),r);for(unsigned n=0;n<4;n++)assert(r.v[n]==(n==k?0xffffffff:a.v[n]));}}
U4 zero=u_zero();S4 sz=s_zero();uint32_t zeros[4]={0};assert(memcmp(&zero,zeros,16)==0 && memcmp(&sz,zeros,16)==0);uint32_t storage[12],out[12],before[12];for(unsigned k=0;k<12;k++){storage[k]=0x80000000+k;out[k]=0xfeedface;}Buffer input={storage+1},output={out+1};const Count starts[]={0,1,4,5,7,8,(Count)-1};for(unsigned q=0;q<7;q++){Count i=starts[q];// REM: load and store are disabled above (Slice parameter).
// "int good=i<=8 && 8-i>=4;Slice whole={storage+1,8},sink={out+1,8};int64_t err=0;U4 v=u_load(&whole,i,&err);assert(err==!good);if(good)assert(memcmp(&v,storage+1+i,16)==0);err=0;S4 sv=s_load(&whole,i,&err);assert(err==!good);if(good)assert(memcmp(&sv,storage+1+i,16)==0);memcpy(before,out,sizeof out);err=0;u_store(&sink,i,u_splat(7),&err);assert(err==!good);if(good)for(unsigned k=0;k<4;k++)before[1+i+k]=7;assert(memcmp(before,out,sizeof out)==0);memcpy(before,out,sizeof out);err=0;s_store(&sink,i,s_splat(-7),&err);assert(err==!good);if(good)for(unsigned k=0;k<4;k++)before[1+i+k]=(uint32_t)-7;assert(memcmp(before,out,sizeof out)==0);",
int64_t err=0;int64_t sr=s_read(&input,i,&err);assert(err==(i>=8));if(i<8)assert(sr==(int32_t)storage[1+i]);err=0;int64_t ur=u_read(&input,i,&err);assert(err==(i>=8));if(i<8)assert(ur==storage[1+i]);}
// "int64_t err=0;Slice none={0,0};s_load(&none,0,&err);assert(err==1);err=0;u_load(&none,(Count)-1,&err);assert(err==1);\n",
int64_t err=0;s_write(&output,0,-1,&err);assert(err==0 && out[1]==0xffffffff);u_write(&output,7,7,&err);assert(err==0 && out[8]==7);
// REM: increment is disabled above ('ref mut' local).
// "s_increment(&output,0,&err);assert(err==0 && out[1]==0);u_write(&output,0,0xffffffff,&err);u_increment(&output,0,&err);assert(err==0 && out[1]==0);\n",
memcpy(before,out,sizeof out);err=0;u_write(&output,(Count)-1,1,&err);assert(err==1 && memcmp(before,out,sizeof out)==0);err=0;s_write(&output,8,1,&err);assert(err==1 && memcmp(before,out,sizeof out)==0);return 0;}
