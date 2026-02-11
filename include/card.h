#ifndef CARD_H
#define CARD_H

typedef enum { CLUBS, DIAMONDS, HEARTS, SPADES } Suit;

typedef enum {
    ACE = 1,
    TWO,
    THREE,
    FOUR,
    FIVE,
    SIX,
    SEVEN,
    EIGHT,
    NINE,
    TEN,
    JACK,
    QUEEN,
    KING,
    JOKER  /* used by initialize_deck_with_jokers; not used in Trash */
} Rank;

typedef struct {
    Rank rank;
    Suit suit;
} Card;

void initialize_deck(Card deck[52]);
void initialize_deck_with_jokers(Card deck[54]);
void shuffle_deck(Card deck[], int size);
Card draw_card(Card deck[], int *deck_size);
char *card_to_string(Card card);

#endif /* CARD_H */
