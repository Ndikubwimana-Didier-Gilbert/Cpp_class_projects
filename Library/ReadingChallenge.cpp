#include "ReadingChallenge.h"

// Reading challenge implementation: initialize progress and detect completion.

// Represent an unconfigured challenge with no goal or progress.
ReadingChallenge::ReadingChallenge() : bookGoal(0), booksCompleted(0) {}

// Start a challenge at zero progress for the requested goal.
ReadingChallenge::ReadingChallenge(int goal)
    : bookGoal(goal), booksCompleted(0)
{
}

// Compare completed returns against the challenge target.
bool ReadingChallenge::isComplete() const
{
    return booksCompleted >= bookGoal;
}
