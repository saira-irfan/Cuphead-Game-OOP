/*
 * Menu.cpp - All the menus and UI screens!
 * 
 * Navigate through:
 * - Main Menu: Start a new adventure or continue an old one
 * - Character Select: Choose between Cuphead (damage) or Mugman (defense)
 * - Overworld: Pick your level from the world map
 * - Pause Menu: Take a breather, save your game, or rewind time!
 * - Victory/Game Over: Celebrate your wins or cry at your defeats
 * 
 * Use arrow keys to navigate, Enter to select. Simple stuff!
 */

#include "Menu.h"
#include "PlaceholderAssets.h"
#include <iostream>
#include <cmath>

using namespace std;

// ==================================================
// Menu Items - clickable options in menus
// ==================================================

MenuItem::MenuItem()
    : text(""), isSelected(false), isEnabled(true), fontRef(nullptr) {
}

MenuItem::MenuItem(const std::string& label, const sf::Font& font, unsigned int size)
    : text(label), isSelected(false), isEnabled(true), fontRef(&font) {
    displayText.emplace(font, label, size);
}

MenuItem::~MenuItem() {}

void MenuItem::setPosition(float x, float y) {
    position = sf::Vector2f(x, y);
    if (displayText) {
        displayText->setPosition(position);
    }
}

void MenuItem::setSelected(bool selected) {
    isSelected = selected;
    if (displayText) {
        if (isSelected) {
            displayText->setFillColor(sf::Color::Yellow);
            displayText->setScale(sf::Vector2f(1.1f, 1.1f));
        } else {
            displayText->setFillColor(isEnabled ? sf::Color::White : sf::Color(128, 128, 128));
            displayText->setScale(sf::Vector2f(1.0f, 1.0f));
        }
    }
}

void MenuItem::setEnabled(bool enabled) {
    isEnabled = enabled;
    if (displayText) {
        displayText->setFillColor(isEnabled ? sf::Color::White : sf::Color(128, 128, 128));
    }
}

void MenuItem::setCallback(std::function<void()> callback) {
    onSelect = callback;
}

void MenuItem::render(sf::RenderWindow& window) {
    if (displayText) {
        window.draw(*displayText);
    }
}

void MenuItem::execute() {
    if (isEnabled && onSelect) {
        onSelect();
    }
}

sf::FloatRect MenuItem::getBounds() const {
    if (displayText) {
        return displayText->getGlobalBounds();
    }
    return sf::FloatRect();
}

// ==================================================
// Menu Base - shared menu functionality
// ==================================================

Menu::Menu(MenuType menuType)
    : type(menuType), selectedIndex(0), isActive(false) {
}

Menu::~Menu() {
    menuMusic.stop();
}

void Menu::load() {
    // Load font - try multiple paths
    if (!font.openFromFile("Data/arial.ttf")) {
        if (!font.openFromFile("Data/font.ttf")) {
            std::cout << "Could not load menu font\n";
        }
    }
    
    // Load background
    if (!backgroundTexture.loadFromFile("Data/background_sky.png")) {
        backgroundTexture = PlaceholderAssets::createBackgroundTexture(1136, 896);
    }
    backgroundSprite.emplace(backgroundTexture);
    
    // Load sounds
    if (selectSoundBuffer.loadFromFile("Data/Sounds/menu_select.wav")) {
        selectSound = std::make_unique<sf::Sound>(selectSoundBuffer);
    }
    if (confirmSoundBuffer.loadFromFile("Data/Sounds/menu_confirm.wav")) {
        confirmSound = std::make_unique<sf::Sound>(confirmSoundBuffer);
    }
}

void Menu::update(float deltaTime) {
    // Base menu doesn't need update
}

void Menu::render(sf::RenderWindow& window) {
    // Draw background
    if (backgroundSprite) {
        window.draw(*backgroundSprite);
    }
    
    // Draw menu items
    for (auto& item : items) {
        item.render(window);
    }
}

void Menu::handleInput(const sf::Event& event) {
    // SFML 3 event handling
    if (const auto* keyPressed = event.getIf<sf::Event::KeyPressed>()) {
        if (keyPressed->code == sf::Keyboard::Key::Up || keyPressed->code == sf::Keyboard::Key::W) {
            navigateUp();
        }
        else if (keyPressed->code == sf::Keyboard::Key::Down || keyPressed->code == sf::Keyboard::Key::S) {
            navigateDown();
        }
        else if (keyPressed->code == sf::Keyboard::Key::Enter || keyPressed->code == sf::Keyboard::Key::Space) {
            select();
        }
    }
}

void Menu::navigateUp() {
    if (items.empty()) return;
    
    items[selectedIndex].setSelected(false);
    selectedIndex--;
    if (selectedIndex < 0) {
        selectedIndex = static_cast<int>(items.size()) - 1;
    }
    items[selectedIndex].setSelected(true);
    
    if (selectSound) {
        selectSound->play();
    }
}

void Menu::navigateDown() {
    if (items.empty()) return;
    
    items[selectedIndex].setSelected(false);
    selectedIndex++;
    if (selectedIndex >= static_cast<int>(items.size())) {
        selectedIndex = 0;
    }
    items[selectedIndex].setSelected(true);
    
    if (selectSound) {
        selectSound->play();
    }
}

void Menu::select() {
    if (items.empty()) return;
    
    if (confirmSound) {
        confirmSound->play();
    }
    
    items[selectedIndex].execute();
}

void Menu::addItem(const std::string& label, std::function<void()> callback) {
    MenuItem item(label, font, 36);
    item.setCallback(callback);
    items.push_back(std::move(item));
    
    if (items.size() == 1) {
        items[0].setSelected(true);
    }
}

void Menu::positionItems() {
    float startY = 400.f;
    float spacing = 60.f;
    float centerX = 568.f;
    
    for (size_t i = 0; i < items.size(); i++) {
        sf::FloatRect bounds = items[i].getBounds();
        float x = centerX - bounds.size.x / 2.f;
        float y = startY + i * spacing;
        items[i].setPosition(x, y);
    }
}

// ==================================================
// Main Menu - where your adventure begins!
// ==================================================

MainMenu::MainMenu() : Menu(MenuType::MAIN_MENU) {
}

MainMenu::~MainMenu() {}

void MainMenu::load() {
    Menu::load();
    
    // Load title/background
    if (!titleTexture.loadFromFile("Data/background_sky.png")) {
        titleTexture = PlaceholderAssets::createBackgroundTexture(400, 150);
    }
    titleSprite.emplace(titleTexture);
    titleSprite->setPosition(sf::Vector2f(300.f, 50.f));
    titleSprite->setScale(sf::Vector2f(0.5f, 0.5f));
    
    // Add menu items
    addItem("Start Game", [this]() { if (onStartGame) onStartGame(); });
    addItem("Load Game", [this]() { if (onLoadGame) onLoadGame(); });
    addItem("Options", [this]() { if (onOptions) onOptions(); });
    addItem("Exit", [this]() { if (onExit) onExit(); });
    
    positionItems();
    
    // Load music
    if (!menuMusic.openFromFile("Data/Sounds/menu_music.ogg")) {
        std::cout << "Could not load menu music\n";
    } else {
        menuMusic.setLooping(true);
        menuMusic.setVolume(50.f);
    }
}

void MainMenu::render(sf::RenderWindow& window) {
    Menu::render(window);
    
    // Draw title
    if (titleSprite) {
        window.draw(*titleSprite);
    }
}

// ==================================================
// Character Select - Cuphead or Mugman?
// ==================================================

CharacterSelectMenu::CharacterSelectMenu()
    : Menu(MenuType::CHARACTER_SELECT), selectedCharacter(0) {
}

CharacterSelectMenu::~CharacterSelectMenu() {}

void CharacterSelectMenu::load() {
    Menu::load();
    
    // Load character textures from actual files
    if (!cupheadTexture.loadFromFile("Data/Cuphead.png")) {
        std::cout << "Failed to load Cuphead.png\n";
        cupheadTexture = PlaceholderAssets::getTexture("cuphead_idle");
    }
    if (!mugmanTexture.loadFromFile("Data/Mugman.png")) {
        std::cout << "Failed to load Mugman.png\n";
        mugmanTexture = PlaceholderAssets::getTexture("mugman_idle");
    }
    
    cupheadSprite.emplace(cupheadTexture);
    mugmanSprite.emplace(mugmanTexture);
    
    cupheadSprite->setPosition(sf::Vector2f(250.f, 300.f));
    cupheadSprite->setScale(sf::Vector2f(2.f, 2.f));
    
    mugmanSprite->setPosition(sf::Vector2f(600.f, 300.f));
    mugmanSprite->setScale(sf::Vector2f(2.f, 2.f));
    
    // Create text labels
    cupheadName.emplace(font, "Cuphead", 36);
    cupheadName->setPosition(sf::Vector2f(250.f, 520.f));
    cupheadName->setFillColor(sf::Color::Yellow);
    
    mugmanName.emplace(font, "Mugman", 36);
    mugmanName->setPosition(sf::Vector2f(700.f, 520.f));
    mugmanName->setFillColor(sf::Color::White);
    
    cupheadDescription.emplace(font, "Mega Damage Super", 20);
    cupheadDescription->setPosition(sf::Vector2f(200.f, 570.f));
    
    mugmanDescription.emplace(font, "Invincibility Super", 20);
    mugmanDescription->setPosition(sf::Vector2f(650.f, 570.f));
    
    // Add select and back items
    addItem("Select", [this]() {
        if (onCharacterSelected) onCharacterSelected(selectedCharacter);
    });
    addItem("Back", []() {});
    
    positionItems();
    
    // Reposition items
    for (auto& item : items) {
        sf::FloatRect bounds = item.getBounds();
        item.setPosition(568.f - bounds.size.x / 2.f, 650.f);
    }
    items[1].setPosition(568.f - items[1].getBounds().size.x / 2.f, 720.f);
}

void CharacterSelectMenu::update(float deltaTime) {
    // Update selection visuals
    if (cupheadName && mugmanName) {
        cupheadName->setFillColor(selectedCharacter == 0 ? sf::Color::Yellow : sf::Color::White);
        mugmanName->setFillColor(selectedCharacter == 1 ? sf::Color::Yellow : sf::Color::White);
    }
    
    if (cupheadSprite && mugmanSprite) {
        cupheadSprite->setScale(selectedCharacter == 0 ? sf::Vector2f(3.5f, 3.5f) : sf::Vector2f(3.f, 3.f));
        mugmanSprite->setScale(selectedCharacter == 1 ? sf::Vector2f(3.5f, 3.5f) : sf::Vector2f(3.f, 3.f));
    }
}

void CharacterSelectMenu::render(sf::RenderWindow& window) {
    Menu::render(window);
    
    if (cupheadSprite) window.draw(*cupheadSprite);
    if (mugmanSprite) window.draw(*mugmanSprite);
    if (cupheadName) window.draw(*cupheadName);
    if (mugmanName) window.draw(*mugmanName);
    if (cupheadDescription) window.draw(*cupheadDescription);
    if (mugmanDescription) window.draw(*mugmanDescription);
}

void CharacterSelectMenu::handleInput(const sf::Event& event) {
    // Character switching will be handled externally
}

// ==================================================
// Overworld Map - pick your level!
// ==================================================

OverworldMenu::OverworldMenu()
    : Menu(MenuType::OVERWORLD), selectedLevelIndex(0), moveSpeed(5.0f) {
}

OverworldMenu::~OverworldMenu() {}

void OverworldMenu::load() {
    Menu::load();
    
    // Create level icons
    LevelIcon forest;
    forest.texture = PlaceholderAssets::getTexture("forest_layer1");
    forest.sprite.emplace(forest.texture);
    forest.position = sf::Vector2f(300.f, 400.f);
    forest.sprite->setPosition(forest.position);
    forest.sprite->setScale(sf::Vector2f(0.3f, 0.3f));
    forest.levelName = "Forest Follies";
    forest.levelId = 1;
    forest.isUnlocked = true;
    forest.isCompleted = false;
    levelIcons.push_back(std::move(forest));
    
    LevelIcon boss;
    boss.texture = PlaceholderAssets::getTexture("boss_arena_bg");
    boss.sprite.emplace(boss.texture);
    boss.position = sf::Vector2f(700.f, 400.f);
    boss.sprite->setPosition(boss.position);
    boss.sprite->setScale(sf::Vector2f(0.3f, 0.3f));
    boss.levelName = "The Devil";
    boss.levelId = 2;
    boss.isUnlocked = false;
    boss.isCompleted = false;
    levelIcons.push_back(std::move(boss));
    
    // Create player icon
    playerIconTexture = PlaceholderAssets::getTexture("cuphead_idle");
    playerIcon.emplace(playerIconTexture);
    playerPosition = levelIcons[0].position;
    targetPosition = playerPosition;
    playerIcon->setPosition(sf::Vector2f(playerPosition.x - 32.f, playerPosition.y - 100.f));
    playerIcon->setScale(sf::Vector2f(1.5f, 1.5f));
}

void OverworldMenu::update(float deltaTime) {
    // Move player icon toward target
    if (playerIcon) {
        sf::Vector2f diff = targetPosition - playerPosition;
        float dist = std::sqrt(diff.x * diff.x + diff.y * diff.y);
        
        if (dist > 5.f) {
            playerPosition += (diff / dist) * moveSpeed;
            playerIcon->setPosition(sf::Vector2f(playerPosition.x - 32.f, playerPosition.y - 100.f));
        }
    }
}

void OverworldMenu::render(sf::RenderWindow& window) {
    Menu::render(window);
    
    // Draw level icons
    for (size_t i = 0; i < levelIcons.size(); i++) {
        if (levelIcons[i].sprite) {
            // Dim locked levels
            if (!levelIcons[i].isUnlocked) {
                levelIcons[i].sprite->setColor(sf::Color(100, 100, 100));
            } else if (static_cast<int>(i) == selectedLevelIndex) {
                levelIcons[i].sprite->setColor(sf::Color::Yellow);
            } else {
                levelIcons[i].sprite->setColor(sf::Color::White);
            }
            window.draw(*levelIcons[i].sprite);
        }
    }
    
    // Draw player icon
    if (playerIcon) {
        window.draw(*playerIcon);
    }
}

void OverworldMenu::handleInput(const sf::Event& event) {
    // Handled externally
}

void OverworldMenu::unlockLevel(int levelId) {
    for (auto& icon : levelIcons) {
        if (icon.levelId == levelId) {
            icon.isUnlocked = true;
            break;
        }
    }
}

void OverworldMenu::completeLevel(int levelId) {
    for (auto& icon : levelIcons) {
        if (icon.levelId == levelId) {
            icon.isCompleted = true;
            break;
        }
    }
}

void OverworldMenu::moveToLevel(int index) {
    if (index >= 0 && index < static_cast<int>(levelIcons.size())) {
        if (levelIcons[index].isUnlocked) {
            selectedLevelIndex = index;
            targetPosition = levelIcons[index].position;
        }
    }
}

void OverworldMenu::selectLevel() {
    if (selectedLevelIndex >= 0 && selectedLevelIndex < static_cast<int>(levelIcons.size())) {
        if (levelIcons[selectedLevelIndex].isUnlocked && onLevelSelected) {
            onLevelSelected(levelIcons[selectedLevelIndex].levelId);
        }
    }
}

// ==================================================
// Pause Menu - take a break, save, or rewind!
// ==================================================

PauseMenu::PauseMenu() : Menu(MenuType::PAUSE_MENU), availableRewindTime(0.f) {
}

PauseMenu::~PauseMenu() {}

void PauseMenu::load() {
    Menu::load();
    
    addItem("Resume", [this]() { if (onResume) onResume(); });
    addItem("Restart", [this]() { if (onRestart) onRestart(); });
    addItem("Save Game", [this]() { if (onSave) onSave(); });
    addItem("Rewind", [this]() { if (onRewind) onRewind(); });
    addItem("Quit", [this]() { if (onQuit) onQuit(); });
    
    positionItems();
}

void PauseMenu::render(sf::RenderWindow& window) {
    // Draw semi-transparent overlay
    sf::RectangleShape overlay(sf::Vector2f(1136.f, 896.f));
    overlay.setFillColor(sf::Color(0, 0, 0, 150));
    window.draw(overlay);
    
    // Draw menu items
    for (auto& item : items) {
        item.render(window);
    }
}

// ==================================================
// Game Over - better luck next time!
// ==================================================

GameOverMenu::GameOverMenu() : Menu(MenuType::GAME_OVER), finalScore(0) {
}

GameOverMenu::~GameOverMenu() {}

void GameOverMenu::load() {
    Menu::load();
    
    addItem("Retry", [this]() { if (onRetry) onRetry(); });
    addItem("Quit", [this]() { if (onQuit) onQuit(); });
    
    positionItems();
}

void GameOverMenu::render(sf::RenderWindow& window) {
    Menu::render(window);
    
    // Draw game over text
    sf::Text gameOverText(font, "GAME OVER", 72);
    gameOverText.setPosition(sf::Vector2f(400.f, 200.f));
    gameOverText.setFillColor(sf::Color::Red);
    window.draw(gameOverText);
    
    // Draw score
    sf::Text scoreText(font, "Score: " + std::to_string(finalScore), 36);
    scoreText.setPosition(sf::Vector2f(480.f, 320.f));
    window.draw(scoreText);
}

// ==================================================
// Victory Screen - you did it, champ!
// ==================================================

VictoryMenu::VictoryMenu()
    : Menu(MenuType::VICTORY), finalScore(0), levelTime(0.f),
      noDamageBonus(false), timeBonus(false) {
}

VictoryMenu::~VictoryMenu() {}

void VictoryMenu::load() {
    Menu::load();
    
    addItem("Continue", [this]() { if (onContinue) onContinue(); });
    addItem("Main Menu", [this]() { if (onMainMenu) onMainMenu(); });
    
    positionItems();
}

void VictoryMenu::render(sf::RenderWindow& window) {
    Menu::render(window);
    
    // Draw victory text
    sf::Text victoryText(font, "VICTORY!", 72);
    victoryText.setPosition(sf::Vector2f(420.f, 150.f));
    victoryText.setFillColor(sf::Color::Yellow);
    window.draw(victoryText);
    
    // Draw stats
    float yPos = 280.f;
    
    sf::Text scoreText(font, "Final Score: " + std::to_string(finalScore), 30);
    scoreText.setPosition(sf::Vector2f(400.f, yPos));
    window.draw(scoreText);
    yPos += 50.f;
    
    int minutes = static_cast<int>(levelTime) / 60;
    int seconds = static_cast<int>(levelTime) % 60;
    sf::Text timeText(font, "Time: " + std::to_string(minutes) + ":" + 
                      (seconds < 10 ? "0" : "") + std::to_string(seconds), 30);
    timeText.setPosition(sf::Vector2f(400.f, yPos));
    window.draw(timeText);
    yPos += 50.f;
    
    if (noDamageBonus) {
        sf::Text bonusText(font, "No Damage Bonus!", 24);
        bonusText.setPosition(sf::Vector2f(400.f, yPos));
        bonusText.setFillColor(sf::Color::Green);
        window.draw(bonusText);
        yPos += 40.f;
    }
    
    if (timeBonus) {
        sf::Text bonusText(font, "Time Bonus!", 24);
        bonusText.setPosition(sf::Vector2f(400.f, yPos));
        bonusText.setFillColor(sf::Color::Cyan);
        window.draw(bonusText);
    }
}
