// persona_seal implementation. Uses Trusty's ChaCha20-Poly1305 from the
// trusted openssl stubs (mbedtls-flavoured on Trusty). The CDI_Seal value is
// obtained from open-dice in trusty/user/base/lib/dice.

#include "seal.h"
#include "dice.h"
#include <openssl/chacha20poly1305.h>
#include <openssl/hkdf.h>
#include <openssl/rand.h>
#include <string.h>

static const uint8_t kSalt[16] = {
    0xa3, 0x1f, 0xee, 0x77, 0x55, 0x12, 0x09, 0x9b,
    0x4f, 0xc8, 0x2d, 0xe0, 0xa5, 0x71, 0xb3, 0x44,
};
static const uint8_t kInfo[]  = "PersonaPhone snapshot seal v1";

static persona_seal_status_t derive_key(
        const uint8_t dice[PERSONA_SEAL_DICE_SIZE],
        uint8_t out_key[32]) {
    uint8_t cdi[32];
    if (persona_dice_get_cdi_seal(cdi, sizeof(cdi)) != 0)
        return PERSONA_SEAL_ERR_KEY;
    // ikm = HKDF-Extract(salt, cdi || dice)
    uint8_t ikm[64];
    memcpy(ikm,        cdi,  32);
    memcpy(ikm + 32,   dice, 32);
    if (HKDF(out_key, 32, EVP_sha256(),
             ikm, sizeof(ikm), kSalt, sizeof(kSalt),
             kInfo, sizeof(kInfo) - 1) != 1) {
        memset(ikm, 0, sizeof(ikm));
        return PERSONA_SEAL_ERR_KEY;
    }
    memset(ikm, 0, sizeof(ikm));
    return PERSONA_SEAL_OK;
}

persona_seal_status_t persona_seal_init(void) {
    return persona_dice_init();
}

persona_seal_status_t persona_seal(
        const uint8_t dice[PERSONA_SEAL_DICE_SIZE],
        const uint8_t* pt, size_t pt_len,
        uint8_t* ct_out, size_t* ct_len_inout,
        uint8_t nonce_out[PERSONA_SEAL_NONCE_SIZE],
        uint8_t tag_out[PERSONA_SEAL_TAG_SIZE]) {

    if (*ct_len_inout < pt_len) return PERSONA_SEAL_ERR_SIZE;

    uint8_t key[32];
    persona_seal_status_t s = derive_key(dice, key);
    if (s != PERSONA_SEAL_OK) return s;

    if (RAND_bytes(nonce_out, PERSONA_SEAL_NONCE_SIZE) != 1) {
        memset(key, 0, sizeof(key));
        return PERSONA_SEAL_ERR_AEAD;
    }

    EVP_AEAD_CTX ctx;
    EVP_AEAD_CTX_init(&ctx, EVP_aead_chacha20_poly1305(), key, 32, 0, NULL);
    size_t out_len = 0;
    int ok = EVP_AEAD_CTX_seal(&ctx, ct_out, &out_len, pt_len + PERSONA_SEAL_TAG_SIZE,
                               nonce_out, PERSONA_SEAL_NONCE_SIZE,
                               pt, pt_len, NULL, 0);
    EVP_AEAD_CTX_cleanup(&ctx);
    memset(key, 0, sizeof(key));
    if (!ok) return PERSONA_SEAL_ERR_AEAD;

    // The tag is appended to ct_out by EVP_AEAD; copy it out for our format.
    memcpy(tag_out, ct_out + pt_len, PERSONA_SEAL_TAG_SIZE);
    *ct_len_inout = pt_len;
    return PERSONA_SEAL_OK;
}

persona_seal_status_t persona_unseal(
        const uint8_t dice[PERSONA_SEAL_DICE_SIZE],
        const uint8_t* ct, size_t ct_len,
        const uint8_t nonce[PERSONA_SEAL_NONCE_SIZE],
        const uint8_t tag[PERSONA_SEAL_TAG_SIZE],
        uint8_t* pt_out, size_t* pt_len_inout) {

    if (*pt_len_inout < ct_len) return PERSONA_SEAL_ERR_SIZE;

    uint8_t key[32];
    persona_seal_status_t s = derive_key(dice, key);
    if (s != PERSONA_SEAL_OK) return s;

    // Re-assemble ct||tag into a contiguous buffer for boringssl AEAD open.
    uint8_t* buf = pt_out + 0;  // alias for in-place open in caller buf
    memcpy(buf, ct, ct_len);
    memcpy(buf + ct_len, tag, PERSONA_SEAL_TAG_SIZE);

    EVP_AEAD_CTX ctx;
    EVP_AEAD_CTX_init(&ctx, EVP_aead_chacha20_poly1305(), key, 32, 0, NULL);
    size_t out_len = 0;
    int ok = EVP_AEAD_CTX_open(&ctx, pt_out, &out_len, ct_len,
                               nonce, PERSONA_SEAL_NONCE_SIZE,
                               buf, ct_len + PERSONA_SEAL_TAG_SIZE,
                               NULL, 0);
    EVP_AEAD_CTX_cleanup(&ctx);
    memset(key, 0, sizeof(key));
    if (!ok) return PERSONA_SEAL_ERR_DICE;
    *pt_len_inout = out_len;
    return PERSONA_SEAL_OK;
}
