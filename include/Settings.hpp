#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <string>

// Les actions dont la touche clavier peut être changée par le joueur.
// (clic gauche/droit et boutons de manette restent toujours actifs)
enum class Action
{
    MoveUp, MoveDown, MoveLeft, MoveRight,
    Attack, Bow, Dodge, Interact
};

class Settings
{
public:
    static constexpr int ACTION_COUNT = 8;

    Settings();

    // ---- touches
    bool isPressed(Action action) const;                    // la touche est-elle enfoncée en ce moment ?
    sf::Keyboard::Scancode getKey(Action action) const;
    void rebind(Action action, sf::Keyboard::Scancode key); // si la touche servait déjà, les deux actions s'échangent
    void resetKeys();
    std::string keyName(Action action) const;               // nom de la touche, en UTF-8
    static std::string actionLabel(Action action);          // "Haut", "Attaque"...

    // ---- options
    bool fullscreen = false;
    float zoom = 2.f;                                       // zoom de la caméra, entre 1 et 3

    // ---- sauvegarde (fichier JSON)
    bool load(const std::string& path);                     // false si le fichier n'existe pas ou est illisible
    bool save(const std::string& path) const;

private:
    std::array<sf::Keyboard::Scancode, ACTION_COUNT> m_keys;
};
