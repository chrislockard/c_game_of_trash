# c_game_of_trash

"Trash" card game implemented in C

[Rules Reference](https://bicyclecards.com/how-to-play/trash)

## Objective

Be the first player to get rid of all your cards by playing them in order from 1
to 10:

A 2 3 4 5
6 7 8 9 10

## Card Values

Aces count as one, two through ten are worth their face value, Jacks are wild,
and Queens and Kings are trash cards that automatically end your turn.

## The Deal

Each player is dealt ten cards face down in a row. Players cannot look at their
cards until they are played. The remaining deck is placed face down in the
center.

## Game Rules

The first player draws a card from the deck or the discard pile. If the card can
be played (i.e., it matches the next required value in their sequence), they
place it face up in the appropriate position, if available, displacing the
face-down card there. This displaced card can then be played if it can be placed
in a face-down position earlier or later in the sequence. If the card cannot be
played, it is placed on the discard pile and the player's turn ends.

Because Jacks are wild, they can be played in any position. Players may place a
Jack in a face-up position to displace the card there, which can then be played
if it fits in the sequence. Queens and Kings, being trash cards, end the
player's turn immediately when played.

If the stockpile runs out, the discard pile is shuffled to form a new stockpile.

## Scoring

The first player to complete their face-up sequence from Ace to 10 wins the
round.

The cards are then re-shuffled, and a new round begins, however, the winner of
the previous round only has locations Ace-9 to fill and 10s become trash cards.
A player that's won twice will have locations Ace-8 to fill, and 9s and 10s
become trash and so on. The game continues until a player only has one location
and wins that round by filling it with an Ace or a Jack.
