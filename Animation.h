/*
 * Cuphead Clone - OOP Final Project
 * Animation.h - Animation system for sprite animations (SFML 3)
 */

#ifndef ANIMATION_H
#define ANIMATION_H

#include <SFML/Graphics.hpp>
#include <vector>
#include <string>

class Animation {
private:
    sf::Texture* texture;
    std::vector<sf::IntRect> frames;
    
    int currentFrame;
    int totalFrames;
    float frameTime;
    float elapsedTime;
    
    bool isLooping;
    bool isPlaying;
    bool isFinished;
    
    sf::Vector2i frameSize;
    
public:
    Animation() : texture(nullptr), currentFrame(0), totalFrames(0),
                  frameTime(0.1f), elapsedTime(0.f), isLooping(true),
                  isPlaying(false), isFinished(false), frameSize(0, 0) {}
                  
    Animation(sf::Texture* tex, int frameWidth, int frameHeight, int frameCount, float frameDuration, bool loop = true)
        : texture(tex), currentFrame(0), totalFrames(frameCount),
          frameTime(frameDuration), elapsedTime(0.f), isLooping(loop),
          isPlaying(false), isFinished(false), frameSize(frameWidth, frameHeight) {
        setFrames(0, 0, frameWidth, frameHeight, frameCount);
    }
    
    ~Animation() = default;
    
    void setTexture(sf::Texture* tex) { texture = tex; }
    
    void addFrame(const sf::IntRect& frame) {
        frames.push_back(frame);
        totalFrames = static_cast<int>(frames.size());
    }
    
    void setFrames(int startX, int startY, int frameWidth, int frameHeight, int count) {
        frames.clear();
        for (int i = 0; i < count; i++) {
            frames.push_back(sf::IntRect({startX + i * frameWidth, startY}, {frameWidth, frameHeight}));
        }
        totalFrames = count;
        frameSize = sf::Vector2i(frameWidth, frameHeight);
    }
    
    void setFrameTime(float time) { frameTime = time; }
    void setLooping(bool loop) { isLooping = loop; }
    
    void play() { isPlaying = true; isFinished = false; }
    void pause() { isPlaying = false; }
    void stop() { isPlaying = false; currentFrame = 0; elapsedTime = 0; }
    void reset() { currentFrame = 0; elapsedTime = 0; isFinished = false; }
    
    void update(float deltaTime) {
        if (!isPlaying || totalFrames == 0) return;
        
        elapsedTime += deltaTime;
        
        if (elapsedTime >= frameTime) {
            elapsedTime = 0;
            currentFrame++;
            
            if (currentFrame >= totalFrames) {
                if (isLooping) {
                    currentFrame = 0;
                } else {
                    currentFrame = totalFrames - 1;
                    isFinished = true;
                    isPlaying = false;
                }
            }
        }
    }
    
    sf::IntRect getCurrentFrame() const {
        if (frames.empty()) return sf::IntRect({0, 0}, {32, 32});
        return frames[currentFrame];
    }
    
    bool isAnimationFinished() const { return isFinished; }
    bool isAnimationPlaying() const { return isPlaying; }
    int getCurrentFrameIndex() const { return currentFrame; }
    int getTotalFrames() const { return totalFrames; }
};

// Animation Controller - manages multiple animations for an entity
class AnimationController {
private:
    std::vector<Animation> animations;
    std::vector<std::string> animationNames;
    
    int currentAnimationIndex;
    sf::Sprite* targetSprite;
    
public:
    AnimationController() : currentAnimationIndex(-1), targetSprite(nullptr) {}
    AnimationController(sf::Sprite* sprite) : currentAnimationIndex(-1), targetSprite(sprite) {}
    ~AnimationController() = default;
    
    void addAnimation(const std::string& name, const Animation& anim) {
        animationNames.push_back(name);
        animations.push_back(anim);
    }
    
    void playAnimation(const std::string& name) {
        for (size_t i = 0; i < animationNames.size(); i++) {
            if (animationNames[i] == name) {
                playAnimation(static_cast<int>(i));
                return;
            }
        }
    }
    
    void playAnimation(int index) {
        if (index < 0 || index >= static_cast<int>(animations.size())) return;
        
        if (currentAnimationIndex != index) {
            currentAnimationIndex = index;
            animations[index].reset();
        }
        animations[index].play();
    }
    
    void update(float deltaTime) {
        if (currentAnimationIndex < 0 || currentAnimationIndex >= static_cast<int>(animations.size())) return;
        
        animations[currentAnimationIndex].update(deltaTime);
        
        if (targetSprite) {
            sf::IntRect frame = animations[currentAnimationIndex].getCurrentFrame();
            targetSprite->setTextureRect(frame);
        }
    }
    
    std::string getCurrentAnimationName() const {
        if (currentAnimationIndex >= 0 && currentAnimationIndex < static_cast<int>(animationNames.size())) {
            return animationNames[currentAnimationIndex];
        }
        return "";
    }
    
    Animation* getCurrentAnimation() {
        if (currentAnimationIndex >= 0 && currentAnimationIndex < static_cast<int>(animations.size())) {
            return &animations[currentAnimationIndex];
        }
        return nullptr;
    }
    
    void setTargetSprite(sf::Sprite* sprite) { targetSprite = sprite; }
};

#endif // ANIMATION_H
