#include "arvion/chain/merkle.hpp"

#include <algorithm>
#include <array>
#include <vector>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <bcrypt.h>
#else
#include <openssl/evp.h>
#endif

namespace arvion::chain {
namespace {

std::optional<Hash256> sha256(std::span<const std::uint8_t> bytes) {
    Hash256 digest{};
#ifdef _WIN32
    BCRYPT_ALG_HANDLE algorithm = nullptr;
    BCRYPT_HASH_HANDLE hash = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(
        &algorithm, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
    if (status < 0) return std::nullopt;
    status = BCryptCreateHash(algorithm, &hash, nullptr, 0, nullptr, 0, 0);
    if (status >= 0 && !bytes.empty())
        status = BCryptHashData(hash, const_cast<PUCHAR>(bytes.data()),
                                static_cast<ULONG>(bytes.size()), 0);
    if (status >= 0)
        status = BCryptFinishHash(hash, digest.data(),
                                  static_cast<ULONG>(digest.size()), 0);
    if (hash != nullptr) BCryptDestroyHash(hash);
    BCryptCloseAlgorithmProvider(algorithm, 0);
    if (status < 0) return std::nullopt;
#else
    EVP_MD_CTX* context = EVP_MD_CTX_new();
    if (context == nullptr) return std::nullopt;
    unsigned int length = 0;
    const bool ok = EVP_DigestInit_ex(context, EVP_sha256(), nullptr) == 1 &&
                    EVP_DigestUpdate(context, bytes.data(), bytes.size()) == 1 &&
                    EVP_DigestFinal_ex(context, digest.data(), &length) == 1 &&
                    length == digest.size();
    EVP_MD_CTX_free(context);
    if (!ok) return std::nullopt;
#endif
    return digest;
}

std::optional<Hash256> sha256d(std::span<const std::uint8_t> bytes) {
    const auto first = sha256(bytes);
    if (!first) return std::nullopt;
    return sha256(*first);
}

} // namespace

std::optional<MerkleResult>
compute_merkle_root(std::span<const Hash256> transaction_ids) {
    if (transaction_ids.empty() ||
        transaction_ids.size() > kMaximumMerkleLeaves) {
        return std::nullopt;
    }

    std::vector<Hash256> level(transaction_ids.begin(), transaction_ids.end());
    bool mutated = false;
    while (level.size() > 1) {
        for (std::size_t i = 0; i + 1 < level.size(); i += 2) {
            if (level[i] == level[i + 1]) mutated = true;
        }
        if ((level.size() & 1U) != 0U) level.push_back(level.back());

        std::vector<Hash256> next;
        next.reserve(level.size() / 2);
        for (std::size_t i = 0; i < level.size(); i += 2) {
            std::array<std::uint8_t, 64> pair{};
            std::copy(level[i].begin(), level[i].end(), pair.begin());
            std::copy(level[i + 1].begin(), level[i + 1].end(),
                      pair.begin() + 32);
            const auto parent = sha256d(pair);
            if (!parent) return std::nullopt;
            next.push_back(*parent);
        }
        level = std::move(next);
    }
    return MerkleResult{level.front(), mutated};
}

} // namespace arvion::chain
