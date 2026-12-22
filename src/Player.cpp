#include "Player.hpp"
#include <algorithm>
#include <cstdint>

Player::Player() : m_speed(300.f), m_sprite(m_texture)
{
    if (!m_texture.loadFromFile("assets/textures/chevalier.png"))
        std::cerr << "Texture joueur introuvable\n";

    m_sprite.setTexture(m_texture, true);

    sf::Vector2u t = m_texture.getSize();
    m_sprite.setOrigin({t.x / 2.f, t.y / 2.f});
    m_sprite.setPosition({START_X, START_Y});
}

void Player::reset()
{
    m_sprite.setPosition({START_X, START_Y});
    m_sprite.setRotation(sf::degrees(0.f));
    m_sprite.setColor(sf::Color::White);

    m_facing = {0.f, -1.f};
    m_weaponIndex = 0;
    m_attackTimer = 0.f;
    m_attackVisualTimer = 0.f;
    m_bowTimer = 0.f;
    m_dodgeTimer = 0.f;
    m_dodgeCooldown = 0.f;
    m_health = m_maxHealth;
    m_invincibleTimer = 0.f;
    m_gold = 0;
}

void Player::moveWithCollision(sf::Vector2f movement, const Map& map)
{
    // axe X
    m_sprite.move({movement.x, 0.f});
    if (map.isSolidRect(m_sprite.getPosition(), m_halfSize))
        m_sprite.move({-movement.x, 0.f});      // on annule

    // axe Y
    m_sprite.move({0.f, movement.y});
    if (map.isSolidRect(m_sprite.getPosition(), m_halfSize))
        m_sprite.move({0.f, -movement.y});
}

void Player::update(float dt, const Map& map)
{
    m_attackTimer -= dt;
    m_attackVisualTimer -= dt;
    m_invincibleTimer -= dt;
    m_bowTimer -= dt;
    m_dodgeTimer -= dt;
    m_dodgeCooldown -= dt;

    sf::Vector2f direction{0.f, 0.f};

    // scancode = position physique sur le clavier (ZQSD sur AZERTY)
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::W))
        direction.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::S))
        direction.y += 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::A))
        direction.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::D))
        direction.x += 1.f;

    sf::Vector2f aim{0.f, 0.f};

    if (sf::Joystick::isConnected(0))
    {
        // stick gauche : déplacement
        float jx = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::X);
        float jy = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::Y);
        sf::Vector2f stick(jx / 100.f, jy / 100.f);
        if (stick.length() > 0.2f)
            direction += stick;

        // stick droit : visée
        float ax = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::Z);
        float ay = sf::Joystick::getAxisPosition(0, sf::Joystick::Axis::R);
        sf::Vector2f stickDroit(ax / 100.f, ay / 100.f);
        if (stickDroit.length() > 0.3f)
            aim = stickDroit;
    }

    // normalisation unique, une fois tout lu
    if (direction.lengthSquared() > 1.f)
        direction = direction.normalized();

    // orientation : stick droit prioritaire, sinon la marche
    if (aim != sf::Vector2f(0.f, 0.f))
        m_facing = aim.normalized();
    else if (direction != sf::Vector2f(0.f, 0.f))
        m_facing = direction.normalized();

    m_sprite.setRotation(m_facing.angle() + sf::degrees(90.f));

    // esquive : Maj gauche ou bouton 1 (B sur une manette Xbox)
    bool dodgePressed = sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::LShift)
                     || (sf::Joystick::isConnected(0) && sf::Joystick::isButtonPressed(0, 1));

    if (dodgePressed && m_dodgeCooldown <= 0.f && m_dodgeTimer <= 0.f)
    {
        // on roule dans la direction de marche, ou vers l'avant si on est immobile
        m_dodgeDir = (direction != sf::Vector2f(0.f, 0.f)) ? direction.normalized() : m_facing;
        m_dodgeTimer = DODGE_DURATION;
        m_dodgeCooldown = DODGE_COOLDOWN;
    }

    sf::Vector2f movement = (m_dodgeTimer > 0.f)
        ? m_dodgeDir * DODGE_SPEED * dt
        : direction * m_speed * dt;

    moveWithCollision(movement, map);
}

void Player::draw(sf::RenderWindow& window)
{
    if (m_dodgeTimer > 0.f)
        m_sprite.setColor(sf::Color(255, 255, 255, 120));       // roulade : semi-transparent
    else if (m_invincibleTimer > 0.f && static_cast<int>(m_invincibleTimer * 20) % 2 == 0)
        m_sprite.setColor(sf::Color(255, 255, 255, 100));       // clignote après un coup
    else
        m_sprite.setColor(sf::Color::White);

    window.draw(m_sprite);
}

sf::Vector2f Player::getPosition() const
{
    return m_sprite.getPosition();
}

bool Player::tryAttack()
{
    if (m_attackTimer > 0.f || m_dodgeTimer > 0.f)
        return false;

    bool pressed = sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::Space)
                || sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)
                || (sf::Joystick::isConnected(0) && sf::Joystick::isButtonPressed(0, 0));

    if (!pressed)
        return false;

    m_attackTimer = getWeapon().cooldown;
    m_attackVisualTimer = ATTACK_VISUAL_DURATION;

    // on fige la position, la direction et l'arme : l'effet visuel reste où le coup a été porté
    m_attackOrigin = getPosition();
    m_attackFacing = m_facing;
    m_attackWeaponIndex = m_weaponIndex;
    return true;
}

sf::Vector2f Player::getFacing() const
{
    return m_facing;
}

const WeaponStats& Player::getWeapon() const
{
    return m_weapons[m_weaponIndex];
}

int Player::getWeaponIndex() const
{
    return m_weaponIndex;
}

void Player::selectWeapon(int index)
{
    if (index >= 0 && index < WEAPON_COUNT)
        m_weaponIndex = index;
}

void Player::cycleWeapon(int step)
{
    // le "+ WEAPON_COUNT" évite un résultat négatif quand on recule depuis 0
    m_weaponIndex = (m_weaponIndex + step + WEAPON_COUNT) % WEAPON_COUNT;
}

void Player::drawAttack(sf::RenderWindow& window) const
{
    if (m_attackVisualTimer <= 0.f)
        return;

    const WeaponStats& w = m_weapons[m_attackWeaponIndex];
    float alpha = 150.f * m_attackVisualTimer / ATTACK_VISUAL_DURATION;
    sf::Color color(255, 255, 255, static_cast<std::uint8_t>(alpha));

    // marteau : un cercle placé devant le joueur
    if (w.shape == WeaponShape::Circle)
    {
        sf::CircleShape zone(w.range);
        zone.setOrigin({w.range, w.range});     // origine au centre du cercle
        zone.setPosition(m_attackOrigin + m_attackFacing * w.offset);
        zone.setFillColor(color);
        window.draw(zone);
        return;
    }

    // épée et lance : un secteur de disque centré sur le point d'attaque
    const int segments = 20;
    sf::ConvexShape arc(segments + 2);
    arc.setPoint(0, {0.f, 0.f});

    sf::Angle start = m_attackFacing.angle() - sf::degrees(w.arcDegrees / 2.f);

    for (int i = 0; i <= segments; i++)
    {
        sf::Angle angle = start + sf::degrees(w.arcDegrees * i / segments);
        arc.setPoint(i + 1, sf::Vector2f(w.range, 0.f).rotatedBy(angle));
    }

    arc.setPosition(m_attackOrigin);
    arc.setFillColor(color);
    window.draw(arc);
}

bool Player::tryShoot()
{
    if (m_bowTimer > 0.f || m_dodgeTimer > 0.f)
        return false;

    // clic droit, touche E, ou bouton 2 de la manette (X sur une manette Xbox)
    bool pressed = sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)
                || sf::Keyboard::isKeyPressed(sf::Keyboard::Scancode::E)
                || (sf::Joystick::isConnected(0) && sf::Joystick::isButtonPressed(0, 2));

    if (!pressed)
        return false;

    m_bowTimer = m_bow.cooldown;
    return true;
}

const BowStats& Player::getBow() const
{
    return m_bow;
}

void Player::takeDamage(float amount)
{
    // invincible juste après un coup, et pendant la roulade
    if (m_invincibleTimer > 0.f || m_dodgeTimer > 0.f)
        return;

    m_health -= amount;
    m_invincibleTimer = INVINCIBLE_TIME;
}

void Player::heal(float amount)
{
    m_health = std::min(m_maxHealth, m_health + amount);
}

bool Player::isDead() const         { return m_health <= 0.f; }
float Player::getHealth() const     { return m_health; }
float Player::getMaxHealth() const  { return m_maxHealth; }

void Player::addGold(int amount)    { m_gold += amount; }
int Player::getGold() const         { return m_gold; }