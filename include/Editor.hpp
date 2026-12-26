#pragma once
#include <SFML/Graphics.hpp>
#include <functional>
#include <string>
#include <vector>
#include "LevelData.hpp"
#include "Map.hpp"
#include "Model3D.hpp"
#include "PropLibrary.hpp"

// Éditeur de niveau intégré au jeu. Il modifie un LevelData (décors, murs invisibles, portes...) et
// les cases solides de la Map, SANS toucher à la carte Tiled : tout est enregistré dans "<niveau>.level.json".
//
// L'éditeur ne dessine pas le monde lui-même (c'est Game qui sait dessiner la carte, les décors, les modèles) :
// il fournit la vue (applyView), un calque d'aides par-dessus (drawWorldOverlay) et le panneau d'outils (drawUi).
class Editor
{
public:
    Editor(Map& map, LevelData& data, PropLibrary& props, ModelLibrary& models);

    // ---- à brancher par Game
    std::function<void()> onChanged;                            // les données ont changé : reconstruire collisions et cases
    std::function<bool()> onSave;                               // sauvegarder le niveau (et les décors)
    std::function<void(int)> onSwitchLevel;                     // -1 / +1 : niveau précédent / suivant
    std::function<void()> onNewInterior;                        // créer un intérieur à partir du modèle
    std::function<void()> onExit;                               // quitter l'éditeur
    std::function<void(const std::string&)> onTestCinematic;    // lancer une cinématique pour l'essayer

    void setFont(const sf::Font* font) { m_font = font; }
    void setLists(std::vector<std::string> levels, std::vector<std::string> cinematics);
    void setLevelName(const std::string& name) { m_levelName = name; }
    void open(sf::Vector2f viewCenter);                         // à appeler en entrant dans l'éditeur
    void clearHistory();                                        // après un changement de niveau
    void setMessage(const std::string& message);                // message temporaire en bas de l'écran

    bool isDirty() const { return m_dirty; }
    void setDirty(bool dirty) { m_dirty = dirty; }

    // ---- boucle
    void handleEvent(const sf::Event& event, sf::RenderWindow& window);
    void update(float dt, sf::RenderWindow& window);
    void applyView(sf::RenderWindow& window);                   // active la vue de l'éditeur (avant de dessiner le monde)
    void drawWorldOverlay(sf::RenderWindow& window);            // grille, collisions, zones, repères (vue de l'éditeur)
    void drawUi(sf::RenderWindow& window);                      // panneau d'outils et barre d'état (vue par défaut)

private:
    enum class Tool { Tiles = 0, Props, Colliders, Spawns, Doors, Triggers, Models, Start };
    static constexpr int TOOL_COUNT = 8;
    static constexpr float PANEL_WIDTH = 320.f;

    struct Button
    {
        sf::FloatRect rect;
        std::string label;
        std::function<void()> action;
        bool active = false;
    };
    struct Label
    {
        sf::Vector2f position;
        std::string text;
        unsigned int size = 18;
        sf::Color color = sf::Color::White;
    };

    // ---- interface
    void layoutUi(std::vector<Button>& buttons, std::vector<Label>& labels);
    void drawUiText(sf::RenderWindow& window, const std::string& text, sf::Vector2f position, unsigned int size, sf::Color color);
    void drawWorldText(sf::RenderWindow& window, const std::string& text, sf::Vector2f position, sf::Color color);

    // ---- vue
    void syncView(const sf::RenderWindow& window);
    sf::Vector2f toWorld(sf::Vector2i pixel, const sf::RenderWindow& window);
    sf::Vector2f snap(sf::Vector2f point) const;

    // ---- actions dans le monde
    void worldPress(sf::Vector2f world, sf::Mouse::Button button, bool ctrl, bool shift);
    void worldMove(sf::Vector2f world);
    void worldRelease(sf::Vector2f world, sf::Mouse::Button button);
    void paintTile(sf::Vector2f world);
    int propAt(sf::Vector2f world);
    sf::FloatRect dragRect() const;

    void changed();                                             // marque modifié + prévient Game
    void pushUndo();
    void undo();
    void cycleChoice(int direction);                            // choix courant de l'outil (décor, modèle, destination...)
    void refreshLists();
    std::vector<std::string> doorTargets() const;               // niveaux + "@back"
    std::string hint() const;

    Map& m_map;
    LevelData& m_data;
    PropLibrary& m_props;
    ModelLibrary& m_models;
    const sf::Font* m_font = nullptr;

    std::string m_levelName;
    std::vector<std::string> m_levels;
    std::vector<std::string> m_cinematics;
    std::vector<std::string> m_propIds;
    std::vector<std::string> m_modelNames;

    // vue
    sf::View m_view;
    sf::Vector2f m_center{0.f, 0.f};
    float m_zoom = 1.f;
    sf::Vector2f m_mouseWorld{0.f, 0.f};
    sf::Vector2i m_mousePixel{0, 0};

    Tool m_tool = Tool::Tiles;
    bool m_grid = true;                 // grille affichée ET magnétisme (8 px)
    bool m_dirty = false;
    std::string m_message;
    float m_messageTimer = 0.f;
    std::vector<LevelData> m_undo;

    // choix en cours pour chaque outil
    int m_propIndex = 0;
    int m_propPage = 0;
    int m_modelIndex = 0;
    int m_cinematicIndex = 0;
    int m_doorTargetIndex = 0;
    float m_modelRadius = 40.f;
    float m_modelSpin = 45.f;
    float m_modelTilt = 40.f;
    bool m_triggerOnce = true;

    // gestes en cours
    bool m_dragging = false;            // un rectangle est en train d'être tracé
    sf::Vector2f m_dragStart{0.f, 0.f};
    sf::Vector2f m_dragEnd{0.f, 0.f};
    bool m_painting = false;
    bool m_paintSolid = true;
    int m_movingProp = -1;              // décor en cours de déplacement
    sf::Vector2f m_moveOffset{0.f, 0.f};
    bool m_drawingPropCollider = false; // Ctrl + glisser sur un décor : dessine sa collision
    bool m_panning = false;
    sf::Vector2i m_panLast{0, 0};
};
