// Trustlet that exposes seal/unseal over the persona_seal TIPC port.
//
//   seal:  (persona_dice, plaintext)  -> ciphertext  (key derived from CDI_Seal)
//   unseal:(persona_dice, ciphertext) -> plaintext   (fails on dice mismatch)
//
// The CDI_Seal value NEVER leaves the trustlet. The key derivation is HKDF
// with a device-unique salt fused into Titan M2.

#pragma once
#include <stdint.h>
#include <stddef.h>

typedef enum {
    PERSONA_SEAL_OK = 0,
    PERSONA_SEAL_ERR_DICE = 1,
    PERSONA_SEAL_ERR_KEY  = 2,
    PERSONA_SEAL_ERR_AEAD = 3,
    PERSONA_SEAL_ERR_SIZE = 4,
} persona_seal_status_t;

#define PERSONA_SEAL_DICE_SIZE   32
#define PERSONA_SEAL_NONCE_SIZE  12
#define PERSONA_SEAL_TAG_SIZE    16

persona_seal_status_t persona_seal_init(void);

persona_seal_status_t persona_seal(
    const uint8_t dice[PERSONA_SEAL_DICE_SIZE],
    const uint8_t* plaintext, size_t pt_len,
    uint8_t* ciphertext_out, size_t* ct_len_inout,
    uint8_t nonce_out[PERSONA_SEAL_NONCE_SIZE],
    uint8_t tag_out[PERSONA_SEAL_TAG_SIZE]);

persona_seal_status_t persona_unseal(
    const uint8_t dice[PERSONA_SEAL_DICE_SIZE],
    const uint8_t* ciphertext, size_t ct_len,
    const uint8_t nonce[PERSONA_SEAL_NONCE_SIZE],
    const uint8_t tag[PERSONA_SEAL_TAG_SIZE],
    uint8_t* plaintext_out, size_t* pt_len_inout);
