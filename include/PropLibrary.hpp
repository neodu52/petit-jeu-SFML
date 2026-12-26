#pragma once
#include <SFML/Graphics.hpp>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <vector>

// Un type de décor : une image + sa façon de s'ancrer sur la carte + sa collision propre.
struct PropDef
{
    std::string id;                     // nom du fichier image sans extension
    std::string image;                  // nom du fichier dans le dossier des décors
    float scale = 1.f;
    sf::Vector2f anchor{0.5f, 1.f};     // point de l'image posé sur la position (0..1) : (0.5, 1) = milieu du bas
    sf::FloatRect collider;             // zone bloquante, RELATIVE au point d'ancrage, en pixels de l'image (avant échelle)
    bool hasCollider = true;
    bool foreground = false;            // toujours dessiné au-dessus du joueur (cimes d'arbres, auvents...)
};

// Charge les définitions (props.json) et les images du dossier des décors.
// Toute image du dossier qui n'a pas encore de définition en reçoit une automatiquement
// (échelle 1, collision = le bas de l'image) : il suffit donc de déposer un .png dans le dossier.
class PropLibrary
{
public:
    void init(const std::string& defsPath, const std::string& folder);
    void rescan();                      // relit le dossier : nouvelles images et images modifiées
    bool save();                        // écrit props.json (atomique, avec .bak)

    const PropDef* get(const std::string& id) const;
    PropDef* getMutable(const std::string& id);
    std::vector<std::string> ids() const;

    const sf::Texture* texture(const std::string& id);          // nullptr si l'image est introuvable

    // zones en coordonnées du monde, pour un décor posé à `position`
    sf::FloatRect worldBounds(const PropDef& def, sf::Vector2f position);
    sf::FloatRect worldCollider(const PropDef& def, sf::Vector2f position) const;

    void draw(sf::RenderTarget& target, const PropDef& def, sf::Vector2f position, std::uint8_t alpha = 255);

    bool isDirty() const { return m_dirty; }
    void markDirty()     { m_dirty = true; }

private:
    void addMissingDefs();
    PropDef makeDefaultDef(const std::string& id, const std::string& image);

    std::string m_defsPath;
    std::string m_folder;
    std::map<std::string, PropDef> m_defs;
    std::map<std::string, sf::Texture> m_textures;      // std::map : les adresses des textures restent stables
    std::set<std::string> m_failed;                     // images introuvables (on n'insiste pas à chaque image)
    bool m_dirty = false;
};
