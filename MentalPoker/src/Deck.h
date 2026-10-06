#pragma once

#include "Card.h"
#include <vector>

class Deck {
public:
    Deck();

    void create();
    void shuffle();
    Card take();
    int size() const;
    const std::vector<Card>& cards() const;

private:
    std::vector<Card> m_cards;
};
