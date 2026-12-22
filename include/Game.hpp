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
#include "Ennemies.hpp"
#include "Projectile.hpp"

class Game
{
private:
    enum class State { Playing, Paused, GameOver };
    enum class WavePhase { Break, Fight };
    enum class Align { Left, Center, Right };
    struct Coin { sf::Vector2f position; int value; };

    // boucle principale
    void processEvents();
    void update(float dt);
    void render();

    // gameplay
    void playerAttack();
    void updateProjectiles(float dt);
    void updateCoins(float dt);
    void updateWaves(float dt);
    void startWave();
    void spawnEnemy(EnemyType type);
    void restart();

    // interface
    void drawHud();
    void drawOverlay(const std::string& title, const std::string& line1, const std::string& line2);
    void drawText(const std::string& str, sf::Vector2f position, unsigned int size,
                  Align align = Align::Left, sf::Color color = sf::Color::White);

    sf::RenderWindow m_window;
    Player m_player;
    Camera m_camera;
    Map m_map;
    sf::Texture m_goblinTexture;        // partagée par tous les ennemis (araignée et orc sont des gobelins teintés en attendant leurs sprites)
    std::vector<Ennemies> m_ennemies;
    std::vector<Projectile> m_projectiles;
    std::vector<Coin> m_coins;

    sf::Font m_font;
    bool m_fontLoaded = false;

    State m_state = State::Playing;

    // vagues
    WavePhase m_phase = WavePhase::Break;
    int m_wave = 0;
    float m_phaseTimer = FIRST_BREAK;
    float m_spawnTimer = 0.f;
    std::vector<EnemyType> m_spawnQueue;
    sf::Vector2f m_spawnPoint{600.f, 300.f};
    std::mt19937 m_rng{std::random_device{}()};

    static constexpr float FIRST_BREAK = 3.f;       // pause avant la première vague
    static constexpr float BREAK_TIME  = 6.f;       // pause entre deux vagues
    static constexpr float SPAWN_DELAY = 0.8f;      // délai entre deux apparitions dans une vague
    static constexpr float BREAK_HEAL  = 30.f;      // soin à la fin d'une vague

public:
    Game();
    void run();
};