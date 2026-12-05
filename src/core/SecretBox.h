#pragma once

#include <QByteArray>
#include <QString>

#include <optional>

// Passphrase-based authenticated encryption: PBKDF2-HMAC-SHA256 for the keys,
// AES-256-CTR for the data, HMAC-SHA256 over everything (encrypt-then-MAC).
namespace SecretBox {

QByteArray seal(const QByteArray &plainText, const QString &passphrase);

// Empty when the passphrase is wrong or the data was damaged or tampered with.
std::optional<QByteArray> open(const QByteArray &sealed, const QString &passphrase);

}  // namespace SecretBox
