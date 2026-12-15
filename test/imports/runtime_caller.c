#include <assert.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#ifdef COUNT32
typedef uint32_t Count;
#else
typedef uint64_t Count;
#endif
typedef struct{char *data;Count count,cap;}Str;extern Str decorate(Str*),replace(Str*),roundtrip(Str*),literal(void);extern Count owned_length(Str*);extern void append(Str*);
int main(void){char input[32]="a\0b";Str s={input,3,31};for(int i=0;i<1000;i++){Str r=decorate(&s);assert(r.count==5 && memcmp(r.data,"[a\0b]",5)==0);free(r.data);r=replace(&s);assert(r.count==4 && memcmp(r.data,"a\0b!",4)==0);free(r.data);r=roundtrip(&s);assert(r.count==3 && memcmp(r.data,input,3)==0);free(r.data);assert(owned_length(&s)==5);r=literal();assert(r.count==7 && r.cap==(Count)-2 && memcmp(r.data,"literal",7)==0);}append(&s);assert(s.count==4 && input[3]=='!');return 0;}
