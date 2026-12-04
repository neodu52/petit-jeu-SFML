#pragma once
#include <SFML/Graphics.hpp>
#include "Map.hpp"
#include <iostream>
#include <algorithm>

class Ennemies
{
public:
    Ennemies(const sf::Texture& texture, sf::Vector2f position,
    float vie, float vitesse, float degat);
    bool update(float dt, sf::Vector2f playerPos, const Map& map);
    void draw(sf::RenderWindow& window);
    sf::Vector2f getPosition() const;
    void takeDamage(float amount, sf::Vector2f knockbackVelocity);
    bool isDead() const;
    float getDegat() const;

private:
    sf::Sprite m_sprite;
    sf::Vector2f m_halfSize{14.f, 14.f};
    float m_vie;
    float m_vitesse;
    float m_degat;

    enum class State { Chase, Windup, Recover };
    State m_state = State::Chase;
    float m_stateTimer = 0.f;

    static constexpr float TRIGGER_RANGE = 45.f;   // distance qui déclenche la préparation
    static constexpr float STRIKE_RANGE  = 55.f;   // distance max pour que le coup touche
    static constexpr float WINDUP_TIME   = 0.4f;
    static constexpr float RECOVER_TIME  = 0.6f;

    void moveWithCollision(sf::Vector2f movement, const Map& map);

    sf::Vector2f m_knockback{0.f, 0.f};
    float m_hitTimer = 0.f;
    static constexpr float HIT_STUN_TIME      = 0.15f;
    static constexpr float KNOCKBACK_FRICTION = 8.f;
    };