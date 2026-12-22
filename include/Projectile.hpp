#pragma once
#include <SFML/Graphics.hpp>
#include "Map.hpp"

// Une flèche : avance en ligne droite, disparaît contre un mur ou après sa portée maximale.
class Projectile
{
public:
    Projectile(sf::Vector2f position, sf::Vector2f direction,
               float speed, float damage, float knockback, float maxRange);

    void update(float dt, const Map& map);
    void draw(sf::RenderWindow& window) const;

    sf::Vector2f getPosition() const;
    sf::Vector2f getDirection() const;
    float getDamage() const;
    float getKnockback() const;
    bool isAlive() const;
    void kill();

private:
    sf::RectangleShape m_shape;
    sf::Vector2f m_direction;
    float m_speed;
    float m_damage;
    float m_knockback;
    float m_remainingRange;
    bool m_alive = true;
};