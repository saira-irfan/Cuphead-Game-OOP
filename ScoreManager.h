// ScoreManager.h - Scoring System
// OOP Principles: Singleton pattern for global score management

#ifndef SCOREMANAGER_H
#define SCOREMANAGER_H

#include <fstream>
#include <string>
#include <vector>
#include <algorithm>

// Score values for different enemies
namespace ScoreValues {
    const int DEADLY_DAISY = 40;
    const int AGGRAVATING_ACORN = 60;
    const int MURDEROUS_MUSHROOM = 50;
    const int TERRIBLE_TULIP = 60;
    const int TOOTHY_TERROR = 120;
    const int BOTHERSOME_BLUEBERRY = 80;
    const int ACORN_MAKER = 180;
    
    // Bonus scores
    const int LEVEL_CLEAR = 500;
    const int BOSS_PHASE1_CLEAR = 400;
    const int BOSS_PHASE2_CLEAR = 600;
    const int NO_DAMAGE_BONUS = 300;
    const int UNDER_2_MIN_BONUS = 200;
    const int PARRY_BONUS = 30;
}

// High score entry structure
struct HighScoreEntry {
    std::string name;
    int score;
    int levelCompleted;
    
    HighScoreEntry() : name(""), score(0), levelCompleted(0) {}
    HighScoreEntry(const std::string& n, int s, int l) : name(n), score(s), levelCompleted(l) {}
    
    bool operator>(const HighScoreEntry& other) const {
        return score > other.score;
    }
};

// ScoreManager class - Singleton pattern
class ScoreManager {
private:
    int currentScore;
    int highScore;
    int enemiesDefeated;
    int parriesPerformed;
    bool tookDamage;
    float levelTime;
    int currentLevel;
    
    std::vector<HighScoreEntry> highScores;
    const int MAX_HIGH_SCORES = 10;
    
    // Private constructor for singleton
    ScoreManager() : currentScore(0), highScore(0), enemiesDefeated(0),
                     parriesPerformed(0), tookDamage(false), levelTime(0.0f),
                     currentLevel(1) {
        loadHighScores();
    }
    
    // Prevent copying
    ScoreManager(const ScoreManager&) = delete;
    ScoreManager& operator=(const ScoreManager&) = delete;

public:
    // Singleton instance
    static ScoreManager& getInstance() {
        static ScoreManager instance;
        return instance;
    }
    
    // Score manipulation
    void addScore(int points) {
        currentScore += points;
        if (currentScore > highScore) {
            highScore = currentScore;
        }
    }
    
    void resetScore() {
        currentScore = 0;
        enemiesDefeated = 0;
        parriesPerformed = 0;
        tookDamage = false;
        levelTime = 0.0f;
    }
    
    void resetForNewLevel() {
        tookDamage = false;
        levelTime = 0.0f;
    }
    
    // Enemy defeat scoring
    void onEnemyDefeated(const std::string& enemyType) {
        enemiesDefeated++;
        
        if (enemyType == "DeadlyDaisy") {
            addScore(ScoreValues::DEADLY_DAISY);
        } else if (enemyType == "AggravatingAcorn") {
            addScore(ScoreValues::AGGRAVATING_ACORN);
        } else if (enemyType == "MurderousMushroom") {
            addScore(ScoreValues::MURDEROUS_MUSHROOM);
        } else if (enemyType == "TerribleTulip") {
            addScore(ScoreValues::TERRIBLE_TULIP);
        } else if (enemyType == "ToothyTerror") {
            addScore(ScoreValues::TOOTHY_TERROR);
        } else if (enemyType == "BothersomeBlueberry") {
            addScore(ScoreValues::BOTHERSOME_BLUEBERRY);
        } else if (enemyType == "AcornMaker") {
            addScore(ScoreValues::ACORN_MAKER);
        }
    }
    
    void onBossPhaseComplete(int phase) {
        if (phase == 1) {
            addScore(ScoreValues::BOSS_PHASE1_CLEAR);
        } else if (phase == 2) {
            addScore(ScoreValues::BOSS_PHASE2_CLEAR);
        }
    }
    
    void onParryPerformed() {
        parriesPerformed++;
        addScore(ScoreValues::PARRY_BONUS);
    }
    
    void onPlayerDamaged() {
        tookDamage = true;
    }
    
    void onLevelComplete() {
        addScore(ScoreValues::LEVEL_CLEAR);
        
        // Apply bonuses
        if (!tookDamage) {
            addScore(ScoreValues::NO_DAMAGE_BONUS);
        }
        
        if (levelTime < 120.0f) { // Under 2 minutes
            addScore(ScoreValues::UNDER_2_MIN_BONUS);
        }
        
        currentLevel++;
    }
    
    // Time tracking
    void updateLevelTime(float deltaTime) {
        levelTime += deltaTime;
    }
    
    // Getters
    int getCurrentScore() const { return currentScore; }
    int getHighScore() const { return highScore; }
    int getEnemiesDefeated() const { return enemiesDefeated; }
    int getParriesPerformed() const { return parriesPerformed; }
    float getLevelTime() const { return levelTime; }
    int getCurrentLevel() const { return currentLevel; }
    bool didTakeDamage() const { return tookDamage; }
    
    // High score management
    void addHighScore(const std::string& name) {
        HighScoreEntry entry(name, currentScore, currentLevel);
        highScores.push_back(entry);
        
        // Sort by score (descending)
        std::sort(highScores.begin(), highScores.end(), 
                  [](const HighScoreEntry& a, const HighScoreEntry& b) {
                      return a.score > b.score;
                  });
        
        // Keep only top scores
        if (highScores.size() > MAX_HIGH_SCORES) {
            highScores.resize(MAX_HIGH_SCORES);
        }
        
        saveHighScores();
    }
    
    const std::vector<HighScoreEntry>& getHighScores() const {
        return highScores;
    }
    
    bool isHighScore() const {
        if (highScores.size() < MAX_HIGH_SCORES) {
            return currentScore > 0;
        }
        return currentScore > highScores.back().score;
    }
    
    // File I/O
    void saveHighScores() {
        std::ofstream file("Data/highscores.dat", std::ios::binary);
        if (file.is_open()) {
            int count = highScores.size();
            file.write(reinterpret_cast<char*>(&count), sizeof(count));
            
            for (const auto& entry : highScores) {
                int nameLen = entry.name.length();
                file.write(reinterpret_cast<char*>(&nameLen), sizeof(nameLen));
                file.write(entry.name.c_str(), nameLen);
                file.write(reinterpret_cast<const char*>(&entry.score), sizeof(entry.score));
                file.write(reinterpret_cast<const char*>(&entry.levelCompleted), sizeof(entry.levelCompleted));
            }
            
            file.close();
        }
    }
    
    void loadHighScores() {
        std::ifstream file("Data/highscores.dat", std::ios::binary);
        if (file.is_open()) {
            highScores.clear();
            
            int count;
            file.read(reinterpret_cast<char*>(&count), sizeof(count));
            
            for (int i = 0; i < count; i++) {
                int nameLen;
                file.read(reinterpret_cast<char*>(&nameLen), sizeof(nameLen));
                
                std::string name(nameLen, '\0');
                file.read(&name[0], nameLen);
                
                int score, level;
                file.read(reinterpret_cast<char*>(&score), sizeof(score));
                file.read(reinterpret_cast<char*>(&level), sizeof(level));
                
                highScores.push_back(HighScoreEntry(name, score, level));
            }
            
            file.close();
            
            // Update high score
            if (!highScores.empty()) {
                highScore = highScores[0].score;
            }
        }
    }
    
    // State for save/load system
    struct ScoreState {
        int score;
        int enemiesDefeated;
        int parriesPerformed;
        bool tookDamage;
        float levelTime;
        int level;
    };
    
    ScoreState getState() const {
        ScoreState state;
        state.score = currentScore;
        state.enemiesDefeated = enemiesDefeated;
        state.parriesPerformed = parriesPerformed;
        state.tookDamage = tookDamage;
        state.levelTime = levelTime;
        state.level = currentLevel;
        return state;
    }
    
    void loadState(const ScoreState& state) {
        currentScore = state.score;
        enemiesDefeated = state.enemiesDefeated;
        parriesPerformed = state.parriesPerformed;
        tookDamage = state.tookDamage;
        levelTime = state.levelTime;
        currentLevel = state.level;
    }
};

#endif // SCOREMANAGER_H
