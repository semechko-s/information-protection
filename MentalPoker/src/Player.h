#pragma once

#include "Card.h"
#include "Crypto.h"

#include <QString>
#include <vector>

class Player {
public:
    Player(int id, const QString& name);

    int id() const;
    QString name() const;

    void generateKeys(const BigInt& prime);

    const BigInt& privateKey() const;
    const BigInt& inverseKey() const;

    void addCard(const Card& card);
    void clearCards();
    const std::vector<Card>& cards() const;

    QString commitment() const;
    QString nonce() const;
    void createCommitment();

    bool verifyCommitment() const;

private:
    int m_id;
    QString m_name;
    BigInt m_privateKey;
    BigInt m_inverseKey;

    std::vector<Card> m_cards;

    QString m_nonce;
    QString m_commitment;
};
