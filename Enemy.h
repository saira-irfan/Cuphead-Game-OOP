/*
 * Cuphead Clone - OOP Final Project
 * Enemy.h - Enemy system with different enemy types
 * 
 * Demonstrates Inheritance: All enemies inherit from Enemy base class
 * Demonstrates Polymorphism: Each enemy has unique behavior and attack patterns
 */

#ifndef ENEMY_H
#define ENEMY_H

#include "GameObject.h"
#include "Animation.h"
#include <SFML/Audio.hpp>
#include <memory>
#include <vector>

// Forward declaration
class Player;

// Enemy states
enum class EnemyState {
    IDLE,
    MOVING,
    ATTACKING,
    HIT,
    DYING,
    DEAD,
    DORMANT,  // For enemies like Blueberry that become dormant
    SPAWNING
};

// Score values for enemies
struct EnemyScore {
    static const int DEADLY_DAISY = 40;
    static const int AGGRAVATING_ACORN = 60;
    static const int MURDEROUS_MUSHROOM = 50;
    static const int TERRIBLE_TULIP = 60;
    static const int TOOTHY_TERROR = 120;
    static const int ACORN_MAKER = 180;
    static const int BOTHERSOME_BLUEBERRY = 0; // Can't be permanently killed
};

/*
 * EnemyProjectile - Base class for enemy projectiles
 */
class EnemyProjectile : public GameObject {
protected:
    int damage;
    float speed;
    float dirX, dirY;  // Direction components
    bool isPink;  // Pink projectiles can be parried
    
public:
    EnemyProjectile();
    EnemyProjectile(float x, float y, float dX, float dY, int dmg, float spd);
    virtual ~EnemyProjectile();
    
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    
    bool canBeParried() const { return isPink; }
    void setIsPink(bool pink) { isPink = pink; }
    int getDamage() const { return damage; }
};

/*
 * Enemy - Abstract base class for all enemies
 * Demonstrates: Abstraction, Inheritance base
 */
class Enemy : public GameObject {
protected:
    int health;
    int maxHealth;
    int damage;
    int scoreValue;
    
    float moveSpeed;
    EnemyState currentState;
    
    bool canBeParried;     // Some enemies are pink
    bool isPink;           // Visual indicator
    
    AnimationController animController;
    
    // AI
    Player* targetPlayer;  // Association - reference to player for AI targeting
    float detectionRange;
    float attackRange;
    float attackCooldown;
    float attackTimer;
    
    // Ground level for ground-based enemies
    float groundLevel;
    
    // Projectiles (for ranged enemies)
    std::vector<std::unique_ptr<EnemyProjectile>> projectiles;
    
public:
    Enemy();
    Enemy(float x, float y, int hp, int dmg, int score);
    virtual ~Enemy();
    
    // Inherited from GameObject
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    virtual void onCollision(GameObject* other) override;
    
    // Pure virtual - enemy-specific behavior (Polymorphism)
    virtual void updateBehavior(float deltaTime) = 0;
    virtual void attack() = 0;
    virtual void onDeath() = 0;
    
    // Common methods
    void takeDamage(int amount);
    void die();
    void setState(EnemyState newState);
    
    // AI
    void setTarget(Player* player) { targetPlayer = player; }
    float getDistanceToPlayer() const;
    bool isPlayerInRange(float range) const;
    
    // State queries
    bool isDead() const { return currentState == EnemyState::DEAD; }
    bool isDormant() const { return currentState == EnemyState::DORMANT; }
    EnemyState getState() const { return currentState; }
    
    // Scoring
    int getScoreValue() const { return scoreValue; }
    
    // Projectile management
    void updateProjectiles(float deltaTime);
    void renderProjectiles(sf::RenderWindow& window);
    std::vector<std::unique_ptr<EnemyProjectile>>& getProjectiles() { return projectiles; }
    
    // Ground level
    void setGroundLevel(float level) { groundLevel = level; }
};

/*
 * DeadlyDaisy - Weakest enemy, one-hit kill
 * Slow-moving, drops from sky, walks toward player
 */
class DeadlyDaisy : public Enemy {
private:
    bool hasLanded;
    float fallSpeed;
    
public:
    DeadlyDaisy();
    DeadlyDaisy(float x, float y);
    virtual ~DeadlyDaisy();
    
    virtual void updateBehavior(float deltaTime) override;
    virtual void attack() override;
    virtual void onDeath() override;
};

/*
 * AggravatingAcorn - Flying enemy, one-hit kill
 * Flies horizontally then drops straight down
 */
class AggravatingAcorn : public Enemy {
private:
    bool isDropping;
    float horizontalDistance;
    float maxHorizontalDistance;
    float dropSpeed;
    
public:
    AggravatingAcorn();
    AggravatingAcorn(float x, float y);
    virtual ~AggravatingAcorn();
    
    virtual void updateBehavior(float deltaTime) override;
    virtual void attack() override;
    virtual void onDeath() override;
    
    void startDrop() { isDropping = true; }
};

/*
 * MurderousMushroom - Ground enemy with ranged attack
 * Hops along ground, launches smoke cloud (pink = parryable)
 */
class MurderousMushroom : public Enemy {
private:
    float hopCooldown;
    float hopTimer;
    bool isHopping;
    float hopHeight;
    float hopVelocity;
    float gravity;
    
    // Smoke cloud projectile
    class SmokeCloud : public EnemyProjectile {
    public:
        SmokeCloud(float x, float y, float dX, float dY);
        virtual void update(float deltaTime) override;
    };
    
public:
    MurderousMushroom();
    MurderousMushroom(float x, float y);
    virtual ~MurderousMushroom();
    
    virtual void updateBehavior(float deltaTime) override;
    virtual void attack() override;
    virtual void onDeath() override;
    
    void hop();
};

/*
 * ToothyTerror - Hidden enemy that ambushes
 * Hides in ground, jumps out to bite, requires multiple hits
 */
class ToothyTerror : public Enemy {
private:
    bool isHidden;
    bool isAttacking;
    float hideTimer;
    float attackDuration;
    float originalY;
    
public:
    ToothyTerror();
    ToothyTerror(float x, float y);
    virtual ~ToothyTerror();
    
    virtual void updateBehavior(float deltaTime) override;
    virtual void attack() override;
    virtual void onDeath() override;
    
    void hide();
    void emerge();
};

/*
 * BothersomeBlueberry - Cannot be permanently killed
 * Walks on platforms, becomes dormant when hit, revives after delay
 */
class BothersomeBlueberry : public Enemy {
private:
    float dormantTimer;
    float dormantDuration;
    bool walkingRight;
    float platformLeft;
    float platformRight;
    int timesDefeated;
    int maxDefeats;
    
public:
    BothersomeBlueberry();
    BothersomeBlueberry(float x, float y, float platLeft, float platRight);
    virtual ~BothersomeBlueberry();
    
    virtual void updateBehavior(float deltaTime) override;
    virtual void attack() override;
    virtual void onDeath() override;
    
    void goDormant();
    void revive();
    bool canBePermanentlyKilled() const { return timesDefeated >= maxDefeats; }
};

/*
 * TerribleTulip - Stationary ranged enemy
 * Spits seed projectiles that explode on impact
 */
class TerribleTulip : public Enemy {
private:
    float shootCooldown;
    float shootTimer;
    
    // Exploding seed projectile
    class ExplodingSeed : public EnemyProjectile {
    private:
        bool hasExploded;
        float explosionRadius;
        
    public:
        ExplodingSeed(float x, float y, float dX, float dY);
        virtual void update(float deltaTime) override;
        void explode();
    };
    
public:
    TerribleTulip();
    TerribleTulip(float x, float y);
    virtual ~TerribleTulip();
    
    virtual void updateBehavior(float deltaTime) override;
    virtual void attack() override;
    virtual void onDeath() override;
};

/*
 * AcornMaker - Mini-boss, spawns Aggravating Acorns
 * Stationary machine that must be destroyed to stop acorn spawns
 */
class AcornMaker : public Enemy {
private:
    float spawnCooldown;
    float spawnTimer;
    std::vector<std::unique_ptr<AggravatingAcorn>> pendingAcorns; // Queue of spawned acorns
    int maxSpawnedAcorns;
    int currentAcornCount;
    
public:
    AcornMaker();
    AcornMaker(float x, float y);
    virtual ~AcornMaker();
    
    virtual void updateBehavior(float deltaTime) override;
    virtual void attack() override;
    virtual void onDeath() override;
    
    bool hasPendingAcorns() const { return !pendingAcorns.empty(); }
    std::unique_ptr<AggravatingAcorn> popPendingAcorn();
    void spawnAcorn();
    void decrementAcornCount() { if (currentAcornCount > 0) currentAcornCount--; }
};

#endif // ENEMY_H
