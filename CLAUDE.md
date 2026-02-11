# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Build & Run

```bash
make          # build → produces ./trash
make clean    # remove binary
./trash       # run the game
```

Compiler flags: `-Wall -Wextra -Wpedantic -Oz -Iinclude` (gcc).

## Project Structure

- `main.c` — all game logic: setup, round loop, turn loop, board display, I/O
- `src/card.c` — card/deck utilities: `initialize_deck`, `shuffle_deck`, `draw_card`, `card_to_string`
- `include/card.h` — `Card` struct, `Suit`/`Rank` enums (ACE=1..KING=13, JOKER=14), and function prototypes
- `Makefile` — compiles `main.c` and `src/card.c` together into `./trash`

## Architecture

**Card model** (`include/card.h`, `src/card.c`):
- `Rank` enum: `ACE=1` through `KING`; Jacks are wild, Queens/Kings are trash (end turn)
- `Card` struct holds `rank` and `suit`
- `card_to_string` returns a pointer to a static buffer — not re-entrant, do not call twice in one expression

**Game state** (all in `main.c`):
- `GameState` holds the stock pile, discard pile, and array of `Player`s
- `Player` holds a `slots[MAX_SLOTS]` array of `Slot` (each slot has a `Card` and `CardState`: `FACE_DOWN`/`FACE_UP`), plus `num_slots` (shrinks by 1 each time that player wins a round)
- Number of decks: 1 deck for 2 players, 2 for 3–4, 3 for 5–6

**Turn flow** (`try_place_card`):
- Recursively chains displaced cards: placing a card flips the face-down card there, which is then attempted to be placed, continuing until an unplayable card (trash, already face-up slot, rank beyond player's `num_slots`) ends the chain and is discarded
- Jack (wild) goes into the first available face-down slot; if all slots are filled, treated as trash

**Win condition**: `slot_complete` checks that all `num_slots` slots are `FACE_UP`. Round winner has `num_slots` decremented; when it reaches 0, that player wins the game.

**I/O safety**:
- All user input uses `safe_read_line` (bounded `fgets` + flush excess) and `read_int_in_range` (validates with `strtol`)
- Player names are filtered to printable characters only (`isprint`)
