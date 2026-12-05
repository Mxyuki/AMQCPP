#pragma once

#include <QByteArray>

#include <array>
#include <cstdint>

// AES-256 in counter mode. Qt ships no cipher, and a vault must work the same on every platform.
class Aes256 {
public:
  static constexpr int KeySize = 32;
  static constexpr int BlockSize = 16;

  explicit Aes256(const QByteArray &key);

  // Encrypting and decrypting are the same operation in counter mode.
  QByteArray applyCounterMode(const QByteArray &nonce, const QByteArray &data) const;

private:
  static constexpr int Rounds = 14;
  static constexpr int RoundKeyWords = 4 * (Rounds + 1);

  using Block = std::array<uint8_t, BlockSize>;

  Block encryptBlock(const Block &input) const;
  void addRoundKey(Block &state, int round) const;

  std::array<uint32_t, RoundKeyWords> m_roundKeys{};
};
