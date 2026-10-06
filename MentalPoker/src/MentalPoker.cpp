#include "MentalPoker.h"

#include <algorithm>
#include <random>
#include <set>
#include <stdexcept>

const BigInt MentalPoker::PRIME = BigInt("1000000007");

MentalPoker::MentalPoker(int playerCount)
    : m_playerCount(playerCount) {
    if (m_playerCount < 2)
        m_playerCount = 2;
    reset();
}

void MentalPoker::reset() {
    m_deck.create();
    m_players.clear();
    m_communityCards.clear();
    m_encryptedDeck.clear();
    m_dealtCipherCards.clear();
    m_log.clear();

    initializePlayers();
}

void MentalPoker::initializePlayers() {
    for (int i = 0; i < m_playerCount; ++i) {
        Player p(i, QString("Player %1").arg(i + 1));
        p.generateKeys(PRIME);
        p.createCommitment();
        m_players.push_back(p);

        m_log << QString("[KEY] %1 generated a private key.")
                     .arg(p.name());
        m_log << QString("[COMMIT] %1 commitment: %2")
                     .arg(p.name(), p.commitment());
    }
}

void MentalPoker::encryptDeckForEachPlayer() {
    m_encryptedDeck.clear();

    // Card IDs are 1..52, never zero.
    for (const Card& card : m_deck.cards()) {
        m_encryptedDeck.push_back(
            { BigInt(card.id()), card.id() }
        );
    }

    for (const Player& player : m_players) {
        for (auto& c : m_encryptedDeck)
            c.value = Crypto::encrypt(c.value, player.privateKey(), PRIME);

        m_log << QString("[ENCRYPT] Deck encrypted by %1.")
                     .arg(player.name());
    }
}

void MentalPoker::shuffleEncryptedDeck() {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::shuffle(m_encryptedDeck.begin(), m_encryptedDeck.end(), gen);

    m_log << "[SHUFFLE] Encrypted deck shuffled.";
}

void MentalPoker::dealEncryptedCards() {
    // We deal encrypted positions. The original ID is kept internally
    // only to simulate the trusted protocol and verify the final result.
    // In a real distributed implementation it would not be visible
    // to any single participant.
    m_dealtCipherCards.clear();

    // Hole cards: 2 per player.
    for (int round = 0; round < 2; ++round) {
        for (int i = 0; i < m_playerCount; ++i) {
            m_dealtCipherCards.push_back(m_encryptedDeck.back());
            m_encryptedDeck.pop_back();
        }
    }

    // Burn + flop
    m_encryptedDeck.pop_back();
    for (int i = 0; i < 3; ++i) {
        m_dealtCipherCards.push_back(m_encryptedDeck.back());
        m_encryptedDeck.pop_back();
    }

    // Burn + turn
    m_encryptedDeck.pop_back();
    m_dealtCipherCards.push_back(m_encryptedDeck.back());
    m_encryptedDeck.pop_back();

    // Burn + river
    m_encryptedDeck.pop_back();
    m_dealtCipherCards.push_back(m_encryptedDeck.back());
    m_encryptedDeck.pop_back();

    m_log << QString("[DEAL] %1 hole cards + 5 community cards dealt.")
                 .arg(m_playerCount * 2);
}

bool MentalPoker::revealCards() {
    // Every layer is removed using the inverse exponent.
    std::vector<int> revealedIds;

    for (auto& dealt : m_dealtCipherCards) {
        BigInt value = dealt.value;

        for (const Player& player : m_players)
            value = Crypto::decrypt(value, player.inverseKey(), PRIME);

        const int id = value.convert_to<int>();

        if (id < 1 || id > 52)
            return false;

        revealedIds.push_back(id);
    }

    // First 2*N are hole cards.
    int pos = 0;
    for (int i = 0; i < m_playerCount; ++i) {
        for (int j = 0; j < 2; ++j) {
            int id = revealedIds[pos++];
            int zeroBased = id - 1;
            Rank rank = static_cast<Rank>(zeroBased % 13 + 2);
            Suit suit = static_cast<Suit>(zeroBased / 13);
            m_players[i].addCard(Card(rank, suit));
        }
    }

    // Remaining 5 are community cards.
    m_communityCards.clear();
    while (pos < static_cast<int>(revealedIds.size())) {
        int id = revealedIds[pos++];
        int zeroBased = id - 1;
        Rank rank = static_cast<Rank>(zeroBased % 13 + 2);
        Suit suit = static_cast<Suit>(zeroBased / 13);
        m_communityCards.emplace_back(rank, suit);
    }

    m_log << "[REVEAL] All encryption layers removed.";
    return verifyUniqueCards();
}

bool MentalPoker::verifyUniqueCards() const {
    std::set<int> ids;

    for (const auto& p : m_players)
        for (const auto& c : p.cards())
            ids.insert(c.id());

    for (const auto& c : m_communityCards)
        ids.insert(c.id());

    return ids.size() ==
           static_cast<size_t>(m_playerCount * 2 + 5);
}

bool MentalPoker::runProtocol() {
    reset();

    m_log << "=== MENTAL POKER PROTOCOL ===";
    m_log << QString("Players: %1").arg(m_playerCount);
    m_log << QString("Prime p: %1").arg(QString::fromStdString(PRIME.convert_to<std::string>()));

    encryptDeckForEachPlayer();
    shuffleEncryptedDeck();
    dealEncryptedCards();

    const bool revealOk = revealCards();
    const bool commitOk = commitmentsValid();
    const bool cardsOk = revealOk && cardsValid();

    m_log << QString("[VERIFY] Commitments: %1")
                 .arg(commitOk ? "OK" : "FAILED");
    m_log << QString("[VERIFY] Card uniqueness/range: %1")
                 .arg(cardsOk ? "OK" : "FAILED");

    if (commitOk && cardsOk)
        m_log << "=== PROTOCOL FINISHED: FAIRNESS CHECK PASSED ===";
    else
        m_log << "=== PROTOCOL FAILED ===";

    return commitOk && cardsOk;
}

bool MentalPoker::commitmentsValid() const {
    for (const Player& p : m_players)
        if (!p.verifyCommitment())
            return false;
    return true;
}

bool MentalPoker::cardsValid() const {
    return verifyUniqueCards() &&
           m_communityCards.size() == 5;
}

const std::vector<Player>& MentalPoker::players() const {
    return m_players;
}

const std::vector<Card>& MentalPoker::communityCards() const {
    return m_communityCards;
}

QStringList MentalPoker::log() const {
    return m_log;
}
