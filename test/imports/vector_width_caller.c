#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <math.h>
typedef struct{const float*data;uint64_t len;}FloatSlice;
#define DECLARE_WIDTH(W) \
    typedef struct{float v[W]; \
    }F##W; \
    typedef struct{int32_t v[W]; \
    }S##W; \
    typedef struct{bool v[W]; \
    }M##W; \
    extern F##W forward##W(F##W,F##W),choose##W(M##W,F##W,F##W),float##W(S##W),zero##W(void),splat##W(float),construct##W(void); \
    extern S##W divide##W(S##W,S##W),cast##W(F##W); \
    extern M##W mask##W(F##W,F##W),invert##W(M##W); \
    extern bool all##W(M##W); \
    extern float sum##W(F##W),min##W(F##W),max##W(F##W),lane##W(F##W,uint64_t,int64_t*); \
    extern F##W load##W(const FloatSlice*,uint64_t,int64_t*); \
    extern void store##W(F##W,FloatSlice*,uint64_t,int64_t*);
DECLARE_WIDTH(1)
DECLARE_WIDTH(2)
DECLARE_WIDTH(8)
DECLARE_WIDTH(16)
DECLARE_WIDTH(32)
#define CHECK_WIDTH(W) \
    {enum{N=W}; \
    F##W a,b; \
    S##W s,t; \
    for(unsigned i=0;i<N;i++){a.v[i]=(float)((int)i-8)/4; \
    b.v[i]=(float)(i+1); \
    s.v[i]=i%2?INT32_MIN:INT32_MAX; \
    t.v[i]=i%3?-1:0; \
    }F##W r=forward##W(a,b),z=zero##W(),sp=splat##W(-0.0f),ct=construct##W(); \
    M##W m=mask##W(a,b),im=invert##W(m); \
    F##W selected=choose##W(m,a,b); \
    S##W d=divide##W(s,t),c=cast##W(a); \
    F##W f=float##W(c); \
    bool every=true; \
    float tree[N]; \
    for(unsigned i=0;i<N;i++){assert(r.v[i]==a.v[i]+b.v[i] && z.v[i]==0 && ct.v[i]==(float)(i+1)); \
    assert(signbit(sp.v[i])); \
    bool less=a.v[i]<b.v[i]; \
    every=every&&less; \
    assert(m.v[i]==less && im.v[i]!=less && selected.v[i]==(less?a.v[i]:b.v[i])); \
    int32_t expected=!t.v[i]?0:(s.v[i]==INT32_MIN?INT32_MIN:-s.v[i]); \
    assert(d.v[i]==expected && c.v[i]==(int32_t)a.v[i] && f.v[i]==(float)c.v[i]); \
    tree[i]=a.v[i]; \
    }assert(all##W(m)==every); \
    for(unsigned half=N/2;half;half/=2)for(unsigned i=0;i<half;i++)tree[i]=tree[i]+tree[i+half]; \
    float total=sum##W(a); \
    assert(!memcmp(&total,tree,4)); \
    float negative=sum##W(sp); \
    assert(signbit(negative)); \
    assert(min##W(a)==a.v[0] && max##W(a)==a.v[N-1]); \
    int64_t error=0; \
    for(unsigned i=0;i<N;i++)assert(lane##W(b,i,&error)==b.v[i] && !error); \
    error=0; \
    lane##W(b,N,&error); \
    assert(error==1); \
    } \
    {enum{N=W}; \
    float input[N+1],output[N+3]; \
    for(unsigned i=0;i<N+1;i++)input[i]=(float)i; \
    for(unsigned i=0;i<N+3;i++)output[i]=-99; \
    FloatSlice in={input,N+1},out={output,N+3}; \
    int64_t error=0; \
    F##W loaded=load##W(&in,1,&error); \
    assert(!error && !memcmp(loaded.v,input+1,N*4)); \
    for(unsigned i=0;i<N;i++)assert(lane##W(loaded,i,&error)==input[i+1] && !error); \
    error=0; \
    load##W(&in,2,&error); \
    assert(error==1); \
    error=0; \
    load##W(&in,UINT64_MAX,&error); \
    assert(error==1); \
    error=0; \
    store##W(loaded,&out,1,&error); \
    assert(!error && !memcmp(output+1,input+1,N*4) && output[0]==-99 && output[N+1]==-99); \
    error=0; \
    store##W(loaded,&out,UINT64_MAX,&error); \
    assert(error==1 && output[0]==-99 && output[N+1]==-99); \
    } \
    {enum{N=W}; \
    F##W a,b; \
    for(unsigned i=0;i<N;i++){a.v[i]=(float)i; \
    b.v[i]=(float)i+(i%2?-1:1); \
    }M##W m=mask##W(a,b),im=invert##W(m); \
    F##W chosen=choose##W(m,a,b); \
    for(unsigned i=0;i<N;i++)assert(m.v[i]==!(i%2) && im.v[i]==(i%2) && chosen.v[i]==(i%2?b.v[i]:a.v[i])); \
    for(unsigned i=0;i<N;i++)a.v[i]=i%2?0.0f:-0.0f; \
    float lo=min##W(a),hi=max##W(a); \
    assert(signbit(lo) && (!!signbit(hi)==(N==1))); \
    uint32_t payload=0x7f800123; \
    memcpy(a.v+N-1,&payload,4); \
    lo=min##W(a); \
    hi=max##W(a); \
    assert(!memcmp(&lo,&payload,4) && !memcmp(&hi,&payload,4)); \
    }
int main(int argc,char**argv){(void)argv;if(argc>1){F16 bad;for(unsigned i=0;i<16;i++)bad.v[i]=1;bad.v[15]=2147483648.0f;cast16(bad);return 77;}

    CHECK_WIDTH(1);
    CHECK_WIDTH(2);
    CHECK_WIDTH(8);
    CHECK_WIDTH(16);
    CHECK_WIDTH(32);
    return 0;
}
