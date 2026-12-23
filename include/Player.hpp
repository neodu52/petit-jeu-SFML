#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <iostream>
#include "Map.hpp"
#include "Enchantment.hpp"
#include "Settings.hpp"
#include "Weapon.hpp"

class Player
{
public:
    static constexpr int WEAPON_COUNT = 3;
    static constexpr int MAX_UPGRADE_LEVEL = 5;
    static constexpr int START_ARROWS  = 20;        // flèches (et capacité du carquois) au début de la partie
    static constexpr int MAX_ARROWS_CAP = 60;       // capacité maximale du carquois, même avec les améliorations

private:
    const Settings& m_settings;         // touches configurées par le joueur

    static constexpr float START_X = 400.f;
    static constexpr float START_Y = 300.f;

    sf::Vector2f m_facing{0.f, -1.f};
    sf::Vector2f m_halfSize{16.f, 16.f};
    float m_speed;
    sf::Texture m_texture;
    sf::Sprite  m_sprite;

    // armes de mêlée (valeurs de départ : voir defaultWeapons() dans Player.cpp)
    std::array<WeaponStats, WEAPON_COUNT> m_weapons;
    std::array<int, WEAPON_COUNT> m_weaponLevel{};      // niveau d'amélioration de chaque arme
    int m_weaponIndex = 0;
    float m_attackTimer = 0.f;

    // effet visuel de l'attaque : position, direction et arme figées au moment du coup
    float m_attackVisualTimer = 0.f;
    static constexpr float ATTACK_VISUAL_DURATION = 0.15f;
    sf::Vector2f m_attackOrigin{0.f, 0.f};
    sf::Vector2f m_attackFacing{0.f, -1.f};
    int m_attackWeaponIndex = 0;

    // arc (valeurs de départ : voir defaultBow() dans Player.cpp)
    BowStats m_bow{};
    int m_bowLevel = 0;
    float m_bowTimer = 0.f;
    int m_arrows = START_ARROWS;
    int m_maxArrows = START_ARROWS;

    // niveau de chaque enchantement (0 = pas acheté)
    std::array<int, Enchantment::COUNT> m_enchantLevel{};

    // esquive (roulade) : brève invincibilité, puis temps de recharge
    float m_dodgeTimer = 0.f;
    float m_dodgeCooldown = 0.f;
    sf::Vector2f m_dodgeDir{0.f, 0.f};
    static constexpr float DODGE_DURATION = 0.18f;
    static constexpr float DODGE_SPEED    = 650.f;
    static constexpr float DODGE_COOLDOWN = 0.8f;

    static constexpr float BASE_MAX_HEALTH = 100.f;
    float m_maxHealth = BASE_MAX_HEALTH;
    float m_health = BASE_MAX_HEALTH;
    float m_invincibleTimer = 0.f;
    static constexpr float INVINCIBLE_TIME = 0.6f;

    int m_gold = 0;

    void moveWithCollision(sf::Vector2f movement, const Map& map);

public:
    explicit Player(const Settings& settings);

    void update(float dt, const Map& map);
    void draw(sf::RenderWindow& window);
    void reset();                               // remet le joueur à zéro (nouvelle partie)
    sf::Vector2f getPosition() const;

    // mêlée
    bool tryAttack();
    sf::Vector2f getFacing() const;
    const WeaponStats& getWeapon() const;
    int getWeaponIndex() const;
    void selectWeapon(int index);
    void cycleWeapon(int step);                 // +1 : suivante, -1 : précédente
    void drawAttack(sf::RenderWindow& window) const;

    // arc
    bool tryShoot();                            // false s'il n'y a plus de flèche
    const BowStats& getBow() const;
    int getArrows() const;
    int getMaxArrows() const;
    void addArrows(int amount);                 // plafonné à la capacité du carquois
    void increaseMaxArrows(int amount);         // agrandit le carquois (et le remplit d'autant)

    // enchantements (marchand)
    int getEnchantLevel(int id) const;
    bool upgradeEnchant(int id);                // false si niveau maximum

    // améliorations (marchand) : chaque niveau = +20 % de dégâts et -5 % de temps de recharge
    const WeaponStats& getWeaponStats(int index) const;
    int getWeaponLevel(int index) const;
    int getBowLevel() const;
    bool upgradeWeapon(int index);              // false si niveau maximum
    bool upgradeBow();
    void increaseMaxHealth(float amount);

    // vie
    void takeDamage(float amount);
    void heal(float amount);
    bool isDead() const;
    float getHealth() const;
    float getMaxHealth() const;

    // or
    void addGold(int amount);
    bool spendGold(int amount);                 // false si pas assez d'or
    int getGold() const;
};