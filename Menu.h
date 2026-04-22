/*
 * Cuphead Clone - OOP Final Project
 * Menu.h - Menu system (SFML 3)
 */

#ifndef MENU_H
#define MENU_H

#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>
#include <vector>
#include <string>
#include <functional>
#include <optional>
#include <memory>

// Menu types
enum class MenuType {
    MAIN_MENU,
    CHARACTER_SELECT,
    OVERWORLD,
    PAUSE_MENU,
    OPTIONS,
    GAME_OVER,
    VICTORY
};

/*
 * MenuItem - Individual menu option
 */
class MenuItem {
private:
    std::string text;
    std::optional<sf::Text> displayText;
    sf::Vector2f position;
    bool isSelected;
    bool isEnabled;
    std::function<void()> onSelect;
    const sf::Font* fontRef;  // Non-owning reference

public:
    MenuItem();
    MenuItem(const std::string& label, const sf::Font& font, unsigned int size = 30);
    ~MenuItem();

    void setPosition(float x, float y);
    void setSelected(bool selected);
    void setEnabled(bool enabled);
    void setCallback(std::function<void()> callback);

    void render(sf::RenderWindow& window);
    void execute();

    sf::FloatRect getBounds() const;
    bool getEnabled() const { return isEnabled; }
};

/*
 * Menu - Base class for all menus
 */
class Menu {
protected:
    MenuType type;
    std::vector<MenuItem> items;
    int selectedIndex;

    sf::Font font;
    sf::Texture backgroundTexture;
    std::optional<sf::Sprite> backgroundSprite;

    sf::Music menuMusic;
    sf::SoundBuffer selectSoundBuffer;
    std::unique_ptr<sf::Sound> selectSound;
    sf::SoundBuffer confirmSoundBuffer;
    std::unique_ptr<sf::Sound> confirmSound;

    bool isActive;

public:
    Menu(MenuType menuType);
    virtual ~Menu();

    virtual void load();
    virtual void update(float deltaTime);
    virtual void render(sf::RenderWindow& window);
    virtual void handleInput(const sf::Event& event);

    void navigateUp();
    void navigateDown();
    void select();

    void setActive(bool active) { isActive = active; }
    bool getActive() const { return isActive; }
    MenuType getType() const { return type; }

protected:
    void addItem(const std::string& label, std::function<void()> callback);
    void positionItems();
};

/*
 * MainMenu - Title screen
 */
class MainMenu : public Menu {
private:
    sf::Texture titleTexture;
    std::optional<sf::Sprite> titleSprite;

    std::function<void()> onStartGame;
    std::function<void()> onLoadGame;
    std::function<void()> onOptions;
    std::function<void()> onExit;

public:
    MainMenu();
    virtual ~MainMenu();

    virtual void load() override;
    virtual void render(sf::RenderWindow& window) override;

    void setStartCallback(std::function<void()> cb) { onStartGame = cb; }
    void setLoadCallback(std::function<void()> cb) { onLoadGame = cb; }
    void setOptionsCallback(std::function<void()> cb) { onOptions = cb; }
    void setExitCallback(std::function<void()> cb) { onExit = cb; }
};

/*
 * CharacterSelectMenu - Choose Cuphead or Mugman
 */
class CharacterSelectMenu : public Menu {
private:
    sf::Texture cupheadTexture;
    sf::Texture mugmanTexture;
    std::optional<sf::Sprite> cupheadSprite;
    std::optional<sf::Sprite> mugmanSprite;

    std::optional<sf::Text> cupheadName;
    std::optional<sf::Text> mugmanName;
    std::optional<sf::Text> cupheadDescription;
    std::optional<sf::Text> mugmanDescription;

    int selectedCharacter;

    std::function<void(int)> onCharacterSelected;

public:
    CharacterSelectMenu();
    virtual ~CharacterSelectMenu();

    virtual void load() override;
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    virtual void handleInput(const sf::Event& event) override;

    void setCharacterSelectedCallback(std::function<void(int)> cb) { onCharacterSelected = cb; }
    int getSelectedCharacter() const { return selectedCharacter; }
};

/*
 * OverworldMenu - Navigate Inkwell Isle
 */
class OverworldMenu : public Menu {
public:
    struct LevelIcon {
        sf::Texture texture;
        std::optional<sf::Sprite> sprite;
        sf::Vector2f position;
        std::string levelName;
        int levelId;
        bool isUnlocked;
        bool isCompleted;
        
        LevelIcon() : levelId(0), isUnlocked(false), isCompleted(false) {}
    };

private:
    std::vector<LevelIcon> levelIcons;
    int selectedLevelIndex;

    sf::Texture playerIconTexture;
    std::optional<sf::Sprite> playerIcon;
    sf::Vector2f playerPosition;
    sf::Vector2f targetPosition;
    float moveSpeed;

    std::function<void(int)> onLevelSelected;

public:
    OverworldMenu();
    virtual ~OverworldMenu();

    virtual void load() override;
    virtual void update(float deltaTime) override;
    virtual void render(sf::RenderWindow& window) override;
    virtual void handleInput(const sf::Event& event) override;

    void unlockLevel(int levelId);
    void completeLevel(int levelId);
    void setLevelSelectedCallback(std::function<void(int)> cb) { onLevelSelected = cb; }

private:
    void moveToLevel(int index);
    void selectLevel();
};

/*
 * PauseMenu - In-game pause menu
 */
class PauseMenu : public Menu {
private:
    std::function<void()> onResume;
    std::function<void()> onRestart;
    std::function<void()> onSave;
    std::function<void()> onRewind;
    std::function<void()> onQuit;

    float availableRewindTime;

public:
    PauseMenu();
    virtual ~PauseMenu();

    virtual void load() override;
    virtual void render(sf::RenderWindow& window) override;

    void setResumeCallback(std::function<void()> cb) { onResume = cb; }
    void setRestartCallback(std::function<void()> cb) { onRestart = cb; }
    void setSaveCallback(std::function<void()> cb) { onSave = cb; }
    void setRewindCallback(std::function<void()> cb) { onRewind = cb; }
    void setQuitCallback(std::function<void()> cb) { onQuit = cb; }

    void setAvailableRewindTime(float time) { availableRewindTime = time; }
};

/*
 * GameOverMenu - Shown when player loses all lives
 */
class GameOverMenu : public Menu {
private:
    int finalScore;
    std::function<void()> onRetry;
    std::function<void()> onQuit;

public:
    GameOverMenu();
    virtual ~GameOverMenu();

    virtual void load() override;
    virtual void render(sf::RenderWindow& window) override;

    void setFinalScore(int score) { finalScore = score; }
    void setRetryCallback(std::function<void()> cb) { onRetry = cb; }
    void setQuitCallback(std::function<void()> cb) { onQuit = cb; }
};

/*
 * VictoryMenu - Shown when player completes the game
 */
class VictoryMenu : public Menu {
private:
    int finalScore;
    float levelTime;
    bool noDamageBonus;
    bool timeBonus;

    std::function<void()> onContinue;
    std::function<void()> onMainMenu;

public:
    VictoryMenu();
    virtual ~VictoryMenu();

    virtual void load() override;
    virtual void render(sf::RenderWindow& window) override;

    void setFinalScore(int score) { finalScore = score; }
    void setLevelTime(float time) { levelTime = time; }
    void setNoDamageBonus(bool bonus) { noDamageBonus = bonus; }
    void setTimeBonus(bool bonus) { timeBonus = bonus; }
    void setContinueCallback(std::function<void()> cb) { onContinue = cb; }
    void setMainMenuCallback(std::function<void()> cb) { onMainMenu = cb; }
};

#endif // MENU_H
