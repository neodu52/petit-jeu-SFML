#include "Projectile.hpp"

Projectile::Projectile(sf::Vector2f position, sf::Vector2f direction,
                       float speed, float damage, float knockback, float maxRange)
    : m_shape({20.f, 4.f}),
      m_direction(direction.lengthSquared() > 0.f ? direction.normalized() : sf::Vector2f(1.f, 0.f)),
      m_speed(speed),
      m_damage(damage),
      m_knockback(knockback),
      m_remainingRange(maxRange)
{
    m_shape.setOrigin({10.f, 2.f});                 // origine au centre de la flèche
    m_shape.setPosition(position);
    m_shape.setRotation(m_direction.angle());
    m_shape.setFillColor(sf::Color(235, 225, 170));
}

void Projectile::update(float dt, const Map& map)
{
    float step = m_speed * dt;
    m_shape.move(m_direction * step);
    m_remainingRange -= step;

    // fin de vie : portée atteinte, ou mur (hors de la carte compte aussi comme mur)
    if (m_remainingRange <= 0.f || map.isSolidAt(m_shape.getPosition()))
        m_alive = false;
}

void Projectile::draw(sf::RenderWindow& window) const
{
    window.draw(m_shape);
}

sf::Vector2f Projectile::getPosition() const  { return m_shape.getPosition(); }
sf::Vector2f Projectile::getDirection() const { return m_direction; }
float Projectile::getDamage() const           { return m_damage; }
float Projectile::getKnockback() const        { return m_knockback; }
bool Projectile::isAlive() const              { return m_alive; }
void Projectile::kill()                       { m_alive = false; }