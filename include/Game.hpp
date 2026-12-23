#pragma once
#include <SFML/Graphics.hpp>
#include <cstddef>
#include <iostream>
#include <random>
#include <string>
#include <vector>
#include "Player.hpp"
#include "Camera.hpp"
#include "Map.hpp"
#include "Enchantment.hpp"
#include "Ennemies.hpp"
#include "Projectile.hpp"
#include "Settings.hpp"
#include "Menu.hpp"

class Game
{
private:
    enum class State { MainMenu, Playing, Paused, Shop, Options, Controls, GameOver };
    enum class WavePhase { Break, Fight };
    enum class Align { Left, Center, Right };
    enum class MenuInput { None, Up, Down, Left, Right, Select, Back };
    struct Coin { sf::Vector2f position; int value; };
    struct MenuLayout { float topY; unsigned int size; float spacing; };   // position et taille d'un menu à l'écran
    struct Bolt { sf::Vector2f from; sf::Vector2f to; float timer; };      // éclair de l'enchantement Foudre

    // onglet 0 de la boutique, "Équipement" : 0..2 = armes de mêlée (même numéro que dans Player), puis :
    static constexpr int ITEM_BOW          = 3;
    static constexpr int ITEM_POTION       = 4;
    static constexpr int ITEM_MAX_HEALTH   = 5;
    static constexpr int ITEM_ARROWS       = 6;
    static constexpr int ITEM_QUIVER       = 7;
    static constexpr int EQUIP_ITEM_COUNT  = 8;
    // onglet 1, "Enchantements" : un article par enchantement (voir Enchantment.hpp)

    static constexpr const char* SETTINGS_FILE = "settings.json";

    // fenêtre
    void createWindow();                // (re)crée la fenêtre selon les options (plein écran ou non)

    // boucle principale
    void processEvents();
    void update(float dt);
    void render();

    // menus
    static MenuInput translateInput(const sf::Event& event);    // clavier / manette -> action de menu
    bool isMenuState() const;
    Menu* currentMenu();                            // le menu de l'état courant (nullptr si l'état n'a pas de menu)
    MenuLayout menuLayout() const;                  // où le menu de l'état courant est dessiné
    int menuItemAt(sf::Vector2f point);             // numéro de l'entrée sous un point de l'écran, -1 si aucune
    void handleMenuMouse(const sf::Event& event);   // survol = sélection, clic gauche = valider, clic droit = retour
    void handleMenuInput(MenuInput input);
    void refreshMenus();                // met à jour les textes des menus qui affichent des valeurs
    void openOptions(State returnTo);
    void closeOptions();
    void goToMainMenu();

    // gameplay
    void playerAttack();
    bool attackInputHeld() const;                   // une touche d'attaque ou de tir est-elle enfoncée ?
    sf::Vector2f mousePosition() const;             // position de la souris dans le repère de l'interface
    void updateProjectiles(float dt);
    void updateCoins(float dt);
    void updateWaves(float dt);
    void startWave();
    void spawnEnemy(EnemyType type);
    // tous les dégâts du joueur passent par ici : critique, brûlure, givre, vampirisme, foudre
    void dealDamage(Ennemies& target, float amount, sf::Vector2f knockback);
    void updateBolts(float dt);
    void restart();                     // nouvelle partie

    // placement : choisit au hasard une case libre dont la distance au joueur est dans [minDist, maxDist]
    sf::Vector2f findFreePosition(float minDist, float maxDist, float halfSize);

    // marchand
    void placeMerchant();
    bool nearMerchant() const;
    void tryOpenShop();
    void handleShopMouse(const sf::Event& event);
    sf::FloatRect shopRowRect(int index) const;     // zones cliquables de la boutique (aussi utilisées pour l'affichage)
    sf::FloatRect shopTabRect(int tab) const;
    sf::FloatRect shopCloseRect() const;
    void hitMerchant();                             // le marchand est frappé : la vague suivante démarre
    int shopItemCount() const;          // dépend de l'onglet ouvert
    int itemCost(int item) const;       // -1 si indisponible (niveau max, vie pleine)
    std::string itemLabel(int item) const;
    std::string itemDetail(int item) const;
    void buyItem(int item);
    int enchantCost(int id) const;      // -1 si niveau maximum
    std::string enchantLabel(int id) const;
    std::string enchantDetail(int id) const;
    void buyEnchant(int id);

    // affichage
    void drawWorld();
    void drawHud();
    void drawShop();
    void drawShade();
    void drawTitle(const std::string& title, const std::string& subtitle = "");
    void drawMenu(const Menu& menu, const MenuLayout& layout);
    void drawText(const std::string& str, sf::Vector2f position, unsigned int size,
                  Align align = Align::Left, sf::Color color = sf::Color::White);

    Settings m_settings;                // doit être déclaré avant m_player (qui en dépend)
    sf::RenderWindow m_window;
    Player m_player;
    Camera m_camera;
    Map m_map;
    sf::Texture m_goblinTexture;        // partagée par tous les ennemis (araignée et orc sont des gobelins teintés en attendant leurs sprites)
    std::vector<Ennemies> m_ennemies;
    std::vector<Projectile> m_projectiles;
    std::vector<Coin> m_coins;
    std::vector<Bolt> m_bolts;

    sf::Font m_font;
    bool m_fontLoaded = false;

    // menus
    State m_state = State::MainMenu;
    Menu m_mainMenu;
    Menu m_pauseMenu;
    Menu m_gameOverMenu;
    Menu m_optionsMenu;
    Menu m_controlsMenu;
    State m_optionsReturn = State::MainMenu;    // où revenir en quittant les options
    bool m_waitingForKey = false;               // on attend la nouvelle touche à assigner
    bool m_recreateWindow = false;              // changement de mode d'affichage demandé

    // après un menu, la boutique ou un clic : on ignore l'attaque tant que ses touches restent enfoncées
    // (sinon cliquer sur « Reprendre » ou « Fermer » donnerait un coup involontaire, et pourrait frapper le marchand)
    bool m_wasPlaying = false;
    bool m_inputLock = false;

    // message temporaire affiché en haut de l'écran
    std::string m_notice;
    float m_noticeTimer = 0.f;

    // vagues
    WavePhase m_phase = WavePhase::Break;
    int m_wave = 0;
    float m_phaseTimer = FIRST_BREAK;
    float m_spawnTimer = 0.f;
    std::vector<EnemyType> m_spawnQueue;
    std::mt19937 m_rng{std::random_device{}()};

    // marchand (présent seulement pendant les pauses entre les vagues)
    bool m_merchantActive = false;
    sf::Vector2f m_merchantPos{0.f, 0.f};
    int m_shopTab = 0;                  // 0 = équipement, 1 = enchantements
    int m_shopSelection = 0;
    std::string m_shopMessage;

    static constexpr float FIRST_BREAK = 3.f;       // pause avant la première vague
    static constexpr float BREAK_TIME  = 6.f;       // pause entre deux vagues
    static constexpr float SPAWN_DELAY = 0.8f;      // délai entre deux apparitions dans une vague
    static constexpr float BREAK_HEAL  = 30.f;      // soin à la fin d'une vague
    static constexpr int   BREAK_ARROWS = 10;       // flèches rendues à la fin d'une vague
    static constexpr float MERCHANT_RANGE = 90.f;   // distance d'interaction avec le marchand

public:
    Game();
    void run();
};