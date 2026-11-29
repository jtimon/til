/* The messages are opaque to Til. Only their identities cross the boundary. */
/* link_c supplies the generated forward header with the struct tag. */
static struct nng_msg messages[2];

struct nng_msg *message_result(void) {
    return &messages[1];
}

void recv_message(struct nng_msg **out) {
    *out = *out == 0 ? &messages[0] : message_result();
}
