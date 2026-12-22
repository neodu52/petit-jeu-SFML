#pragma once

enum class WeaponShape { Arc, Circle };

// Armes de mêlée (épée, lance, marteau)
struct WeaponStats
{
    const char* name;
    WeaponShape shape;
    float damage;
    float range;        // arc : portée depuis le joueur / cercle : rayon de la zone
    float arcDegrees;   // angle d'ouverture total (ignoré pour un cercle)
    float cooldown;     // secondes entre deux attaques
    float knockback;    // vitesse de recul initiale de l'ennemi, en px/s
    float offset;       // cercle : distance entre le joueur et le centre de la zone
};

// Arme à distance (toujours équipée, bouton séparé)
struct BowStats
{
    float damage;
    float cooldown;
    float arrowSpeed;   // px/s
    float range;        // distance maximale parcourue par une flèche
    float knockback;
};