#include "Settings.hpp"
#include <algorithm>
#include <fstream>
#include <nlohmann/json.hpp>

namespace
{
    using Scan = sf::Keyboard::Scancode;

    // identifiants utilisés dans le fichier de sauvegarde (même ordre que l'enum Action)
    const char* const ACTION_IDS[Settings::ACTION_COUNT] = {
        "MoveUp", "MoveDown", "MoveLeft", "MoveRight", "Attack", "Bow", "Dodge", "Interact"
    };

    const char* const ACTION_LABELS[Settings::ACTION_COUNT] = {
        "Haut", "Bas", "Gauche", "Droite", "Attaque", "Arc", "Esquive", "Interaction (marchand)"
    };

    int index(Action action) { return static_cast<int>(action); }
}

Settings::Settings()
{
    resetKeys();
}

void Settings::resetKeys()
{
    // scancodes : position physique sur le clavier (W, A, S, D = Z, Q, S, D sur AZERTY)
    m_keys[index(Action::MoveUp)]    = Scan::W;
    m_keys[index(Action::MoveDown)]  = Scan::S;
    m_keys[index(Action::MoveLeft)]  = Scan::A;
    m_keys[index(Action::MoveRight)] = Scan::D;
    m_keys[index(Action::Attack)]    = Scan::Space;
    m_keys[index(Action::Bow)]       = Scan::E;
    m_keys[index(Action::Dodge)]     = Scan::LShift;
    m_keys[index(Action::Interact)]  = Scan::F;
}

bool Settings::isPressed(Action action) const
{
    return sf::Keyboard::isKeyPressed(m_keys[index(action)]);
}

sf::Keyboard::Scancode Settings::getKey(Action action) const
{
    return m_keys[index(action)];
}

void Settings::rebind(Action action, sf::Keyboard::Scancode key)
{
    if (key == Scan::Unknown)
        return;

    // si une autre action utilisait déjà cette touche, elle récupère l'ancienne touche de celle-ci
    for (int i = 0; i < ACTION_COUNT; i++)
        if (i != index(action) && m_keys[i] == key)
            m_keys[i] = m_keys[index(action)];

    m_keys[index(action)] = key;
}

std::string Settings::keyName(Action action) const
{
    sf::U8String utf8 = sf::Keyboard::getDescription(m_keys[index(action)]).toUtf8();

    std::string name;
    for (std::uint8_t byte : utf8)
        name.push_back(static_cast<char>(byte));

    if (name.empty())
        name = "Touche " + std::to_string(static_cast<int>(m_keys[index(action)]));
    return name;
}

std::string Settings::actionLabel(Action action)
{
    return ACTION_LABELS[index(action)];
}

bool Settings::load(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
        return false;

    try
    {
        nlohmann::json j = nlohmann::json::parse(file);

        fullscreen = j.value("fullscreen", fullscreen);
        zoom = std::clamp(j.value("zoom", zoom), 1.f, 3.f);

        if (j.contains("keys"))
        {
            for (int i = 0; i < ACTION_COUNT; i++)
            {
                if (!j["keys"].contains(ACTION_IDS[i]))
                    continue;

                int code = j["keys"][ACTION_IDS[i]].get<int>();
                if (code >= 0 && code < static_cast<int>(sf::Keyboard::ScancodeCount))
                    m_keys[i] = static_cast<Scan>(code);        // une valeur hors limites est ignorée
            }
        }
    }
    catch (const nlohmann::json::exception&)
    {
        return false;       // fichier abîmé : on garde les valeurs par défaut
    }

    return true;
}

bool Settings::save(const std::string& path) const
{
    nlohmann::json j;
    j["fullscreen"] = fullscreen;
    j["zoom"] = zoom;
    for (int i = 0; i < ACTION_COUNT; i++)
        j["keys"][ACTION_IDS[i]] = static_cast<int>(m_keys[i]);

    std::ofstream file(path);
    if (!file.is_open())
        return false;

    file << j.dump(4) << "\n";
    return true;
}
