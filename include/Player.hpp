# pragma once
#include <SFML/Graphics.hpp>
#include "Map.hpp"
#include "Weapon.hpp"
#include <iostream>

class Player
{
private:
    sf::Vector2f m_facing{0.f, -1.f};
    sf::Vector2f m_halfSize{16.f, 16.f};
    float m_speed;
    sf::Texture m_texture;
    sf::Sprite  m_sprite;

    WeaponStats m_weapon{25.f, 80.f, 160.f, 0.4f, 250.f};
    float m_attackTimer = 0.f;

    float m_attackVisualTimer = 0.f;
    static constexpr float ATTACK_VISUAL_DURATION = 0.15f;

    float m_maxHealth = 100.f;
    float m_health = 100.f;
    float m_invincibleTimer = 0.f;
    static constexpr float INVINCIBLE_TIME = 0.6f;

public:
    Player();

    void update(float dt, const Map& map);
    void draw(sf::RenderWindow& window);
    sf::Vector2f getPosition() const;

    bool tryAttack();
    sf::Vector2f getFacing() const;
    const WeaponStats& getWeapon() const;

    void drawAttack(sf::RenderWindow& window) const;

    void takeDamage(float amount);
    bool isDead() const;
    float getHealth() const;
    float getMaxHealth() const;

};