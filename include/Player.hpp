#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <iostream>
#include "Map.hpp"
#include "Weapon.hpp"

class Player
{
public:
    static constexpr int WEAPON_COUNT = 3;

private:
    static constexpr float START_X = 400.f;
    static constexpr float START_Y = 300.f;

    sf::Vector2f m_facing{0.f, -1.f};
    sf::Vector2f m_halfSize{16.f, 16.f};
    float m_speed;
    sf::Texture m_texture;
    sf::Sprite  m_sprite;

    // armes de mêlée : name, shape, damage, range, arc, cooldown, knockback, offset
    std::array<WeaponStats, WEAPON_COUNT> m_weapons{{
        {"Epee",    WeaponShape::Arc,    25.f,  80.f, 160.f, 0.4f, 250.f,  0.f},
        {"Lance",   WeaponShape::Arc,    20.f, 140.f,  30.f, 0.3f, 150.f,  0.f},
        {"Marteau", WeaponShape::Circle, 60.f,  60.f, 360.f, 1.0f, 600.f, 70.f}
    }};
    int m_weaponIndex = 0;
    float m_attackTimer = 0.f;

    // effet visuel de l'attaque : position, direction et arme figées au moment du coup
    float m_attackVisualTimer = 0.f;
    static constexpr float ATTACK_VISUAL_DURATION = 0.15f;
    sf::Vector2f m_attackOrigin{0.f, 0.f};
    sf::Vector2f m_attackFacing{0.f, -1.f};
    int m_attackWeaponIndex = 0;

    // arc : damage, cooldown, vitesse de la flèche, portée, recul
    BowStats m_bow{15.f, 0.5f, 700.f, 500.f, 120.f};
    float m_bowTimer = 0.f;

    // esquive (roulade) : brève invincibilité, puis temps de recharge
    float m_dodgeTimer = 0.f;
    float m_dodgeCooldown = 0.f;
    sf::Vector2f m_dodgeDir{0.f, 0.f};
    static constexpr float DODGE_DURATION = 0.18f;
    static constexpr float DODGE_SPEED    = 650.f;
    static constexpr float DODGE_COOLDOWN = 0.8f;

    float m_maxHealth = 100.f;
    float m_health = 100.f;
    float m_invincibleTimer = 0.f;
    static constexpr float INVINCIBLE_TIME = 0.6f;

    int m_gold = 0;

    void moveWithCollision(sf::Vector2f movement, const Map& map);

public:
    Player();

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
    bool tryShoot();
    const BowStats& getBow() const;

    // vie
    void takeDamage(float amount);
    void heal(float amount);
    bool isDead() const;
    float getHealth() const;
    float getMaxHealth() const;

    // or
    void addGold(int amount);
    int getGold() const;
};