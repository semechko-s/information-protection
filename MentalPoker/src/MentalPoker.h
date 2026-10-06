#pragma once

#include "Deck.h"
#include "Player.h"

#include <vector>
#include <QStringList>

class MentalPoker {
public:
    explicit MentalPoker(int playerCount);

    void reset();
    bool runProtocol();

    const std::vector<Player>& players() const;
    const std::vector<Card>& communityCards() const;

    QStringList log() const;
    bool commitmentsValid() const;
    bool cardsValid() const;

private:
    static const BigInt PRIME;

    int m_playerCount;
    Deck m_deck;
    std::vector<Player> m_players;
    std::vector<Card> m_communityCards;
    QStringList m_log;

    struct CipherCard {
        BigInt value;
        int originalId;
    };

    std::vector<CipherCard> m_encryptedDeck;
    std::vector<CipherCard> m_dealtCipherCards;

    void initializePlayers();
    void encryptDeckForEachPlayer();
    void shuffleEncryptedDeck();
    void dealEncryptedCards();
    bool revealCards();
    bool verifyUniqueCards() const;
};
