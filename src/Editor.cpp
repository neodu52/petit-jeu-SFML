#include "Editor.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
    const sf::Color GOLD(255, 215, 0);
    const sf::Color GRAY(170, 170, 170);

    const char* const TOOL_NAMES[] = {
        "1  Cases solides", "2  Décors (images)", "3  Murs invisibles", "4  Apparition des ennemis",
        "5  Portes (maisons)", "6  Déclencheurs de cinématique", "7  Modèles 3D", "8  Départ du joueur"
    };

    std::string number(float v, int decimals)
    {
        char buffer[32];
        std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, static_cast<double>(v));
        return buffer;
    }

    int wrapIndex(int index, int direction, int count)
    {
        return (index + direction + count) % count;
    }
}

Editor::Editor(Map& map, LevelData& data, PropLibrary& props, ModelLibrary& models)
    : m_map(map), m_data(data), m_props(props), m_models(models)
{
}

// ---------------------------------------------------------------- état général

void Editor::setLists(std::vector<std::string> levels, std::vector<std::string> cinematics)
{
    m_levels = std::move(levels);
    m_cinematics = std::move(cinematics);
    if (m_cinematicIndex >= static_cast<int>(m_cinematics.size()))
        m_cinematicIndex = 0;
}

void Editor::refreshLists()
{
    m_propIds = m_props.ids();
    m_modelNames = m_models.names();

    if (m_propIndex >= static_cast<int>(m_propIds.size()))
        m_propIndex = 0;
    if (m_modelIndex >= static_cast<int>(m_modelNames.size()))
        m_modelIndex = 0;
}

void Editor::open(sf::Vector2f viewCenter)
{
    m_center = viewCenter;
    refreshLists();
    m_dragging = m_painting = m_panning = m_drawingPropCollider = false;
    m_movingProp = -1;
}

void Editor::clearHistory()
{
    m_undo.clear();
    m_dirty = false;
    m_dragging = m_painting = m_drawingPropCollider = false;
    m_movingProp = -1;
}

void Editor::setMessage(const std::string& message)
{
    m_message = message;
    m_messageTimer = 4.f;
}

void Editor::changed()
{
    m_dirty = true;
    if (onChanged)
        onChanged();
}

void Editor::pushUndo()
{
    m_undo.push_back(m_data);
    if (m_undo.size() > 60)
        m_undo.erase(m_undo.begin());
}

void Editor::undo()
{
    if (m_undo.empty())
    {
        setMessage("Rien à annuler");
        return;
    }

    m_data = m_undo.back();
    m_undo.pop_back();
    m_dragging = m_painting = m_drawingPropCollider = false;
    m_movingProp = -1;

    changed();
    setMessage("Annulé (les définitions de décors ne sont pas concernées)");
}

std::vector<std::string> Editor::doorTargets() const
{
    std::vector<std::string> targets;
    for (const auto& level : m_levels)
        if (level != m_levelName)
            targets.push_back(level);
    targets.push_back("@back");         // revenir au niveau d'où l'on vient
    return targets;
}

void Editor::cycleChoice(int direction)
{
    switch (m_tool)
    {
    case Tool::Props:
        if (!m_propIds.empty())
        {
            m_propIndex = wrapIndex(m_propIndex, direction, static_cast<int>(m_propIds.size()));
            m_propPage = m_propIndex / 8;
        }
        break;
    case Tool::Models:
        if (!m_modelNames.empty())
            m_modelIndex = wrapIndex(m_modelIndex, direction, static_cast<int>(m_modelNames.size()));
        break;
    case Tool::Doors:
        m_doorTargetIndex = wrapIndex(std::min(m_doorTargetIndex, static_cast<int>(doorTargets().size()) - 1),
                                      direction, static_cast<int>(doorTargets().size()));
        break;
    case Tool::Triggers:
        if (!m_cinematics.empty())
            m_cinematicIndex = wrapIndex(m_cinematicIndex, direction, static_cast<int>(m_cinematics.size()));
        break;
    default:
        break;
    }
}

std::string Editor::hint() const
{
    switch (m_tool)
    {
    case Tool::Tiles:     return "Clic gauche : rendre solide     Clic droit : rendre libre     (glisser pour peindre)";
    case Tool::Props:     return "Clic : poser / déplacer (Maj : forcer la pose)     Ctrl + glisser : dessiner la collision     Clic droit : supprimer";
    case Tool::Colliders: return "Glisser : tracer un mur invisible     Clic droit : supprimer";
    case Tool::Spawns:    return "Clic : ajouter un point d'apparition     Clic droit : supprimer     (aucun point = apparition aléatoire)";
    case Tool::Doors:     return "Glisser : tracer la zone de la porte     Tab : changer la destination     Clic droit : supprimer";
    case Tool::Triggers:  return "Glisser : tracer la zone     Tab : changer de cinématique     Clic droit : supprimer";
    case Tool::Models:    return "Clic : poser le modèle 3D     Tab : changer de modèle     Clic droit : supprimer";
    case Tool::Start:     return "Clic : placer le point de départ du joueur";
    }
    return "";
}

// ---------------------------------------------------------------- vue

void Editor::syncView(const sf::RenderWindow& window)
{
    m_view.setSize(sf::Vector2f(window.getSize()) / m_zoom);
    m_view.setCenter(m_center);
}

sf::Vector2f Editor::toWorld(sf::Vector2i pixel, const sf::RenderWindow& window)
{
    syncView(window);
    return window.mapPixelToCoords(pixel, m_view);
}

sf::Vector2f Editor::snap(sf::Vector2f point) const
{
    if (!m_grid)
        return point;
    return {std::round(point.x / 8.f) * 8.f, std::round(point.y / 8.f) * 8.f};
}

void Editor::applyView(sf::RenderWindow& window)
{
    syncView(window);
    window.setView(m_view);
}

void Editor::update(float dt, sf::RenderWindow& window)
{
    m_messageTimer -= dt;

    m_mousePixel = sf::Mouse::getPosition(window);
    m_mouseWorld = toWorld(m_mousePixel, window);

    // déplacer la vue : Z Q S D (position physique) ou flèches, Maj pour aller plus vite
    // (on ne déplace pas quand Ctrl est enfoncé : Ctrl+S est « sauvegarder »)
    using Scan = sf::Keyboard::Scancode;
    bool ctrl = sf::Keyboard::isKeyPressed(Scan::LControl) || sf::Keyboard::isKeyPressed(Scan::RControl);
    if (ctrl)
        return;

    sf::Vector2f dir{0.f, 0.f};
    if (sf::Keyboard::isKeyPressed(Scan::W) || sf::Keyboard::isKeyPressed(Scan::Up))    dir.y -= 1.f;
    if (sf::Keyboard::isKeyPressed(Scan::S) || sf::Keyboard::isKeyPressed(Scan::Down))  dir.y += 1.f;
    if (sf::Keyboard::isKeyPressed(Scan::A) || sf::Keyboard::isKeyPressed(Scan::Left))  dir.x -= 1.f;
    if (sf::Keyboard::isKeyPressed(Scan::D) || sf::Keyboard::isKeyPressed(Scan::Right)) dir.x += 1.f;

    if (dir != sf::Vector2f(0.f, 0.f))
    {
        bool fast = sf::Keyboard::isKeyPressed(Scan::LShift) || sf::Keyboard::isKeyPressed(Scan::RShift);
        m_center += dir.normalized() * (600.f * (fast ? 2.5f : 1.f) / m_zoom) * dt;
    }
}

// ---------------------------------------------------------------- événements

void Editor::handleEvent(const sf::Event& event, sf::RenderWindow& window)
{
    using Key  = sf::Keyboard::Key;
    using Scan = sf::Keyboard::Scancode;

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        // les lettres utilisent `code` (la lettre inscrite sur la touche, donc correct en AZERTY),
        // les chiffres utilisent `scancode` (la rangée du haut, sans avoir à appuyer sur Maj)
        if (key->code == Key::F1)
        {
            if (onExit)
                onExit();
        }
        else if (key->control && key->code == Key::S)
        {
            bool ok = onSave && onSave();
            if (ok)
                m_dirty = false;
            setMessage(ok ? "Niveau sauvegardé" : "ÉCHEC de la sauvegarde (voir la console)");
        }
        else if (key->control && key->code == Key::Z)
            undo();
        else if (!key->control)
        {
            const Scan toolKeys[TOOL_COUNT] = {Scan::Num1, Scan::Num2, Scan::Num3, Scan::Num4,
                                               Scan::Num5, Scan::Num6, Scan::Num7, Scan::Num8};
            for (int i = 0; i < TOOL_COUNT; i++)
            {
                if (key->scancode == toolKeys[i])
                {
                    m_tool = static_cast<Tool>(i);
                    m_dragging = m_painting = m_drawingPropCollider = false;
                    m_movingProp = -1;
                }
            }

            if (key->code == Key::G)
                m_grid = !m_grid;
            else if (key->code == Key::R)
            {
                m_props.rescan();
                m_models.rescan();
                refreshLists();
                changed();
                setMessage("Images et modèles rechargés");
            }
            else if (key->code == Key::Tab)
                cycleChoice(key->shift ? -1 : 1);
            else if (key->code == Key::PageUp && onSwitchLevel)
                onSwitchLevel(-1);
            else if (key->code == Key::PageDown && onSwitchLevel)
                onSwitchLevel(1);
        }
    }
    else if (const auto* wheel = event.getIf<sf::Event::MouseWheelScrolled>())
    {
        if (static_cast<float>(wheel->position.x) >= PANEL_WIDTH)
            m_zoom = std::clamp(m_zoom * std::pow(1.1f, wheel->delta), 0.25f, 4.f);
    }
    else if (const auto* press = event.getIf<sf::Event::MouseButtonPressed>())
    {
        const sf::Vector2i pixel = press->position;

        if (static_cast<float>(pixel.x) < PANEL_WIDTH)
        {
            // clic dans le panneau : on cherche le bouton touché
            if (press->button == sf::Mouse::Button::Left)
            {
                std::vector<Button> buttons;
                std::vector<Label> labels;
                layoutUi(buttons, labels);

                sf::Vector2f p(pixel);
                for (const auto& b : buttons)
                {
                    if (b.rect.contains(p))
                    {
                        if (b.action)
                            b.action();
                        break;
                    }
                }
            }
            return;
        }

        if (press->button == sf::Mouse::Button::Middle)
        {
            m_panning = true;
            m_panLast = pixel;
            return;
        }

        bool ctrl  = sf::Keyboard::isKeyPressed(Scan::LControl) || sf::Keyboard::isKeyPressed(Scan::RControl);
        bool shift = sf::Keyboard::isKeyPressed(Scan::LShift)   || sf::Keyboard::isKeyPressed(Scan::RShift);
        worldPress(toWorld(pixel, window), press->button, ctrl, shift);
    }
    else if (const auto* move = event.getIf<sf::Event::MouseMoved>())
    {
        if (m_panning)
        {
            sf::Vector2i delta = m_panLast - move->position;
            m_center += sf::Vector2f(delta) / m_zoom;
            m_panLast = move->position;
        }
        else
            worldMove(toWorld(move->position, window));
    }
    else if (const auto* release = event.getIf<sf::Event::MouseButtonReleased>())
    {
        if (release->button == sf::Mouse::Button::Middle)
            m_panning = false;
        else
            worldRelease(toWorld(release->position, window), release->button);
    }
}

// ---------------------------------------------------------------- actions dans le monde

sf::FloatRect Editor::dragRect() const
{
    sf::Vector2f topLeft(std::min(m_dragStart.x, m_dragEnd.x), std::min(m_dragStart.y, m_dragEnd.y));
    sf::Vector2f size(std::abs(m_dragEnd.x - m_dragStart.x), std::abs(m_dragEnd.y - m_dragStart.y));
    return sf::FloatRect(topLeft, size);
}

int Editor::propAt(sf::Vector2f world)
{
    for (int i = static_cast<int>(m_data.props.size()) - 1; i >= 0; i--)
    {
        const PropInstance& inst = m_data.props[i];
        const PropDef* def = m_props.get(inst.def);

        if (def)
        {
            if (m_props.worldBounds(*def, inst.position).contains(world))
                return i;
        }
        else if ((inst.position - world).length() < 16.f)       // décor dont la définition a disparu : on peut quand même le supprimer
            return i;
    }
    return -1;
}

void Editor::paintTile(sf::Vector2f world)
{
    int ts = m_map.getTileSize();
    int tx = static_cast<int>(std::floor(world.x / ts));
    int ty = static_cast<int>(std::floor(world.y / ts));

    if (tx < 0 || ty < 0 || tx >= m_map.getWidth() || ty >= m_map.getHeight())
        return;
    if (m_map.isSolid(tx, ty) == m_paintSolid)
        return;

    m_map.setSolid(tx, ty, m_paintSolid);

    // on ne garde une modification que si elle diffère de la carte Tiled
    if (m_map.isBaseSolid(tx, ty) == m_paintSolid)
        m_data.removeTileOverride(tx, ty);
    else
        m_data.setTileOverride(tx, ty, m_paintSolid);

    m_dirty = true;
}

void Editor::worldPress(sf::Vector2f world, sf::Mouse::Button button, bool ctrl, bool shift)
{
    const bool left  = (button == sf::Mouse::Button::Left);
    const bool right = (button == sf::Mouse::Button::Right);
    if (!left && !right)
        return;

    auto startDrag = [&]()
    {
        m_dragging = true;
        m_dragStart = m_dragEnd = snap(world);
    };

    switch (m_tool)
    {
    case Tool::Tiles:
        pushUndo();
        m_painting = true;
        m_paintSolid = left;
        paintTile(world);
        break;

    case Tool::Props:
    {
        int hit = propAt(world);

        if (right)
        {
            if (hit >= 0)
            {
                pushUndo();
                m_data.props.erase(m_data.props.begin() + hit);
                changed();
            }
        }
        else if (ctrl)
        {
            // Ctrl + glisser sur un décor : dessiner sa zone de collision
            if (hit >= 0)
            {
                m_drawingPropCollider = true;
                m_movingProp = hit;
                startDrag();
            }
        }
        else if (hit >= 0 && !shift)
        {
            pushUndo();                                         // clic sur un décor existant : on le déplace
            m_movingProp = hit;
            m_moveOffset = m_data.props[hit].position - world;
        }
        else if (!m_propIds.empty())
        {
            pushUndo();
            PropInstance inst;
            inst.def = m_propIds[std::min(m_propIndex, static_cast<int>(m_propIds.size()) - 1)];
            inst.position = snap(world);
            m_data.props.push_back(inst);
            changed();
        }
        break;
    }

    case Tool::Colliders:
        if (left)
            startDrag();
        else
        {
            for (int i = static_cast<int>(m_data.colliders.size()) - 1; i >= 0; i--)
            {
                if (m_data.colliders[i].rect.contains(world))
                {
                    pushUndo();
                    m_data.colliders.erase(m_data.colliders.begin() + i);
                    changed();
                    break;
                }
            }
        }
        break;

    case Tool::Spawns:
        if (left)
        {
            pushUndo();
            m_data.spawns.push_back({snap(world)});
            changed();
        }
        else
        {
            int best = -1;
            float bestDist = 24.f / m_zoom;
            for (int i = 0; i < static_cast<int>(m_data.spawns.size()); i++)
            {
                float d = (m_data.spawns[i].position - world).length();
                if (d < bestDist)
                {
                    bestDist = d;
                    best = i;
                }
            }
            if (best >= 0)
            {
                pushUndo();
                m_data.spawns.erase(m_data.spawns.begin() + best);
                changed();
            }
        }
        break;

    case Tool::Doors:
        if (left)
            startDrag();
        else
        {
            for (int i = static_cast<int>(m_data.doors.size()) - 1; i >= 0; i--)
            {
                if (m_data.doors[i].zone.contains(world))
                {
                    pushUndo();
                    m_data.doors.erase(m_data.doors.begin() + i);
                    changed();
                    break;
                }
            }
        }
        break;

    case Tool::Triggers:
        if (left)
            startDrag();
        else
        {
            for (int i = static_cast<int>(m_data.triggers.size()) - 1; i >= 0; i--)
            {
                if (m_data.triggers[i].zone.contains(world))
                {
                    pushUndo();
                    m_data.triggers.erase(m_data.triggers.begin() + i);
                    changed();
                    break;
                }
            }
        }
        break;

    case Tool::Models:
        if (left)
        {
            if (m_modelNames.empty())
            {
                setMessage("Aucun modèle .obj dans assets/models");
                break;
            }
            pushUndo();
            ModelProp m;
            m.model = m_modelNames[std::min(m_modelIndex, static_cast<int>(m_modelNames.size()) - 1)];
            m.position = snap(world);
            m.radius = m_modelRadius;
            m.spinDegPerSec = m_modelSpin;
            m.tiltDeg = m_modelTilt;
            m_data.models.push_back(m);
            changed();
        }
        else
        {
            int best = -1;
            float bestDist = 1e9f;
            for (int i = 0; i < static_cast<int>(m_data.models.size()); i++)
            {
                float d = (m_data.models[i].position - world).length();
                if (d < m_data.models[i].radius && d < bestDist)
                {
                    bestDist = d;
                    best = i;
                }
            }
            if (best >= 0)
            {
                pushUndo();
                m_data.models.erase(m_data.models.begin() + best);
                changed();
            }
        }
        break;

    case Tool::Start:
        if (left)
        {
            pushUndo();
            m_data.playerStart = snap(world);
            changed();
        }
        break;
    }
}

void Editor::worldMove(sf::Vector2f world)
{
    if (m_dragging)
        m_dragEnd = snap(world);

    if (m_painting)
        paintTile(world);

    if (m_movingProp >= 0 && !m_drawingPropCollider && m_movingProp < static_cast<int>(m_data.props.size()))
    {
        m_data.props[m_movingProp].position = snap(world + m_moveOffset);
        changed();
    }
}

void Editor::worldRelease(sf::Vector2f world, sf::Mouse::Button button)
{
    m_painting = false;

    if (m_movingProp >= 0 && !m_drawingPropCollider)
        m_movingProp = -1;

    if (!m_dragging || button != sf::Mouse::Button::Left)
        return;

    m_dragEnd = snap(world);
    m_dragging = false;
    const sf::FloatRect r = dragRect();

    // Ctrl + glisser sur un décor : la zone devient la collision de sa définition (valable pour tous ses exemplaires)
    if (m_drawingPropCollider)
    {
        int index = m_movingProp;
        m_drawingPropCollider = false;
        m_movingProp = -1;

        if (index >= 0 && index < static_cast<int>(m_data.props.size()) && r.size.x >= 2.f && r.size.y >= 2.f)
        {
            const PropInstance& inst = m_data.props[index];
            if (PropDef* def = m_props.getMutable(inst.def))
            {
                def->collider = sf::FloatRect((r.position - inst.position) / def->scale, r.size / def->scale);
                def->hasCollider = true;
                m_props.markDirty();
                changed();
                setMessage("Collision de \"" + def->id + "\" mise à jour (tous les exemplaires)");
            }
        }
        return;
    }

    if (r.size.x < 8.f || r.size.y < 8.f)
        return;                                                 // simple clic : pas de zone

    switch (m_tool)
    {
    case Tool::Colliders:
        pushUndo();
        m_data.colliders.push_back({r});
        changed();
        break;

    case Tool::Doors:
    {
        std::vector<std::string> targets = doorTargets();
        Door d;
        d.zone = r;
        d.target = targets[std::min(m_doorTargetIndex, static_cast<int>(targets.size()) - 1)];
        pushUndo();
        m_data.doors.push_back(d);
        changed();
        break;
    }

    case Tool::Triggers:
        if (m_cinematics.empty())
        {
            setMessage("Aucune cinématique dans assets/cinematics");
            break;
        }
        {
            Trigger t;
            t.zone = r;
            t.cinematic = m_cinematics[std::min(m_cinematicIndex, static_cast<int>(m_cinematics.size()) - 1)];
            t.once = m_triggerOnce;
            pushUndo();
            m_data.triggers.push_back(t);
            changed();
        }
        break;

    default:
        break;
    }
}

// ---------------------------------------------------------------- interface

void Editor::layoutUi(std::vector<Button>& buttons, std::vector<Label>& labels)
{
    auto label = [&](float x, float y, const std::string& text, unsigned int size = 18, sf::Color color = sf::Color::White)
    {
        labels.push_back({{x, y}, text, size, color});
    };
    auto button = [&](float x, float y, float w, float h, const std::string& text, std::function<void()> action, bool active = false)
    {
        buttons.push_back({sf::FloatRect({x, y}, {w, h}), text, std::move(action), active});
    };

    label(12.f, 8.f, std::string("ÉDITEUR") + (m_dirty ? "  *" : ""), 26, GOLD);

    label(12.f, 50.f, "Niveau : " + m_levelName, 18);
    button(238.f, 44.f, 34.f, 28.f, "<", [this] { if (onSwitchLevel) onSwitchLevel(-1); });
    button(276.f, 44.f, 34.f, 28.f, ">", [this] { if (onSwitchLevel) onSwitchLevel(1); });

    button(10.f, 82.f, 300.f, 30.f, "Nouvel intérieur (modèle)", [this] { if (onNewInterior) onNewInterior(); });

    button(10.f, 118.f, 147.f, 30.f, "Sauver  Ctrl+S", [this]
    {
        bool ok = onSave && onSave();
        if (ok)
            m_dirty = false;
        setMessage(ok ? "Niveau sauvegardé" : "ÉCHEC de la sauvegarde (voir la console)");
    });
    button(163.f, 118.f, 147.f, 30.f, "Annuler  Ctrl+Z", [this] { undo(); });
    button(10.f, 154.f, 300.f, 30.f, "Quitter  F1", [this] { if (onExit) onExit(); });

    label(12.f, 196.f, "Outils (touches 1 à 8)", 17, GRAY);
    for (int i = 0; i < TOOL_COUNT; i++)
    {
        button(10.f, 220.f + i * 34.f, 300.f, 30.f, TOOL_NAMES[i], [this, i]
        {
            m_tool = static_cast<Tool>(i);
            m_dragging = m_painting = m_drawingPropCollider = false;
            m_movingProp = -1;
        }, m_tool == static_cast<Tool>(i));
    }

    float y = 506.f;

    switch (m_tool)
    {
    case Tool::Tiles:
        label(12.f, y, "Rend une case solide ou libre,", 17, GRAY);
        label(12.f, y + 22.f, "par-dessus la carte Tiled.", 17, GRAY);
        label(12.f, y + 52.f, "Les cases modifiées sont enregistrées", 17, GRAY);
        label(12.f, y + 74.f, "dans le fichier .level.json.", 17, GRAY);
        break;

    case Tool::Props:
    {
        label(12.f, y, "Décor à poser :", 18, GOLD);
        y += 26.f;

        const int perPage = 8;
        const int total = static_cast<int>(m_propIds.size());
        const int pages = std::max(1, (total + perPage - 1) / perPage);
        m_propPage = std::clamp(m_propPage, 0, pages - 1);

        if (total == 0)
            label(12.f, y, "Aucune image dans assets/props", 17, GRAY);

        for (int i = m_propPage * perPage; i < std::min(total, (m_propPage + 1) * perPage); i++)
        {
            button(10.f, y, 300.f, 26.f, m_propIds[i], [this, i] { m_propIndex = i; }, i == m_propIndex);
            y += 28.f;
        }
        y = 506.f + 26.f + perPage * 28.f + 4.f;

        button(10.f, y, 40.f, 26.f, "<", [this] { m_propPage = std::max(0, m_propPage - 1); });
        label(108.f, y + 3.f, "Page " + std::to_string(m_propPage + 1) + "/" + std::to_string(pages), 17);
        button(270.f, y, 40.f, 26.f, ">", [this, pages] { m_propPage = std::min(pages - 1, m_propPage + 1); });
        y += 34.f;

        const PropDef* constDef = (total > 0) ? m_props.get(m_propIds[std::min(m_propIndex, total - 1)]) : nullptr;
        if (constDef)
        {
            const std::string id = constDef->id;
            button(10.f, y, 300.f, 28.f, std::string("Collision : ") + (constDef->hasCollider ? "oui" : "non"), [this, id]
            {
                if (PropDef* d = m_props.getMutable(id))
                {
                    d->hasCollider = !d->hasCollider;
                    m_props.markDirty();
                    changed();
                }
            });
            y += 32.f;

            button(10.f, y, 300.f, 28.f, std::string("Premier plan : ") + (constDef->foreground ? "oui" : "non"), [this, id]
            {
                if (PropDef* d = m_props.getMutable(id))
                {
                    d->foreground = !d->foreground;
                    m_props.markDirty();
                    changed();
                }
            });
            y += 32.f;

            label(12.f, y + 4.f, "Échelle : x" + number(constDef->scale, 2), 18);
            button(210.f, y, 45.f, 28.f, "-", [this, id]
            {
                if (PropDef* d = m_props.getMutable(id))
                {
                    d->scale = std::max(0.25f, d->scale - 0.25f);
                    m_props.markDirty();
                    changed();
                }
            });
            button(265.f, y, 45.f, 28.f, "+", [this, id]
            {
                if (PropDef* d = m_props.getMutable(id))
                {
                    d->scale = std::min(4.f, d->scale + 0.25f);
                    m_props.markDirty();
                    changed();
                }
            });
            y += 36.f;
        }

        label(12.f, y, "R : recharger les images du dossier", 16, GRAY);
        label(12.f, y + 20.f, "Ctrl + glisser : dessiner la collision", 16, GRAY);
        break;
    }

    case Tool::Colliders:
        label(12.f, y, "Murs invisibles : bloquent le joueur", 17, GRAY);
        label(12.f, y + 22.f, "et les ennemis, sans rien dessiner.", 17, GRAY);
        label(12.f, y + 52.f, "Utile pour fermer un passage ou", 17, GRAY);
        label(12.f, y + 74.f, "border un décor.", 17, GRAY);
        break;

    case Tool::Spawns:
    {
        label(12.f, y, "Points d'apparition des ennemis.", 17, GRAY);
        label(12.f, y + 22.f, "Sans aucun point, les ennemis", 17, GRAY);
        label(12.f, y + 44.f, "apparaissent sur une case libre", 17, GRAY);
        label(12.f, y + 66.f, "au hasard.", 17, GRAY);
        label(12.f, y + 100.f, "Points posés : " + std::to_string(m_data.spawns.size()), 18);
        break;
    }

    case Tool::Doors:
    {
        label(12.f, y, "Destination de la porte :", 18, GOLD);
        std::vector<std::string> targets = doorTargets();
        m_doorTargetIndex = std::min(m_doorTargetIndex, static_cast<int>(targets.size()) - 1);
        button(10.f, y + 28.f, 40.f, 30.f, "<", [this] { cycleChoice(-1); });
        label(60.f, y + 33.f, targets[m_doorTargetIndex], 18);
        button(270.f, y + 28.f, 40.f, 30.f, ">", [this] { cycleChoice(1); });
        label(12.f, y + 76.f, "\"@back\" : revient au niveau", 16, GRAY);
        label(12.f, y + 96.f, "d'où le joueur vient (sortie d'une maison).", 16, GRAY);
        label(12.f, y + 126.f, "Le joueur arrive au point de départ", 16, GRAY);
        label(12.f, y + 146.f, "du niveau d'arrivée.", 16, GRAY);
        break;
    }

    case Tool::Triggers:
    {
        label(12.f, y, "Cinématique à déclencher :", 18, GOLD);
        button(10.f, y + 28.f, 40.f, 30.f, "<", [this] { cycleChoice(-1); });
        label(60.f, y + 33.f, m_cinematics.empty() ? std::string("(aucune)") : m_cinematics[std::min(m_cinematicIndex, static_cast<int>(m_cinematics.size()) - 1)], 18);
        button(270.f, y + 28.f, 40.f, 30.f, ">", [this] { cycleChoice(1); });

        button(10.f, y + 68.f, 300.f, 28.f, std::string("Une seule fois : ") + (m_triggerOnce ? "oui" : "non"), [this] { m_triggerOnce = !m_triggerOnce; });
        button(10.f, y + 102.f, 300.f, 28.f, "Tester la cinématique", [this]
        {
            if (!m_cinematics.empty() && onTestCinematic)
                onTestCinematic(m_cinematics[std::min(m_cinematicIndex, static_cast<int>(m_cinematics.size()) - 1)]);
        });
        label(12.f, y + 146.f, "Se déclenche quand le joueur entre", 16, GRAY);
        label(12.f, y + 166.f, "dans la zone.", 16, GRAY);
        break;
    }

    case Tool::Models:
    {
        label(12.f, y, "Modèle 3D à poser :", 18, GOLD);
        button(10.f, y + 28.f, 40.f, 30.f, "<", [this] { cycleChoice(-1); });
        label(60.f, y + 33.f, m_modelNames.empty() ? std::string("(aucun .obj)") : m_modelNames[std::min(m_modelIndex, static_cast<int>(m_modelNames.size()) - 1)], 18);
        button(270.f, y + 28.f, 40.f, 30.f, ">", [this] { cycleChoice(1); });

        label(12.f, y + 76.f, "Taille : " + number(m_modelRadius, 0) + " px", 18);
        button(210.f, y + 72.f, 45.f, 28.f, "-", [this] { m_modelRadius = std::max(8.f, m_modelRadius - 8.f); });
        button(265.f, y + 72.f, 45.f, 28.f, "+", [this] { m_modelRadius = std::min(300.f, m_modelRadius + 8.f); });

        label(12.f, y + 112.f, "Rotation : " + number(m_modelSpin, 0) + " °/s", 18);
        button(210.f, y + 108.f, 45.f, 28.f, "-", [this] { m_modelSpin = std::max(-360.f, m_modelSpin - 15.f); });
        button(265.f, y + 108.f, 45.f, 28.f, "+", [this] { m_modelSpin = std::min(360.f, m_modelSpin + 15.f); });

        label(12.f, y + 148.f, "Inclinaison : " + number(m_modelTilt, 0) + " °", 18);
        button(210.f, y + 144.f, 45.f, 28.f, "-", [this] { m_modelTilt = std::max(0.f, m_modelTilt - 10.f); });
        button(265.f, y + 144.f, 45.f, 28.f, "+", [this] { m_modelTilt = std::min(90.f, m_modelTilt + 10.f); });

        label(12.f, y + 184.f, "90° = vu exactement du dessus.", 16, GRAY);
        label(12.f, y + 204.f, "Les réglages valent pour les", 16, GRAY);
        label(12.f, y + 224.f, "modèles posés ensuite.", 16, GRAY);
        break;
    }

    case Tool::Start:
        label(12.f, y, "Point où le joueur apparaît quand", 17, GRAY);
        label(12.f, y + 22.f, "il arrive dans ce niveau.", 17, GRAY);
        label(12.f, y + 52.f, "(" + number(m_data.playerStart.x, 0) + ", " + number(m_data.playerStart.y, 0) + ")", 18);
        break;
    }
}

void Editor::drawUiText(sf::RenderWindow& window, const std::string& text, sf::Vector2f position, unsigned int size, sf::Color color)
{
    if (!m_font || text.empty())
        return;

    sf::Text t(*m_font, sf::String::fromUtf8(text.begin(), text.end()), size);
    t.setFillColor(color);
    t.setPosition(position);
    window.draw(t);
}

void Editor::drawWorldText(sf::RenderWindow& window, const std::string& text, sf::Vector2f position, sf::Color color)
{
    if (!m_font || text.empty())
        return;

    // texte de taille constante à l'écran, quel que soit le zoom de la vue
    sf::Text t(*m_font, sf::String::fromUtf8(text.begin(), text.end()), 16);
    t.setFillColor(color);
    t.setOutlineColor(sf::Color::Black);
    t.setOutlineThickness(2.f);
    t.setScale({1.f / m_zoom, 1.f / m_zoom});
    t.setPosition(position);
    window.draw(t);
}

void Editor::drawUi(sf::RenderWindow& window)
{
    window.setView(window.getDefaultView());
    const sf::Vector2f screen(window.getSize());

    // panneau
    sf::RectangleShape panel({PANEL_WIDTH, screen.y});
    panel.setFillColor(sf::Color(25, 25, 35, 240));
    window.draw(panel);

    std::vector<Button> buttons;
    std::vector<Label> labels;
    layoutUi(buttons, labels);

    for (const auto& l : labels)
        drawUiText(window, l.text, l.position, l.size, l.color);

    const sf::Vector2f mouse(m_mousePixel);
    for (const auto& b : buttons)
    {
        bool hover = b.rect.contains(mouse);

        sf::RectangleShape box(b.rect.size);
        box.setPosition(b.rect.position);
        box.setFillColor(b.active ? sf::Color(120, 80, 160) : hover ? sf::Color(80, 80, 110) : sf::Color(55, 55, 75));
        box.setOutlineThickness(1.f);
        box.setOutlineColor(b.active ? GOLD : sf::Color(90, 90, 120));
        window.draw(box);

        if (!m_font || b.label.empty())
            continue;

        sf::Text t(*m_font, sf::String::fromUtf8(b.label.begin(), b.label.end()), 17);
        t.setFillColor(b.active ? GOLD : sf::Color::White);
        sf::FloatRect bounds = t.getLocalBounds();

        float x = (b.rect.size.x < 70.f)
            ? b.rect.position.x + (b.rect.size.x - bounds.size.x) / 2.f - bounds.position.x       // petits boutons : centré
            : b.rect.position.x + 8.f;                                                          // sinon : aligné à gauche
        t.setPosition({x, b.rect.position.y + (b.rect.size.y - bounds.size.y) / 2.f - bounds.position.y});
        window.draw(t);
    }

    // barre d'état
    sf::RectangleShape bar({screen.x - PANEL_WIDTH, 34.f});
    bar.setPosition({PANEL_WIDTH, screen.y - 34.f});
    bar.setFillColor(sf::Color(25, 25, 35, 230));
    window.draw(bar);

    drawUiText(window, hint(), {PANEL_WIDTH + 10.f, screen.y - 28.f}, 17, sf::Color(200, 200, 200));

    int ts = m_map.getTileSize();
    std::string coords = "x " + number(m_mouseWorld.x, 0) + "  y " + number(m_mouseWorld.y, 0)
                       + "   case " + std::to_string(static_cast<int>(std::floor(m_mouseWorld.x / ts)))
                       + "," + std::to_string(static_cast<int>(std::floor(m_mouseWorld.y / ts)))
                       + "   zoom " + number(m_zoom, 2) + (m_grid ? "   grille G" : "");
    drawUiText(window, coords, {screen.x - 520.f, screen.y - 28.f}, 17, GRAY);

    if (m_messageTimer > 0.f)
        drawUiText(window, m_message, {PANEL_WIDTH + 10.f, screen.y - 66.f}, 22, GOLD);
}

void Editor::drawWorldOverlay(sf::RenderWindow& window)
{
    const float ts = static_cast<float>(m_map.getTileSize());
    const float line = 1.5f / m_zoom;                       // épaisseur constante à l'écran

    auto rect = [&](sf::FloatRect r, sf::Color fill, sf::Color outline)
    {
        sf::RectangleShape shape(r.size);
        shape.setPosition(r.position);
        shape.setFillColor(fill);
        shape.setOutlineThickness(line);
        shape.setOutlineColor(outline);
        window.draw(shape);
    };

    // contour de la carte
    rect(sf::FloatRect({0.f, 0.f}, {m_map.getWidth() * ts, m_map.getHeight() * ts}), sf::Color::Transparent, sf::Color(255, 255, 255, 140));

    // cases solides, dessinées d'un seul coup
    sf::VertexArray solids(sf::PrimitiveType::Triangles);
    const sf::Color solidColor(220, 40, 40, 90);
    for (int y = 0; y < m_map.getHeight(); y++)
    {
        for (int x = 0; x < m_map.getWidth(); x++)
        {
            if (!m_map.isSolid(x, y))
                continue;

            sf::Vector2f a(x * ts, y * ts), b((x + 1) * ts, y * ts), c((x + 1) * ts, (y + 1) * ts), d(x * ts, (y + 1) * ts);
            for (const sf::Vector2f& p : {a, b, c, a, c, d})
                solids.append(sf::Vertex{p, solidColor});
        }
    }
    window.draw(solids);

    // grille
    if (m_grid)
    {
        sf::VertexArray grid(sf::PrimitiveType::Lines);
        const sf::Color gridColor(255, 255, 255, 35);
        for (int x = 0; x <= m_map.getWidth(); x++)
        {
            grid.append(sf::Vertex{{x * ts, 0.f}, gridColor});
            grid.append(sf::Vertex{{x * ts, m_map.getHeight() * ts}, gridColor});
        }
        for (int y = 0; y <= m_map.getHeight(); y++)
        {
            grid.append(sf::Vertex{{0.f, y * ts}, gridColor});
            grid.append(sf::Vertex{{m_map.getWidth() * ts, y * ts}, gridColor});
        }
        window.draw(grid);
    }

    // décors : zone de collision (orange) et point d'ancrage
    for (const auto& inst : m_data.props)
    {
        const PropDef* def = m_props.get(inst.def);
        if (def && def->hasCollider)
            rect(m_props.worldCollider(*def, inst.position), sf::Color(255, 140, 0, 50), sf::Color(255, 140, 0, 220));

        sf::CircleShape anchor(3.f / m_zoom);
        anchor.setOrigin({3.f / m_zoom, 3.f / m_zoom});
        anchor.setPosition(inst.position);
        anchor.setFillColor(sf::Color(255, 140, 0));
        window.draw(anchor);
    }

    // murs invisibles
    for (const auto& c : m_data.colliders)
        rect(c.rect, sf::Color(60, 120, 255, 70), sf::Color(60, 120, 255, 230));

    // points d'apparition
    for (const auto& s : m_data.spawns)
    {
        sf::CircleShape dot(10.f);
        dot.setOrigin({10.f, 10.f});
        dot.setPosition(s.position);
        dot.setFillColor(sf::Color(60, 200, 80, 120));
        dot.setOutlineThickness(line);
        dot.setOutlineColor(sf::Color(60, 200, 80));
        window.draw(dot);
        drawWorldText(window, "Apparition", s.position + sf::Vector2f(12.f, -8.f), sf::Color(120, 255, 140));
    }

    // portes
    for (const auto& d : m_data.doors)
    {
        rect(d.zone, sf::Color(170, 70, 200, 80), sf::Color(200, 110, 230));
        drawWorldText(window, "Porte -> " + d.target, d.zone.position + sf::Vector2f(2.f, -18.f / m_zoom), sf::Color(230, 160, 255));
    }

    // déclencheurs de cinématique
    for (const auto& t : m_data.triggers)
    {
        rect(t.zone, sf::Color(40, 200, 220, 60), sf::Color(40, 200, 220));
        drawWorldText(window, "Cinématique : " + t.cinematic + (t.once ? "" : " (répétée)"),
                      t.zone.position + sf::Vector2f(2.f, -18.f / m_zoom), sf::Color(140, 240, 255));
    }

    // modèles 3D (le modèle lui-même est dessiné par Game : on ajoute seulement un repère)
    for (const auto& m : m_data.models)
    {
        sf::CircleShape ring(m.radius);
        ring.setOrigin({m.radius, m.radius});
        ring.setPosition(m.position);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(line);
        ring.setOutlineColor(sf::Color(255, 230, 80, 160));
        window.draw(ring);
        drawWorldText(window, "3D : " + m.model, m.position + sf::Vector2f(-m.radius, m.radius + 2.f), sf::Color(255, 240, 140));
    }

    // départ du joueur
    {
        const sf::Vector2f p = m_data.playerStart;
        const float arm = 10.f;
        sf::VertexArray cross(sf::PrimitiveType::Lines);
        cross.append(sf::Vertex{{p.x - arm, p.y}, sf::Color::White});
        cross.append(sf::Vertex{{p.x + arm, p.y}, sf::Color::White});
        cross.append(sf::Vertex{{p.x, p.y - arm}, sf::Color::White});
        cross.append(sf::Vertex{{p.x, p.y + arm}, sf::Color::White});
        window.draw(cross);
        drawWorldText(window, "Départ", p + sf::Vector2f(arm + 2.f, -8.f), sf::Color::White);
    }

    // rectangle en cours de tracé
    if (m_dragging)
        rect(dragRect(), sf::Color(255, 255, 255, 40), sf::Color::White);

    // aperçu sous la souris
    if (static_cast<float>(m_mousePixel.x) >= PANEL_WIDTH && !m_dragging)
    {
        if (m_tool == Tool::Tiles)
        {
            int tx = static_cast<int>(std::floor(m_mouseWorld.x / ts));
            int ty = static_cast<int>(std::floor(m_mouseWorld.y / ts));
            rect(sf::FloatRect({tx * ts, ty * ts}, {ts, ts}), sf::Color(255, 255, 255, 40), sf::Color::White);
        }
        else if (m_tool == Tool::Props && !m_propIds.empty() && m_movingProp < 0)
        {
            if (const PropDef* def = m_props.get(m_propIds[std::min(m_propIndex, static_cast<int>(m_propIds.size()) - 1)]))
                m_props.draw(window, *def, snap(m_mouseWorld), 130);       // décor « fantôme » avant de le poser
        }
    }
}
