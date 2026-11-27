#ifndef LIBRARY_READING_CHALLENGE_H
#define LIBRARY_READING_CHALLENGE_H

// Progress toward the number of books a patron plans to return.
struct ReadingChallenge {
    int bookGoal;
    int booksCompleted;

    // Create a challenge with no goal and no completed books.
    ReadingChallenge();
    // Start a challenge for goal books with progress initially at zero.
    explicit ReadingChallenge(int goal);
    // Return true once the completed count reaches or exceeds the goal.
    bool isComplete() const;
};

#endif
