#pragma once
#include <SFML/Graphics.hpp>

struct WeaponStats
{
    float damage;
    float range;        // portée en pixels
    float arcDegrees;   // angle d'ouverture total (360 = cercle)
    float cooldown;     // secondes entre deux attaques
    float knockback;    // vitesse de recul initiale, en px/s
};