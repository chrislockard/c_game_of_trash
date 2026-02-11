/*
 * Trash (a.k.a. Garbage) card game
 *
 * Rules: https://bicyclecards.com/how-to-play/trash
 *
 * Supports 2-6 players (human or CPU).
 * Number of decks scales with player count:
 *   2 players  -> 1 deck (52 cards)
 *   3-4 players -> 2 decks (104 cards)
 *   5-6 players -> 3 decks (156 cards)
 */

#include "card.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* -------------------------------------------------------------------------
 * Constants & limits
 * ---------------------------------------------------------------------- */
#define MAX_PLAYERS      6
#define MAX_SLOTS       10   /* starting slots per player */
#define MAX_DECKS        3
#define MAX_STOCK      (MAX_DECKS * 52)
#define MAX_DISCARD    (MAX_DECKS * 52)
#define INPUT_BUF_SIZE  16

/* -------------------------------------------------------------------------
 * Types
 * ---------------------------------------------------------------------- */
typedef enum { FACE_DOWN, FACE_UP } CardState;

typedef struct {
    Card     card;
    CardState state;
} Slot;

typedef struct {
    char name[32];
    Slot slots[MAX_SLOTS];
    int  num_slots;   /* active slots this round (shrinks each win) */
    int  is_cpu;
} Player;

/* -------------------------------------------------------------------------
 * Global game state (kept local to main to avoid global mutable state)
 * ---------------------------------------------------------------------- */
typedef struct {
    Card stock[MAX_STOCK];
    int  stock_size;

    Card discard[MAX_DISCARD];
    int  discard_size;

    Player players[MAX_PLAYERS];
    int    num_players;
    int    num_decks;
} GameState;

/* -------------------------------------------------------------------------
 * Forward declarations
 * ---------------------------------------------------------------------- */
static void    setup_round(GameState *g);
static int     play_round(GameState *g);   /* returns index of winner, -1 if none */
static void    play_turn(GameState *g, int player_idx, int *round_over, int *winner);
static void    try_place_card(GameState *g, int player_idx, Card card,
                               int *round_over, int *winner);
static void    discard_card(GameState *g, Card card);
static void    refill_stock_from_discard(GameState *g);
static Card    cpu_choose_draw(const GameState *g, int player_idx);
static void    display_board(const GameState *g, int current_player);
static void    display_player_row(const Player *p, int is_current);
static int     slot_complete(const Player *p);
static int     read_int_in_range(int lo, int hi);
static void    safe_read_line(char *buf, size_t buf_size);

/* -------------------------------------------------------------------------
 * Entry point
 * ---------------------------------------------------------------------- */
int main(void) {
    srand((unsigned int)time(NULL));

    printf("=== TRASH (Garbage) Card Game ===\n\n");

    /* --- Determine number of players --- */
    printf("How many players? (2-6): ");
    int num_players = read_int_in_range(2, MAX_PLAYERS);

    /* --- Determine number of decks --- */
    int num_decks;
    if (num_players <= 2)      num_decks = 1;
    else if (num_players <= 4) num_decks = 2;
    else                       num_decks = 3;

    GameState g;
    memset(&g, 0, sizeof(g));
    g.num_players = num_players;
    g.num_decks   = num_decks;

    /* --- Name each player --- */
    for (int i = 0; i < num_players; i++) {
        printf("Player %d — enter name (or press Enter for 'CPU'): ", i + 1);
        char buf[INPUT_BUF_SIZE];
        safe_read_line(buf, sizeof(buf));

        if (buf[0] == '\0') {
            snprintf(g.players[i].name, sizeof(g.players[i].name), "CPU%d", i + 1);
            g.players[i].is_cpu = 1;
        } else {
            /* Copy at most 31 printable characters, reject control chars */
            int out = 0;
            for (int j = 0; buf[j] != '\0' && out < 31; j++) {
                if (isprint((unsigned char)buf[j])) {
                    g.players[i].name[out++] = buf[j];
                }
            }
            g.players[i].name[out] = '\0';
            if (out == 0) {
                snprintf(g.players[i].name, sizeof(g.players[i].name), "Player%d", i + 1);
            }
            g.players[i].is_cpu = 0;
        }
        g.players[i].num_slots = MAX_SLOTS;
    }

    /* --- Play until someone wins the whole game --- */
    int overall_winner = -1;
    int round_num = 1;

    while (overall_winner < 0) {
        printf("\n========== ROUND %d ==========\n", round_num++);
        setup_round(&g);
        int winner = play_round(&g);

        if (winner >= 0) {
            Player *w = &g.players[winner];
            printf("\n*** %s wins the round! ***\n", w->name);
            w->num_slots--;
            if (w->num_slots == 0) {
                overall_winner = winner;
            } else {
                printf("%s now needs to fill %d slot(s) next round.\n",
                       w->name, w->num_slots);
            }
        }
    }

    printf("\n========================================\n");
    printf("  %s wins the GAME!\n", g.players[overall_winner].name);
    printf("========================================\n");
    return 0;
}

/* -------------------------------------------------------------------------
 * Round setup: build & shuffle combined deck, deal 10 face-down cards each
 * ---------------------------------------------------------------------- */
static void setup_round(GameState *g) {
    /* Build stock from num_decks standard decks */
    g->stock_size = 0;
    for (int d = 0; d < g->num_decks; d++) {
        Card tmp[52];
        initialize_deck(tmp);
        for (int i = 0; i < 52; i++) {
            g->stock[g->stock_size++] = tmp[i];
        }
    }
    shuffle_deck(g->stock, g->stock_size);

    g->discard_size = 0;

    /* Deal num_slots face-down cards to each player */
    for (int i = 0; i < g->num_players; i++) {
        Player *p = &g->players[i];
        for (int s = 0; s < p->num_slots; s++) {
            p->slots[s].card  = draw_card(g->stock, &g->stock_size);
            p->slots[s].state = FACE_DOWN;
        }
    }
}

/* -------------------------------------------------------------------------
 * Play one round; returns index of the player who completed their layout,
 * or -1 if the game ended without a winner (shouldn't happen).
 * ---------------------------------------------------------------------- */
static int play_round(GameState *g) {
    int current = 0;
    int round_over = 0;
    int winner = -1;

    while (!round_over) {
        display_board(g, current);
        play_turn(g, current, &round_over, &winner);
        if (!round_over) {
            current = (current + 1) % g->num_players;
        }
    }
    return winner;
}

/* -------------------------------------------------------------------------
 * One player's turn.
 * ---------------------------------------------------------------------- */
static void play_turn(GameState *g, int player_idx, int *round_over, int *winner) {
    Player *p = &g->players[player_idx];
    printf("\n--- %s's turn ---\n", p->name);

    if (p->is_cpu) {
        /* CPU: always prefers the discard if it can play it, else draws stock */
        Card drawn;
        if (g->discard_size > 0) {
            Card top = g->discard[g->discard_size - 1];
            Card chosen = cpu_choose_draw(g, player_idx);
            if (chosen.rank == top.rank && chosen.suit == top.suit) {
                g->discard_size--;
                drawn = chosen;
                printf("%s takes from discard: %s\n", p->name, card_to_string(drawn));
            } else {
                /* Ensure stock is available */
                if (g->stock_size == 0) refill_stock_from_discard(g);
                if (g->stock_size == 0) { printf("No cards left anywhere!\n"); return; }
                drawn = draw_card(g->stock, &g->stock_size);
                printf("%s draws from stock.\n", p->name);
            }
        } else {
            if (g->stock_size == 0) refill_stock_from_discard(g);
            if (g->stock_size == 0) { printf("No cards left anywhere!\n"); return; }
            drawn = draw_card(g->stock, &g->stock_size);
            printf("%s draws from stock.\n", p->name);
        }
        try_place_card(g, player_idx, drawn, round_over, winner);
    } else {
        /* Human turn */
        while (1) {
            printf("Draw from [S]tock");
            if (g->discard_size > 0) {
                printf(" or [D]iscard (top: %s)", card_to_string(g->discard[g->discard_size - 1]));
            }
            printf("? ");

            char buf[INPUT_BUF_SIZE];
            safe_read_line(buf, sizeof(buf));
            char ch = toupper((unsigned char)buf[0]);

            if (ch == 'S') {
                if (g->stock_size == 0) refill_stock_from_discard(g);
                if (g->stock_size == 0) { printf("No cards available!\n"); continue; }
                Card drawn = draw_card(g->stock, &g->stock_size);
                printf("You drew: %s\n", card_to_string(drawn));
                try_place_card(g, player_idx, drawn, round_over, winner);
                break;
            } else if (ch == 'D' && g->discard_size > 0) {
                Card drawn = g->discard[--g->discard_size];
                printf("You took from discard: %s\n", card_to_string(drawn));
                try_place_card(g, player_idx, drawn, round_over, winner);
                break;
            } else {
                printf("Invalid choice. Try again.\n");
            }
        }
    }
}

/* -------------------------------------------------------------------------
 * Attempt to place `card` in the player's layout.
 * This is recursive/iterative: placing a card displaces a face-down card,
 * which we then try to place, continuing until the chain ends.
 * ---------------------------------------------------------------------- */
static void try_place_card(GameState *g, int player_idx, Card card,
                            int *round_over, int *winner) {
    Player *p = &g->players[player_idx];

    /* Determine if this card is immediately trash */
    int is_trash = (card.rank == QUEEN || card.rank == KING);

    /* Also treat ranks beyond the player's num_slots as trash.
     * e.g. if num_slots == 3, only ACE/TWO/THREE (and JACKs) are playable. */
    if (!is_trash && card.rank != JACK) {
        if ((int)card.rank > p->num_slots) {
            is_trash = 1;
        }
    }

    if (is_trash) {
        printf("  %s is a trash card — turn ends.\n", card_to_string(card));
        discard_card(g, card);
        return;
    }

    if (card.rank == JACK) {
        /* Wild: place in the first available (face-down) slot */
        int placed = 0;
        for (int s = 0; s < p->num_slots; s++) {
            if (p->slots[s].state == FACE_DOWN) {
                Card displaced = p->slots[s].card;
                p->slots[s].card  = card;
                p->slots[s].state = FACE_UP;
                printf("  Jack placed in slot %d (wild), displacing %s.\n",
                       s + 1, card_to_string(displaced));

                /* Check completion before recursing */
                if (slot_complete(p)) {
                    *round_over = 1;
                    *winner = player_idx;
                    return;
                }
                try_place_card(g, player_idx, displaced, round_over, winner);
                placed = 1;
                break;
            }
        }
        if (!placed) {
            /* All slots are face-up — Jack can still displace a Jack in any slot,
             * but that leads to an infinite loop; treat as trash in this case. */
            printf("  Jack played but all slots already filled — trash.\n");
            discard_card(g, card);
        }
        return;
    }

    /* Numbered card (ACE=1 .. TEN=10): target slot index = rank - 1 */
    int target = (int)card.rank - 1;  /* 0-based */

    if (p->slots[target].state == FACE_UP) {
        /* Slot already revealed — unplayable */
        printf("  Slot %d already filled — turn ends.\n", target + 1);
        discard_card(g, card);
        return;
    }

    /* Place it */
    Card displaced = p->slots[target].card;
    p->slots[target].card  = card;
    p->slots[target].state = FACE_UP;
    printf("  Placed %s in slot %d, displacing %s.\n",
           card_to_string(card), target + 1, card_to_string(displaced));

    /* Check for round win */
    if (slot_complete(p)) {
        *round_over = 1;
        *winner = player_idx;
        return;
    }

    /* Continue the chain with the displaced card */
    try_place_card(g, player_idx, displaced, round_over, winner);
}

/* -------------------------------------------------------------------------
 * Push a card onto the discard pile.
 * ---------------------------------------------------------------------- */
static void discard_card(GameState *g, Card card) {
    if (g->discard_size < MAX_DISCARD) {
        g->discard[g->discard_size++] = card;
    }
}

/* -------------------------------------------------------------------------
 * Shuffle the discard pile back into the stock when stock runs out.
 * The top discard card stays as the foundation of the new discard pile.
 * ---------------------------------------------------------------------- */
static void refill_stock_from_discard(GameState *g) {
    if (g->discard_size <= 1) return;  /* nothing to refill with */

    printf("  [Stock exhausted — reshuffling discard pile into stock]\n");

    /* Keep the top card as the new discard */
    Card top = g->discard[g->discard_size - 1];

    /* Move the rest into the stock */
    g->stock_size = g->discard_size - 1;
    for (int i = 0; i < g->stock_size; i++) {
        g->stock[i] = g->discard[i];
    }
    shuffle_deck(g->stock, g->stock_size);

    g->discard_size = 1;
    g->discard[0]   = top;
}

/* -------------------------------------------------------------------------
 * CPU heuristic: prefer the discard if it maps to a face-down slot the CPU
 * needs; otherwise signal to draw from stock.
 * ---------------------------------------------------------------------- */
static Card cpu_choose_draw(const GameState *g, int player_idx) {
    const Player *p = &g->players[player_idx];
    if (g->discard_size == 0) {
        Card none = {0, 0};
        return none;
    }
    Card top = g->discard[g->discard_size - 1];
    /* Take it if it's a Jack (always useful) or maps to a face-down slot */
    if (top.rank == JACK) return top;
    if (top.rank >= ACE && top.rank <= TEN && (int)top.rank <= p->num_slots) {
        int target = (int)top.rank - 1;
        if (p->slots[target].state == FACE_DOWN) return top;
    }
    /* Signal: don't take from discard (return a zero card) */
    Card none = {0, 0};
    return none;
}

/* -------------------------------------------------------------------------
 * Returns 1 if all of the player's active slots are face-up.
 * ---------------------------------------------------------------------- */
static int slot_complete(const Player *p) {
    for (int s = 0; s < p->num_slots; s++) {
        if (p->slots[s].state == FACE_DOWN) return 0;
    }
    return 1;
}

/* -------------------------------------------------------------------------
 * Display the full game board.
 * ---------------------------------------------------------------------- */
static void display_board(const GameState *g, int current_player) {
    printf("\n--- Board ---\n");
    printf("Stock: %d card(s)  |  Discard top: %s\n",
           g->stock_size,
           g->discard_size > 0 ? card_to_string(g->discard[g->discard_size - 1]) : "(empty)");
    for (int i = 0; i < g->num_players; i++) {
        display_player_row(&g->players[i], i == current_player);
    }
    printf("\n");
}

static void display_player_row(const Player *p, int is_current) {
    printf("%s%s [%d slots]: ",
           is_current ? ">> " : "   ",
           p->name,
           p->num_slots);
    for (int s = 0; s < p->num_slots; s++) {
        if (p->slots[s].state == FACE_UP) {
            /* Left-pad to 4 chars for alignment */
            printf("%-4s", card_to_string(p->slots[s].card));
        } else {
            printf("??  ");
        }
    }
    printf("\n");
}

/* -------------------------------------------------------------------------
 * Safe integer input: re-prompts until value is in [lo, hi].
 * ---------------------------------------------------------------------- */
static int read_int_in_range(int lo, int hi) {
    char buf[INPUT_BUF_SIZE];
    while (1) {
        safe_read_line(buf, sizeof(buf));
        /* Reject empty input or input starting with non-digit (except '-') */
        if (buf[0] == '\0') { printf("Please enter a number (%d-%d): ", lo, hi); continue; }
        char *end;
        long val = strtol(buf, &end, 10);
        /* Reject if strtol didn't consume everything or value is out of range */
        if (*end != '\0' || val < lo || val > hi) {
            printf("Please enter a number between %d and %d: ", lo, hi);
            continue;
        }
        return (int)val;
    }
}

/* -------------------------------------------------------------------------
 * Read a line from stdin into buf, stripping the newline.
 * Always NUL-terminates. Discards excess characters to avoid buffer issues.
 * ---------------------------------------------------------------------- */
static void safe_read_line(char *buf, size_t buf_size) {
    if (buf_size == 0) return;
    buf[0] = '\0';

    if (fgets(buf, (int)buf_size, stdin) == NULL) {
        /* EOF or error — leave buf as empty string */
        return;
    }

    size_t len = strlen(buf);
    if (len > 0 && buf[len - 1] == '\n') {
        buf[len - 1] = '\0';
    } else {
        /* Line was longer than buf — flush remaining characters */
        int ch;
        while ((ch = getchar()) != '\n' && ch != EOF)
            ;
    }
}
