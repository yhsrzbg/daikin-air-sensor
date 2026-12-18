// Host test of the firmware's actual command and data handlers, with deterministic crypto.
#include "miot_auth.h"
#include "miot_crypto.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static miot_auth_t auth;
static miot_auth_identity_t stored;
static int saves;
static uint8_t result;

static void save(void *user, const miot_auth_identity_t *id) {
    stored = *id;
    saves++;
}
static bool load(void *user, miot_auth_identity_t *id) {
    *id = stored;
    return saves > 0;
}
static int notify(void *user, const uint8_t *p, size_t n) {
    assert(n == 4);
    result = p[0];
    return 0;
}
static int random_bytes(void *user, uint8_t *out, size_t len) {
    memset(out, 1, len);
    return 0;
}
static int keygen(void *ctx, uint8_t *out) { return random_bytes(ctx, out, 64); }
static int shared(void *ctx, const uint8_t *in, uint8_t *out) { return random_bytes(ctx, out, 32); }
static int hmac(void *ctx, const uint8_t *key, size_t klen, const uint8_t *data, size_t dlen, uint8_t *out) {
    memset(out, 0x77, 32);
    return 0;
}
static int decrypt_did(void *ctx, int enc, const uint8_t *key, const uint8_t *nonce,
                       const uint8_t *aad, size_t aad_len, const uint8_t *in, size_t len,
                       uint8_t *out, uint8_t *tag) {
    assert(!enc && key[0] == 0x77 && len == 88);
    memset(out, 0x55, len);
    return 0;
}
static void command(uint8_t cmd) {
    const uint8_t frame[] = {cmd, 0, 0, 0};
    miot_auth_on_0010(&auth, frame, sizeof(frame));
}
static void payload(uint8_t type, uint8_t fill, size_t len) {
    uint8_t frame[4 + 92] = {0, 0, 2, type};
    memset(frame + 4, fill, len);
    miot_auth_on_0019(&auth, frame, len + 4);
}
static void rejected(void) {
    int before = saves;
    const miot_auth_identity_t old = auth.id;
    command(0xa2);
    assert(result == MIOT_AUTH_R_REG_FAIL);
    result = 0;
    command(0x22);
    assert(result == MIOT_AUTH_R_REG_FAIL);
    payload(3, 1, 64);
    payload(0, 0, 92);
    payload(0, 1, 26);  // AUTO PSK start
    payload(0, '1', 13);
    command(0x13);
    assert(auth.state == MIOT_AUTH_ST_IDLE && !auth.ecdh_ok);
    assert(saves == before && !memcmp(&old, &auth.id, sizeof(old)));
}

int main(void) {
    const miot_crypto_ops_t crypto = {.ecdh_keygen = keygen, .ecdh_shared = shared,
                                      .hmac_sha256 = hmac, .aes_ccm = decrypt_did};
    const miot_auth_port_t port = {.load = load, .save = save, .notify_0010 = notify, .random = random_bytes};
    miot_crypto_set_ops(&crypto);
    miot_auth_init(&auth, &port);
    assert(auth.pairing_enabled && !auth.bound);
    miot_auth_set_pairing_enabled(&auth, false);
    rejected();
    assert(!auth.bound && auth.psk_state == MIOT_PSK_IDLE);
    command(0x24);
    assert(result == MIOT_AUTH_R_LOGIN_FAIL);
    miot_auth_set_mode(&auth, MIOT_AUTH_MODE_PSK);
    rejected();
    assert(!auth.bound);

    // Cancel a re-registration after key exchange but before its binding confirmation.
    memset(&stored, 0x42, sizeof(stored));
    saves = 1;
    miot_auth_init(&auth, &port);
    command(0xa2);
    payload(3, 1, 64);
    assert(auth.ecdh_ok && auth.state == MIOT_AUTH_ST_REG_ENCDATA);
    assert(auth.id.token[0] == 0x42 && auth.pending_id.token[0] == 0x77);
    miot_auth_set_pairing_enabled(&auth, false);
    rejected();
    assert(auth.bound && !memcmp(&auth.id, &stored, sizeof(stored)) && saves == 1);

    // LOGIN still works, even if the switch changes mid-fragment.
    command(0x24);
    const uint8_t start[] = {0, 0, 0, 0x0b, 2, 0};
    const uint8_t first[10] = {1, 0}, last[10] = {2, 0};
    miot_auth_on_0019(&auth, start, sizeof(start));
    miot_auth_on_0019(&auth, first, sizeof(first));
    miot_auth_set_pairing_enabled(&auth, true);
    miot_auth_set_pairing_enabled(&auth, false);
    miot_auth_on_0019(&auth, last, sizeof(last));
    assert(auth.state == MIOT_AUTH_ST_LOGIN_SENT_CONF);
    payload(0x0a, 0x77, 32);
    assert(result == MIOT_AUTH_R_LOGIN_OK && auth.logged_in);
    miot_auth_set_pairing_enabled(&auth, true);
    miot_auth_set_pairing_enabled(&auth, false);
    rejected();
    assert(auth.bound && auth.logged_in && auth.session[0] == 0x77 && saves == 1);

    miot_auth_on_disconnect(&auth);
    rejected();
    miot_auth_set_pairing_enabled(&auth, true);
    command(0x13);  // stale confirmation must not revive a cancelled registration
    assert(saves == 1);
    command(0x22);
    payload(3, 1, 64);
    command(0x13);
    assert(auth.bound && saves == 2 && stored.token[0] == 0x77);
    payload(0, 0, 92);
    payload(7, 0, 24);
    assert(result == MIOT_AUTH_R_REG_OK && saves == 3 && stored.did[0] == 0x55);
    miot_auth_on_disconnect(&auth);
    payload(0, 1, 28);
    assert(auth.psk_state == MIOT_PSK_WAIT_START);
    miot_auth_set_pairing_enabled(&auth, false);
    payload(0, '1', 13);
    assert(auth.psk_state == MIOT_PSK_IDLE && saves == 3 && auth.id.did[0] == 0x55);
    puts("PASS Mi Home pairing");
}
