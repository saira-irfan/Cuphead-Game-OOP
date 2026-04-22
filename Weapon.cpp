/*
 * Weapon.cpp - All the pew pew goes here!
 * 
 * I implemented all 6 weapons from the original game:
 * - Peashooter: Your trusty default, rapid fire goodness
 * - Spread: Shotgun style, lots of bullets in a cone
 * - Chaser: Home in on enemies, great for beginners!
 * - Lobber: Bouncy grenades with high damage
 * - Charge: Hold to power up, release for a big blast
 * - Roundabout: Boomerang bullets that come back!
 * 
 * Each weapon also has an EX move when you have super cards.
 */

#include "Weapon.h"
#include "Player.h"
#include <cmath>
#include <algorithm>

using namespace std;

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

const int SCREEN_WIDTH = 1136;
const int SCREEN_HEIGHT = 896;

// --- Projectile Base Class (bullets, shots, etc.) ---==================

Projectile::Projectile() 
    : GameObject(), damage(10), speed(10.0f), lifetime(5.0f), elapsedTime(0.f),
      type(ProjectileType::PEASHOOTER), direction(1.f, 0.f),
      isPink(false), isEXShot(false), owner(nullptr) {
    setTag("projectile");
}

Projectile::Projectile(float x, float y, const sf::Vector2f& dir, int dmg, float spd)
    : GameObject(x, y), damage(dmg), speed(spd), lifetime(5.0f), elapsedTime(0.f),
      type(ProjectileType::PEASHOOTER), direction(dir),
      isPink(false), isEXShot(false), owner(nullptr) {
    setTag("projectile");
    
    // Normalize direction
    float length = std::sqrt(direction.x * direction.x + direction.y * direction.y);
    if (length > 0) {
        direction.x /= length;
        direction.y /= length;
    }
}

Projectile::~Projectile() {
}

void Projectile::update(float deltaTime) {
    if (!isActive) return;
    
    // Move in direction
    position.x += direction.x * speed;
    position.y += direction.y * speed;
    
    if (sprite) {
        sprite->setPosition(position);
    }
    
    // Update lifetime
    elapsedTime += deltaTime;
    if (elapsedTime >= lifetime) {
        onExpire();
    }
    
    // Only check vertical bounds - horizontal is fine with scrolling camera
    // This was a tricky bug to fix!
    if (position.y < -100 || position.y > SCREEN_HEIGHT + 100) {
        isActive = false;
    }
}

void Projectile::render(sf::RenderWindow& window) {
    if (!isVisible || !isActive) return;
    
    if (sprite) {
        window.draw(*sprite);
    } else {
        // Draw placeholder
        sf::RectangleShape shape({width, height});
        shape.setPosition(position);
        shape.setFillColor(sf::Color::Yellow);
        window.draw(shape);
    }
}

void Projectile::onCollision(GameObject* other) {
    if (other == nullptr || !isActive) return;
    
    if (other == owner) return;
    
    std::string otherTag = other->getTag();
    
    if (otherTag == "enemy" || otherTag == "boss") {
        onHit(other);
    }
}

void Projectile::onHit(GameObject* target) {
    (void)target;
    isActive = false;
}

void Projectile::onExpire() {
    isActive = false;
}

// --- Weapon Base Class (all guns inherit from this) ---==================

Weapon::Weapon() 
    : name("Weapon"), baseDamage(10), fireRate(5.0f), timeSinceLastShot(1.0f),
      owner(nullptr), isAutomatic(true) {
}

Weapon::Weapon(const std::string& weaponName, int damage, float rate)
    : name(weaponName), baseDamage(damage), fireRate(rate), timeSinceLastShot(1.0f),
      owner(nullptr), isAutomatic(true) {
}

Weapon::~Weapon() {
    clearProjectiles();
}

void Weapon::update(float deltaTime) {
    timeSinceLastShot += deltaTime;
    updateProjectiles(deltaTime);
}

void Weapon::render(sf::RenderWindow& window) {
    renderProjectiles(window);
}

void Weapon::updateProjectiles(float deltaTime) {
    for (auto& proj : activeProjectiles) {
        if (proj && proj->getActive()) {
            proj->update(deltaTime);
        }
    }
    
    activeProjectiles.erase(
        std::remove_if(activeProjectiles.begin(), activeProjectiles.end(),
            [](const std::unique_ptr<Projectile>& p) { return !p || !p->getActive(); }),
        activeProjectiles.end()
    );
}

void Weapon::renderProjectiles(sf::RenderWindow& window) {
    for (auto& proj : activeProjectiles) {
        if (proj && proj->getActive()) {
            proj->render(window);
        }
    }
}

void Weapon::clearProjectiles() {
    activeProjectiles.clear();
}

// --- Peashooter: Your default weapon, rapid fire peas! ---==================

Peashooter::PeashooterProjectile::PeashooterProjectile(float x, float y, const sf::Vector2f& dir, int dmg)
    : Projectile(x, y, dir, dmg, 15.0f) {
    type = ProjectileType::PEASHOOTER;
    setDimensions(20, 15);
    loadTexture("Data/peashooter.png");
}

void Peashooter::PeashooterProjectile::update(float deltaTime) {
    Projectile::update(deltaTime);
}

Peashooter::Peashooter() : Weapon("Peashooter", 10, 8.0f) {
}

Peashooter::~Peashooter() {
}

void Peashooter::fire(const sf::Vector2f& position, const sf::Vector2f& direction) {
    if (!canFire()) return;
    
    auto projectile = std::make_unique<PeashooterProjectile>(
        position.x, position.y, direction, baseDamage);
    projectile->setOwner(owner);
    activeProjectiles.push_back(std::move(projectile));
    
    resetFireTimer();
}

void Peashooter::executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) {
    auto projectile = std::make_unique<PeashooterProjectile>(
        position.x, position.y, direction, baseDamage * 5);
    projectile->setOwner(owner);
    projectile->setEX(true);
    projectile->setScale(3.0f, 3.0f);
    activeProjectiles.push_back(std::move(projectile));
}

// --- Spread: Shotgun blast, 8 bullets in a cone! ---==================

Spread::SpreadProjectile::SpreadProjectile(float x, float y, const sf::Vector2f& dir, int dmg)
    : Projectile(x, y, dir, dmg, 12.0f) {
    type = ProjectileType::SPREAD;
    lifetime = 0.5f;
    setDimensions(15, 15);
    loadTexture("Data/Spread.png");
}

void Spread::SpreadProjectile::update(float deltaTime) {
    Projectile::update(deltaTime);
}

Spread::Spread() : Weapon("Spread", 8, 6.0f), projectilesPerShot(8), spreadAngle(60.0f) {
}

Spread::~Spread() {
}

void Spread::fire(const sf::Vector2f& position, const sf::Vector2f& direction) {
    if (!canFire()) return;
    
    float baseAngle = std::atan2(direction.y, direction.x);
    float halfSpread = spreadAngle * static_cast<float>(M_PI) / 180.0f / 2.0f;
    
    for (int i = 0; i < projectilesPerShot; i++) {
        float angle = baseAngle - halfSpread + (halfSpread * 2.0f * i / (projectilesPerShot - 1));
        sf::Vector2f spreadDir(std::cos(angle), std::sin(angle));
        
        auto projectile = std::make_unique<SpreadProjectile>(
            position.x, position.y, spreadDir, baseDamage);
        projectile->setOwner(owner);
        activeProjectiles.push_back(std::move(projectile));
    }
    
    resetFireTimer();
}

void Spread::executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) {
    float baseAngle = std::atan2(direction.y, direction.x);
    float halfSpread = 90.0f * static_cast<float>(M_PI) / 180.0f / 2.0f;
    
    for (int i = 0; i < 16; i++) {
        float angle = baseAngle - halfSpread + (halfSpread * 2.0f * i / 15);
        sf::Vector2f spreadDir(std::cos(angle), std::sin(angle));
        
        auto projectile = std::make_unique<SpreadProjectile>(
            position.x, position.y, spreadDir, baseDamage * 3);
        projectile->setOwner(owner);
        projectile->setEX(true);
        activeProjectiles.push_back(std::move(projectile));
    }
}

// --- Chaser: Homing bullets that track enemies! ---==================

Chaser::ChaserProjectile::ChaserProjectile(float x, float y, int dmg)
    : Projectile(x, y, sf::Vector2f(1.f, 0.f), dmg, 8.0f), target(nullptr), turnSpeed(5.0f) {
    type = ProjectileType::CHASER;
    lifetime = 10.0f;
    setDimensions(15, 15);
    loadTexture("Data/chaser.png");
}

void Chaser::ChaserProjectile::update(float deltaTime) {
    if (!isActive) return;
    
    if (target && target->getActive()) {
        sf::Vector2f targetPos = target->getPosition();
        sf::Vector2f toTarget = targetPos - position;
        float distance = std::sqrt(toTarget.x * toTarget.x + toTarget.y * toTarget.y);
        
        if (distance > 0) {
            sf::Vector2f desiredDir(toTarget.x / distance, toTarget.y / distance);
            
            direction.x += (desiredDir.x - direction.x) * turnSpeed * deltaTime;
            direction.y += (desiredDir.y - direction.y) * turnSpeed * deltaTime;
            
            float len = std::sqrt(direction.x * direction.x + direction.y * direction.y);
            if (len > 0) {
                direction.x /= len;
                direction.y /= len;
            }
        }
    }
    
    Projectile::update(deltaTime);
}

Chaser::Chaser() : Weapon("Chaser", 6, 6.0f), enemyList(nullptr) {
}

Chaser::~Chaser() {
}

void Chaser::fire(const sf::Vector2f& position, const sf::Vector2f& direction) {
    (void)direction;
    if (!canFire()) return;
    
    auto projectile = std::make_unique<ChaserProjectile>(position.x, position.y, baseDamage);
    projectile->setOwner(owner);
    
    if (enemyList && !enemyList->empty()) {
        float nearestDist = 99999.f;
        GameObject* nearest = nullptr;
        
        for (auto* enemy : *enemyList) {
            if (enemy && enemy->getActive()) {
                sf::Vector2f diff = enemy->getPosition() - position;
                float dist = std::sqrt(diff.x * diff.x + diff.y * diff.y);
                if (dist < nearestDist) {
                    nearestDist = dist;
                    nearest = enemy;
                }
            }
        }
        
        projectile->setTarget(nearest);
    }
    
    activeProjectiles.push_back(std::move(projectile));
    resetFireTimer();
}

void Chaser::executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) {
    (void)direction;
    for (int i = 0; i < 5; i++) {
        auto projectile = std::make_unique<ChaserProjectile>(
            position.x, position.y + i * 20.f, baseDamage * 2);
        projectile->setOwner(owner);
        projectile->setEX(true);
        
        if (enemyList && !enemyList->empty()) {
            size_t targetIdx = static_cast<size_t>(i) % enemyList->size();
            projectile->setTarget((*enemyList)[targetIdx]);
        }
        
        activeProjectiles.push_back(std::move(projectile));
    }
}

void Chaser::setTargetList(std::vector<GameObject*>* enemies) {
    enemyList = enemies;
}

// --- Lobber: Bouncy grenades with arc trajectory! ---==================

Lobber::LobberProjectile::LobberProjectile(float x, float y, const sf::Vector2f& dir, int dmg)
    : Projectile(x, y, dir, dmg, 10.0f), gravity(0.5f), bounceCount(0), maxBounces(2) {
    type = ProjectileType::LOBBER;
    setDimensions(25, 25);
    loadTexture("Data/lobber.png");
}

void Lobber::LobberProjectile::update(float deltaTime) {
    if (!isActive) return;
    
    velocity.y += gravity;
    
    position.x += direction.x * speed;
    position.y += velocity.y;
    
    if (sprite) {
        sprite->setPosition(position);
    }
    
    if (position.y >= SCREEN_HEIGHT - 100) {
        bounce(static_cast<float>(SCREEN_HEIGHT - 100));
    }
    
    elapsedTime += deltaTime;
    if (elapsedTime >= lifetime) {
        onExpire();
    }
    
    if (position.x < -100 || position.x > SCREEN_WIDTH + 100) {
        isActive = false;
    }
}

void Lobber::LobberProjectile::bounce(float groundY) {
    if (bounceCount >= maxBounces) {
        isActive = false;
        return;
    }
    
    position.y = groundY - height;
    velocity.y = -velocity.y * 0.7f;
    bounceCount++;
}

Lobber::Lobber() : Weapon("Lobber", 15, 4.0f) {
}

Lobber::~Lobber() {
}

void Lobber::fire(const sf::Vector2f& position, const sf::Vector2f& direction) {
    if (!canFire()) return;
    
    sf::Vector2f lobDir(direction.x, -0.5f);
    
    auto projectile = std::make_unique<LobberProjectile>(position.x, position.y, lobDir, baseDamage);
    projectile->setOwner(owner);
    projectile->setVelocity(0, -8.0f);
    activeProjectiles.push_back(std::move(projectile));
    
    resetFireTimer();
}

void Lobber::executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) {
    sf::Vector2f lobDir(direction.x, -0.5f);
    
    auto projectile = std::make_unique<LobberProjectile>(position.x, position.y, lobDir, baseDamage * 4);
    projectile->setOwner(owner);
    projectile->setEX(true);
    projectile->setVelocity(0, -12.0f);
    projectile->setScale(2.0f, 2.0f);
    activeProjectiles.push_back(std::move(projectile));
}

// --- Charge: Hold to power up, release for BIG damage! ---==================

Charge::ChargeProjectile::ChargeProjectile(float x, float y, const sf::Vector2f& dir, int dmg, float charge)
    : Projectile(x, y, dir, dmg, 12.0f), chargeLevel(charge) {
    type = ProjectileType::CHARGE;
    
    float scale = 0.5f + chargeLevel * 1.5f;
    setDimensions(20 * scale, 20 * scale);
    loadTexture("Data/charge.png");
}

void Charge::ChargeProjectile::update(float deltaTime) {
    Projectile::update(deltaTime);
}

Charge::Charge() : Weapon("Charge", 25, 1.0f), chargeTime(0.f), maxChargeTime(1.5f), isCharging(false) {
    isAutomatic = false;
}

Charge::~Charge() {
}

void Charge::update(float deltaTime) {
    // Update charging
    if (isCharging) {
        chargeTime += deltaTime;
        if (chargeTime > maxChargeTime) {
            chargeTime = maxChargeTime;
        }
    }
    // Update projectiles
    Weapon::update(deltaTime);
}

void Charge::fire(const sf::Vector2f& position, const sf::Vector2f& direction) {
    (void)position;
    (void)direction;
    if (!isCharging) {
        startCharging();
    }
}

void Charge::startCharging() {
    isCharging = true;
    chargeTime = 0.f;
}

void Charge::updateCharge(float deltaTime) {
    if (isCharging) {
        chargeTime += deltaTime;
        if (chargeTime > maxChargeTime) {
            chargeTime = maxChargeTime;
        }
    }
}

void Charge::releaseCharge(const sf::Vector2f& position, const sf::Vector2f& direction) {
    if (!isCharging) return;
    
    float chargePercent = chargeTime / maxChargeTime;
    int damage = static_cast<int>(baseDamage * (0.5f + chargePercent * 2.0f));
    
    auto projectile = std::make_unique<ChargeProjectile>(
        position.x, position.y, direction, damage, chargePercent);
    projectile->setOwner(owner);
    activeProjectiles.push_back(std::move(projectile));
    
    isCharging = false;
    chargeTime = 0.f;
}

void Charge::executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) {
    auto projectile = std::make_unique<ChargeProjectile>(
        position.x, position.y, direction, baseDamage * 5, 1.0f);
    projectile->setOwner(owner);
    projectile->setEX(true);
    projectile->setScale(2.5f, 2.5f);
    activeProjectiles.push_back(std::move(projectile));
}

// --- Roundabout: Boomerang bullets that come back! ---==================

Roundabout::RoundaboutProjectile::RoundaboutProjectile(float x, float y, const sf::Vector2f& dir, int dmg)
    : Projectile(x, y, dir, dmg, 8.0f), travelDistance(0.f), maxForwardDistance(200.0f),
      isReturning(false), startPosition(x, y) {
    type = ProjectileType::ROUNDABOUT;
    lifetime = 10.0f;
    setDimensions(25, 25);
    loadTexture("Data/roundabout.png");
}

void Roundabout::RoundaboutProjectile::update(float deltaTime) {
    if (!isActive) return;
    
    if (!isReturning) {
        position.x += direction.x * speed;
        position.y += direction.y * speed;
        travelDistance += speed;
        
        if (travelDistance >= maxForwardDistance) {
            isReturning = true;
            direction.x = -direction.x;
            speed *= 1.5f;
        }
    } else {
        position.x += direction.x * speed;
        position.y += direction.y * speed;
    }
    
    if (sprite) {
        sprite->setPosition(position);
    }
    
    elapsedTime += deltaTime;
    if (elapsedTime >= lifetime) {
        onExpire();
    }
    
    if (position.x < -200 || position.x > SCREEN_WIDTH + 200) {
        isActive = false;
    }
}

Roundabout::Roundabout() : Weapon("Roundabout", 12, 5.0f) {
}

Roundabout::~Roundabout() {
}

void Roundabout::fire(const sf::Vector2f& position, const sf::Vector2f& direction) {
    if (!canFire()) return;
    
    auto projectile = std::make_unique<RoundaboutProjectile>(
        position.x, position.y, direction, baseDamage);
    projectile->setOwner(owner);
    activeProjectiles.push_back(std::move(projectile));
    
    resetFireTimer();
}

void Roundabout::executeEXMove(const sf::Vector2f& position, const sf::Vector2f& direction) {
    for (int i = -1; i <= 1; i++) {
        float angle = std::atan2(direction.y, direction.x) + i * 0.3f;
        sf::Vector2f dir(std::cos(angle), std::sin(angle));
        
        auto projectile = std::make_unique<RoundaboutProjectile>(
            position.x, position.y, dir, baseDamage * 2);
        projectile->setOwner(owner);
        projectile->setEX(true);
        activeProjectiles.push_back(std::move(projectile));
    }
}
