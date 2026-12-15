#pragma once

// Manages the current score and coin tally.
class ScoreManager {
public:
    // Add points to the current score
    void addPoints(int points);

    // Count one collected coin
    void addCoin();

    // Reset the current score and coin count to zero
    void resetScore();

    // Get the current score
    int getCurrentScore() const;

    // Get the number of coins collected
    int getCoins() const;

private:
    int m_currentScore = 0;
    int m_coins = 0;
};
