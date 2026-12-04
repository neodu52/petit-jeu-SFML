#include "Ennemies.hpp"

Ennemies::Ennemies(const sf::Texture& texture, sf::Vector2f position,
                   float vie, float vitesse, float degat)
    : m_sprite(texture), m_vie(vie), m_vitesse(vitesse), m_degat(degat)
{
    sf::Vector2u t = texture.getSize();
    m_sprite.setOrigin({t.x / 2.f, t.y / 2.f});
    m_sprite.setPosition(position);
}

bool Ennemies::update(float dt, sf::Vector2f playerPos, const Map& map)
{
    sf::Vector2f toPlayer = playerPos - m_sprite.getPosition();
    float dist = toPlayer.length();
    bool strike = false;
    m_hitTimer -= dt;

     // 1. le recul, qui s'atténue avec le temps
    if (m_knockback.lengthSquared() > 1.f)
    {
        moveWithCollision(m_knockback * dt, map);
        m_knockback -= m_knockback * std::min(1.f, KNOCKBACK_FRICTION * dt);
    }
    else
        m_knockback = {0.f, 0.f};


    if (m_hitTimer <= 0.f)
    {

        switch (m_state)
        {
        case State::Chase:
            // à toi : si dist <= TRIGGER_RANGE :
            //     m_state = Windup, m_stateTimer = WINDUP_TIME, m_sprite.setColor(rouge)
            // sinon : ton déplacement axe par axe actuel (dist > 0 pour normaliser)

            if(dist <= TRIGGER_RANGE)
            {
                m_state = State::Windup;
                m_stateTimer = WINDUP_TIME;
            }

            else
            {
                sf::Vector2f direction = toPlayer.normalized();   // dist > TRIGGER_RANGE, donc jamais nul
                moveWithCollision(direction * m_vitesse * dt, map);
                m_sprite.setRotation(direction.angle() + sf::degrees(90.f));
            }

            break;

        case State::Windup:
            m_stateTimer -= dt;
            if (m_stateTimer <= 0.f)
            {
                strike = (dist <= STRIKE_RANGE);
                m_state = State::Recover;
                m_stateTimer = RECOVER_TIME;
                if (dist > 0.001f)
                {
                    sf::Vector2f vers_joueur = playerPos - m_sprite.getPosition();
                    sf::Vector2f direction = vers_joueur.normalized();
                    m_sprite.setRotation(direction.angle() + sf::degrees(90));
                }
            }
            break;

        case State::Recover:
            // à toi : décompter le timer, repasser en Chase à 0

            m_stateTimer -= dt;
            if (m_stateTimer <= 0)
                m_state = State::Chase;

            break;
        }
    }
    if (m_hitTimer > 0.f)
        m_sprite.setColor(sf::Color(255, 255, 255, 110));   // semi-transparent
    else if (m_state == State::Windup)
        m_sprite.setColor(sf::Color::Red);
    else
        m_sprite.setColor(sf::Color::White);

    return strike;
}

void Ennemies::draw(sf::RenderWindow& window)
{
    window.draw(m_sprite);
}

sf::Vector2f Ennemies::getPosition() const
{
    return m_sprite.getPosition();
}

void Ennemies::takeDamage(float amount, sf::Vector2f knockbackVelocity)
{
    m_vie -= amount;
    m_knockback = knockbackVelocity;
    m_hitTimer  = HIT_STUN_TIME;
    m_state     = State::Chase;     // l'attaque en préparation est annulée

    return;
}

bool Ennemies::isDead() const
{
    return m_vie <= 0.f;
}

float Ennemies::getDegat() const
{
    return m_degat;
}

void Ennemies::moveWithCollision(sf::Vector2f movement, const Map& map)
{
    m_sprite.move({movement.x, 0.f});
    if (map.isSolidRect(m_sprite.getPosition(), m_halfSize))
        m_sprite.move({-movement.x, 0.f});

    m_sprite.move({0.f, movement.y});
    if (map.isSolidRect(m_sprite.getPosition(), m_halfSize))
        m_sprite.move({0.f, -movement.y});
}