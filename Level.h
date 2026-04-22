/*
 * Cuphead Clone - OOP Final Project
 * Level.h - Level system (SFML 3)
 */

#ifndef LEVEL_H
#define LEVEL_H

#include "GameObject.h"
#include "Enemy.h"
#include "Boss.h"
#include "Player.h"
#include <SFML/Audio.hpp>
#include <vector>
#include <memory>
#include <string>
#include <optional>

// Forward declarations
class ScoreManager;
class Weapon;

/*
 * Platform - Platforms for player and enemies
 */
class Platform : public GameObject {
private:
    bool isOneWay;
    bool isCrumbling;
    float crumbleTimer;
    bool isCrumbled;
    
public:
    Platform();
    Platform(float x, float y, float w, float h, bool oneWay = false);
    virtual ~Platform();
    
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    
    bool isOneWayPlatform() const { return isOneWay; }
    void startCrumble();
    bool hasCrumbled() const { return isCrumbled; }
};

/*
 * Background - Parallax scrolling background layers
 */
class Background {
private:
    struct Layer {
        sf::Texture texture;
        std::optional<sf::Sprite> sprite1;
        std::optional<sf::Sprite> sprite2;
        float scrollSpeed;
        float currentOffset;
        
        Layer() : scrollSpeed(0.f), currentOffset(0.f) {}
    };
    
    std::vector<Layer> layers;
    float levelWidth;
    
public:
    Background();
    ~Background();
    
    void addLayer(const std::string& texturePath, float scrollSpeed);
    void update(float deltaTime, float cameraX);
    void render(sf::RenderWindow& window);
    void setLevelWidth(float width) { levelWidth = width; }
};

/*
 * Level - Abstract base class for all levels
 */
class Level {
protected:
    std::string levelName;
    int levelId;
    
    float levelWidth;
    float levelHeight;
    float groundLevel;
    
    float cameraX;
    float cameraY;
    
    Player* player;
    
    std::unique_ptr<Background> background;
    std::vector<std::unique_ptr<Platform>> platforms;
    std::vector<std::unique_ptr<Enemy>> enemies;
    
    sf::Texture groundTexture;
    std::optional<sf::Sprite> groundSprite;
    
    sf::Music levelMusic;
    
    bool isCompleted;
    bool isFailed;
    float levelTime;
    
    ScoreManager* scoreManager;
    
public:
    Level();
    Level(const std::string& name, int id);
    virtual ~Level();
    
    virtual void load() = 0;
    virtual void unload() = 0;
    virtual void update(float deltaTime) = 0;
    virtual void render(sf::RenderWindow& window) = 0;
    virtual void spawnEnemies() = 0;
    
    void setPlayer(Player* p);
    void setScoreManager(ScoreManager* sm) { scoreManager = sm; }
    void setCameraX(float x) { cameraX = x; }
    
    void updateCamera();
    sf::Vector2f getCameraPosition() const { return sf::Vector2f(cameraX, cameraY); }
    
    void handleCollisions();
    void checkPlayerEnemyCollisions();
    void checkProjectileCollisions();
    void checkPlatformCollisions();
    
    bool isLevelCompleted() const { return isCompleted; }
    bool isLevelFailed() const { return isFailed; }
    void completeLevel();
    void failLevel();
    
    std::string getName() const { return levelName; }
    int getId() const { return levelId; }
    float getGroundLevel() const { return groundLevel; }
    float getLevelTime() const { return levelTime; }
};

// Spawn point structure for triggering enemies based on player position
struct SpawnPoint {
    float triggerX;           // X position that triggers this spawn
    std::string enemyType;    // Type of enemy to spawn
    float spawnX, spawnY;     // Where to spawn the enemy
    float patrolMin, patrolMax; // For blueberry patrol bounds
    bool triggered;           // Has this spawn point been used?
    
    SpawnPoint(float tx, const std::string& type, float sx, float sy, 
               float pMin = 0, float pMax = 0)
        : triggerX(tx), enemyType(type), spawnX(sx), spawnY(sy),
          patrolMin(pMin), patrolMax(pMax), triggered(false) {}
};

/*
 * ForestFollies - Level 1: Run and gun platformer level
 */
class ForestFollies : public Level {
private:
    std::vector<SpawnPoint> spawnPoints;  // Enemies spawn as player progresses
    
    std::unique_ptr<AcornMaker> acornMaker;
    bool acornMakerDefeated;
    float acornMakerTriggerX;  // When to spawn acorn maker
    
    std::vector<AggravatingAcorn*> activeAcorns;
    
public:
    ForestFollies();
    virtual ~ForestFollies();
    
    virtual void load() override;
    virtual void unload() override;
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    virtual void spawnEnemies() override;
    
    void setupPlatforms();
    void setupSpawnPoints();  // Setup trigger-based spawns
    void checkSpawnPoints();  // Check if player triggered any spawns
    void checkLevelProgress();
};

/*
 * BossLevel - Level 2: The Devil boss fight
 */
class BossLevel : public Level {
private:
    std::unique_ptr<TheDevil> devil;
    
    BossPhase currentBossPhase;
    bool phase1Complete;
    bool phase2Complete;
    
    bool arenaTransitioned;
    std::vector<Platform*> crumblingPlatforms;
    
public:
    BossLevel();
    virtual ~BossLevel();
    
    virtual void load() override;
    virtual void unload() override;
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    virtual void spawnEnemies() override;
    
    void setupPhase1Arena();
    void setupPhase2Arena();
    void transitionArena();
    void checkBossState();
};

/*
 * LevelManager - Manages level loading and transitions
 */
class LevelManager {
private:
    std::vector<std::unique_ptr<Level>> levels;
    int currentLevelIndex;
    Level* activeLevel;
    
    Player* player;
    ScoreManager* scoreManager;
    
public:
    LevelManager();
    ~LevelManager();
    
    void addLevel(std::unique_ptr<Level> level);
    void loadLevel(int index);
    void loadNextLevel();
    void restartCurrentLevel();
    
    void setPlayer(Player* p) { player = p; }
    void setScoreManager(ScoreManager* sm) { scoreManager = sm; }
    
    Level* getCurrentLevel() { return activeLevel; }
    int getCurrentLevelIndex() const { return currentLevelIndex; }
    bool hasMoreLevels() const { return currentLevelIndex < static_cast<int>(levels.size()) - 1; }
};

#endif // LEVEL_H
