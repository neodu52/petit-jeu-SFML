#include "Player.hpp"
#include <algorithm>
#include <cstdint>

namespace
{
    // name, shape, damage, range, arc, cooldown, knockback, offset
    std::array<WeaponStats, Player::WEAPON_COUNT> defaultWeapons()
    {
        return {{
            {"Epee",    WeaponShape::Arc,    25.f,  80.f, 160.f, 0.4f, 250.f,  0.f},
            {"Lance",   WeaponShape::Arc,    20.f, 140.f,  30.f, 0.3f, 150.f,  0.f},
            {"Marteau", WeaponShape::Circle, 60.f,  60.f, 360.f, 1.0f, 600.f, 70.f}
        }};
    }

    // damage, cooldown, vitesse de la flèche, portée, recul
    BowStats defaultBow()
    {
        return {15.f, 0.5f, 700.f, 500.f, 120.f};
    }

    constexpr float UPGRADE_DAMAGE_FACTOR   = 1.2f;
    constexpr float UPGRADE_COOLDOWN_FACTOR = 0.95f;
}

Player::Player(const Settings& settings) : m_settings(settings), m_speed(300.f), m_sprite(m_texture)
{
    m_weapons = defaultWeapons();
    m_bow = defaultBow();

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
    m_weapons = defaultWeapons();               // les améliorations sont perdues
    m_weaponLevel.fill(0);
    m_bow = defaultBow();
    m_bowLevel = 0;
    m_arrows = START_ARROWS;
    m_maxArrows = START_ARROWS;
    m_enchantLevel.fill(0);
    m_weaponIndex = 0;
    m_attackTimer = 0.f;
    m_attackVisualTimer = 0.f;
    m_bowTimer = 0.f;
    m_dodgeTimer = 0.f;
    m_dodgeCooldown = 0.f;
    m_maxHealth = BASE_MAX_HEALTH;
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

    // les touches sont celles des options (par défaut ZQSD sur AZERTY : position physique du clavier)
    if (m_settings.isPressed(Action::MoveUp))
        direction.y -= 1.f;
    if (m_settings.isPressed(Action::MoveDown))
        direction.y += 1.f;
    if (m_settings.isPressed(Action::MoveLeft))
        direction.x -= 1.f;
    if (m_settings.isPressed(Action::MoveRight))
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

    // esquive : touche configurée (Maj gauche par défaut) ou bouton 1 (B sur une manette Xbox)
    bool dodgePressed = m_settings.isPressed(Action::Dodge)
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

    bool pressed = m_settings.isPressed(Action::Attack)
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
    if (m_bowTimer > 0.f || m_dodgeTimer > 0.f || m_arrows <= 0)
        return false;

    // clic droit, touche configurée (E par défaut), ou bouton 2 de la manette (X sur une manette Xbox)
    bool pressed = sf::Mouse::isButtonPressed(sf::Mouse::Button::Right)
                || m_settings.isPressed(Action::Bow)
                || (sf::Joystick::isConnected(0) && sf::Joystick::isButtonPressed(0, 2));

    if (!pressed)
        return false;

    m_bowTimer = m_bow.cooldown;
    m_arrows--;
    return true;
}

const BowStats& Player::getBow() const
{
    return m_bow;
}

int Player::getArrows() const    { return m_arrows; }
int Player::getMaxArrows() const { return m_maxArrows; }

void Player::addArrows(int amount)
{
    m_arrows = std::min(m_maxArrows, m_arrows + amount);
}

void Player::increaseMaxArrows(int amount)
{
    m_maxArrows = std::min(MAX_ARROWS_CAP, m_maxArrows + amount);
    m_arrows = std::min(m_maxArrows, m_arrows + amount);
}

int Player::getEnchantLevel(int id) const
{
    return m_enchantLevel[id];
}

bool Player::upgradeEnchant(int id)
{
    if (id < 0 || id >= Enchantment::COUNT || m_enchantLevel[id] >= Enchantment::MAX_LEVEL)
        return false;

    m_enchantLevel[id]++;
    return true;
}

const WeaponStats& Player::getWeaponStats(int index) const
{
    return m_weapons[index];
}

int Player::getWeaponLevel(int index) const
{
    return m_weaponLevel[index];
}

int Player::getBowLevel() const
{
    return m_bowLevel;
}

bool Player::upgradeWeapon(int index)
{
    if (index < 0 || index >= WEAPON_COUNT || m_weaponLevel[index] >= MAX_UPGRADE_LEVEL)
        return false;

    m_weaponLevel[index]++;
    m_weapons[index].damage   *= UPGRADE_DAMAGE_FACTOR;
    m_weapons[index].cooldown *= UPGRADE_COOLDOWN_FACTOR;
    return true;
}

bool Player::upgradeBow()
{
    if (m_bowLevel >= MAX_UPGRADE_LEVEL)
        return false;

    m_bowLevel++;
    m_bow.damage   *= UPGRADE_DAMAGE_FACTOR;
    m_bow.cooldown *= UPGRADE_COOLDOWN_FACTOR;
    return true;
}

void Player::increaseMaxHealth(float amount)
{
    m_maxHealth += amount;
    m_health += amount;             // la vie gagnée est aussi remplie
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

bool Player::spendGold(int amount)
{
    if (m_gold < amount)
        return false;
    m_gold -= amount;
    return true;
}

int Player::getGold() const         { return m_gold; }