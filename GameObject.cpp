/*
 * GameObject.cpp - The granddaddy of all game objects!
 * 
 * Everything in the game inherits from this class: players, enemies,
 * projectiles, platforms... you name it. It handles the basics like
 * position, velocity, collision detection, and sprite rendering.
 * 
 * This is classic OOP inheritance in action - one base class to rule them all!
 */

#include "GameObject.h"
#include <iostream>

using namespace std;

// Default constructor
GameObject::GameObject() 
    : position(0.f, 0.f), velocity(0.f, 0.f), width(0.f), height(0.f),
      isActive(true), isVisible(true), tag("") {
    // sprite is std::optional, starts empty
}

// Parameterized constructor
GameObject::GameObject(float x, float y) 
    : position(x, y), velocity(0.f, 0.f), width(0.f), height(0.f),
      isActive(true), isVisible(true), tag("") {
    // sprite is std::optional, starts empty
}

// Destructor
GameObject::~GameObject() {
    // Virtual destructor for proper cleanup in derived classes
}

// Handle collision with another object (can be overridden)
void GameObject::onCollision(GameObject* other) {
    // Default implementation - do nothing
    // Derived classes can override for specific behavior
}

// Get bounding box for collision detection (SFML 3 syntax)
sf::FloatRect GameObject::getBounds() const {
    return sf::FloatRect({position.x, position.y}, {width, height});
}

// Check collision with another object using AABB (SFML 3)
bool GameObject::checkCollision(const GameObject& other) const {
    return getBounds().findIntersection(other.getBounds()).has_value();
}

// Set position using separate coordinates
void GameObject::setPosition(float x, float y) {
    position.x = x;
    position.y = y;
    if (sprite) {
        sprite->setPosition(position);
    }
}

// Set position using vector
void GameObject::setPosition(const sf::Vector2f& pos) {
    position = pos;
    if (sprite) {
        sprite->setPosition(position);
    }
}

// Set velocity using separate components
void GameObject::setVelocity(float vx, float vy) {
    velocity.x = vx;
    velocity.y = vy;
}

// Set velocity using vector
void GameObject::setVelocity(const sf::Vector2f& vel) {
    velocity = vel;
}

// Move by offset
void GameObject::move(float dx, float dy) {
    position.x += dx;
    position.y += dy;
    if (sprite) {
        sprite->setPosition(position);
    }
}

// Move by vector offset
void GameObject::move(const sf::Vector2f& offset) {
    position += offset;
    if (sprite) {
        sprite->setPosition(position);
    }
}

// Load texture from file
bool GameObject::loadTexture(const std::string& filename) {
    if (!texture.loadFromFile(filename)) {
        std::cerr << "Error: Failed to load texture: " << filename << std::endl;
        return false;
    }
    // SFML 3: Create sprite with texture
    sprite.emplace(texture);
    
    sf::Vector2u size = texture.getSize();
    width = static_cast<float>(size.x);
    height = static_cast<float>(size.y);
    
    return true;
}

// Set sprite scale (SFML 3 uses Vector2f)
void GameObject::setScale(float scaleX, float scaleY) {
    if (sprite) {
        sprite->setScale({scaleX, scaleY});
        width *= scaleX;
        height *= scaleY;
    }
}

// Set texture rectangle for sprite sheets (SFML 3 IntRect)
void GameObject::setTextureRect(const sf::IntRect& rect) {
    if (sprite) {
        sprite->setTextureRect(rect);
        width = static_cast<float>(rect.size.x);
        height = static_cast<float>(rect.size.y);
    }
}
