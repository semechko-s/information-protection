#include "Player.h"
#include <QRandomGenerator>

Player::Player(int id, const QString& name)
    : m_id(id), m_name(name) {}

int Player::id() const { return m_id; }
QString Player::name() const { return m_name; }

void Player::generateKeys(const BigInt& prime) {
    m_privateKey = Crypto::randomCoprimeKey(prime - 1);
    m_inverseKey = Crypto::modInverse(m_privateKey, prime - 1);
}

const BigInt& Player::privateKey() const { return m_privateKey; }
const BigInt& Player::inverseKey() const { return m_inverseKey; }

void Player::addCard(const Card& card) { m_cards.push_back(card); }
void Player::clearCards() { m_cards.clear(); }
const std::vector<Card>& Player::cards() const { return m_cards; }

void Player::createCommitment() {
    QByteArray seed = QByteArray::number(QRandomGenerator::system()->generate64(), 16);
    m_nonce = QString::fromLatin1(seed);

    QByteArray material =
        QByteArray::fromStdString(m_privateKey.convert_to<std::string>());
    material += "|";
    material += m_nonce.toUtf8();

    m_commitment = Crypto::sha256(material);
}

QString Player::commitment() const { return m_commitment; }
QString Player::nonce() const { return m_nonce; }

bool Player::verifyCommitment() const {
    QByteArray material =
        QByteArray::fromStdString(m_privateKey.convert_to<std::string>());
    material += "|";
    material += m_nonce.toUtf8();

    return Crypto::sha256(material) == m_commitment;
}
