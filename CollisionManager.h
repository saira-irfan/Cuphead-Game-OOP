// CollisionManager.h - Collision Detection System (SFML 3 Compatible)
// OOP Principles: Composition, Association

#ifndef COLLISIONMANAGER_H
#define COLLISIONMANAGER_H

#include "SFML/Graphics.hpp"
#include <vector>
#include <functional>
#include <cmath>
#include <limits>

// Forward declarations
class Player;
class Enemy;
class Boss;
class Projectile;
class Level;

// Collision layer types
enum class CollisionLayer {
    PLAYER,
    PLAYER_PROJECTILE,
    ENEMY,
    ENEMY_PROJECTILE,
    BOSS,
    BOSS_PROJECTILE,
    PLATFORM,
    PARRYABLE
};

// Collision result structure
struct CollisionResult {
    bool collided;
    sf::Vector2f normal;
    float penetration;
    sf::Vector2f contactPoint;
    
    CollisionResult() : collided(false), penetration(0.0f) {}
};

// Collision callback types
using CollisionCallback = std::function<void(void*, void*)>;

// Collision pair for tracking what collides with what
struct CollisionPair {
    CollisionLayer layer1;
    CollisionLayer layer2;
    CollisionCallback callback;
};

class CollisionManager {
private:
    std::vector<CollisionPair> collisionPairs;
    
    // SFML 3: FloatRect uses findIntersection() and position/size members
    static bool checkAABB(const sf::FloatRect& a, const sf::FloatRect& b) {
        return a.findIntersection(b).has_value();
    }
    
    // Circle collision detection
    static bool checkCircle(const sf::Vector2f& pos1, float r1, 
                           const sf::Vector2f& pos2, float r2) {
        float dx = pos2.x - pos1.x;
        float dy = pos2.y - pos1.y;
        float distSq = dx * dx + dy * dy;
        float radiusSum = r1 + r2;
        return distSq <= radiusSum * radiusSum;
    }
    
    // Point in rect
    static bool pointInRect(const sf::Vector2f& point, const sf::FloatRect& rect) {
        return rect.contains(point);
    }
    
    // Get collision normal and penetration for AABB (SFML 3 version)
    static CollisionResult getAABBCollisionDetails(const sf::FloatRect& a, const sf::FloatRect& b) {
        CollisionResult result;
        
        if (!a.findIntersection(b).has_value()) {
            result.collided = false;
            return result;
        }
        
        result.collided = true;
        
        // SFML 3: Use position.x/y and size.x/y instead of left/top/width/height
        float aCenterX = a.position.x + a.size.x / 2.0f;
        float aCenterY = a.position.y + a.size.y / 2.0f;
        float bCenterX = b.position.x + b.size.x / 2.0f;
        float bCenterY = b.position.y + b.size.y / 2.0f;
        
        float overlapX = (a.size.x + b.size.x) / 2.0f - std::abs(aCenterX - bCenterX);
        float overlapY = (a.size.y + b.size.y) / 2.0f - std::abs(aCenterY - bCenterY);
        
        if (overlapX < overlapY) {
            result.penetration = overlapX;
            result.normal.x = (aCenterX < bCenterX) ? -1.0f : 1.0f;
            result.normal.y = 0.0f;
        } else {
            result.penetration = overlapY;
            result.normal.x = 0.0f;
            result.normal.y = (aCenterY < bCenterY) ? -1.0f : 1.0f;
        }
        
        return result;
    }

public:
    CollisionManager() {}
    
    // Register collision handlers
    void registerCollisionPair(CollisionLayer layer1, CollisionLayer layer2, 
                               CollisionCallback callback) {
        CollisionPair pair;
        pair.layer1 = layer1;
        pair.layer2 = layer2;
        pair.callback = callback;
        collisionPairs.push_back(pair);
    }
    
    // Check single collision
    static bool checkCollision(const sf::FloatRect& a, const sf::FloatRect& b) {
        return checkAABB(a, b);
    }
    
    // Check collision with details
    static CollisionResult checkCollisionDetailed(const sf::FloatRect& a, const sf::FloatRect& b) {
        return getAABBCollisionDetails(a, b);
    }
    
    // Check player vs ground (SFML 3 version)
    static bool checkGroundCollision(const sf::FloatRect& playerBounds, float groundY, 
                                     float& penetration) {
        if (playerBounds.position.y + playerBounds.size.y >= groundY) {
            penetration = (playerBounds.position.y + playerBounds.size.y) - groundY;
            return true;
        }
        return false;
    }
    
    // Check player vs platform (SFML 3 version)
    static bool checkPlatformCollision(const sf::FloatRect& playerBounds,
                                       const sf::FloatRect& platformBounds,
                                       float playerVelocityY,
                                       float& penetration) {
        if (playerVelocityY < 0) return false;
        
        float playerBottom = playerBounds.position.y + playerBounds.size.y;
        float platformTop = platformBounds.position.y;
        
        if (playerBottom - playerVelocityY * 0.016f <= platformTop) {
            if (checkAABB(playerBounds, platformBounds)) {
                penetration = playerBottom - platformTop;
                return penetration > 0 && penetration < 20.0f;
            }
        }
        
        return false;
    }
    
    // Check player vs wall (SFML 3 version)
    static bool checkWallCollision(const sf::FloatRect& bounds, float leftWall, 
                                   float rightWall, float& penetration, int& side) {
        if (bounds.position.x < leftWall) {
            penetration = leftWall - bounds.position.x;
            side = -1;
            return true;
        }
        if (bounds.position.x + bounds.size.x > rightWall) {
            penetration = (bounds.position.x + bounds.size.x) - rightWall;
            side = 1;
            return true;
        }
        return false;
    }
    
    // Raycast for line of sight
    static bool raycast(const sf::Vector2f& origin, const sf::Vector2f& direction,
                       const std::vector<sf::FloatRect>& obstacles, 
                       float maxDistance, sf::Vector2f& hitPoint) {
        float closestDist = maxDistance;
        bool hit = false;
        
        sf::Vector2f normDir = direction;
        float len = std::sqrt(normDir.x * normDir.x + normDir.y * normDir.y);
        if (len > 0) {
            normDir.x /= len;
            normDir.y /= len;
        }
        
        for (const auto& rect : obstacles) {
            float steps = maxDistance / 5.0f;
            for (float t = 0; t < maxDistance; t += 5.0f) {
                sf::Vector2f point = origin + normDir * t;
                if (rect.contains(point)) {
                    if (t < closestDist) {
                        closestDist = t;
                        hitPoint = point;
                        hit = true;
                    }
                    break;
                }
            }
        }
        
        return hit;
    }
    
    // Check if point is in any obstacle
    static bool isPointBlocked(const sf::Vector2f& point, 
                              const std::vector<sf::FloatRect>& obstacles) {
        for (const auto& rect : obstacles) {
            if (rect.contains(point)) {
                return true;
            }
        }
        return false;
    }
    
    // Sweep collision for fast-moving objects (SFML 3 version)
    static bool sweepAABB(const sf::FloatRect& a, const sf::Vector2f& velA,
                         const sf::FloatRect& b, float& hitTime, sf::Vector2f& normal) {
        // Extended bounds to account for velocity
        sf::FloatRect sweep = a;
        if (velA.x > 0) {
            sweep.size.x += velA.x;
        } else {
            sweep.position.x += velA.x;
            sweep.size.x -= velA.x;
        }
        if (velA.y > 0) {
            sweep.size.y += velA.y;
        } else {
            sweep.position.y += velA.y;
            sweep.size.y -= velA.y;
        }
        
        if (!checkAABB(sweep, b)) {
            return false;
        }
        
        float xEntry, yEntry, xExit, yExit;
        
        if (velA.x > 0) {
            xEntry = (b.position.x - (a.position.x + a.size.x)) / velA.x;
            xExit = ((b.position.x + b.size.x) - a.position.x) / velA.x;
        } else if (velA.x < 0) {
            xEntry = ((b.position.x + b.size.x) - a.position.x) / velA.x;
            xExit = (b.position.x - (a.position.x + a.size.x)) / velA.x;
        } else {
            xEntry = -std::numeric_limits<float>::infinity();
            xExit = std::numeric_limits<float>::infinity();
        }
        
        if (velA.y > 0) {
            yEntry = (b.position.y - (a.position.y + a.size.y)) / velA.y;
            yExit = ((b.position.y + b.size.y) - a.position.y) / velA.y;
        } else if (velA.y < 0) {
            yEntry = ((b.position.y + b.size.y) - a.position.y) / velA.y;
            yExit = (b.position.y - (a.position.y + a.size.y)) / velA.y;
        } else {
            yEntry = -std::numeric_limits<float>::infinity();
            yExit = std::numeric_limits<float>::infinity();
        }
        
        float entryTime = std::max(xEntry, yEntry);
        float exitTime = std::min(xExit, yExit);
        
        if (entryTime > exitTime || (xEntry < 0 && yEntry < 0) || entryTime > 1.0f) {
            return false;
        }
        
        hitTime = entryTime;
        
        if (xEntry > yEntry) {
            normal.x = (velA.x > 0) ? -1.0f : 1.0f;
            normal.y = 0.0f;
        } else {
            normal.x = 0.0f;
            normal.y = (velA.y > 0) ? -1.0f : 1.0f;
        }
        
        return true;
    }
    
    // Broad phase collision detection
    static std::vector<std::pair<int, int>> broadPhaseCheck(
        const std::vector<sf::FloatRect>& bounds) {
        std::vector<std::pair<int, int>> potentialCollisions;
        
        for (size_t i = 0; i < bounds.size(); i++) {
            for (size_t j = i + 1; j < bounds.size(); j++) {
                if (checkAABB(bounds[i], bounds[j])) {
                    potentialCollisions.push_back({static_cast<int>(i), static_cast<int>(j)});
                }
            }
        }
        
        return potentialCollisions;
    }
};

// NOTE: Platform class is defined in Level.h, not here, to avoid redefinition

#endif // COLLISIONMANAGER_H
