#pragma once

#include <QString>

enum class Suit { Clubs, Diamonds, Hearts, Spades };
enum class Rank {
    Two = 2, Three, Four, Five, Six, Seven, Eight, Nine,
    Ten, Jack, Queen, King, Ace
};

class Card {
public:
    Card(Rank rank = Rank::Two, Suit suit = Suit::Clubs);

    Rank rank() const;
    Suit suit() const;
    int id() const;                 // 1..52
    QString toString() const;

private:
    Rank m_rank;
    Suit m_suit;
};
