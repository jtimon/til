#include <assert.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#define CHECK_BORROW(T, C, qualifier, initial, changed) do {                 \
    extern qualifier C *borrow_##T(qualifier C *), *relay_##T(qualifier C *); \
    extern void set_##T(C *, C);                                              \
    struct { C a; unsigned char tail[16]; } s;                                \
    memset(&s, 0x5a, sizeof s);                                               \
    s.a = initial;                                                            \
    assert(borrow_##T(&s.a) == &s.a && relay_##T(&s.a) == &s.a);              \
    set_##T(&s.a, changed);                                                   \
    assert(*relay_##T(&s.a) == changed);                                      \
    for (unsigned j = 0; j < sizeof s.tail; ++j) assert(s.tail[j] == 0x5a);   \
} while (0)

#define CHECK_RAW(T, C, changed) do {                                         \
    extern void raw_set_##T(void *, C);                                       \
    extern C raw_get_##T(const void *);                                       \
    unsigned char bytes[32];                                                  \
    memset(bytes, 0x5a, sizeof bytes);                                        \
    C want = changed;                                                         \
    raw_set_##T(bytes + 1, want);                                             \
    assert(!memcmp(bytes + 1, &want, sizeof want));                           \
    assert(raw_get_##T(bytes + 1) == want);                                   \
    assert(bytes[0] == 0x5a && bytes[1 + sizeof want] == 0x5a);               \
} while (0)

#define CHECK_NUMBER(T, C) do { CHECK_BORROW(T, C, const, -1, 7); CHECK_RAW(T, C, 7); } while (0)

static void check_scalars(void) {
    CHECK_NUMBER(I8, int8_t);   CHECK_NUMBER(U8, uint8_t);
    CHECK_NUMBER(I16, int16_t); CHECK_NUMBER(U16, uint16_t);
    CHECK_NUMBER(I32, int32_t); CHECK_NUMBER(U32, uint32_t);
    CHECK_NUMBER(I64, int64_t); CHECK_NUMBER(U64, uint64_t);
    CHECK_NUMBER(F32, float);
    CHECK_BORROW(F64, double, const, -1, 7);
    CHECK_BORROW(Bool, bool, , false, true);
    CHECK_RAW(Bool, bool, true);
}
typedef struct{int8_t value;}Small;typedef struct{int64_t a,b,c,d;}Large;typedef struct{bool lead;Large value;}Outer;typedef struct{float v[4];}F4;typedef struct{int32_t v[4];}S4;typedef struct{bool v[4];}M4;typedef struct{char*data;uint64_t count,cap;}Text;typedef struct{float*data;}Buffer;
extern const Small*borrow_small(const Small*);extern const Large*borrow_large(const Large*),*relay_large(const Large*),*choose_ref(const Large*,const Large*,bool),*budget_ref(int64_t,int64_t,int64_t,int64_t,S4,const Large*,const Large*),*budget_relay(int64_t,int64_t,int64_t,int64_t,S4,const Large*,const Large*);extern const int64_t*field_ref(const Outer*);extern void mutate_ref(Outer*,int64_t);extern int64_t read_narrow(int8_t);
extern const F4*borrow_f4(const F4*);extern const M4*borrow_m4(const M4*);extern F4 read_f4(F4);extern M4 read_m4(M4);extern void set_mask(M4*,M4);extern uint64_t mask_bytes(M4);extern const Text*borrow_text(const Text*),*relay_text(const Text*);extern uint64_t text_length(const Text*);extern const int8_t*text_byte(const Text*,uint64_t);extern const Buffer*borrow_array(const Buffer*);extern const float*array_element(const Buffer*,uint64_t,int64_t*),*relay_element(const Buffer*,uint64_t,int64_t*);
extern void copy_bytes(void*,const void*,uint64_t),move_bytes(void*,const void*,uint64_t),fill_bytes(void*,int32_t,uint64_t),store_slot(void*,const void*),raw_write(void*,int32_t),release_bytes(void*),free_value(int64_t);extern int64_t compare_bytes(const void*,const void*,uint64_t),heap_cycle(uint64_t),heap_fill(uint64_t);extern void*offset_ptr(const void*,uint64_t),*from_address(uint64_t),*load_slot(const void*),*allocate_bytes(uint64_t),*transfer_bytes(uint64_t),*null_pointer(void);extern uint64_t address_bits(const void*),literal_memset(void);extern bool null_test(const void*),same_ptr(const void*,const void*),stable_address(int64_t,bool);extern const int32_t*raw_i32(const void*,uint64_t);extern int32_t raw_read(const void*,uint64_t);
int main(int argc,char**argv){(void)argv;if(argc>1){raw_read(NULL,0);return 99;}check_scalars();free_value(42);assert(literal_memset()==3);
Small small={-128};assert(borrow_small(&small)==&small);Large a={1,2,3,4},b={5,6,7,8};assert(borrow_large(&a)==&a && relay_large(&a)==&a && choose_ref(&a,&b,true)==&a && choose_ref(&a,&b,false)==&b);Outer o={true,{11,12,13,14}};assert(field_ref(&o)==&o.value.c);mutate_ref(&o,17);assert(o.value.c==30 && o.value.b==12 && o.value.d==14);assert(read_narrow(-128)==-128);S4 v={{1,2,3,4}};assert(budget_ref(1,2,3,4,v,&a,&b)==&a && budget_relay(-100,2,3,4,v,&a,&b)==&b);
uint32_t raw[4]={0x7f800001,0xffc12345,0x80000000,1};F4 f;memcpy(&f,raw,16);assert(borrow_f4(&f)==&f);F4 copied=read_f4(f);assert(memcmp(&copied,raw,16)==0);for(unsigned mask=0;mask<16;mask++){M4 m={{mask&1,(mask>>1)&1,(mask>>2)&1,(mask>>3)&1}};assert(borrow_m4(&m)==&m);M4 copy=read_m4(m);assert(memcmp(&m,&copy,4)==0);uint32_t bits;memcpy(&bits,&m,4);assert(mask_bytes(m)==bits);M4 other={{true,false,true,false}};set_mask(&m,other);assert(memcmp(&m,&other,4)==0);}
Text text={(char*)"abc",3,(uint64_t)-1};assert(borrow_text(&text)==&text && relay_text(&text)==&text && text_length(&text)==3 && text_byte(&text,1)==(const int8_t*)text.data+1);float floats[4]={1,2,3,4};Buffer buffer={floats};assert(borrow_array(&buffer)==&buffer);for(uint64_t i=0;i<4;i++){int64_t error=0;assert(array_element(&buffer,i,&error)==floats+i && error==0);assert(relay_element(&buffer,i,&error)==floats+i && error==0);}int64_t error=0;relay_element(&buffer,UINT64_MAX,&error);assert(error==1);
for(unsigned n=0;n<65;n++){unsigned char src[96],dst[96],want[96];for(unsigned j=0;j<96;j++){src[j]=(unsigned char)(j*17);dst[j]=want[j]=0x5a;}copy_bytes(dst+1,src+1,n);memcpy(want+1,src+1,n);assert(memcmp(dst,want,96)==0);fill_bytes(dst+1,0x1234,n);memset(want+1,0x1234,n);assert(memcmp(dst,want,96)==0);move_bytes(dst+3,dst+1,n);memmove(want+3,want+1,n);assert(memcmp(dst,want,96)==0);move_bytes(dst+1,dst+3,n);memmove(want+1,want+3,n);assert(memcmp(dst,want,96)==0);int64_t cmp=compare_bytes(dst,src,n);int expected=memcmp(dst,src,n);assert((cmp>0)-(cmp<0)==(expected>0)-(expected<0));assert(offset_ptr(src,n)==src+n);}
unsigned char bytes[24]={0};int32_t value=-1234567;memcpy(bytes+1,&value,4);assert(raw_i32(bytes,1)==(const int32_t*)(bytes+1) && raw_read(bytes,1)==value);raw_write(bytes+1,7654321);memcpy(&value,bytes+1,4);assert(value==7654321 && bytes[0]==0 && bytes[5]==0);void*slot=NULL;store_slot(&slot,&a);assert(slot==&a && load_slot(&slot)==&a);store_slot(&slot,NULL);assert(load_slot(&slot)==NULL);
const uint64_t addresses[]={0,1,0x100000000ULL,0x8000000000000000ULL,UINT64_MAX};for(unsigned i=0;i<5;i++)assert(address_bits(from_address(addresses[i]))==addresses[i]);assert(null_pointer()==NULL && null_test(NULL) && !null_test(&a) && same_ptr(&a,&a) && !same_ptr(&a,&b));for(unsigned i=0;i<1000;i++){assert(stable_address(i,false) && stable_address(i,true));assert(heap_cycle(2)==42 && heap_fill(16)==17);void*p=allocate_bytes(32);assert(p!=NULL);for(unsigned j=0;j<32;j++)assert(((unsigned char*)p)[j]==0);release_bytes(p);void*q=transfer_bytes(32);memset(q,0x5a,32);release_bytes(q);}return 0;}
