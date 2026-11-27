#ifndef LIBRARY_READING_CHALLENGE_H
#define LIBRARY_READING_CHALLENGE_H

struct ReadingChallenge {
    int bookGoal;
    int booksCompleted;

    ReadingChallenge();
    explicit ReadingChallenge(int goal);
    bool isComplete() const;
};

#endif
