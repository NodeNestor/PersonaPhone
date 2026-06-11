// persona_seal Trusty trustlet — TIPC server.
//
// Wire protocol (binary, little-endian):
//   request : u32 op | u32 reserved | u8 dice[32] | u32 len | u8 buf[len]
//             where op is 1 (seal) or 2 (unseal)
//   response: u32 status | u8 nonce[12] | u8 tag[16] | u32 len | u8 buf[len]
//
// Errors map to non-zero status.

#include "seal.h"
#include <lib/tipc/tipc.h>
#include <lib/tipc/tipc_srv.h>
#include <stdio.h>
#include <string.h>
#include <trusty_log.h>

#define LOG_TAG "persona_seal"
#define SVC_NAME "com.personaphone.persona_seal"
#define OP_SEAL 1
#define OP_UNSEAL 2

struct req_hdr {
    uint32_t op;
    uint32_t reserved;
    uint8_t  dice[PERSONA_SEAL_DICE_SIZE];
    uint32_t len;
};

static int on_message(const struct tipc_port* port, handle_t chan, void* ctx) {
    (void)port; (void)ctx;
    uint8_t buf[16384];
    int n = tipc_recv(chan, sizeof(struct req_hdr), buf, sizeof(buf));
    if (n < (int)sizeof(struct req_hdr)) return ERR_NO_MSG;

    struct req_hdr* h = (struct req_hdr*)buf;
    uint8_t* payload  = buf + sizeof(*h);
    size_t   pay_len  = h->len;

    uint32_t status = 0;
    uint8_t  out_nonce[PERSONA_SEAL_NONCE_SIZE] = {0};
    uint8_t  out_tag[PERSONA_SEAL_TAG_SIZE]   = {0};
    uint8_t  out_buf[16384];
    size_t   out_len = sizeof(out_buf);

    if (h->op == OP_SEAL) {
        status = persona_seal(h->dice, payload, pay_len,
                              out_buf, &out_len, out_nonce, out_tag);
    } else if (h->op == OP_UNSEAL) {
        // Expect payload = ct||nonce||tag (caller-packed)
        if (pay_len < PERSONA_SEAL_NONCE_SIZE + PERSONA_SEAL_TAG_SIZE) {
            status = PERSONA_SEAL_ERR_SIZE;
        } else {
            size_t ct_len = pay_len - PERSONA_SEAL_NONCE_SIZE - PERSONA_SEAL_TAG_SIZE;
            const uint8_t* nonce = payload + ct_len;
            const uint8_t* tag   = nonce   + PERSONA_SEAL_NONCE_SIZE;
            status = persona_unseal(h->dice, payload, ct_len,
                                    nonce, tag, out_buf, &out_len);
        }
    } else {
        status = (uint32_t)PERSONA_SEAL_ERR_SIZE;
    }

    uint8_t resp[64 + sizeof(out_buf)];
    memcpy(resp + 0,  &status,    4);
    memcpy(resp + 4,  out_nonce,  PERSONA_SEAL_NONCE_SIZE);
    memcpy(resp + 16, out_tag,    PERSONA_SEAL_TAG_SIZE);
    uint32_t olen = (uint32_t)out_len;
    memcpy(resp + 32, &olen,      4);
    memcpy(resp + 36, out_buf,    out_len);
    tipc_send1(chan, resp, 36 + out_len);
    return NO_ERROR;
}

int main(void) {
    persona_seal_init();
    struct tipc_hset* hset = tipc_hset_create();
    struct tipc_port_acl acl = { .flags = IPC_PORT_ALLOW_NS_CONNECT };
    struct tipc_port port = {
        .name        = SVC_NAME,
        .msg_max_size = 16384,
        .msg_queue_len = 8,
        .acl = &acl,
    };
    static struct tipc_srv_ops ops = { .on_message = on_message };
    tipc_add_service(hset, &port, 1, 1, &ops);
    return tipc_run_event_loop(hset);
}
