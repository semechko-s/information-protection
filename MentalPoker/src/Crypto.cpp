#include "Crypto.h"

#include <openssl/sha.h>
#include <QRandomGenerator>
#include <QByteArray>
#include <stdexcept>

BigInt Crypto::modPow(BigInt base, BigInt exponent, const BigInt& modulus) {
    BigInt result = 1;
    base %= modulus;

    while (exponent > 0) {
        if ((exponent & 1) != 0)
            result = (result * base) % modulus;

        base = (base * base) % modulus;
        exponent >>= 1;
    }
    return result;
}

BigInt Crypto::gcd(BigInt a, BigInt b) {
    while (b != 0) {
        BigInt t = a % b;
        a = b;
        b = t;
    }
    return a;
}

BigInt Crypto::modInverse(const BigInt& a, const BigInt& m) {
    BigInt oldR = a, r = m;
    BigInt oldS = 1, s = 0;

    while (r != 0) {
        BigInt q = oldR / r;

        BigInt tr = oldR - q * r;
        oldR = r;
        r = tr;

        BigInt ts = oldS - q * s;
        oldS = s;
        s = ts;
    }

    if (oldR != 1)
        throw std::runtime_error("Modular inverse does not exist");

    oldS %= m;
    if (oldS < 0)
        oldS += m;

    return oldS;
}

BigInt Crypto::encrypt(const BigInt& message,
                       const BigInt& key,
                       const BigInt& prime) {
    return modPow(message, key, prime);
}

BigInt Crypto::decrypt(const BigInt& ciphertext,
                       const BigInt& inverseKey,
                       const BigInt& prime) {
    return modPow(ciphertext, inverseKey, prime);
}

BigInt Crypto::randomCoprimeKey(const BigInt& phi) {
    // The educational prime below has phi = p-1 = 1000000006.
    // We generate a random 64-bit value and reduce it modulo phi.
    while (true) {
        quint64 raw = QRandomGenerator::system()->generate64();
        BigInt k = BigInt(raw % 900000000ULL + 1000001ULL);
        k %= phi;
        if (k < 3) k += 3;

        if (gcd(k, phi) == 1)
            return k;
    }
}

QString Crypto::sha256(const QByteArray& data) {
    unsigned char hash[SHA256_DIGEST_LENGTH];
    SHA256(
        reinterpret_cast<const unsigned char*>(data.constData()),
        static_cast<size_t>(data.size()),
        hash
    );

    QString result;
    result.reserve(SHA256_DIGEST_LENGTH * 2);

    for (unsigned char c : hash)
        result += QString("%1").arg(c, 2, 16, QChar('0'));

    return result;
}
