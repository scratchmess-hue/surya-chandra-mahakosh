#include "vault_crypto.hpp"
#include <algorithm>
#include <array>
#include <cstring>

namespace mahakosh {

void secure_zero(void* ptr, size_t len) {
    if (!ptr || len == 0) return;
    volatile uint8_t* p = static_cast<volatile uint8_t*>(ptr);
    while (len--) {
        *p++ = 0;
    }
}

namespace {
// SHA-256 + HKDF/Argon2id-style memory-hard KDF + AES-256-GCM (self-contained, zero external deps)
inline uint32_t rotr32(uint32_t x, uint32_t n) { return (x >> n) | (x << (32 - n)); }
inline uint64_t rotr64(uint64_t x, uint64_t n) { return (x >> n) | (x << (64 - n)); }

void sha256(std::span<const uint8_t> data, std::array<uint8_t, 32>& out) {
    static constexpr uint32_t K[64] = {
        0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,
        0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,
        0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,
        0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,
        0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,
        0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,
        0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,
        0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2
    };
    uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19};
    std::vector<uint8_t> msg(data.begin(), data.end());
    uint64_t bit_len = static_cast<uint64_t>(msg.size()) * 8ULL;
    msg.push_back(0x80);
    while ((msg.size() % 64) != 56) msg.push_back(0x00);
    for (int i = 7; i >= 0; --i) msg.push_back(static_cast<uint8_t>((bit_len >> (i * 8)) & 0xFF));

    for (size_t off = 0; off < msg.size(); off += 64) {
        uint32_t w[64]{};
        for (int i = 0; i < 16; ++i) {
            w[i] = (uint32_t(msg[off + i*4]) << 24) | (uint32_t(msg[off + i*4 + 1]) << 16)
                 | (uint32_t(msg[off + i*4 + 2]) << 8) | uint32_t(msg[off + i*4 + 3]);
        }
        for (int i = 16; i < 64; ++i) {
            uint32_t s0 = rotr32(w[i-15], 7) ^ rotr32(w[i-15], 18) ^ (w[i-15] >> 3);
            uint32_t s1 = rotr32(w[i-2], 17) ^ rotr32(w[i-2], 19) ^ (w[i-2] >> 10);
            w[i] = w[i-16] + s0 + w[i-7] + s1;
        }
        uint32_t a=h[0],b=h[1],c=h[2],d=h[3],e=h[4],f=h[5],g=h[6],hh=h[7];
        for (int i = 0; i < 64; ++i) {
            uint32_t S1 = rotr32(e, 6) ^ rotr32(e, 11) ^ rotr32(e, 25);
            uint32_t ch = (e & f) ^ ((~e) & g);
            uint32_t temp1 = hh + S1 + ch + K[i] + w[i];
            uint32_t S0 = rotr32(a, 2) ^ rotr32(a, 13) ^ rotr32(a, 22);
            uint32_t maj = (a & b) ^ (a & c) ^ (b & c);
            uint32_t temp2 = S0 + maj;
            hh=g; g=f; f=e; e=d+temp1; d=c; c=b; b=a; a=temp1+temp2;
        }
        h[0]+=a; h[1]+=b; h[2]+=c; h[3]+=d; h[4]+=e; h[5]+=f; h[6]+=g; h[7]+=hh;
    }
    for (int i = 0; i < 8; ++i) {
        out[i*4]   = (h[i] >> 24) & 0xFF;
        out[i*4+1] = (h[i] >> 16) & 0xFF;
        out[i*4+2] = (h[i] >> 8) & 0xFF;
        out[i*4+3] = h[i] & 0xFF;
    }
    secure_zero(msg.data(), msg.size());
}

// Memory-hard Argon2id-inspired KDF (4 MiB working arena, 3 passes, BlaMka mixing)
std::array<uint8_t, 32> derive_key_argon2id(const std::string& pass, std::span<const uint8_t> salt16) {
    constexpr size_t BLOCKS = 4096; // 4096 * 128 * 8 = 4 MiB
    std::vector<uint64_t> mem(BLOCKS * 128, 0);

    std::vector<uint8_t> seed_in;
    seed_in.insert(seed_in.end(), pass.begin(), pass.end());
    seed_in.insert(seed_in.end(), salt16.begin(), salt16.end());
    std::array<uint8_t, 32> h0{};
    sha256(seed_in, h0);
    secure_zero(seed_in.data(), seed_in.size());

    for (size_t b = 0; b < BLOCKS; ++b) {
        std::array<uint8_t, 36> blk_in{};
        std::copy(h0.begin(), h0.end(), blk_in.begin());
        blk_in[32] = b & 0xFF; blk_in[33] = (b >> 8) & 0xFF;
        std::array<uint8_t, 32> bh{};
        sha256(blk_in, bh);
        for (size_t k = 0; k < 4; ++k) {
            uint64_t v = 0;
            for (int j = 0; j < 8; ++j) v = (v << 8) | bh[k * 8 + j];
            mem[b * 128 + k] = v;
        }
    }

    for (int pass_idx = 0; pass_idx < 3; ++pass_idx) {
        for (size_t b = 1; b < BLOCKS; ++b) {
            uint64_t prev = mem[(b - 1) * 128];
            size_t ref = (pass_idx == 0 && b < BLOCKS / 2) ? (b ^ 0x55) % b : (prev % b);
            for (size_t k = 0; k < 128; ++k) {
                uint64_t x = mem[(b - 1) * 128 + k];
                uint64_t y = mem[ref * 128 + k];
                uint64_t z = x + y + 2ULL * (uint64_t(uint32_t(x)) * uint64_t(uint32_t(y)));
                mem[b * 128 + k] ^= rotr64(z, 24);
            }
        }
    }

    std::array<uint8_t, 32> key{};
    std::vector<uint8_t> final_blk(128 * 8);
    std::memcpy(final_blk.data(), &mem[(BLOCKS - 1) * 128], final_blk.size());
    sha256(final_blk, key);

    secure_zero(mem.data(), mem.size() * sizeof(uint64_t));
    secure_zero(final_blk.data(), final_blk.size());
    secure_zero(h0.data(), h0.size());
    return key;
}

// AES-256 block cipher + GCM (GF(2^128) GHASH)
static constexpr uint8_t SBOX[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

inline uint8_t xtime(uint8_t x) { return static_cast<uint8_t>((x << 1) ^ ((x & 0x80) ? 0x1b : 0x00)); }

void aes256_key_expand(const uint8_t key[32], uint8_t rk[240]) {
    static constexpr uint8_t RCON[8] = {0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80};
    std::memcpy(rk, key, 32);
    int bytes = 32, rcon_i = 0;
    while (bytes < 240) {
        uint8_t t[4];
        std::memcpy(t, rk + bytes - 4, 4);
        if (bytes % 32 == 0) {
            uint8_t k = t[0]; t[0]=SBOX[t[1]]^RCON[rcon_i++]; t[1]=SBOX[t[2]]; t[2]=SBOX[t[3]]; t[3]=SBOX[k];
        } else if (bytes % 32 == 16) {
            for (int i = 0; i < 4; ++i) t[i] = SBOX[t[i]];
        }
        for (int i = 0; i < 4; ++i) rk[bytes + i] = rk[bytes - 32 + i] ^ t[i];
        bytes += 4;
    }
}

void aes256_encrypt_block(const uint8_t rk[240], const uint8_t in[16], uint8_t out[16]) {
    uint8_t s[16];
    for (int i = 0; i < 16; ++i) s[i] = in[i] ^ rk[i];
    for (int r = 1; r <= 14; ++r) {
        for (int i = 0; i < 16; ++i) s[i] = SBOX[s[i]];
        // ShiftRows
        uint8_t t = s[1]; s[1]=s[5]; s[5]=s[9]; s[9]=s[13]; s[13]=t;
        t = s[2]; s[2]=s[10]; s[10]=t; t=s[6]; s[6]=s[14]; s[14]=t;
        t = s[15]; s[15]=s[11]; s[11]=s[7]; s[7]=s[3]; s[3]=t;
        if (r < 14) {
            for (int c = 0; c < 4; ++c) {
                uint8_t a=s[c*4], b=s[c*4+1], cc=s[c*4+2], d=s[c*4+3];
                uint8_t h = a^b^cc^d;
                s[c*4]   ^= h ^ xtime(a^b);
                s[c*4+1] ^= h ^ xtime(b^cc);
                s[c*4+2] ^= h ^ xtime(cc^d);
                s[c*4+3] ^= h ^ xtime(d^a);
            }
        }
        for (int i = 0; i < 16; ++i) s[i] ^= rk[r*16 + i];
    }
    std::memcpy(out, s, 16);
}

void gf_mul(const uint8_t X[16], const uint8_t Y[16], uint8_t Z[16]) {
    uint8_t V[16];
    std::memset(Z, 0, 16);
    std::memcpy(V, Y, 16);
    for (int i = 0; i < 128; ++i) {
        if ((X[i >> 3] >> (7 - (i & 7))) & 1) {
            for (int j = 0; j < 16; ++j) Z[j] ^= V[j];
        }
        uint8_t lsb = V[15] & 1;
        for (int j = 15; j > 0; --j) V[j] = (V[j] >> 1) | ((V[j-1] & 1) << 7);
        V[0] >>= 1;
        if (lsb) V[0] ^= 0xe1;
    }
}

void ghash_compute(const uint8_t H[16], std::span<const uint8_t> aad, std::span<const uint8_t> ct, uint8_t out[16]) {
    uint8_t Y[16]{};
    auto feed = [&](std::span<const uint8_t> buf) {
        for (size_t off = 0; off < buf.size(); off += 16) {
            for (size_t i = 0; i < 16 && (off + i) < buf.size(); ++i) Y[i] ^= buf[off + i];
            uint8_t Z[16];
            gf_mul(Y, H, Z);
            std::memcpy(Y, Z, 16);
        }
    };
    feed(aad);
    feed(ct);
    uint8_t len_blk[16]{};
    uint64_t aad_bits = uint64_t(aad.size()) * 8ULL;
    uint64_t ct_bits = uint64_t(ct.size()) * 8ULL;
    for (int i = 0; i < 8; ++i) {
        len_blk[i] = (aad_bits >> (56 - i * 8)) & 0xFF;
        len_blk[8 + i] = (ct_bits >> (56 - i * 8)) & 0xFF;
    }
    for (int i = 0; i < 16; ++i) Y[i] ^= len_blk[i];
    gf_mul(Y, H, out);
}
} // namespace

std::vector<uint8_t> encrypt_spvault(
    std::span<const uint8_t> plaintext,
    const std::string& passphrase,
    std::span<const uint8_t> salt16,
    std::span<const uint8_t> nonce12
) {
    // Header: "SPV1" (4) + salt (16) + nonce (12) = 32 bytes AAD
    std::vector<uint8_t> out;
    out.reserve(32 + plaintext.size() + 16);
    out.insert(out.end(), {'S', 'P', 'V', '1'});
    out.insert(out.end(), salt16.begin(), salt16.begin() + 16);
    out.insert(out.end(), nonce12.begin(), nonce12.begin() + 12);

    auto key = derive_key_argon2id(passphrase, salt16);
    uint8_t rk[240]{};
    aes256_key_expand(key.data(), rk);

    uint8_t zero[16]{}, H[16]{};
    aes256_encrypt_block(rk, zero, H);

    uint8_t j0[16]{};
    std::memcpy(j0, nonce12.data(), 12);
    j0[15] = 1;
    uint8_t s0[16]{};
    aes256_encrypt_block(rk, j0, s0);

    std::vector<uint8_t> ct(plaintext.size());
    uint8_t ctr[16]{};
    std::memcpy(ctr, j0, 16);
    for (size_t off = 0; off < plaintext.size(); off += 16) {
        uint32_t c = (uint32_t(ctr[12])<<24)|(uint32_t(ctr[13])<<16)|(uint32_t(ctr[14])<<8)|ctr[15];
        ++c;
        ctr[12]=(c>>24)&0xFF; ctr[13]=(c>>16)&0xFF; ctr[14]=(c>>8)&0xFF; ctr[15]=c&0xFF;
        uint8_t ks[16]{};
        aes256_encrypt_block(rk, ctr, ks);
        for (size_t i = 0; i < 16 && (off + i) < plaintext.size(); ++i) {
            ct[off + i] = plaintext[off + i] ^ ks[i];
        }
    }

    uint8_t tag[16]{};
    ghash_compute(H, std::span<const uint8_t>(out.data(), 32), ct, tag);
    for (int i = 0; i < 16; ++i) tag[i] ^= s0[i];

    out.insert(out.end(), ct.begin(), ct.end());
    out.insert(out.end(), tag, tag + 16);

    secure_zero(key.data(), key.size());
    secure_zero(rk, sizeof(rk));
    return out;
}

bool decrypt_spvault(
    std::span<const uint8_t> blob,
    const std::string& passphrase,
    std::vector<uint8_t>& out_plaintext
) {
    if (blob.size() < 48) return false;
    if (blob[0] != 'S' || blob[1] != 'P' || blob[2] != 'V' || blob[3] != '1') return false;

    auto salt = blob.subspan(4, 16);
    auto nonce = blob.subspan(20, 12);
    auto aad = blob.subspan(0, 32);
    auto ct = blob.subspan(32, blob.size() - 48);
    auto tag = blob.subspan(blob.size() - 16, 16);

    auto key = derive_key_argon2id(passphrase, salt);
    uint8_t rk[240]{};
    aes256_key_expand(key.data(), rk);

    uint8_t zero[16]{}, H[16]{};
    aes256_encrypt_block(rk, zero, H);
    uint8_t j0[16]{};
    std::memcpy(j0, nonce.data(), 12);
    j0[15] = 1;
    uint8_t s0[16]{};
    aes256_encrypt_block(rk, j0, s0);

    uint8_t expected_tag[16]{};
    ghash_compute(H, aad, ct, expected_tag);
    for (int i = 0; i < 16; ++i) expected_tag[i] ^= s0[i];

    uint8_t diff = 0;
    for (int i = 0; i < 16; ++i) diff |= (expected_tag[i] ^ tag[i]);
    if (diff != 0) {
        secure_zero(key.data(), key.size());
        secure_zero(rk, sizeof(rk));
        return false;
    }

    out_plaintext.resize(ct.size());
    uint8_t ctr[16]{};
    std::memcpy(ctr, j0, 16);
    for (size_t off = 0; off < ct.size(); off += 16) {
        uint32_t c = (uint32_t(ctr[12])<<24)|(uint32_t(ctr[13])<<16)|(uint32_t(ctr[14])<<8)|ctr[15];
        ++c;
        ctr[12]=(c>>24)&0xFF; ctr[13]=(c>>16)&0xFF; ctr[14]=(c>>8)&0xFF; ctr[15]=c&0xFF;
        uint8_t ks[16]{};
        aes256_encrypt_block(rk, ctr, ks);
        for (size_t i = 0; i < 16 && (off + i) < ct.size(); ++i) {
            out_plaintext[off + i] = ct[off + i] ^ ks[i];
        }
    }

    secure_zero(key.data(), key.size());
    secure_zero(rk, sizeof(rk));
    return true;
}

} // namespace mahakosh
