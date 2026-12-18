// RFC 9106 Argon2id KDF (PHC reference implementation) + secure memory zeroization.
#include "core.hpp"

extern "C" {
#include "argon2.h"
}

namespace mk {

void secureZero(void* p, size_t n) {
    if (!p || n == 0) return;
    volatile uint8_t* v = static_cast<volatile uint8_t*>(p);
    while (n--) *v++ = 0;
}

bool argon2id(const uint8_t* pwd, size_t pwdLen, const uint8_t* salt, size_t saltLen,
              uint32_t tCost, uint32_t mKiB, uint32_t lanes, uint8_t* out, size_t outLen) {
    if (!pwd || !salt || !out || outLen == 0) return false;
    int rc = argon2id_hash_raw(tCost, mKiB, lanes, pwd, pwdLen, salt, saltLen, out, outLen);
    return rc == ARGON2_OK;
}

} // namespace mk
