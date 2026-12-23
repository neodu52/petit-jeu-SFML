#include "Ennemies.hpp"

// Ordre : hp, speed, damage, triggerRange, strikeRange, windup, recover, scale, tint,
//         halfSize, knockbackResist, interruptible, leaps, leapSpeed, leapTime, recoverDamageMult, gold
Ennemies::Stats Ennemies::statsFor(EnemyType type)
{
    switch (type)
    {
    case EnemyType::Spider:
        // rapide, s'arrête à distance, puis saute en ligne droite. Vulnérable (jaune) après l'atterrissage.
        return {20.f, 170.f, 12.f, 190.f, 30.f, 0.5f, 0.9f, 0.8f, sf::Color(130, 100, 160),
                11.f, 0.f, true, true, 700.f, 0.3f, 1.5f, 8};

    case EnemyType::Orc:
        // lent, très résistant, frappe en zone après une longue préparation. Le coup de l'épée ne l'interrompt pas.
        return {150.f, 70.f, 25.f, 75.f, 95.f, 0.8f, 1.1f, 1.7f, sf::Color(210, 160, 120),
                24.f, 0.8f, false, false, 0.f, 0.f, 1.f, 25};

    case EnemyType::Goblin:
    default:
        // monstre de base : fonce sur le joueur, s'arrête, lève son arme, frappe.
        return {30.f, 120.f, 10.f, 45.f, 55.f, 0.4f, 0.6f, 1.f, sf::Color::White,
                14.f, 0.f, true, false, 0.f, 0.f, 1.f, 5};
    }
}

Ennemies::Ennemies(EnemyType type, const sf::Texture& texture, sf::Vector2f position)
    : m_sprite(texture), m_stats(statsFor(type)), m_vie(m_stats.hp)
{
    sf::Vector2u t = texture.getSize();
    m_sprite.setOrigin({t.x / 2.f, t.y / 2.f});
    m_sprite.setScale({m_stats.scale, m_stats.scale});
    m_sprite.setPosition(position);
    m_sprite.setColor(m_stats.tint);
}

void Ennemies::moveWithCollision(sf::Vector2f movement, const Map& map)
{
    sf::Vector2f half{m_stats.halfSize, m_stats.halfSize};

    m_sprite.move({movement.x, 0.f});
    if (map.isSolidRect(m_sprite.getPosition(), half))
        m_sprite.move({-movement.x, 0.f});

    m_sprite.move({0.f, movement.y});
    if (map.isSolidRect(m_sprite.getPosition(), half))
        m_sprite.move({0.f, -movement.y});
}

void Ennemies::faceDirection(sf::Vector2f dir)
{
    if (dir.lengthSquared() > 0.0001f)      // l'angle d'un vecteur nul n'est pas défini
        m_sprite.setRotation(dir.angle() + sf::degrees(90.f));
}

bool Ennemies::update(float dt, sf::Vector2f playerPos, const Map& map)
{
    m_hitTimer   -= dt;
    m_flashTimer -= dt;

    // effets d'état : la brûlure retire de la vie en continu, le ralentissement
    // ralentit tout ce que fait l'ennemi (déplacement, préparation, saut, récupération)
    if (m_burnTimer > 0.f)
    {
        m_burnTimer -= dt;
        m_vie -= m_burnDps * dt;
        if (m_vie <= 0.f)
            return false;               // mort par les flammes : il n'attaque plus
    }
    if (m_slowTimer > 0.f)
        m_slowTimer -= dt;
    const float sdt = (m_slowTimer > 0.f) ? dt * m_slowFactor : dt;   // dt "ralenti"

    sf::Vector2f toPlayer = playerPos - m_sprite.getPosition();
    float dist = toPlayer.length();
    bool strike = false;

    // 1. le recul, qui s'atténue avec le temps
    if (m_knockback.lengthSquared() > 1.f)
    {
        moveWithCollision(m_knockback * dt, map);
        m_knockback -= m_knockback * std::min(1.f, KNOCKBACK_FRICTION * dt);
    }
    else
        m_knockback = {0.f, 0.f};

    // 2. le comportement, seulement si l'ennemi n'est pas étourdi
    if (m_hitTimer <= 0.f)
    {
        switch (m_state)
        {
        case State::Chase:
            if (dist <= m_stats.triggerRange)
            {
                m_state = State::Windup;
                m_stateTimer = m_stats.windup;
            }
            else    // dist > triggerRange > 0 : on peut normaliser
            {
                sf::Vector2f dir = toPlayer.normalized();
                moveWithCollision(dir * m_stats.speed * sdt, map);
                faceDirection(dir);
            }
            break;

        case State::Windup:
            faceDirection(toPlayer);
            m_stateTimer -= sdt;
            if (m_stateTimer <= 0.f)
            {
                if (m_stats.leaps)
                {
                    // la direction du saut est figée : le joueur peut l'éviter en se déplaçant
                    m_leapDir = (dist > 0.001f) ? toPlayer / dist : sf::Vector2f(0.f, 1.f);
                    m_leapHit = false;
                    m_state = State::Leap;
                    m_stateTimer = m_stats.leapTime;
                }
                else
                {
                    strike = (dist <= m_stats.strikeRange);
                    m_state = State::Recover;
                    m_stateTimer = m_stats.recover;
                }
            }
            break;

        case State::Leap:
        {
            moveWithCollision(m_leapDir * m_stats.leapSpeed * sdt, map);

            float d = (playerPos - m_sprite.getPosition()).length();
            if (!m_leapHit && d <= m_stats.strikeRange)
            {
                strike = true;
                m_leapHit = true;           // un seul coup par saut
            }

            m_stateTimer -= sdt;
            if (m_stateTimer <= 0.f)
            {
                m_state = State::Recover;
                m_stateTimer = m_stats.recover;
            }
            break;
        }

        case State::Recover:
            m_stateTimer -= sdt;
            if (m_stateTimer <= 0.f)
                m_state = State::Chase;
            break;
        }
    }

    // 3. la couleur, décidée à un seul endroit
    if (m_flashTimer > 0.f)
        m_sprite.setColor(sf::Color(m_stats.tint.r, m_stats.tint.g, m_stats.tint.b, 110));
    else if (m_state == State::Windup)
        m_sprite.setColor(sf::Color::Red);                          // attaque imminente
    else if (m_state == State::Recover && m_stats.recoverDamageMult > 1.f)
        m_sprite.setColor(sf::Color(255, 230, 120));                // vulnérable : frappe maintenant
    else if (m_burnTimer > 0.f)
        m_sprite.setColor(sf::Color(255, 150, 60));                 // en feu
    else if (m_slowTimer > 0.f)
        m_sprite.setColor(sf::Color(130, 180, 255));                // gelé
    else
        m_sprite.setColor(m_stats.tint);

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
    // l'araignée subit plus de dégâts quand elle récupère après son saut
    if (m_state == State::Recover)
        amount *= m_stats.recoverDamageMult;

    m_vie -= amount;
    m_knockback = knockbackVelocity * (1.f - m_stats.knockbackResist);
    m_flashTimer = FLASH_TIME;

    if (m_stats.interruptible)
    {
        m_hitTimer = HIT_STUN_TIME;
        m_state = State::Chase;         // l'attaque en préparation (ou le saut) est annulée
    }
}

void Ennemies::applyBurn(float damagePerSecond, float duration)
{
    // pas de cumul : une nouvelle brûlure garde la plus forte et relance la durée
    if (m_burnTimer > 0.f)
        m_burnDps = std::max(m_burnDps, damagePerSecond);
    else
        m_burnDps = damagePerSecond;
    m_burnTimer = duration;
}

void Ennemies::applySlow(float speedFactor, float duration)
{
    m_slowFactor = (m_slowTimer > 0.f) ? std::min(m_slowFactor, speedFactor) : speedFactor;
    m_slowTimer = duration;
}

bool Ennemies::isDead() const        { return m_vie <= 0.f; }
float Ennemies::getDegat() const     { return m_stats.damage; }
float Ennemies::getRadius() const    { return m_stats.halfSize; }
int Ennemies::getGoldValue() const   { return m_stats.gold; }