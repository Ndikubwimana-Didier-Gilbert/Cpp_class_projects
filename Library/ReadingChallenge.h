#ifndef LIBRARY_READING_CHALLENGE_H
#define LIBRARY_READING_CHALLENGE_H

// Progress toward the number of books a patron plans to return.
struct ReadingChallenge {
    int bookGoal;
    int booksCompleted;

    ReadingChallenge();
    explicit ReadingChallenge(int goal);
    bool isComplete() const;
};

#endif
