// Reads CDI_Seal from Trusty's open-dice library — the secure side stores the
// chain in trusty/user/base/lib/dice; we just expose the seal value.
#include "dice.h"
#include <lib/dice/dice.h>
#include <string.h>

static uint8_t g_cdi_seal[32];
static int     g_init = 0;

int persona_dice_init(void) {
    if (g_init) return 0;
    if (dice_open_get_cdi_seal(g_cdi_seal, sizeof(g_cdi_seal)) != 0)
        return -1;
    g_init = 1;
    return 0;
}

int persona_dice_get_cdi_seal(uint8_t* out, size_t len) {
    if (!g_init) return -1;
    if (len < sizeof(g_cdi_seal)) return -1;
    memcpy(out, g_cdi_seal, sizeof(g_cdi_seal));
    return 0;
}
