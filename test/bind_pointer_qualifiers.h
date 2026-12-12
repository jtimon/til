/* Qualifiers on the pointer parameter itself do not qualify its target. */
void inspect(const int *data);
void replace(const int **slot);
void inspect_slot(int *const *slot);
void write_bytes(char *const data);
void replace_opaque(const void **slot);
typedef const int ReadInt;
typedef ReadInt StillReadInt;
int *write_result(void);
unsigned char *write_octets(void);
unsigned const char *read_octets(void);
int *const write_result_fixed(void);
int const *read_result(void);
StillReadInt *read_alias(void);
void inspect_alias(StillReadInt *data);
typedef struct {
    int *change, *const fixed_change;
    const int *look, *const fixed_look;
    StillReadInt *look_alias;
} PointerFields;

typedef int *WriteInt;
typedef const int *ReadPtr;
typedef ReadPtr ReadAgain;
typedef WriteInt const FixedWrite;
typedef struct nng_msg *Message;
typedef struct nng_msg *AnotherMessage;
typedef struct Completed *BeforeLayout;
typedef struct Completed {
    int code;
} Completed;
BeforeLayout completed_result(void);
Message message_result(void);
void recv_message(Message *out);
void set_value(FixedWrite data);
void read_again(ReadAgain data);
WriteInt result_alias(void);
ReadAgain result_const_alias(void);
typedef void (* const Handler)(const int *value);
void subscribe(void ( * const notify)(const int *value), ReadAgain data);
typedef struct {
    FixedWrite fixed_alias;
    ReadAgain read_alias_field;
    Handler on_value;
} AliasFields;
