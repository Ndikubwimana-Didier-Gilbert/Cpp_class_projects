#include "ReadingChallenge.h"

ReadingChallenge::ReadingChallenge() : bookGoal(0), booksCompleted(0) {}

ReadingChallenge::ReadingChallenge(int goal)
    : bookGoal(goal), booksCompleted(0)
{
}

bool ReadingChallenge::isComplete() const
{
    return booksCompleted >= bookGoal;
}
