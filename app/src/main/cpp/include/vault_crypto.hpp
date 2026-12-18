#pragma once

#include <cstdint>
#include <span>
#include <string>
#include <vector>

namespace mahakosh {

// Secure memory zeroization that cannot be optimized away by the compiler
void secure_zero(void* ptr, size_t len);

// Offline .spvault authenticated backup encryption:
// Argon2id KDF (memory-hard, 128-bit random salt) + AES-256-GCM (96-bit nonce + 128-bit tag)
std::vector<uint8_t> encrypt_spvault(
    std::span<const uint8_t> plaintext,
    const std::string& passphrase,
    std::span<const uint8_t> salt16,
    std::span<const uint8_t> nonce12
);

bool decrypt_spvault(
    std::span<const uint8_t> ciphertext_blob,
    const std::string& passphrase,
    std::vector<uint8_t>& out_plaintext
);

} // namespace mahakosh
