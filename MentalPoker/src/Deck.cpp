#include "Deck.h"
#include <algorithm>
#include <random>
#include <stdexcept>

Deck::Deck() { create(); }

void Deck::create() {
    m_cards.clear();
    for (int suit = 0; suit < 4; ++suit)
        for (int rank = 2; rank <= 14; ++rank)
            m_cards.emplace_back(
                static_cast<Rank>(rank),
                static_cast<Suit>(suit)
            );
}

void Deck::shuffle() {
    std::random_device rd;
    std::mt19937_64 gen(rd());
    std::shuffle(m_cards.begin(), m_cards.end(), gen);
}

Card Deck::take() {
    if (m_cards.empty())
        throw std::runtime_error("Deck is empty");
    Card c = m_cards.back();
    m_cards.pop_back();
    return c;
}

int Deck::size() const { return static_cast<int>(m_cards.size()); }
const std::vector<Card>& Deck::cards() const { return m_cards; }
