#include "card.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

void initialize_deck(Card deck[52]) {
    int i = 0;
    for (int s = CLUBS; s <= SPADES; s++) {
        for (int r = ACE; r <= KING; r++) {
            deck[i].rank = (Rank)r;
            deck[i].suit = (Suit)s;
            i++;
        }
    }
}

void initialize_deck_with_jokers(Card deck[54]) {
    initialize_deck(deck);
    deck[52].rank = JOKER;
    deck[52].suit = CLUBS;
    deck[53].rank = JOKER;
    deck[53].suit = DIAMONDS;
}

/* Fisher-Yates shuffle */
void shuffle_deck(Card deck[], int size) {
    for (int i = size - 1; i > 0; i--) {
        int j = rand() % (i + 1);
        Card tmp = deck[i];
        deck[i] = deck[j];
        deck[j] = tmp;
    }
}

Card draw_card(Card deck[], int *deck_size) {
    /* Caller must ensure deck_size > 0 before calling */
    (*deck_size)--;
    return deck[*deck_size];
}

/* Returns a static string — do not free, not thread-safe */
char *card_to_string(Card card) {
    static char buf[8];

    const char *rank_str;
    switch (card.rank) {
        case ACE:   rank_str = "A";  break;
        case TWO:   rank_str = "2";  break;
        case THREE: rank_str = "3";  break;
        case FOUR:  rank_str = "4";  break;
        case FIVE:  rank_str = "5";  break;
        case SIX:   rank_str = "6";  break;
        case SEVEN: rank_str = "7";  break;
        case EIGHT: rank_str = "8";  break;
        case NINE:  rank_str = "9";  break;
        case TEN:   rank_str = "10"; break;
        case JACK:  rank_str = "J";  break;
        case QUEEN: rank_str = "Q";  break;
        case KING:  rank_str = "K";  break;
        case JOKER: rank_str = "JK"; break;
        default:    rank_str = "?";  break;
    }

    const char *suit_str;
    switch (card.suit) {
        case CLUBS:    suit_str = "C"; break;
        case DIAMONDS: suit_str = "D"; break;
        case HEARTS:   suit_str = "H"; break;
        case SPADES:   suit_str = "S"; break;
        default:       suit_str = "?"; break;
    }

    snprintf(buf, sizeof(buf), "%s%s", rank_str, suit_str);
    return buf;
}
