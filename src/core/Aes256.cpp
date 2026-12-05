#include "Aes256.h"

#include <bit>

namespace {

constexpr int ColumnCount = 4;
constexpr int KeyWords = 8;
constexpr uint8_t ReductionPolynomial = 0x1B;
constexpr uint8_t SboxOffset = 0x63;
constexpr uint8_t InverseStepPolynomial = 0x09;
constexpr uint8_t HighBit = 0x80;

uint8_t multiplyByTwo(uint8_t value) {
  return static_cast<uint8_t>((value << 1) ^ ((value & HighBit) ? ReductionPolynomial : 0));
}

// Builds the substitution table from its definition (multiplicative inverse, then an affine map).
std::array<uint8_t, 256> buildSbox() {
  std::array<uint8_t, 256> sbox{};
  uint8_t power = 1;
  uint8_t inverse = 1;
  do {
    power = static_cast<uint8_t>(power ^ multiplyByTwo(power));

    inverse = static_cast<uint8_t>(inverse ^ (inverse << 1));
    inverse = static_cast<uint8_t>(inverse ^ (inverse << 2));
    inverse = static_cast<uint8_t>(inverse ^ (inverse << 4));
    if (inverse & HighBit)
      inverse ^= InverseStepPolynomial;

    const uint8_t mixed = static_cast<uint8_t>(inverse ^ std::rotl(inverse, 1) ^ std::rotl(inverse, 2) ^
                                               std::rotl(inverse, 3) ^ std::rotl(inverse, 4));
    sbox[power] = mixed ^ SboxOffset;
  } while (power != 1);
  sbox[0] = SboxOffset;
  return sbox;
}

const std::array<uint8_t, 256> &sbox() {
  static const std::array<uint8_t, 256> table = buildSbox();
  return table;
}

uint32_t substituteWord(uint32_t word) {
  const auto &table = sbox();
  return (uint32_t(table[word >> 24]) << 24) | (uint32_t(table[(word >> 16) & 0xFF]) << 16) |
         (uint32_t(table[(word >> 8) & 0xFF]) << 8) | uint32_t(table[word & 0xFF]);
}

void incrementCounter(std::array<uint8_t, Aes256::BlockSize> &counter) {
  for (int i = Aes256::BlockSize - 1; i >= 0; --i) {
    if (++counter[i] != 0)
      return;
  }
}

}  // namespace

Aes256::Aes256(const QByteArray &key) {
  Q_ASSERT(key.size() == KeySize);
  for (int i = 0; i < KeyWords; ++i) {
    m_roundKeys[i] = (uint32_t(uint8_t(key[4 * i])) << 24) | (uint32_t(uint8_t(key[4 * i + 1])) << 16) |
                     (uint32_t(uint8_t(key[4 * i + 2])) << 8) | uint32_t(uint8_t(key[4 * i + 3]));
  }
  uint8_t roundConstant = 1;
  for (int i = KeyWords; i < RoundKeyWords; ++i) {
    uint32_t word = m_roundKeys[i - 1];
    if (i % KeyWords == 0) {
      word = substituteWord(std::rotl(word, 8)) ^ (uint32_t(roundConstant) << 24);
      roundConstant = multiplyByTwo(roundConstant);
    } else if (i % KeyWords == 4) {
      word = substituteWord(word);
    }
    m_roundKeys[i] = m_roundKeys[i - KeyWords] ^ word;
  }
}

void Aes256::addRoundKey(Block &state, int round) const {
  for (int column = 0; column < ColumnCount; ++column) {
    const uint32_t word = m_roundKeys[ColumnCount * round + column];
    for (int row = 0; row < ColumnCount; ++row)
      state[ColumnCount * column + row] ^= uint8_t(word >> (24 - 8 * row));
  }
}

Aes256::Block Aes256::encryptBlock(const Block &input) const {
  const auto &table = sbox();
  Block state = input;
  addRoundKey(state, 0);

  for (int round = 1; round <= Rounds; ++round) {
    for (auto &byte : state)
      byte = table[byte];

    Block shifted;
    for (int column = 0; column < ColumnCount; ++column) {
      for (int row = 0; row < ColumnCount; ++row)
        shifted[ColumnCount * column + row] = state[ColumnCount * ((column + row) % ColumnCount) + row];
    }
    state = shifted;

    if (round != Rounds) {
      for (int column = 0; column < ColumnCount; ++column) {
        uint8_t *bytes = &state[ColumnCount * column];
        const uint8_t a0 = bytes[0], a1 = bytes[1], a2 = bytes[2], a3 = bytes[3];
        bytes[0] = multiplyByTwo(a0) ^ (multiplyByTwo(a1) ^ a1) ^ a2 ^ a3;
        bytes[1] = a0 ^ multiplyByTwo(a1) ^ (multiplyByTwo(a2) ^ a2) ^ a3;
        bytes[2] = a0 ^ a1 ^ multiplyByTwo(a2) ^ (multiplyByTwo(a3) ^ a3);
        bytes[3] = (multiplyByTwo(a0) ^ a0) ^ a1 ^ a2 ^ multiplyByTwo(a3);
      }
    }
    addRoundKey(state, round);
  }
  return state;
}

QByteArray Aes256::applyCounterMode(const QByteArray &nonce, const QByteArray &data) const {
  Q_ASSERT(nonce.size() == BlockSize);
  Block counter;
  std::copy(nonce.begin(), nonce.end(), counter.begin());

  QByteArray output = data;
  for (qsizetype offset = 0; offset < output.size(); offset += BlockSize) {
    const Block keystream = encryptBlock(counter);
    const qsizetype length = qMin<qsizetype>(BlockSize, output.size() - offset);
    for (qsizetype i = 0; i < length; ++i)
      output[offset + i] = char(uint8_t(output[offset + i]) ^ keystream[i]);
    incrementCounter(counter);
  }
  return output;
}
