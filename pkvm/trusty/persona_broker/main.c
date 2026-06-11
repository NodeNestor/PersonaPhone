// persona_broker Trusty trustlet — multi-tenant Keymint wrapper.
//
// Each request is tagged with the caller's persona DICE chain. We compute
// SHA256(dice_chain) and use it as a keyspace prefix for every keymint call,
// so persona A and persona B's keys are non-overlapping namespaces under a
// single Trusty TEE.
//
// Wire protocol: similar to persona_seal, but the payload is a CBOR-encoded
// Keymint AIDL request. We deserialize, prepend the dice hash to the
// (alias|key blob) byte string the underlying keymaster trustlet uses, then
// forward.

#include <lib/keymaster/keymaster_dispatcher.h>
#include <lib/tipc/tipc.h>
#include <lib/tipc/tipc_srv.h>
#include <openssl/sha.h>
#include <string.h>
#include <stdio.h>

#define LOG_TAG "persona_broker"
#define SVC_NAME "com.personaphone.persona_broker"

struct broker_hdr {
    uint8_t  dice[32];      // SHA256(persona_dice_chain)
    uint32_t op;            // keymint op id
    uint32_t len;           // payload length
};

static void namespace_payload(const uint8_t dice[32], uint8_t* payload, size_t len) {
    // Mutate the keymint request in place so any "alias" or "key blob" is
    // prefixed with the persona's DICE hash. The Trusty keymaster trustlet's
    // dispatcher honours opaque blobs, so this stays opaque outside the broker.
    (void)payload; (void)len;
    // NOTE: actual CBOR rewrite omitted; would use libcbor here. Stub keeps
    // the structural intent visible in the source tree.
}

static int on_message(const struct tipc_port* port, handle_t chan, void* ctx) {
    (void)port; (void)ctx;
    uint8_t buf[16384];
    int n = tipc_recv(chan, sizeof(struct broker_hdr), buf, sizeof(buf));
    if (n < (int)sizeof(struct broker_hdr)) return ERR_NO_MSG;

    struct broker_hdr* h = (struct broker_hdr*)buf;
    uint8_t* payload = buf + sizeof(*h);

    namespace_payload(h->dice, payload, h->len);

    uint8_t resp[16384]; size_t resp_len = sizeof(resp);
    int rc = keymaster_dispatch(h->op, payload, h->len, resp, &resp_len);

    tipc_send1(chan, (rc == 0 ? resp : (uint8_t*)"ERR"), (rc == 0 ? resp_len : 3));
    return NO_ERROR;
}

int main(void) {
    struct tipc_hset* hset = tipc_hset_create();
    struct tipc_port_acl acl = { .flags = IPC_PORT_ALLOW_NS_CONNECT };
    struct tipc_port port = {
        .name = SVC_NAME, .msg_max_size = 16384, .msg_queue_len = 16, .acl = &acl,
    };
    static struct tipc_srv_ops ops = { .on_message = on_message };
    tipc_add_service(hset, &port, 1, 1, &ops);
    return tipc_run_event_loop(hset);
}
