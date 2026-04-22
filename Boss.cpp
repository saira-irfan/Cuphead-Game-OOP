/*
 * Boss.cpp - The Final Boss: THE DEVIL!
 * 
 * This is the ultimate test of skill. The Devil has two brutal phases:
 * 
 * Phase 1 (Throne Room): Trident lasers, giant hand swats, and minion summons.
 *                        Watch for the pink tongue - parry it for cards!
 * 
 * Phase 2 (Descent): The Devil transforms! Spider stomps, boulder bounces,
 *                    gargoyle fireballs, and finally... the crying head.
 *                    Those pink tears are your ticket to victory!
 * 
 * Good luck, you're gonna need it!
 */

#include "Boss.h"
#include "Player.h"
#include <cmath>
#include <iostream>
#include <algorithm>

using namespace std;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const int SCREEN_WIDTH = 1136;
const int SCREEN_HEIGHT = 896;

// --- Boss Minions: The Devil's little helpers! ---
// Fire serpents, skulls, and pitchforks... oh my!==================

BossMinion::BossMinion(MinionType t, float x, float y)
    : Enemy(x, y, 2, 1, 50), type(t), bounceHeight(50.0f), bounceTimer(0.f) {
    setTag("boss_minion");
    
    switch (type) {
        case MinionType::FIRE_SERPENT:
            setDimensions(40, 60);
            moveSpeed = 3.0f;
            break;
        case MinionType::SKULL:
            setDimensions(35, 35);
            moveSpeed = 2.5f;
            break;
        case MinionType::PITCHFORK:
            setDimensions(20, 40);
            moveSpeed = 5.0f;
            break;
    }
}

BossMinion::~BossMinion() {
}

void BossMinion::updateBehavior(float deltaTime) {
    bounceTimer += deltaTime;
    
    switch (type) {
        case MinionType::FIRE_SERPENT:
            position.x += moveSpeed * (targetPlayer && targetPlayer->getPosition().x < position.x ? -1 : 1);
            position.y = groundLevel - height - std::abs(std::sin(bounceTimer * 3.0f)) * bounceHeight;
            break;
            
        case MinionType::SKULL:
            if (targetPlayer) {
                sf::Vector2f dir = targetPlayer->getPosition() - position;
                float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
                if (len > 0) {
                    position.x += (dir.x / len) * moveSpeed;
                    position.y += (dir.y / len) * moveSpeed;
                }
            }
            break;
            
        case MinionType::PITCHFORK:
            position.x += std::cos(bounceTimer * 2.0f) * moveSpeed;
            position.y += std::sin(bounceTimer * 3.0f) * moveSpeed * 0.5f;
            break;
    }
}

void BossMinion::attack() {
}

void BossMinion::onDeath() {
    currentState = EnemyState::DEAD;
    isActive = false;
}

// --- Trident Laser: A sweeping beam of doom! ---==================

TridentLaser::TridentLaser(float x, float y, float startAngle)
    : EnemyProjectile(x, y, 0.f, 0.f, 1, 0.f), angle(startAngle),
      sweepSpeed(1.0f), length(800.0f), origin(x, y) {
    
    laserBeam.setSize(sf::Vector2f(length, 10.0f));
    laserBeam.setFillColor(sf::Color::Red);
    laserBeam.setOrigin({0, 5.0f});
    laserBeam.setPosition(origin);
    laserBeam.setRotation(sf::degrees(angle * 180.0f / static_cast<float>(M_PI)));
}

TridentLaser::~TridentLaser() {
}

void TridentLaser::update(float deltaTime) {
    (void)deltaTime;
    if (!isActive) return;
    
    laserBeam.setPosition(origin);
    laserBeam.setRotation(sf::degrees(angle * 180.0f / static_cast<float>(M_PI)));
}

void TridentLaser::render(sf::RenderWindow& window) {
    if (!isActive) return;
    // Laser attack disabled - too visually distracting
    (void)window;
}

void TridentLaser::sweep(float deltaAngle) {
    angle += deltaAngle;
}

// --- Devil's Hand: Giant claws that swat you down! ---==================

DevilHand::DevilHand(float x, float y)
    : EnemyProjectile(x, y, 0.f, 0.f, 1, 0.f), state(HandState::RAISING),
      swatSpeed(20.0f) {
    setDimensions(150, 100);
}

DevilHand::~DevilHand() {
}

void DevilHand::update(float deltaTime) {
    (void)deltaTime;
    if (!isActive) return;
    
    switch (state) {
        case HandState::RAISING:
            if (position.y > targetPosition.y - 200) {
                position.y -= swatSpeed * 0.5f;
            } else {
                swat();
            }
            break;
            
        case HandState::SWATTING:
            position.y += swatSpeed;
            if (position.y >= targetPosition.y) {
                state = HandState::RETREATING;
            }
            break;
            
        case HandState::RETREATING:
            position.y -= swatSpeed * 0.7f;
            if (position.y < -height) {
                isActive = false;
            }
            break;
    }
    
    if (sprite) {
        sprite->setPosition(position);
    }
}

void DevilHand::render(sf::RenderWindow& window) {
    if (!isActive) return;
    
    if (sprite) {
        window.draw(*sprite);
    } else {
        // Draw a stylized demon hand
        sf::RectangleShape palm({width * 0.7f, height * 0.5f});
        palm.setPosition({position.x + width * 0.15f, position.y + height * 0.5f});
        palm.setFillColor(sf::Color(100, 0, 50));
        window.draw(palm);
        
        // Fingers (claws)
        for (int i = 0; i < 4; i++) {
            sf::RectangleShape finger({width * 0.12f, height * 0.5f});
            finger.setPosition({position.x + width * 0.18f + i * width * 0.18f, position.y});
            finger.setFillColor(sf::Color(80, 0, 40));
            window.draw(finger);
            
            // Claw tip
            sf::ConvexShape claw(3);
            claw.setPoint(0, {position.x + width * 0.18f + i * width * 0.18f, position.y});
            claw.setPoint(1, {position.x + width * 0.24f + i * width * 0.18f, position.y - height * 0.1f});
            claw.setPoint(2, {position.x + width * 0.30f + i * width * 0.18f, position.y});
            claw.setFillColor(sf::Color(50, 0, 25));
            window.draw(claw);
        }
    }
}

void DevilHand::swat() {
    state = HandState::SWATTING;
}

void DevilHand::retreat() {
    state = HandState::RETREATING;
}

// --- Pink Tears: Parry these for super cards! ---==================

PinkTear::PinkTear(float x, float y)
    : EnemyProjectile(x, y, 0.f, 1.f, 1, 4.0f), fallSpeed(4.0f) {
    isPink = true;
    setTag("pink_object");
    setDimensions(20, 30);
}

PinkTear::~PinkTear() {
}

void PinkTear::update(float deltaTime) {
    (void)deltaTime;
    if (!isActive) return;
    
    position.y += fallSpeed;
    
    if (sprite) {
        sprite->setPosition(position);
    }
    
    if (position.y > SCREEN_HEIGHT + 50) {
        isActive = false;
    }
}

// --- THE DEVIL: The Final Boss! ---
// Two phases of pain, multiple transformations,
// and one epic showdown. Good luck!==================

TheDevil::TheDevil()
    : Enemy(SCREEN_WIDTH / 2 - 150, 100, 1000, 1, 0), currentPhase(BossPhase::INTRO),
      phaseOneHealth(500), phaseTwoHealth(500),
      currentAttack(DevilAttackPhase1::TRIDENT_LASER), attackSequenceTimer(0.f),
      tridentAngle(0.f), isTongueOut(false),
      currentForm(DevilFormPhase2::SPIDER), formDuration(5.0f), formTimer(0.f),
      minionSpawnTimer(0.f), minionSpawnCooldown(5.0f),
      isDefeated(false), defeatTimer(0.f), tearCount(4) {
    
    setTag("boss");
    setDimensions(200, 200);
    health = phaseOneHealth;
    maxHealth = phaseOneHealth;
    attackCooldown = 2.0f;  // Start attacking quickly
    
    // Load boss texture
    if (texture.loadFromFile("Data/boss_icon.png")) {
        sprite.emplace(texture);
        sprite->setPosition(position);
        // Scale sprite to match dimensions
        sf::Vector2u texSize = texture.getSize();
        sprite->setScale({width / texSize.x, height / texSize.y});
        std::cout << "Loaded boss_icon.png for The Devil" << std::endl;
    }
}

TheDevil::TheDevil(float x, float y)
    : Enemy(x, y, 1000, 1, 0), currentPhase(BossPhase::INTRO),
      phaseOneHealth(500), phaseTwoHealth(500),
      currentAttack(DevilAttackPhase1::TRIDENT_LASER), attackSequenceTimer(0.f),
      tridentAngle(0.f), isTongueOut(false),
      currentForm(DevilFormPhase2::SPIDER), formDuration(5.0f), formTimer(0.f),
      minionSpawnTimer(0.f), minionSpawnCooldown(5.0f),
      isDefeated(false), defeatTimer(0.f), tearCount(4) {
    
    setTag("boss");
    setDimensions(200, 200);
    health = phaseOneHealth;
    maxHealth = phaseOneHealth;
    attackCooldown = 2.0f;
    
    // Load boss texture
    if (texture.loadFromFile("Data/boss_icon.png")) {
        sprite.emplace(texture);
        sprite->setPosition(position);
        sf::Vector2u texSize = texture.getSize();
        sprite->setScale({width / texSize.x, height / texSize.y});
    }
}

TheDevil::~TheDevil() {
}

void TheDevil::updateBehavior(float deltaTime) {
    if (isDefeated) {
        defeatTimer += deltaTime;
        return;
    }
    
    // Update sprite position
    if (sprite) {
        sprite->setPosition(position);
    }
    
    attackSequenceTimer += deltaTime;
    minionSpawnTimer += deltaTime;
    
    switch (currentPhase) {
        case BossPhase::INTRO:
            // Skip intro quickly and start fighting
            if (attackSequenceTimer > 1.0f) {
                startPhase(BossPhase::PHASE_ONE);
            }
            break;
            
        case BossPhase::PHASE_ONE:
            if (attackSequenceTimer >= attackCooldown) {
                attack();
                attackSequenceTimer = 0;
            }
            
            if (health <= 0) {
                transitionToPhase2();
            }
            break;
            
        case BossPhase::TRANSITION:
            if (attackSequenceTimer > 3.0f) {
                startPhase(BossPhase::PHASE_TWO);
            }
            break;
            
        case BossPhase::PHASE_TWO:
            formTimer += deltaTime;
            
            if (formTimer >= formDuration) {
                int nextForm = (static_cast<int>(currentForm) + 1) % 4;
                transformTo(static_cast<DevilFormPhase2>(nextForm));
                formTimer = 0;
            }
            
            switch (currentForm) {
                case DevilFormPhase2::SPIDER:
                    if (attackSequenceTimer >= 1.5f) {
                        spiderStomp();
                        attackSequenceTimer = 0;
                    }
                    break;
                case DevilFormPhase2::BOULDER:
                    boulderBounce();
                    break;
                case DevilFormPhase2::GARGOYLE:
                    if (attackSequenceTimer >= 2.0f) {
                        gargoyleAttack();
                        attackSequenceTimer = 0;
                    }
                    break;
                case DevilFormPhase2::CRYING_HEAD:
                    if (attackSequenceTimer >= 1.0f) {
                        cryingTears();
                        attackSequenceTimer = 0;
                    }
                    break;
            }
            
            if (minionSpawnTimer >= minionSpawnCooldown) {
                spawnPitchforks();
                minionSpawnTimer = 0;
            }
            
            if (health <= 0 && currentForm == DevilFormPhase2::CRYING_HEAD) {
                onDeath();
            }
            break;
            
        case BossPhase::DEFEATED:
            break;
    }
    
    updateMinions(deltaTime);
    updateProjectiles(deltaTime);
}

void TheDevil::attack() {
    switch (currentAttack) {
        case DevilAttackPhase1::TRIDENT_LASER:
            tridentLaserAttack();
            currentAttack = DevilAttackPhase1::HAND_SWAT;
            attackCooldown = 4.0f;
            break;
            
        case DevilAttackPhase1::HAND_SWAT:
            handSwatAttack();
            currentAttack = DevilAttackPhase1::SUMMON_MINION;
            attackCooldown = 3.0f;
            break;
            
        case DevilAttackPhase1::SUMMON_MINION:
            summonMinion();
            currentAttack = DevilAttackPhase1::TONGUE_REVEAL;
            attackCooldown = 2.0f;
            break;
            
        case DevilAttackPhase1::TONGUE_REVEAL:
            revealTongue();
            currentAttack = DevilAttackPhase1::TRIDENT_LASER;
            attackCooldown = 3.0f;
            break;
    }
}

void TheDevil::render(sf::RenderWindow& window) {
    if (!isVisible) return;
    
    if (sprite) {
        window.draw(*sprite);
    } else {
        // Draw a stylized devil shape
        // Body
        sf::RectangleShape body({width * 0.8f, height * 0.7f});
        body.setPosition({position.x + width * 0.1f, position.y + height * 0.3f});
        body.setFillColor(sf::Color(100, 0, 0));  // Dark red
        body.setOutlineColor(sf::Color(50, 0, 0));
        body.setOutlineThickness(3.f);
        window.draw(body);
        
        // Head
        sf::CircleShape head(width * 0.25f);
        head.setPosition({position.x + width * 0.25f, position.y});
        head.setFillColor(sf::Color(120, 0, 0));
        window.draw(head);
        
        // Horns
        sf::ConvexShape horn1(3);
        horn1.setPoint(0, {position.x + width * 0.2f, position.y + height * 0.1f});
        horn1.setPoint(1, {position.x + width * 0.1f, position.y - height * 0.2f});
        horn1.setPoint(2, {position.x + width * 0.35f, position.y + height * 0.05f});
        horn1.setFillColor(sf::Color(80, 0, 0));
        window.draw(horn1);
        
        sf::ConvexShape horn2(3);
        horn2.setPoint(0, {position.x + width * 0.8f, position.y + height * 0.1f});
        horn2.setPoint(1, {position.x + width * 0.9f, position.y - height * 0.2f});
        horn2.setPoint(2, {position.x + width * 0.65f, position.y + height * 0.05f});
        horn2.setFillColor(sf::Color(80, 0, 0));
        window.draw(horn2);
        
        // Eyes (glowing yellow)
        sf::CircleShape eye1(width * 0.05f);
        eye1.setPosition({position.x + width * 0.35f, position.y + height * 0.12f});
        eye1.setFillColor(sf::Color::Yellow);
        window.draw(eye1);
        
        sf::CircleShape eye2(width * 0.05f);
        eye2.setPosition({position.x + width * 0.55f, position.y + height * 0.12f});
        eye2.setFillColor(sf::Color::Yellow);
        window.draw(eye2);
    }
    
    renderMinions(window);
    renderProjectiles(window);
}

void TheDevil::onCollision(GameObject* other) {
    if (other == nullptr) return;
    (void)other->getTag();
}

void TheDevil::startPhase(BossPhase phase) {
    currentPhase = phase;
    attackSequenceTimer = 0;
    
    switch (phase) {
        case BossPhase::PHASE_ONE:
            health = phaseOneHealth;
            maxHealth = phaseOneHealth;
            attackCooldown = 3.0f;
            std::cout << "THE DEVIL PHASE 1: Let the battle begin!" << std::endl;
            break;
            
        case BossPhase::PHASE_TWO:
            health = phaseTwoHealth;
            maxHealth = phaseTwoHealth;
            setupPhase2Platforms();
            transformTo(DevilFormPhase2::SPIDER);
            std::cout << "THE DEVIL PHASE 2: Things just got real!" << std::endl;
            break;
            
        case BossPhase::DEFEATED:
            isDefeated = true;
            std::cout << "YOU DID IT! THE DEVIL IS DEFEATED!" << std::endl;
            break;
            
        default:
            break;
    }
}

void TheDevil::transitionToPhase2() {
    currentPhase = BossPhase::TRANSITION;
    attackSequenceTimer = 0;
    
    minions.clear();
    projectiles.clear();
    
    std::cout << "The Devil is transforming! Phase 2 begins!" << std::endl;
}

void TheDevil::tridentLaserAttack() {
    std::cout << "Trident laser incoming! Jump over it!" << std::endl;
    
    auto laser = std::make_unique<TridentLaser>(position.x, position.y + 100, static_cast<float>(-M_PI / 4));
    projectiles.push_back(std::move(laser));
}

void TheDevil::handSwatAttack() {
    std::cout << "Giant hand coming down - move!" << std::endl;
    
    if (targetPlayer) {
        auto hand = std::make_unique<DevilHand>(targetPlayer->getPosition().x, -100);
        hand->setTarget(targetPlayer->getPosition());
        projectiles.push_back(std::move(hand));
    }
}

void TheDevil::summonMinion() {
    std::cout << "Minions incoming! Take them out!" << std::endl;
    
    int minionType = rand() % 2;
    float spawnX = static_cast<float>(rand() % (SCREEN_WIDTH - 100) + 50);
    
    auto minion = std::make_unique<BossMinion>(
        static_cast<BossMinion::MinionType>(minionType),
        spawnX, 100);
    minion->setTarget(targetPlayer);
    minion->setGroundLevel(groundLevel);
    minions.push_back(std::move(minion));
}

void TheDevil::revealTongue() {
    std::cout << "The Devil stuck out his tongue - parry it!" << std::endl;
    isTongueOut = true;
    
    auto tongue = std::make_unique<EnemyProjectile>(
        position.x, position.y + 150, 0.f, 0.f, 0, 0.f);
    tongue->setIsPink(true);
    tongue->setTag("pink_object");
    projectiles.push_back(std::move(tongue));
}

void TheDevil::transformTo(DevilFormPhase2 form) {
    currentForm = form;
    formTimer = 0;
    
    switch (form) {
        case DevilFormPhase2::SPIDER:
            std::cout << "Whoa! The Devil turned into a giant spider!" << std::endl;
            setDimensions(400, 300);
            formDuration = 8.0f;
            break;
            
        case DevilFormPhase2::BOULDER:
            std::cout << "Now he's a boulder! Avoid the bounces!" << std::endl;
            setDimensions(200, 200);
            formDuration = 6.0f;
            break;
            
        case DevilFormPhase2::GARGOYLE:
            std::cout << "Gargoyle form! Watch for fireballs!" << std::endl;
            setDimensions(250, 250);
            formDuration = 7.0f;
            break;
            
        case DevilFormPhase2::CRYING_HEAD:
            std::cout << "He's crying! Finish him off!" << std::endl;
            setDimensions(150, 150);
            formDuration = 10.0f;
            break;
    }
}

void TheDevil::spiderStomp() {
    if (targetPlayer) {
        position.x = targetPlayer->getPosition().x;
    }
    std::cout << "Watch out! Spider coming down!" << std::endl;
}

void TheDevil::boulderBounce() {
    static float bounceVelX = 5.0f;
    static float bounceVelY = 0.f;
    static const float gravity = 0.5f;
    
    bounceVelY += gravity;
    position.x += bounceVelX;
    position.y += bounceVelY;
    
    if (position.x <= 0 || position.x >= SCREEN_WIDTH - width) {
        bounceVelX = -bounceVelX;
    }
    
    if (position.y >= groundLevel - height) {
        position.y = groundLevel - height;
        bounceVelY = -15.0f;
    }
}

void TheDevil::gargoyleAttack() {
    std::cout << "Gargoyle breathes fire - dodge it!" << std::endl;
    
    if (targetPlayer) {
        sf::Vector2f dir = targetPlayer->getPosition() - position;
        float len = std::sqrt(dir.x * dir.x + dir.y * dir.y);
        if (len > 0) {
            dir.x /= len;
            dir.y /= len;
        }
        
        auto fireball = std::make_unique<EnemyProjectile>(
            position.x, position.y, dir.x, dir.y, 1, 8.0f);
        projectiles.push_back(std::move(fireball));
    }
}

void TheDevil::cryingTears() {
    std::cout << "Pink tears incoming - parry them for cards!" << std::endl;
    
    for (int i = 0; i < tearCount; i++) {
        float tearX = position.x - 50 + i * 33.f;
        auto tear = std::make_unique<PinkTear>(tearX, position.y);
        projectiles.push_back(std::move(tear));
    }
}

void TheDevil::updateMinions(float deltaTime) {
    for (auto& minion : minions) {
        if (minion && minion->getActive()) {
            minion->update(deltaTime);
        }
    }
    
    minions.erase(
        std::remove_if(minions.begin(), minions.end(),
            [](const std::unique_ptr<BossMinion>& m) { return !m || m->isDead(); }),
        minions.end()
    );
}

void TheDevil::renderMinions(sf::RenderWindow& window) {
    for (auto& minion : minions) {
        if (minion && minion->getActive()) {
            minion->render(window);
        }
    }
}

void TheDevil::spawnPitchforks() {
    std::cout << "Pitchforks everywhere - be careful!" << std::endl;
    
    for (int i = 0; i < 5; i++) {
        float spawnX = static_cast<float>(rand() % SCREEN_WIDTH);
        float spawnY = static_cast<float>(rand() % (SCREEN_HEIGHT / 2));
        
        auto pitchfork = std::make_unique<BossMinion>(
            BossMinion::MinionType::PITCHFORK, spawnX, spawnY);
        pitchfork->setTarget(targetPlayer);
        minions.push_back(std::move(pitchfork));
    }
}

void TheDevil::setupPhase2Platforms() {
    std::cout << "The battlefield collapses! Fight on crumbling platforms!" << std::endl;
}

void TheDevil::crumblePlatforms() {
}

void TheDevil::onDeath() {
    isDefeated = true;
    startPhase(BossPhase::DEFEATED);
    
    std::cout << "========================================" << std::endl;
    std::cout << "     CONGRATULATIONS, CHAMPION!" << std::endl;
    std::cout << "  You've defeated The Devil himself!" << std::endl;
    std::cout << "   The contract is finally broken!" << std::endl;
    std::cout << "========================================" << std::endl;
}
