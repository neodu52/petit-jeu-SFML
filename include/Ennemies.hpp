#pragma once
#include <SFML/Graphics.hpp>
#include <algorithm>
#include <iostream>
#include "Map.hpp"

enum class EnemyType { Goblin, Spider, Orc };

class Ennemies
{
public:
    Ennemies(EnemyType type, const sf::Texture& texture, sf::Vector2f position);

    // renvoie true si un coup touche le joueur pendant cette frame
    bool update(float dt, sf::Vector2f playerPos, const Map& map);
    void draw(sf::RenderWindow& window);

    sf::Vector2f getPosition() const;
    void takeDamage(float amount, sf::Vector2f knockbackVelocity);
    bool isDead() const;
    float getDegat() const;
    float getRadius() const;        // rayon de touche (pour les flèches)
    int getGoldValue() const;

    // effets d'état (enchantements du joueur)
    void applyBurn(float damagePerSecond, float duration);      // brûlure : dégâts continus
    void applySlow(float speedFactor, float duration);          // ralentissement (0.5 = deux fois plus lent)

private:
    struct Stats
    {
        float hp;
        float speed;
        float damage;
        float triggerRange;         // distance à laquelle l'ennemi commence sa préparation
        float strikeRange;          // distance max pour que le coup (ou le saut) touche
        float windup;               // durée de la préparation (signal rouge)
        float recover;              // durée de la récupération
        float scale;
        sf::Color tint;
        float halfSize;             // demi-taille de la hitbox
        float knockbackResist;      // 0 = recule normalement, 1 = ne recule pas
        bool interruptible;         // un coup annule la préparation
        bool leaps;                 // saute sur le joueur (araignée)
        float leapSpeed;
        float leapTime;
        float recoverDamageMult;    // dégâts subis pendant la récupération (>1 = vulnérable)
        int gold;
    };
    static Stats statsFor(EnemyType type);

    enum class State { Chase, Windup, Leap, Recover };

    void moveWithCollision(sf::Vector2f movement, const Map& map);
    void faceDirection(sf::Vector2f dir);

    sf::Sprite m_sprite;
    Stats m_stats;
    float m_vie;

    State m_state = State::Chase;
    float m_stateTimer = 0.f;
    sf::Vector2f m_leapDir{0.f, 0.f};
    bool m_leapHit = false;

    sf::Vector2f m_knockback{0.f, 0.f};
    float m_burnTimer = 0.f;
    float m_burnDps = 0.f;
    float m_slowTimer = 0.f;
    float m_slowFactor = 1.f;
    float m_hitTimer = 0.f;         // étourdissement : l'ennemi ne fait rien
    float m_flashTimer = 0.f;       // clignotement visuel
    static constexpr float HIT_STUN_TIME      = 0.15f;
    static constexpr float FLASH_TIME         = 0.12f;
    static constexpr float KNOCKBACK_FRICTION = 8.f;
};