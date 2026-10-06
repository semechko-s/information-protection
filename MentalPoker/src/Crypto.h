#pragma once

#include <boost/multiprecision/cpp_int.hpp>
#include <QString>

using BigInt = boost::multiprecision::cpp_int;

class Crypto {
public:
    // Educational commutative encryption:
    // E_k(m) = m^k mod p
    static BigInt modPow(BigInt base, BigInt exponent, const BigInt& modulus);
    static BigInt gcd(BigInt a, BigInt b);
    static BigInt modInverse(const BigInt& a, const BigInt& m);

    static BigInt encrypt(const BigInt& message,
                          const BigInt& key,
                          const BigInt& prime);

    static BigInt decrypt(const BigInt& ciphertext,
                          const BigInt& inverseKey,
                          const BigInt& prime);

    static BigInt randomCoprimeKey(const BigInt& phi);
    static QString sha256(const QByteArray& data);
};
