# Hangman

This is a console Hangman game written in C++. The program randomly selects a
word from the chosen category. Players can guess letters, try the whole word,
or spend a life to use a smart hint.

## Build and run

From the repository root, compile and run with:

```sh
g++ -std=c++11 -Wall -Wextra -pedantic hangman/test.cpp -o hangman_game
./hangman_game
```

## How to play

1. Choose a difficulty: Easy allows 9 mistakes, Medium 7, and Hard 5.
2. Choose Countries, Animals, or Fruits. The game randomly picks a word from
   that category.
3. Enter a letter to reveal its occurrences, or enter a whole-word guess.
   Invalid input and repeated guesses do not use a mistake. A wrong new letter
   or word guess uses one.
4. Enter `?` to reveal the most frequent letter that is still hidden. A hint
   also costs one mistake, and each round provides two hints. If letters tie
   for frequency, the alphabetically earliest one is chosen.
5. Continue until the word is revealed or the mistake limit is reached. Choose
   `y` after the results to start another round.

The program displays the hidden-word progress, incorrect guesses, remaining
lives, and the hangman drawing. After a round it shows a scoreboard.

## Scoring

- A loss scores zero.
- A win earns 100 points for each letter in the word.
- The difficulty bonus is 100 points on Easy, 200 on Medium, and 300 on Hard.
- Each remaining life adds 50 points.
- Total points, current win streak, and best win streak are tracked until the
  program exits.

## Code guide

The program uses functions and a small `RoundResult` data structure; it does
not use classes.

- `getRandomInt` selects a random entry from the word list.
- `read_difficulty` and `read_category_choice` validate menu input.
- `reveal_char`, `smart_hint`, and `is_letter_word` implement guess-related
  helpers.
- `play_game` manages one complete round and returns its result.
- `calculate_round_score` and `display_scoreboard` handle points and results.
- `main` repeats rounds and updates session totals and streaks.

To add words, edit the category arrays near the beginning of `play_game`.
Comments in `test.cpp` explain the trickier behavior, such as hint costs and
how mistakes map to drawing stages.
