#include "Card.h"

Card::Card(Rank rank, Suit suit) : m_rank(rank), m_suit(suit) {}

Rank Card::rank() const { return m_rank; }
Suit Card::suit() const { return m_suit; }

int Card::id() const {
    const int rankId = static_cast<int>(m_rank) - 2;
    const int suitId = static_cast<int>(m_suit);
    return suitId * 13 + rankId + 1;
}

QString Card::toString() const {
    static const QString ranks[] = {
        "2","3","4","5","6","7","8","9","10","J","Q","K","A"
    };
    static const QString suits[] = {"♣","♦","♥","♠"};

    return ranks[static_cast<int>(m_rank) - 2]
         + suits[static_cast<int>(m_suit)];
}
