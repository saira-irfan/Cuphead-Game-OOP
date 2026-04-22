/*
 * Hey there! This is my OOP Final Project - a Cuphead Clone!
 * 
 * This file is the heart of all enemy logic. I put a lot of work into
 * making each enemy feel unique with different behaviors and attacks.
 * The Deadly Daisy drops from the sky, Murderous Mushroom hops around,
 * and don't even get me started on the Acorn Maker boss... he's tough!
 *
 * Hope you enjoy playing against these baddies!
 */

#include "Enemy.h"
#include "Player.h"
#include <cmath>
#include <iostream>
#include <algorithm>

using namespace std;

const int SCREEN_WIDTH = 1136;
const int SCREEN_HEIGHT = 896;

// --- Enemy Projectiles (the stuff enemies shoot at you!) ---

EnemyProjectile::EnemyProjectile()
    : GameObject(), damage(1), speed(5.0f), dirX(1.f), dirY(0.f), isPink(false) {
    setTag("enemy_projectile");
}

EnemyProjectile::EnemyProjectile(float x, float y, float dX, float dY, int dmg, float spd)
    : GameObject(x, y), damage(dmg), speed(spd), dirX(dX), dirY(dY), isPink(false) {
    setTag("enemy_projectile");
    
    float len = sqrt(dirX * dirX + dirY * dirY);
    if (len > 0) {
        dirX /= len;
        dirY /= len;
    }
}

EnemyProjectile::~EnemyProjectile() {
}

void EnemyProjectile::update(float deltaTime) {
    (void)deltaTime;
    if (!isActive) return;
    
    position.x += dirX * speed;
    position.y += dirY * speed;
    
    if (sprite) {
        sprite->setPosition(position);
    }
    
    if (position.x < -50 || position.x > SCREEN_WIDTH + 50 ||
        position.y < -50 || position.y > SCREEN_HEIGHT + 50) {
        isActive = false;
    }
}

void EnemyProjectile::render(sf::RenderWindow& window) {
    if (!isVisible || !isActive) return;
    
    if (sprite) {
        window.draw(*sprite);
    } else if (isPink) {
        // Hey! These pink ones can be parried for bonus cards!
        sf::CircleShape pinkDot(12.f);;
        pinkDot.setPosition(position);
        pinkDot.setFillColor(sf::Color::Magenta);
        pinkDot.setOutlineColor(sf::Color::White);
        pinkDot.setOutlineThickness(2.f);
        window.draw(pinkDot);
    } else {
        // Regular enemy bullet - dodge or take damage, friend!
        sf::CircleShape bullet(8.f);;
        bullet.setPosition(position);
        bullet.setFillColor(sf::Color(255, 100, 50));  // nice orange-red color
        bullet.setOutlineColor(sf::Color(200, 50, 0));
        bullet.setOutlineThickness(2.f);
        window.draw(bullet);
    }
}

// --- Enemy Base Class (all enemies inherit from this) ---

Enemy::Enemy()
    : GameObject(), health(1), maxHealth(1), damage(1), scoreValue(0),
      moveSpeed(2.0f), currentState(EnemyState::IDLE), canBeParried(false),
      isPink(false), targetPlayer(nullptr), detectionRange(300.0f),
      attackRange(50.0f), attackCooldown(2.0f), attackTimer(0.f),
      groundLevel(static_cast<float>(SCREEN_HEIGHT - 100)) {
    setTag("enemy");
}

Enemy::Enemy(float x, float y, int hp, int dmg, int score)
    : GameObject(x, y), health(hp), maxHealth(hp), damage(dmg), scoreValue(score),
      moveSpeed(2.0f), currentState(EnemyState::IDLE), canBeParried(false),
      isPink(false), targetPlayer(nullptr), detectionRange(300.0f),
      attackRange(50.0f), attackCooldown(2.0f), attackTimer(0.f),
      groundLevel(static_cast<float>(SCREEN_HEIGHT - 100)) {
    setTag("enemy");
}

Enemy::~Enemy() {
}

void Enemy::update(float deltaTime) {
    if (!isActive || currentState == EnemyState::DEAD) return;
    
    if (attackTimer > 0) {
        attackTimer -= deltaTime;
    }
    
    updateBehavior(deltaTime);
    animController.update(deltaTime);
    
    if (sprite) {
        sprite->setPosition(position);
    }
    
    updateProjectiles(deltaTime);
}

void Enemy::render(sf::RenderWindow& window) {
    if (!isVisible || !isActive) return;
    
    if (sprite) {
        window.draw(*sprite);
    } else {
        // No texture? No problem! Here's a friendly fallback shape
        sf::CircleShape shape(width / 2.f);;
        shape.setPosition(position);
        shape.setFillColor(sf::Color(150, 50, 50));  // Reddish
        shape.setOutlineColor(sf::Color(100, 0, 0));
        shape.setOutlineThickness(2.f);
        window.draw(shape);
        
        // Eyes
        sf::CircleShape eye1(width * 0.1f);
        eye1.setPosition({position.x + width * 0.2f, position.y + height * 0.3f});
        eye1.setFillColor(sf::Color::Yellow);
        window.draw(eye1);
        
        sf::CircleShape eye2(width * 0.1f);
        eye2.setPosition({position.x + width * 0.6f, position.y + height * 0.3f});
        eye2.setFillColor(sf::Color::Yellow);
        window.draw(eye2);
    }
    
    renderProjectiles(window);
}

void Enemy::onCollision(GameObject* other) {
    if (other == nullptr) return;
    (void)other->getTag();
}

void Enemy::takeDamage(int amount) {
    if (currentState == EnemyState::DEAD || currentState == EnemyState::DORMANT) return;
    
    health -= amount;
    setState(EnemyState::HIT);
    
    if (health <= 0) {
        die();
    }
}

void Enemy::die() {
    setState(EnemyState::DYING);
    onDeath();
}

void Enemy::setState(EnemyState newState) {
    currentState = newState;
    
    switch (currentState) {
        case EnemyState::IDLE:
            animController.playAnimation("idle");
            break;
        case EnemyState::MOVING:
            animController.playAnimation("move");
            break;
        case EnemyState::ATTACKING:
            animController.playAnimation("attack");
            break;
        case EnemyState::HIT:
            animController.playAnimation("hit");
            break;
        case EnemyState::DYING:
            animController.playAnimation("death");
            break;
        default:
            break;
    }
}

float Enemy::getDistanceToPlayer() const {
    if (!targetPlayer) return 99999.f;
    
    float playerX = targetPlayer->getPosition().x;
    float playerY = targetPlayer->getPosition().y;
    float diffX = playerX - position.x;
    float diffY = playerY - position.y;
    return sqrt(diffX * diffX + diffY * diffY);
}

bool Enemy::isPlayerInRange(float range) const {
    return getDistanceToPlayer() <= range;
}

void Enemy::updateProjectiles(float deltaTime) {
    for (auto& proj : projectiles) {
        if (proj && proj->getActive()) {
            proj->update(deltaTime);
        }
    }
    
    projectiles.erase(
        std::remove_if(projectiles.begin(), projectiles.end(),
            [](const std::unique_ptr<EnemyProjectile>& p) { return !p || !p->getActive(); }),
        projectiles.end()
    );
}

void Enemy::renderProjectiles(sf::RenderWindow& window) {
    for (auto& proj : projectiles) {
        if (proj && proj->getActive()) {
            proj->render(window);
        }
    }
}

// --- Deadly Daisy: Falls from the sky, shoots petal projectiles! ---==================

DeadlyDaisy::DeadlyDaisy() 
    : Enemy(0, 0, 1, 1, EnemyScore::DEADLY_DAISY), hasLanded(false), fallSpeed(5.0f) {
    moveSpeed = 1.5f;
    setDimensions(40, 50);
    loadTexture("Data/DeadlyDaisy.png");
}

DeadlyDaisy::DeadlyDaisy(float x, float y)
    : Enemy(x, y, 1, 1, EnemyScore::DEADLY_DAISY), hasLanded(false), fallSpeed(5.0f) {
    moveSpeed = 1.5f;
    setDimensions(40, 50);
    loadTexture("Data/DeadlyDaisy.png");
}

DeadlyDaisy::~DeadlyDaisy() {
}

void DeadlyDaisy::updateBehavior(float deltaTime) {
    (void)deltaTime;
    if (!hasLanded) {
        position.y += fallSpeed;
        
        if (position.y >= groundLevel - height) {
            position.y = groundLevel - height;
            hasLanded = true;
            setState(EnemyState::MOVING);
        }
    } else {
        // Attack periodically
        attackTimer -= deltaTime;
        if (attackTimer <= 0 && targetPlayer && isPlayerInRange(400.f)) {
            attack();
            attackTimer = 2.0f;  // Pew pew every 2 seconds
        }
        
        if (targetPlayer) {
            float playerX = targetPlayer->getPosition().x;
            if (playerX < position.x) {
                position.x -= moveSpeed;
            } else {
                position.x += moveSpeed;
            }
        }
    }
}

void DeadlyDaisy::attack() {
    // Shoot a petal projectile at player
    if (targetPlayer) {
        float playerX = targetPlayer->getPosition().x;
        float playerY = targetPlayer->getPosition().y;
        float dX = playerX - position.x;
        float dY = playerY - position.y;
        float len = sqrt(dX * dX + dY * dY);
        if (len > 0) {
            dX /= len;
            dY /= len;
        }
        auto petal = make_unique<EnemyProjectile>(position.x, position.y, dX, dY, 1, 5.0f);
        projectiles.push_back(std::move(petal));
    }
}

void DeadlyDaisy::onDeath() {
    currentState = EnemyState::DEAD;
    isActive = false;
    std::cout << "Deadly Daisy defeated! +" << scoreValue << " points" << std::endl;
}

// --- Aggravating Acorn: Tracks you horizontally then drops! ---==================

AggravatingAcorn::AggravatingAcorn()
    : Enemy(0, 0, 1, 1, EnemyScore::AGGRAVATING_ACORN), isDropping(false),
      horizontalDistance(0.f), maxHorizontalDistance(200.0f), dropSpeed(8.0f) {
    moveSpeed = 4.0f;
    setDimensions(30, 35);
    loadTexture("Data/aggravatingacorn.png");
}

AggravatingAcorn::AggravatingAcorn(float x, float y)
    : Enemy(x, y, 1, 1, EnemyScore::AGGRAVATING_ACORN), isDropping(false),
      horizontalDistance(0.f), maxHorizontalDistance(200.0f), dropSpeed(8.0f) {
    moveSpeed = 4.0f;
    setDimensions(30, 35);
    loadTexture("Data/aggravatingacorn.png");
}

AggravatingAcorn::~AggravatingAcorn() {
}

void AggravatingAcorn::updateBehavior(float deltaTime) {
    (void)deltaTime;
    if (!isDropping) {
        if (targetPlayer) {
            float playerX = targetPlayer->getPosition().x;
            if (std::abs(playerX - position.x) > 20) {
                if (playerX < position.x) {
                    position.x -= moveSpeed;
                } else {
                    position.x += moveSpeed;
                }
            } else {
                isDropping = true;
            }
        }
        
        horizontalDistance += moveSpeed;
        if (horizontalDistance >= maxHorizontalDistance) {
            isDropping = true;
        }
    } else {
        position.y += dropSpeed;
        
        if (position.y >= groundLevel) {
            onDeath();
        }
    }
}

void AggravatingAcorn::attack() {
}

void AggravatingAcorn::onDeath() {
    currentState = EnemyState::DEAD;
    isActive = false;
    std::cout << "Aggravating Acorn defeated! +" << scoreValue << " points" << std::endl;
}

// --- Murderous Mushroom: Hops around, shoots pink smoke clouds! ---
// TIP: Parry the pink smoke for super cards!==================

MurderousMushroom::SmokeCloud::SmokeCloud(float x, float y, float dX, float dY)
    : EnemyProjectile(x, y, dX, dY, 1, 4.0f) {
    isPink = true;
    setTag("pink_object");
    setDimensions(25, 25);
}

void MurderousMushroom::SmokeCloud::update(float deltaTime) {
    EnemyProjectile::update(deltaTime);
}

MurderousMushroom::MurderousMushroom()
    : Enemy(0, 0, 3, 1, EnemyScore::MURDEROUS_MUSHROOM), hopCooldown(1.5f),
      hopTimer(0.f), isHopping(false), hopHeight(100.0f), hopVelocity(0.f), gravity(0.8f) {
    moveSpeed = 2.0f;
    attackCooldown = 3.0f;
    setDimensions(45, 50);
    loadTexture("Data/MurderousMushroom.png");
}

MurderousMushroom::MurderousMushroom(float x, float y)
    : Enemy(x, y, 3, 1, EnemyScore::MURDEROUS_MUSHROOM), hopCooldown(1.5f),
      hopTimer(0.f), isHopping(false), hopHeight(100.0f), hopVelocity(0.f), gravity(0.8f) {
    moveSpeed = 2.0f;
    attackCooldown = 3.0f;
    setDimensions(45, 50);
    loadTexture("Data/MurderousMushroom.png");
}

MurderousMushroom::~MurderousMushroom() {
}

void MurderousMushroom::updateBehavior(float deltaTime) {
    hopTimer += deltaTime;
    
    if (isHopping) {
        hopVelocity += gravity;
        position.y += hopVelocity;
        
        if (targetPlayer) {
            float playerX = targetPlayer->getPosition().x;
            if (playerX < position.x) {
                position.x -= moveSpeed;
            } else {
                position.x += moveSpeed;
            }
        }
        
        if (position.y >= groundLevel - height) {
            position.y = groundLevel - height;
            isHopping = false;
            hopVelocity = 0;
        }
    } else {
        if (hopTimer >= hopCooldown) {
            hop();
            hopTimer = 0;
        }
        
        if (attackTimer <= 0 && isPlayerInRange(detectionRange)) {
            attack();
            attackTimer = attackCooldown;
        }
    }
}

void MurderousMushroom::hop() {
    isHopping = true;
    hopVelocity = -15.0f;
}

void MurderousMushroom::attack() {
    if (targetPlayer) {
        float playerX = targetPlayer->getPosition().x;
        float playerY = targetPlayer->getPosition().y;
        float dX = playerX - position.x;
        float dY = playerY - position.y;
        float len = sqrt(dX * dX + dY * dY);
        if (len > 0) {
            dX /= len;
            dY /= len;
        }
        
        auto cloud = make_unique<SmokeCloud>(position.x, position.y, dX, dY);
        projectiles.push_back(std::move(cloud));
    }
}

void MurderousMushroom::onDeath() {
    currentState = EnemyState::DEAD;
    isActive = false;
    std::cout << "Murderous Mushroom defeated! +" << scoreValue << " points" << std::endl;
}

// --- Toothy Terror: Hides underground, pops up when you're close! ---==================

ToothyTerror::ToothyTerror()
    : Enemy(0, 0, 5, 1, EnemyScore::TOOTHY_TERROR), isHidden(true),
      isAttacking(false), hideTimer(0.f), attackDuration(1.0f), originalY(0) {
    attackCooldown = 3.0f;
    setDimensions(50, 60);
    loadTexture("Data/ToothyTerror.png");
}

ToothyTerror::ToothyTerror(float x, float y)
    : Enemy(x, y, 5, 1, EnemyScore::TOOTHY_TERROR), isHidden(true),
      isAttacking(false), hideTimer(0.f), attackDuration(1.0f), originalY(y) {
    attackCooldown = 3.0f;
    setDimensions(50, 60);
    loadTexture("Data/ToothyTerror.png");
}

ToothyTerror::~ToothyTerror() {
}

void ToothyTerror::updateBehavior(float deltaTime) {
    if (isHidden) {
        if (isPlayerInRange(100.0f)) {
            emerge();
        }
    } else if (isAttacking) {
        hideTimer += deltaTime;
        
        if (hideTimer >= attackDuration) {
            isAttacking = false;
            hideTimer = 0;
            hide();
            attackTimer = attackCooldown;
        }
    } else {
        if (attackTimer <= 0 && isPlayerInRange(attackRange)) {
            attack();
        }
    }
}

void ToothyTerror::hide() {
    isHidden = true;
    position.y = originalY + height;
    animController.playAnimation("hide");
}

void ToothyTerror::emerge() {
    isHidden = false;
    position.y = originalY;
    animController.playAnimation("emerge");
    attack();
}

void ToothyTerror::attack() {
    isAttacking = true;
    hideTimer = 0;
    setState(EnemyState::ATTACKING);
    
    // Shoot a tooth projectile upward at player
    if (targetPlayer) {
        float playerX = targetPlayer->getPosition().x;
        float playerY = targetPlayer->getPosition().y;
        float dX = playerX - position.x;
        float dY = playerY - position.y;
        float len = sqrt(dX * dX + dY * dY);
        if (len > 0) {
            dX /= len;
            dY /= len;
        }
        auto tooth = make_unique<EnemyProjectile>(position.x, position.y - 20, dX, dY, 1, 7.0f);
        projectiles.push_back(std::move(tooth));
    }
}

void ToothyTerror::onDeath() {
    currentState = EnemyState::DEAD;
    isActive = false;
    std::cout << "Toothy Terror defeated! +" << scoreValue << " points" << std::endl;
}

// --- Bothersome Blueberry: Tough guy that takes 3 lives to kill! ---
// Goes dormant when "killed", revives after 5 seconds twice==================

BothersomeBlueberry::BothersomeBlueberry()
    : Enemy(0, 0, 15, 1, 150), dormantTimer(0.f), dormantDuration(5.0f),
      walkingRight(true), platformLeft(0), platformRight(static_cast<float>(SCREEN_WIDTH)),
      timesDefeated(0), maxDefeats(3) {
    moveSpeed = 80.0f;
    setDimensions(80, 90);  // Bigger hitbox to match visual
    loadTexture("Data/BothersomeBlueberry.png");
}

BothersomeBlueberry::BothersomeBlueberry(float x, float y, float platLeft, float platRight)
    : Enemy(x, y, 15, 1, 150), dormantTimer(0.f), dormantDuration(5.0f),
      walkingRight(true), platformLeft(platLeft), platformRight(platRight),
      timesDefeated(0), maxDefeats(3) {
    moveSpeed = 80.0f;
    setDimensions(80, 90);  // Bigger hitbox to match visual
    loadTexture("Data/BothersomeBlueberry.png");
}

BothersomeBlueberry::~BothersomeBlueberry() {
}

void BothersomeBlueberry::updateBehavior(float deltaTime) {
    if (currentState == EnemyState::DORMANT) {
        dormantTimer += deltaTime;
        if (dormantTimer >= dormantDuration && timesDefeated < maxDefeats) {
            revive();
        }
    } else {
        if (walkingRight) {
            position.x += moveSpeed * deltaTime;
            if (position.x >= platformRight - width) {
                walkingRight = false;
            }
        } else {
            position.x -= moveSpeed * deltaTime;
            if (position.x <= platformLeft) {
                walkingRight = true;
            }
        }
        
        // Shoot berries at player
        attackTimer -= deltaTime;
        if (attackTimer <= 0 && targetPlayer && isPlayerInRange(350.f)) {
            attack();
            attackTimer = 1.5f;  // This angry berry shoots fast!
        }
    }
}

void BothersomeBlueberry::goDormant() {
    setState(EnemyState::DORMANT);
    dormantTimer = 0;
    animController.playAnimation("dormant");
}

void BothersomeBlueberry::revive() {
    health = maxHealth;
    setState(EnemyState::MOVING);
    animController.playAnimation("move");
}

void BothersomeBlueberry::attack() {
    // Shoot a berry projectile at player
    if (targetPlayer) {
        float playerX = targetPlayer->getPosition().x;
        float playerY = targetPlayer->getPosition().y;
        float dX = playerX - position.x;
        float dY = playerY - position.y;
        float len = sqrt(dX * dX + dY * dY);
        if (len > 0) {
            dX /= len;
            dY /= len;
        }
        auto berry = make_unique<EnemyProjectile>(position.x, position.y, dX, dY, 1, 6.0f);
        projectiles.push_back(std::move(berry));
    }
}

void BothersomeBlueberry::onDeath() {
    timesDefeated++;
    if (timesDefeated >= maxDefeats) {
        // Actually die after being defeated 3 times
        isActive = false;
    } else {
        // Go dormant and can revive
        goDormant();
    }
}

// --- Terrible Tulip: Stationary shooter, fires exploding seeds! ---==================

TerribleTulip::ExplodingSeed::ExplodingSeed(float x, float y, float dX, float dY)
    : EnemyProjectile(x, y, dX, dY, 1, 6.0f), hasExploded(false), explosionRadius(50.0f) {
    setDimensions(15, 15);
}

void TerribleTulip::ExplodingSeed::update(float deltaTime) {
    (void)deltaTime;
    if (!isActive || hasExploded) return;
    
    position.x += dirX * speed;
    position.y += dirY * speed;
    
    if (sprite) {
        sprite->setPosition(position);
    }
    
    if (position.y >= SCREEN_HEIGHT - 100) {
        explode();
    }
    
    if (position.x < -50 || position.x > SCREEN_WIDTH + 50) {
        isActive = false;
    }
}

void TerribleTulip::ExplodingSeed::explode() {
    hasExploded = true;
    isActive = false;
}

TerribleTulip::TerribleTulip()
    : Enemy(0, 0, 3, 1, EnemyScore::TERRIBLE_TULIP), shootCooldown(2.0f), shootTimer(0.f) {
    setDimensions(50, 70);
    loadTexture("Data/TerribleTulip.png");
}

TerribleTulip::TerribleTulip(float x, float y)
    : Enemy(x, y, 3, 1, EnemyScore::TERRIBLE_TULIP), shootCooldown(2.0f), shootTimer(0.f) {
    setDimensions(50, 70);
    loadTexture("Data/TerribleTulip.png");
}

TerribleTulip::~TerribleTulip() {
}

void TerribleTulip::updateBehavior(float deltaTime) {
    shootTimer += deltaTime;
    
    if (shootTimer >= shootCooldown) {
        attack();
        shootTimer = 0;
    }
}

void TerribleTulip::attack() {
    if (targetPlayer) {
        float playerX = targetPlayer->getPosition().x;
        float playerY = targetPlayer->getPosition().y;
        float dX = playerX - position.x;
        float dY = playerY - position.y;
        float len = sqrt(dX * dX + dY * dY);
        if (len > 0) {
            dX /= len;
            dY /= len;
        }
        
        auto seed = make_unique<ExplodingSeed>(position.x, position.y, dX, dY);
        projectiles.push_back(std::move(seed));
        
        setState(EnemyState::ATTACKING);
    }
}

void TerribleTulip::onDeath() {
    currentState = EnemyState::DEAD;
    isActive = false;
    std::cout << "Terrible Tulip defeated! +" << scoreValue << " points" << std::endl;
}

// --- ACORN MAKER: The Mini-Boss of Level 1! ---
// Spawns Aggravating Acorns continuously. Kill it to win the level!==================

AcornMaker::AcornMaker()
    : Enemy(0, 0, 10, 0, EnemyScore::ACORN_MAKER), spawnCooldown(3.0f),
      spawnTimer(0.f), maxSpawnedAcorns(5), currentAcornCount(0) {
    setDimensions(80, 100);
    loadTexture("Data/AcornMaker.png");
}

AcornMaker::AcornMaker(float x, float y)
    : Enemy(x, y, 10, 0, EnemyScore::ACORN_MAKER), spawnCooldown(3.0f),
      spawnTimer(0.f), maxSpawnedAcorns(5), currentAcornCount(0) {
    setDimensions(80, 100);
    loadTexture("Data/AcornMaker.png");
}

AcornMaker::~AcornMaker() {
    pendingAcorns.clear();
}

void AcornMaker::updateBehavior(float deltaTime) {
    spawnTimer += deltaTime;
    
    if (spawnTimer >= spawnCooldown && currentAcornCount < maxSpawnedAcorns) {
        attack();
        spawnTimer = 0;
    }
}

void AcornMaker::attack() {
    spawnAcorn();
}

void AcornMaker::spawnAcorn() {
    auto acorn = std::make_unique<AggravatingAcorn>(position.x, position.y - 50);
    acorn->setTarget(targetPlayer);
    acorn->setGroundLevel(groundLevel);
    pendingAcorns.push_back(std::move(acorn));
    currentAcornCount++;
    
    std::cout << "Acorn Maker spawned an Aggravating Acorn! (Total: " << currentAcornCount << ")" << std::endl;
}

std::unique_ptr<AggravatingAcorn> AcornMaker::popPendingAcorn() {
    if (pendingAcorns.empty()) return nullptr;
    auto acorn = std::move(pendingAcorns.back());
    pendingAcorns.pop_back();
    return acorn;
}

void AcornMaker::onDeath() {
    currentState = EnemyState::DEAD;
    isActive = false;
    std::cout << "Acorn Maker destroyed! +" << scoreValue << " points" << std::endl;
}
