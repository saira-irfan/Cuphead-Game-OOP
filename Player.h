/*
 * Cuphead Clone - OOP Final Project
 * Player.h - Player base class and character classes (SFML 3)
 */

#ifndef PLAYER_H
#define PLAYER_H

#include "GameObject.h"
#include "Animation.h"
#include <memory>

// Forward declaration
class Weapon;
class Projectile;

// Player states for state machine
enum class PlayerState {
    IDLE,
    RUNNING,
    JUMPING,
    FALLING,
    SHOOTING,
    SHOOTING_UP,
    SHOOTING_DIAGONAL_UP,
    SHOOTING_DIAGONAL_DOWN,
    SHOOTING_DOWN,
    DUCKING,
    DUCK_SHOOTING,
    DASHING,
    PARRYING,
    HIT,
    DEAD,
    SUPER_ART
};

// Direction for aiming
enum class AimDirection {
    RIGHT,
    UP_RIGHT,
    UP,
    UP_LEFT,
    LEFT,
    DOWN_LEFT,
    DOWN,
    DOWN_RIGHT
};

/*
 * Player - Base class for playable characters (Abstract class)
 */
class Player : public GameObject {
protected:
    // Player stats
    int lives;
    int maxLives;
    int health;
    int maxHealth;
    
    // Super meter (card system) - 5 cards max
    int superMeter;
    const int maxCards = 5;
    
    // Movement
    float moveSpeed;
    float jumpStrength;
    float gravity;
    float terminalVelocity;
    bool onGround;
    bool isJumping;
    bool canDoubleJump;
    
    // Combat
    bool isShooting;
    bool isLocked;
    bool canParry;
    bool isInvincible;
    float invincibilityTimer;
    float invincibilityDuration;
    
    // State management
    PlayerState currentState;
    PlayerState previousState;
    AimDirection aimDirection;
    bool facingRight;
    
    // Animation controller (Composition)
    AnimationController animController;
    
    // Current weapon (Aggregation - can be changed)
    Weapon* currentWeapon;
    Weapon* secondaryWeapon;
    int activeWeaponSlot;
    
    // Owned weapons (Composition - owned by player) - All 6 weapons
    Weapon* ownedWeapons[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
    int primaryWeaponIndex = 0;
    int secondaryWeaponIndex = 1;
    
    // Ground level reference
    float groundLevel;
    
    // Timers
    float hitTimer;
    float dashTimer;
    float dashCooldown;
    float superArtTimer;
    float superArtDuration;
    
    // Character-specific identifier
    std::string characterName;
    
public:
    Player();
    Player(float x, float y);
    virtual ~Player();
    
    // Inherited from GameObject
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    virtual void onCollision(GameObject* other) override;
    
    // Pure virtual - character-specific super art (Polymorphism)
    virtual void activateSuperArt() = 0;
    virtual void updateSuperArt(float deltaTime) = 0;
    virtual std::string getCharacterName() const = 0;
    
    // Movement
    void moveLeft();
    void moveRight();
    void jump();
    void stopMoving();
    void duck();
    void standUp();
    void dash();
    
    // Combat
    void shoot();
    void stopShooting();
    void toggleLock();
    void parry();
    void aim(AimDirection direction);
    void executeEXMove();
    
    // State management
    void setState(PlayerState newState);
    PlayerState getState() const { return currentState; }
    void setFacingRight(bool right) { facingRight = right; }
    bool isFacingRight() const { return facingRight; }
    
    // Health and lives
    void takeDamage(int damage = 1);
    void heal(int amount);
    void die();
    void respawn();
    void addLife();
    int getLives() const { return lives; }
    int getHealth() const { return health; }
    int getMaxHealth() const { return maxHealth; }
    bool isDead() const { return currentState == PlayerState::DEAD; }
    
    // Super meter
    void addCard(int amount = 1);
    bool useCards(int amount);
    int getCards() const { return superMeter; }
    bool hasFullMeter() const { return superMeter >= maxCards; }
    virtual float getDamageMultiplier() const { return 1.0f; }  // Override in Cuphead
    
    // Weapon management
    void setWeapon(Weapon* weapon, int slot = 0);
    void switchWeapon();
    void selectWeapon(int index);  // Select weapon by index (1-6)
    Weapon* getCurrentWeapon() const { return activeWeaponSlot == 0 ? currentWeapon : secondaryWeapon; }
    Weapon* getWeaponByIndex(int index) const { 
        if (index >= 0 && index < 6) return ownedWeapons[index]; 
        return nullptr; 
    }
    std::string getWeaponName(int index) const;
    
    // Gravity and physics
    void applyGravity(float deltaTime);
    void setGroundLevel(float level) { groundLevel = level; }
    bool isOnGround() const { return onGround; }
    
    // Invincibility
    void setInvincible(float duration);
    bool isPlayerInvincible() const { return isInvincible; }
    
    // Animation setup
    void setupAnimations();
    
protected:
    void updateMovement(float deltaTime);
    void updateCombat(float deltaTime);
    void updateTimers(float deltaTime);
    void updateAnimation(float deltaTime);
    void handleInput();
};

/*
 * Cuphead - Aggressive character with damage-boost super art
 */
class Cuphead : public Player {
private:
    bool megaDamageActive;
    float megaDamageDuration;
    float megaDamageTimer;
    float damageMultiplier;
    
public:
    Cuphead();
    Cuphead(float x, float y);
    virtual ~Cuphead();
    
    virtual void activateSuperArt() override;
    virtual void updateSuperArt(float deltaTime) override;
    virtual std::string getCharacterName() const override { return "Cuphead"; }
    
    bool isMegaDamageActive() const { return megaDamageActive; }
    float getDamageMultiplier() const { return megaDamageActive ? damageMultiplier : 1.0f; }
    
    virtual void update(float deltaTime) override;
};

/*
 * Mugman - Defensive character with invincibility super art
 */
class Mugman : public Player {
private:
    bool superInvincibilityActive;
    float superInvincibilityDuration;
    float superInvincibilityTimer;
    
public:
    Mugman();
    Mugman(float x, float y);
    virtual ~Mugman();
    
    virtual void activateSuperArt() override;
    virtual void updateSuperArt(float deltaTime) override;
    virtual std::string getCharacterName() const override { return "Mugman"; }
    
    bool isSuperInvincibilityActive() const { return superInvincibilityActive; }
    
    virtual void update(float deltaTime) override;
};

#endif // PLAYER_H
