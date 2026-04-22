/*
 * Cuphead Clone - OOP Final Project
 * Boss.h - The Devil boss with two phases (SFML 3)
 */

#ifndef BOSS_H
#define BOSS_H

#include "Enemy.h"
#include <functional>

// Forward declarations
class Player;
class Platform;

// Boss phases
enum class BossPhase {
    INTRO,
    PHASE_ONE,
    TRANSITION,
    PHASE_TWO,
    DEFEATED
};

// Devil's attack types for Phase 1
enum class DevilAttackPhase1 {
    TRIDENT_LASER,
    HAND_SWAT,
    SUMMON_MINION,
    TONGUE_REVEAL
};

// Devil's forms for Phase 2
enum class DevilFormPhase2 {
    SPIDER,
    BOULDER,
    GARGOYLE,
    CRYING_HEAD
};

/*
 * BossMinion - Small enemies summoned by the boss
 */
class BossMinion : public Enemy {
public:
    enum class MinionType {
        FIRE_SERPENT,
        SKULL,
        PITCHFORK
    };
    
private:
    MinionType type;
    float bounceHeight;
    float bounceTimer;
    
public:
    BossMinion(MinionType t, float x, float y);
    virtual ~BossMinion();
    
    virtual void updateBehavior(float deltaTime) override;
    virtual void attack() override;
    virtual void onDeath() override;
};

/*
 * TheDevil - Final boss of the game
 */
class TheDevil : public Enemy {
private:
    BossPhase currentPhase;
    int phaseOneHealth;
    int phaseTwoHealth;
    
    DevilAttackPhase1 currentAttack;
    float attackSequenceTimer;
    float tridentAngle;
    bool isTongueOut;
    
    DevilFormPhase2 currentForm;
    float formDuration;
    float formTimer;
    
    std::vector<std::unique_ptr<BossMinion>> minions;
    float minionSpawnTimer;
    float minionSpawnCooldown;
    
    std::vector<Platform*> platforms;
    
    sf::Texture phase1Texture;
    sf::Texture phase2Texture;
    sf::Texture tridentTexture;
    // No sf::Sprite member - SFML 3 has no default constructor
    
    bool isDefeated;
    float defeatTimer;
    int tearCount;
    
public:
    TheDevil();
    TheDevil(float x, float y);
    virtual ~TheDevil();
    
    virtual void updateBehavior(float deltaTime) override;
    virtual void attack() override;
    virtual void onDeath() override;
    virtual void render(sf::RenderWindow& window) override;
    virtual void onCollision(GameObject* other) override;
    
    void startPhase(BossPhase phase);
    void transitionToPhase2();
    BossPhase getCurrentPhase() const { return currentPhase; }
    
    void tridentLaserAttack();
    void handSwatAttack();
    void summonMinion();
    void revealTongue();
    
    void transformTo(DevilFormPhase2 form);
    void spiderStomp();
    void boulderBounce();
    void gargoyleAttack();
    void cryingTears();
    
    void updateMinions(float deltaTime);
    void renderMinions(sf::RenderWindow& window);
    void spawnPitchforks();
    
    void setupPhase2Platforms();
    void crumblePlatforms();
    
    static const int PHASE1_CLEAR_SCORE = 400;
    static const int PHASE2_CLEAR_SCORE = 600;
};

/*
 * TridentLaser - The Devil's sweeping laser attack
 */
class TridentLaser : public EnemyProjectile {
private:
    float angle;
    float sweepSpeed;
    float length;
    sf::RectangleShape laserBeam;
    sf::Vector2f origin;
    
public:
    TridentLaser(float x, float y, float startAngle);
    virtual ~TridentLaser();
    
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    
    void sweep(float deltaAngle);
    void setAngle(float a) { angle = a; }
    float getAngle() const { return angle; }
};

/*
 * DevilHand - Giant hand that swats at the player
 */
class DevilHand : public EnemyProjectile {
private:
    enum class HandState {
        RAISING,
        SWATTING,
        RETREATING
    };
    
    HandState state;
    sf::Vector2f targetPosition;
    float swatSpeed;
    
public:
    DevilHand(float x, float y);
    virtual ~DevilHand();
    
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    
    void setTarget(const sf::Vector2f& target) { targetPosition = target; }
    void swat();
    void retreat();
};

/*
 * PinkTear - Parryable tears from the crying Devil head
 */
class PinkTear : public EnemyProjectile {
private:
    float fallSpeed;
    
public:
    PinkTear(float x, float y);
    virtual ~PinkTear();
    
    virtual void update(float deltaTime) override;
};

#endif // BOSS_H
