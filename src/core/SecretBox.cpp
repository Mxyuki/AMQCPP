#include "SecretBox.h"

#include <QCryptographicHash>
#include <QMessageAuthenticationCode>
#include <QPasswordDigestor>
#include <QRandomGenerator>

#include "Aes256.h"

namespace {

constexpr auto Magic = "AMQV";
constexpr char FormatVersion = 1;
constexpr int MagicSize = 4;
constexpr int SaltSize = 16;
constexpr int NonceSize = Aes256::BlockSize;
constexpr int MacSize = 32;
constexpr int IterationsSize = 4;
constexpr int HeaderSize = MagicSize + 1 + IterationsSize + SaltSize + NonceSize;
constexpr quint32 KeyDerivationIterations = 200000;
constexpr quint32 MaxAcceptedIterations = 5000000;
constexpr auto HashAlgorithm = QCryptographicHash::Sha256;

struct Keys {
  QByteArray encryption;
  QByteArray authentication;
};

QByteArray randomBytes(int size) {
  QByteArray bytes(size, Qt::Uninitialized);
  QRandomGenerator::system()->fillRange(reinterpret_cast<quint32 *>(bytes.data()), size / 4);
  return bytes;
}

Keys deriveKeys(const QString &passphrase, const QByteArray &salt, quint32 iterations) {
  const QByteArray material = QPasswordDigestor::deriveKeyPbkdf2(
      HashAlgorithm, passphrase.toUtf8(), salt, iterations, Aes256::KeySize + MacSize);
  return {material.left(Aes256::KeySize), material.mid(Aes256::KeySize)};
}

QByteArray computeMac(const Keys &keys, const QByteArray &authenticated) {
  return QMessageAuthenticationCode::hash(authenticated, keys.authentication, HashAlgorithm);
}

bool equalInConstantTime(const QByteArray &left, const QByteArray &right) {
  if (left.size() != right.size())
    return false;
  char difference = 0;
  for (qsizetype i = 0; i < left.size(); ++i)
    difference |= left[i] ^ right[i];
  return difference == 0;
}

QByteArray encodeIterations(quint32 iterations) {
  QByteArray bytes(IterationsSize, Qt::Uninitialized);
  for (int i = 0; i < IterationsSize; ++i)
    bytes[i] = char(iterations >> (8 * (IterationsSize - 1 - i)));
  return bytes;
}

quint32 decodeIterations(const QByteArray &bytes) {
  quint32 iterations = 0;
  for (char byte : bytes)
    iterations = (iterations << 8) | uint8_t(byte);
  return iterations;
}

}  // namespace

QByteArray SecretBox::seal(const QByteArray &plainText, const QString &passphrase) {
  const QByteArray salt = randomBytes(SaltSize);
  const QByteArray nonce = randomBytes(NonceSize);
  const Keys keys = deriveKeys(passphrase, salt, KeyDerivationIterations);

  QByteArray sealed = QByteArray(Magic, MagicSize) + FormatVersion + encodeIterations(KeyDerivationIterations) +
                      salt + nonce + Aes256(keys.encryption).applyCounterMode(nonce, plainText);
  return sealed + computeMac(keys, sealed);
}

std::optional<QByteArray> SecretBox::open(const QByteArray &sealed, const QString &passphrase) {
  if (sealed.size() < HeaderSize + MacSize || !sealed.startsWith(QByteArray(Magic, MagicSize)) ||
      sealed[MagicSize] != FormatVersion)
    return std::nullopt;

  int offset = MagicSize + 1;
  const quint32 iterations = decodeIterations(sealed.mid(offset, IterationsSize));
  if (iterations == 0 || iterations > MaxAcceptedIterations)
    return std::nullopt;
  offset += IterationsSize;
  const QByteArray salt = sealed.mid(offset, SaltSize);
  offset += SaltSize;
  const QByteArray nonce = sealed.mid(offset, NonceSize);
  offset += NonceSize;

  const Keys keys = deriveKeys(passphrase, salt, iterations);
  const QByteArray authenticated = sealed.left(sealed.size() - MacSize);
  if (!equalInConstantTime(computeMac(keys, authenticated), sealed.right(MacSize)))
    return std::nullopt;

  const QByteArray cipherText = sealed.mid(offset, sealed.size() - MacSize - offset);
  return Aes256(keys.encryption).applyCounterMode(nonce, cipherText);
}
