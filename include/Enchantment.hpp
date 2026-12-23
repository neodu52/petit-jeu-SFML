#pragma once
#include <cmath>
#include <string>

// Les enchantements s'achètent chez le marchand et s'appliquent à TOUTES les armes du joueur
// (épée, lance, marteau et arc). Chacun a 3 niveaux.
// Ce fichier est la seule source des chiffres : l'effet en jeu et le texte de la boutique les lisent ici.
namespace Enchantment
{
    enum Id { Fire = 0, Frost, Lightning, Vampirism, Crit, COUNT };

    constexpr int MAX_LEVEL = 3;

    constexpr float BURN_DURATION = 3.f;        // secondes de brûlure
    constexpr float SLOW_DURATION = 2.f;        // secondes de ralentissement
    constexpr float CHAIN_RANGE   = 130.f;      // distance maximale de l'éclair entre deux ennemis (px)
    constexpr float BOLT_TIME     = 0.15f;      // durée d'affichage de l'éclair

    inline int clampLevel(int level)
    {
        return level < 0 ? 0 : (level > MAX_LEVEL ? MAX_LEVEL : level);
    }

    inline const char* name(int id)
    {
        static const char* const names[COUNT] = {"Feu", "Givre", "Foudre", "Vampirisme", "Coup critique"};
        return names[id];
    }

    // --- valeurs par niveau (le niveau 0 = enchantement non acheté = aucun effet)

    inline float burnDps(int level)          // dégâts par seconde
    {
        static const float v[MAX_LEVEL + 1] = {0.f, 6.f, 9.f, 12.f};
        return v[clampLevel(level)];
    }

    inline float slowFactor(int level)       // multiplicateur de vitesse de l'ennemi (1 = pas de ralentissement)
    {
        static const float v[MAX_LEVEL + 1] = {1.f, 0.7f, 0.55f, 0.4f};
        return v[clampLevel(level)];
    }

    inline float chainFraction(int level)    // part des dégâts reçue par l'ennemi voisin
    {
        static const float v[MAX_LEVEL + 1] = {0.f, 0.4f, 0.6f, 0.8f};
        return v[clampLevel(level)];
    }

    inline float lifesteal(int level)        // part des dégâts rendue en points de vie
    {
        static const float v[MAX_LEVEL + 1] = {0.f, 0.05f, 0.10f, 0.15f};
        return v[clampLevel(level)];
    }

    inline float critChance(int level)       // probabilité de doubler les dégâts
    {
        static const float v[MAX_LEVEL + 1] = {0.f, 0.10f, 0.20f, 0.30f};
        return v[clampLevel(level)];
    }

    // prix pour passer du niveau `currentLevel` au suivant : 80, 140, 200
    inline int cost(int currentLevel)
    {
        return 80 + 60 * currentLevel;
    }

    inline int percent(float fraction)
    {
        return static_cast<int>(std::lround(fraction * 100.f));
    }

    // texte de l'effet à un niveau donné
    inline std::string describe(int id, int level)
    {
        switch (id)
        {
        case Fire:
            return "Brûle " + std::to_string(static_cast<int>(std::lround(burnDps(level))))
                 + " dégâts/s pendant " + std::to_string(static_cast<int>(BURN_DURATION)) + " s";
        case Frost:
            return "Ralentit de " + std::to_string(percent(1.f - slowFactor(level)))
                 + " % pendant " + std::to_string(static_cast<int>(SLOW_DURATION)) + " s";
        case Lightning:
            return "Un éclair touche un ennemi proche (" + std::to_string(percent(chainFraction(level))) + " % des dégâts)";
        case Vampirism:
            return "Rend " + std::to_string(percent(lifesteal(level))) + " % des dégâts infligés en vie";
        case Crit:
            return std::to_string(percent(critChance(level))) + " % de chances de doubler les dégâts";
        default:
            return "";
        }
    }
}