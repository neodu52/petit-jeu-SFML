#include "Game.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace
{
    // 2.5 -> "2.5"
    std::string oneDecimal(float value)
    {
        int tenths = static_cast<int>(std::lround(value * 10.f));
        return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
    }
}

Game::Game() : m_player(m_settings), m_camera(sf::Vector2f(1920.f, 1080.f), 1.f)
{
    m_settings.load(SETTINGS_FILE);     // sinon : valeurs par défaut
    createWindow();

    if (!m_goblinTexture.loadFromFile("assets/textures/gobelin.png"))
        std::cerr << "Texture gobelin introuvable\n";

    // police pour le texte : celle du projet en priorité, sinon une police système
    const char* fontPaths[] = {
        "assets/fonts/font.ttf",
        "C:/Windows/Fonts/arial.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf"
    };
    for (const char* path : fontPaths)
    {
        if (m_font.openFromFile(path))
        {
            m_fontLoaded = true;
            break;
        }
    }
    if (!m_fontLoaded)
        std::cerr << "Aucune police trouvee : menus, texte et boutique indisponibles (ajoute assets/fonts/font.ttf)\n";

    m_mainMenu.setItems({"Jouer", "Options", "Quitter"});
    m_pauseMenu.setItems({"Reprendre", "Options", "Menu principal", "Quitter"});
    m_gameOverMenu.setItems({"Rejouer", "Menu principal", "Quitter"});

    placeMerchant();        // la première partie démarre par une pause : le marchand est déjà là

    // sans police, les menus seraient invisibles : on lance directement la partie
    m_state = m_fontLoaded ? State::MainMenu : State::Playing;
}

void Game::createWindow()
{
    if (m_settings.fullscreen)
        m_window.create(sf::VideoMode::getDesktopMode(), "mon jeu", sf::State::Fullscreen);
    else
        m_window.create(sf::VideoMode({1920, 1080}), "mon jeu", sf::Style::Titlebar | sf::Style::Close, sf::State::Windowed);

    m_window.setFramerateLimit(120);
    m_camera.setSize(sf::Vector2f(m_window.getSize()), m_settings.zoom);
}

void Game::run()
{
    sf::Clock clock;
    while (m_window.isOpen())
    {
        // on limite dt : après une pause ou un gel, pas de saut énorme (ni de traversée de mur)
        float dt = std::min(clock.restart().asSeconds(), 0.05f);

        processEvents();
        update(dt);
        render();
    }
}

// ---------------------------------------------------------------- menus

bool Game::isMenuState() const
{
    return m_state == State::MainMenu || m_state == State::Paused || m_state == State::GameOver
        || m_state == State::Options  || m_state == State::Controls;
}

// Traduit un événement clavier ou manette en action de menu.
// Les flèches et W/A/S/D (position physique) naviguent, Entrée/Espace valident, Échap revient.
Game::MenuInput Game::translateInput(const sf::Event& event)
{
    using Key  = sf::Keyboard::Key;
    using Scan = sf::Keyboard::Scancode;

    if (const auto* key = event.getIf<sf::Event::KeyPressed>())
    {
        if (key->code == Key::Up    || key->scancode == Scan::W) return MenuInput::Up;
        if (key->code == Key::Down  || key->scancode == Scan::S) return MenuInput::Down;
        if (key->code == Key::Left  || key->scancode == Scan::A) return MenuInput::Left;
        if (key->code == Key::Right || key->scancode == Scan::D) return MenuInput::Right;
        if (key->code == Key::Enter || key->code == Key::Space)  return MenuInput::Select;
        if (key->code == Key::Escape)                            return MenuInput::Back;
    }
    else if (const auto* btn = event.getIf<sf::Event::JoystickButtonPressed>())
    {
        // 0 : A, 1 : B, 4 et 5 : bumpers, 7 : Start (à vérifier selon la manette)
        if (btn->button == 0) return MenuInput::Select;
        if (btn->button == 1 || btn->button == 7) return MenuInput::Back;
        if (btn->button == 4) return MenuInput::Up;
        if (btn->button == 5) return MenuInput::Down;
    }

    return MenuInput::None;
}

void Game::openOptions(State returnTo)
{
    m_optionsReturn = returnTo;
    m_state = State::Options;
    m_optionsMenu.setSelected(0);
}

void Game::closeOptions()
{
    m_settings.save(SETTINGS_FILE);
    m_state = m_optionsReturn;
}

void Game::goToMainMenu()
{
    m_state = State::MainMenu;
    m_mainMenu.setSelected(0);
}

void Game::refreshMenus()
{
    m_optionsMenu.setItems({
        std::string("Plein écran : ") + (m_settings.fullscreen ? "Oui" : "Non"),
        "Zoom de la caméra : " + oneDecimal(m_settings.zoom),
        "Touches",
        "Retour"
    });

    std::vector<std::string> controls;
    for (int i = 0; i < Settings::ACTION_COUNT; i++)
    {
        Action action = static_cast<Action>(i);
        bool waiting = m_waitingForKey && m_controlsMenu.getSelected() == i;
        controls.push_back(Settings::actionLabel(action) + " : "
                           + (waiting ? std::string("appuie sur une touche...") : m_settings.keyName(action)));
    }
    controls.push_back("Réinitialiser les touches");
    controls.push_back("Retour");
    m_controlsMenu.setItems(controls);
}

void Game::handleMenuInput(MenuInput input)
{
    if (input == MenuInput::None)
        return;

    Menu* menu = nullptr;
    switch (m_state)
    {
    case State::MainMenu: menu = &m_mainMenu;     break;
    case State::Paused:   menu = &m_pauseMenu;    break;
    case State::GameOver: menu = &m_gameOverMenu; break;
    case State::Options:  menu = &m_optionsMenu;  break;
    case State::Controls: menu = &m_controlsMenu; break;
    default: return;
    }

    if (input == MenuInput::Up)   { menu->moveUp();   return; }
    if (input == MenuInput::Down) { menu->moveDown(); return; }

    const int sel = menu->getSelected();
    const bool select = (input == MenuInput::Select);
    const bool back   = (input == MenuInput::Back);

    switch (m_state)
    {
    case State::MainMenu:
        if (select)
        {
            if (sel == 0)      restart();
            else if (sel == 1) openOptions(State::MainMenu);
            else               m_window.close();
        }
        break;

    case State::Paused:
        if (back || (select && sel == 0))
            m_state = State::Playing;
        else if (select)
        {
            if (sel == 1)      openOptions(State::Paused);
            else if (sel == 2) goToMainMenu();
            else               m_window.close();
        }
        break;

    case State::GameOver:
        if (back)
            goToMainMenu();
        else if (select)
        {
            if (sel == 0)      restart();
            else if (sel == 1) goToMainMenu();
            else               m_window.close();
        }
        break;

    case State::Options:
        if (back || (select && sel == 3))
            closeOptions();
        else if (sel == 0)
        {
            // plein écran : Entrée, gauche ou droite basculent
            m_settings.fullscreen = !m_settings.fullscreen;
            m_recreateWindow = true;        // fait plus tard : on ne recrée pas la fenêtre en pleine lecture d'événements
        }
        else if (sel == 1)
        {
            // zoom : gauche/droite par pas de 0,5 ; Entrée fait défiler (utile à la manette)
            if (input == MenuInput::Left)
                m_settings.zoom = std::max(1.f, m_settings.zoom - 0.5f);
            else
            {
                m_settings.zoom += 0.5f;
                if (m_settings.zoom > 3.f)
                    m_settings.zoom = (input == MenuInput::Select) ? 1.f : 3.f;
            }
            m_camera.setSize(sf::Vector2f(m_window.getSize()), m_settings.zoom);
        }
        else if (sel == 2 && select)
        {
            m_state = State::Controls;
            m_controlsMenu.setSelected(0);
        }
        break;

    case State::Controls:
        if (back || (select && sel == Settings::ACTION_COUNT + 1))
            m_state = State::Options;
        else if (select)
        {
            if (sel < Settings::ACTION_COUNT)
                m_waitingForKey = true;                 // la prochaine touche pressée sera assignée
            else if (sel == Settings::ACTION_COUNT)
                m_settings.resetKeys();
        }
        break;

    default:
        break;
    }
}

// ---------------------------------------------------------------- événements

void Game::processEvents()
{
    while (const std::optional event = m_window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
        {
            m_window.close();
            continue;
        }

        if (event->is<sf::Event::FocusLost>())
        {
            if (m_state == State::Playing && m_fontLoaded)
                m_state = State::Paused;        // pause automatique si on quitte la fenêtre
            continue;
        }

        // on attend la touche à assigner : le prochain appui est pris tel quel (Échap annule)
        if (m_waitingForKey)
        {
            if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                if (key->code != sf::Keyboard::Key::Escape)
                    m_settings.rebind(static_cast<Action>(m_controlsMenu.getSelected()), key->scancode);
                m_waitingForKey = false;
            }
            continue;
        }

        if (isMenuState())
        {
            handleMenuInput(translateInput(*event));
            continue;
        }

        if (m_state == State::Shop)
        {
            if (const auto* key = event->getIf<sf::Event::KeyPressed>())
            {
                using Key  = sf::Keyboard::Key;
                using Scan = sf::Keyboard::Scancode;
                const int count = shopItemCount();

                // haut/bas ou W/S (position physique : Z/S sur AZERTY) : choisir ; gauche/droite ou A/D : changer d'onglet
                if (key->code == Key::Escape || key->scancode == m_settings.getKey(Action::Interact))
                    m_state = State::Playing;
                else if (key->code == Key::Up || key->scancode == Scan::W)
                    m_shopSelection = (m_shopSelection + count - 1) % count;
                else if (key->code == Key::Down || key->scancode == Scan::S)
                    m_shopSelection = (m_shopSelection + 1) % count;
                else if (key->code == Key::Left || key->code == Key::Right
                         || key->scancode == Scan::A || key->scancode == Scan::D)
                {
                    m_shopTab = 1 - m_shopTab;
                    m_shopSelection = 0;
                    m_shopMessage.clear();
                }
                else if (key->code == Key::Enter || key->code == Key::Space)
                {
                    if (m_shopTab == 0)
                        buyItem(m_shopSelection);
                    else
                        buyEnchant(m_shopSelection);
                }
            }
            else if (const auto* btn = event->getIf<sf::Event::JoystickButtonPressed>())
            {
                const int count = shopItemCount();

                // 0 : A (acheter) / 1 : B et 3 : Y (fermer) / 2 : X (changer d'onglet) / 4 et 5 : bumpers (choisir)
                if (btn->button == 4)
                    m_shopSelection = (m_shopSelection + count - 1) % count;
                else if (btn->button == 5)
                    m_shopSelection = (m_shopSelection + 1) % count;
                else if (btn->button == 2)
                {
                    m_shopTab = 1 - m_shopTab;
                    m_shopSelection = 0;
                    m_shopMessage.clear();
                }
                else if (btn->button == 0)
                {
                    if (m_shopTab == 0)
                        buyItem(m_shopSelection);
                    else
                        buyEnchant(m_shopSelection);
                }
                else if (btn->button == 1 || btn->button == 3)
                    m_state = State::Playing;
            }
            continue;
        }

        // m_state == Playing
        if (const auto* key = event->getIf<sf::Event::KeyPressed>())
        {
            if (key->code == sf::Keyboard::Key::Escape)
            {
                if (m_fontLoaded)
                    m_state = State::Paused;
                else
                    m_window.close();           // sans police, pas de menu pause
            }
            // scancode : touches 1, 2, 3 de la rangée du haut, quelle que soit la disposition (AZERTY inclus)
            else if (key->scancode == sf::Keyboard::Scancode::Num1)
                m_player.selectWeapon(0);
            else if (key->scancode == sf::Keyboard::Scancode::Num2)
                m_player.selectWeapon(1);
            else if (key->scancode == sf::Keyboard::Scancode::Num3)
                m_player.selectWeapon(2);
            else if (key->scancode == m_settings.getKey(Action::Interact))
                tryOpenShop();
        }
        else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>())
        {
            if (wheel->delta > 0.f)
                m_player.cycleWeapon(1);
            else if (wheel->delta < 0.f)
                m_player.cycleWeapon(-1);
        }
        else if (const auto* btn = event->getIf<sf::Event::JoystickButtonPressed>())
        {
            // 3 : Y / 4 et 5 : LB et RB / 7 : Start (à vérifier selon la manette)
            if (btn->button == 7 && m_fontLoaded)
                m_state = State::Paused;
            else if (btn->button == 4)
                m_player.cycleWeapon(-1);
            else if (btn->button == 5)
                m_player.cycleWeapon(1);
            else if (btn->button == 3)
                tryOpenShop();
        }
    }

    // changement de mode d'affichage demandé dans les options (après la lecture des événements)
    if (m_recreateWindow)
    {
        m_recreateWindow = false;
        createWindow();
    }
}

// ---------------------------------------------------------------- mise à jour

void Game::update(float dt)
{
    if (m_state != State::Playing)
        return;

    m_player.update(dt, m_map);
    m_camera.follow(m_player.getPosition());

    // attaques du joueur
    if (m_player.tryAttack())
        playerAttack();

    if (m_player.tryShoot())
    {
        const BowStats& bow = m_player.getBow();
        sf::Vector2f dir = m_player.getFacing();
        m_projectiles.emplace_back(m_player.getPosition() + dir * 20.f, dir,
                                   bow.arrowSpeed, bow.damage, bow.knockback, bow.range);
    }

    updateProjectiles(dt);

    // ennemis : un coup qui touche retire de la vie au joueur
    for (auto& e : m_ennemies)
    {
        if (e.isDead())
            continue;
        if (e.update(dt, m_player.getPosition(), m_map))
            m_player.takeDamage(e.getDegat());
    }

    // ennemis morts : ils laissent tomber de l'or, puis disparaissent
    for (const auto& e : m_ennemies)
        if (e.isDead())
            m_coins.push_back(Coin{e.getPosition(), e.getGoldValue()});

    m_ennemies.erase(
        std::remove_if(m_ennemies.begin(), m_ennemies.end(),
                       [](const Ennemies& e) { return e.isDead(); }),
        m_ennemies.end());

    updateCoins(dt);
    updateBolts(dt);
    updateWaves(dt);

    if (m_player.isDead())
    {
        if (m_fontLoaded)
            m_state = State::GameOver;
        else
            restart();                  // sans police, pas d'écran de game over : on relance
    }
}

void Game::playerAttack()
{
    const WeaponStats& w = m_player.getWeapon();
    sf::Vector2f origin = m_player.getPosition();
    sf::Vector2f facing = m_player.getFacing();

    for (auto& e : m_ennemies)
    {
        sf::Vector2f v = e.getPosition() - origin;
        float dist = v.length();
        if (dist < 0.001f)
            continue;                   // pile sur le joueur : on ne peut pas normaliser

        bool hit = false;

        if (w.shape == WeaponShape::Arc)
        {
            // dans la portée ET dans l'angle d'ouverture devant le joueur
            if (dist <= w.range)
            {
                float angle = std::abs(facing.angleTo(v).asDegrees());
                hit = angle <= w.arcDegrees / 2.f;
            }
        }
        else
        {
            // cercle centré devant le joueur
            sf::Vector2f center = origin + facing * w.offset;
            hit = (e.getPosition() - center).length() <= w.range;
        }

        if (hit)
            dealDamage(e, w.damage, v.normalized() * w.knockback);
    }
}

void Game::updateProjectiles(float dt)
{
    for (auto& p : m_projectiles)
    {
        p.update(dt, m_map);
        if (!p.isAlive())
            continue;

        for (auto& e : m_ennemies)
        {
            if (e.isDead())
                continue;

            if ((e.getPosition() - p.getPosition()).length() <= e.getRadius())
            {
                dealDamage(e, p.getDamage(), p.getDirection() * p.getKnockback());
                p.kill();               // une flèche ne touche qu'un seul ennemi
                break;
            }
        }
    }

    m_projectiles.erase(
        std::remove_if(m_projectiles.begin(), m_projectiles.end(),
                       [](const Projectile& p) { return !p.isAlive(); }),
        m_projectiles.end());
}

void Game::updateCoins(float dt)
{
    const float magnetRange  = 90.f;    // les pièces proches sont attirées vers le joueur
    const float magnetSpeed  = 320.f;
    const float pickupRange  = 20.f;

    for (std::size_t i = 0; i < m_coins.size(); )
    {
        sf::Vector2f toPlayer = m_player.getPosition() - m_coins[i].position;
        float d = toPlayer.length();

        if (d <= pickupRange)
        {
            m_player.addGold(m_coins[i].value);
            m_coins.erase(m_coins.begin() + static_cast<std::ptrdiff_t>(i));
            continue;                   // on ne passe pas à i + 1 : l'élément suivant a pris la place
        }

        if (d < magnetRange)
            m_coins[i].position += (toPlayer / d) * magnetSpeed * dt;   // d > pickupRange > 0

        ++i;
    }
}

// ---------------------------------------------------------------- dégâts et enchantements

void Game::dealDamage(Ennemies& target, float amount, sf::Vector2f knockback)
{
    using namespace Enchantment;
    auto level = [this](int id) { return m_player.getEnchantLevel(id); };

    // coup critique : dégâts doublés
    float crit = critChance(level(Crit));
    if (crit > 0.f && std::uniform_real_distribution<float>(0.f, 1.f)(m_rng) < crit)
        amount *= 2.f;

    target.takeDamage(amount, knockback);

    // feu : brûle pendant quelques secondes
    if (level(Fire) > 0)
        target.applyBurn(burnDps(level(Fire)), BURN_DURATION);

    // givre : ralentit
    if (level(Frost) > 0)
        target.applySlow(slowFactor(level(Frost)), SLOW_DURATION);

    // vampirisme : une part des dégâts revient en vie
    if (level(Vampirism) > 0)
        m_player.heal(amount * lifesteal(level(Vampirism)));

    // foudre : un éclair frappe l'ennemi vivant le plus proche (une seule fois, sans enchaîner davantage)
    if (level(Lightning) > 0)
    {
        Ennemies* nearest = nullptr;
        float best = CHAIN_RANGE;
        for (auto& other : m_ennemies)
        {
            if (&other == &target || other.isDead())
                continue;
            float d = (other.getPosition() - target.getPosition()).length();
            if (d < best)
            {
                best = d;
                nearest = &other;
            }
        }

        if (nearest)
        {
            nearest->takeDamage(amount * chainFraction(level(Lightning)), {0.f, 0.f});
            m_bolts.push_back(Bolt{target.getPosition(), nearest->getPosition(), BOLT_TIME});
        }
    }
}

void Game::updateBolts(float dt)
{
    for (auto& b : m_bolts)
        b.timer -= dt;

    m_bolts.erase(
        std::remove_if(m_bolts.begin(), m_bolts.end(), [](const Bolt& b) { return b.timer <= 0.f; }),
        m_bolts.end());
}

// ---------------------------------------------------------------- placement

sf::Vector2f Game::findFreePosition(float minDist, float maxDist, float halfSize)
{
    const float tile = static_cast<float>(m_map.getTileSize());
    const sf::Vector2f playerPos = m_player.getPosition();

    // si aucune case ne convient, on assouplit les contraintes pas à pas
    struct Attempt { float minD, maxD, half; };
    const Attempt attempts[] = {
        {minDist, maxDist, halfSize},       // 1. ce qui était demandé
        {0.f, 1e9f, halfSize},              // 2. n'importe quelle distance
        {0.f, 1e9f, 8.f}                    // 3. n'importe quelle distance, avec une hitbox minuscule
    };

    for (const Attempt& a : attempts)
    {
        std::vector<sf::Vector2f> candidates;

        for (int ty = 0; ty < m_map.getHeight(); ty++)
        {
            for (int tx = 0; tx < m_map.getWidth(); tx++)
            {
                sf::Vector2f center((tx + 0.5f) * tile, (ty + 0.5f) * tile);

                if (m_map.isSolidRect(center, {a.half, a.half}))
                    continue;               // la hitbox toucherait un mur

                float d = (center - playerPos).length();
                if (d >= a.minD && d <= a.maxD)
                    candidates.push_back(center);
            }
        }

        if (!candidates.empty())
        {
            std::uniform_int_distribution<std::size_t> pick(0, candidates.size() - 1);
            return candidates[pick(m_rng)];
        }
    }

    return playerPos;                       // carte entièrement bloquée : cas qui ne devrait pas arriver
}

// ---------------------------------------------------------------- vagues

void Game::spawnEnemy(EnemyType type)
{
    // case libre, à au moins 250 px du joueur ; 24 = demi-taille de l'orc, le plus gros ennemi
    sf::Vector2f pos = findFreePosition(250.f, 1e9f, 24.f);
    m_ennemies.emplace_back(type, m_goblinTexture, pos);
}

void Game::startWave()
{
    m_wave++;
    m_spawnQueue.clear();
    m_merchantActive = false;               // le marchand repart quand la vague commence

    int goblins = 3 + m_wave * 2;
    int spiders = (m_wave >= 2) ? std::min(m_wave - 1, 8) : 0;
    int orcs    = (m_wave % 5 == 0) ? m_wave / 5 : 0;      // un orc toutes les 5 vagues

    for (int i = 0; i < goblins; i++) m_spawnQueue.push_back(EnemyType::Goblin);
    for (int i = 0; i < spiders; i++) m_spawnQueue.push_back(EnemyType::Spider);
    for (int i = 0; i < orcs; i++)    m_spawnQueue.push_back(EnemyType::Orc);

    std::shuffle(m_spawnQueue.begin(), m_spawnQueue.end(), m_rng);

    m_phase = WavePhase::Fight;
    m_spawnTimer = 0.f;
}

void Game::updateWaves(float dt)
{
    if (m_phase == WavePhase::Break)
    {
        m_phaseTimer -= dt;
        if (m_phaseTimer <= 0.f)
            startWave();
        return;
    }

    // phase de combat : on fait apparaître les ennemis un par un
    m_spawnTimer -= dt;
    if (!m_spawnQueue.empty() && m_spawnTimer <= 0.f)
    {
        spawnEnemy(m_spawnQueue.back());
        m_spawnQueue.pop_back();
        m_spawnTimer = SPAWN_DELAY;
    }

    // vague terminée : tout est apparu et tout est mort
    if (m_spawnQueue.empty() && m_ennemies.empty())
    {
        m_phase = WavePhase::Break;
        m_phaseTimer = BREAK_TIME;
        m_player.heal(BREAK_HEAL);
        m_player.addArrows(BREAK_ARROWS);
        placeMerchant();
    }
}

void Game::restart()
{
    m_player.reset();
    m_ennemies.clear();
    m_projectiles.clear();
    m_coins.clear();
    m_bolts.clear();
    m_spawnQueue.clear();

    m_wave = 0;
    m_phase = WavePhase::Break;
    m_phaseTimer = FIRST_BREAK;
    m_spawnTimer = 0.f;
    m_shopTab = 0;
    m_shopSelection = 0;
    m_shopMessage.clear();
    m_waitingForKey = false;
    m_state = State::Playing;

    placeMerchant();
}

// ---------------------------------------------------------------- marchand

void Game::placeMerchant()
{
    // une case libre pas trop loin du joueur : ni sur lui, ni hors de portée
    m_merchantPos = findFreePosition(70.f, 220.f, 16.f);
    m_merchantActive = true;
}

bool Game::nearMerchant() const
{
    return m_merchantActive && (m_player.getPosition() - m_merchantPos).length() <= MERCHANT_RANGE;
}

void Game::tryOpenShop()
{
    if (m_phase != WavePhase::Break || !nearMerchant())
        return;

    if (!m_fontLoaded)
    {
        std::cerr << "Boutique indisponible : aucune police chargee (ajoute assets/fonts/font.ttf)\n";
        return;
    }

    m_state = State::Shop;          // le jeu est en pause tant que la boutique est ouverte
    m_shopTab = 0;
    m_shopSelection = 0;
    m_shopMessage.clear();
}

int Game::shopItemCount() const
{
    return (m_shopTab == 0) ? EQUIP_ITEM_COUNT : Enchantment::COUNT;
}

int Game::itemCost(int item) const
{
    if (item < Player::WEAPON_COUNT)
    {
        int level = m_player.getWeaponLevel(item);
        return (level >= Player::MAX_UPGRADE_LEVEL) ? -1 : 30 + 25 * level;
    }

    if (item == ITEM_BOW)
    {
        int level = m_player.getBowLevel();
        return (level >= Player::MAX_UPGRADE_LEVEL) ? -1 : 30 + 25 * level;
    }

    if (item == ITEM_POTION)
        return (m_player.getHealth() >= m_player.getMaxHealth()) ? -1 : 20;

    if (item == ITEM_MAX_HEALTH)
        return 60;

    if (item == ITEM_ARROWS)
        return (m_player.getArrows() >= m_player.getMaxArrows()) ? -1 : 15;

    if (item == ITEM_QUIVER)
        return (m_player.getMaxArrows() >= Player::MAX_ARROWS_CAP) ? -1 : 50;

    return -1;
}

std::string Game::itemLabel(int item) const
{
    const char* weaponNames[Player::WEAPON_COUNT] = {"Épée", "Lance", "Marteau"};

    if (item < Player::WEAPON_COUNT)
        return std::string(weaponNames[item]) + "  (niveau " + std::to_string(m_player.getWeaponLevel(item))
               + "/" + std::to_string(Player::MAX_UPGRADE_LEVEL) + ")";

    if (item == ITEM_BOW)
        return "Arc  (niveau " + std::to_string(m_player.getBowLevel())
               + "/" + std::to_string(Player::MAX_UPGRADE_LEVEL) + ")";

    if (item == ITEM_POTION)
        return "Potion de soin";

    if (item == ITEM_MAX_HEALTH)
        return "Vie maximale";

    if (item == ITEM_ARROWS)
        return "Flèches (+10)";

    return "Grand carquois";
}

std::string Game::itemDetail(int item) const
{
    auto fmt = [](float v) { return std::to_string(static_cast<int>(std::lround(v))); };

    if (item < Player::WEAPON_COUNT)
    {
        if (itemCost(item) < 0)
            return "Niveau maximum";
        float d = m_player.getWeaponStats(item).damage;
        return "Dégâts " + fmt(d) + " -> " + fmt(d * 1.2f) + "   Recharge -5 %";
    }

    if (item == ITEM_BOW)
    {
        if (itemCost(item) < 0)
            return "Niveau maximum";
        float d = m_player.getBow().damage;
        return "Dégâts " + fmt(d) + " -> " + fmt(d * 1.2f) + "   Recharge -5 %";
    }

    if (item == ITEM_POTION)
        return (itemCost(item) < 0) ? "Votre vie est déjà pleine" : "Rend 50 points de vie";

    if (item == ITEM_MAX_HEALTH)
        return "Vie max " + fmt(m_player.getMaxHealth()) + " -> " + fmt(m_player.getMaxHealth() + 20.f);

    if (item == ITEM_ARROWS)
        return (itemCost(item) < 0) ? "Votre carquois est plein"
               : "Vous avez " + std::to_string(m_player.getArrows()) + " / " + std::to_string(m_player.getMaxArrows()) + " flèches";

    // grand carquois
    if (itemCost(item) < 0)
        return "Capacité maximale (" + std::to_string(Player::MAX_ARROWS_CAP) + " flèches)";
    return "Capacité " + std::to_string(m_player.getMaxArrows()) + " -> "
           + std::to_string(std::min(m_player.getMaxArrows() + 10, Player::MAX_ARROWS_CAP)) + " flèches";
}

void Game::buyItem(int item)
{
    int cost = itemCost(item);
    if (cost < 0)
    {
        m_shopMessage = "Indisponible";
        return;
    }

    if (!m_player.spendGold(cost))
    {
        m_shopMessage = "Pas assez d'or";
        return;
    }

    if (item < Player::WEAPON_COUNT)
        m_player.upgradeWeapon(item);
    else if (item == ITEM_BOW)
        m_player.upgradeBow();
    else if (item == ITEM_POTION)
        m_player.heal(50.f);
    else if (item == ITEM_MAX_HEALTH)
        m_player.increaseMaxHealth(20.f);
    else if (item == ITEM_ARROWS)
        m_player.addArrows(10);
    else if (item == ITEM_QUIVER)
        m_player.increaseMaxArrows(10);

    m_shopMessage = "Achat effectué";
}

int Game::enchantCost(int id) const
{
    int level = m_player.getEnchantLevel(id);
    return (level >= Enchantment::MAX_LEVEL) ? -1 : Enchantment::cost(level);
}

std::string Game::enchantLabel(int id) const
{
    return std::string(Enchantment::name(id)) + "  (niveau " + std::to_string(m_player.getEnchantLevel(id))
           + "/" + std::to_string(Enchantment::MAX_LEVEL) + ")";
}

std::string Game::enchantDetail(int id) const
{
    int level = m_player.getEnchantLevel(id);

    if (level >= Enchantment::MAX_LEVEL)
        return "Niveau maximum : " + Enchantment::describe(id, level);

    if (level == 0)
        return Enchantment::describe(id, 1);

    return Enchantment::describe(id, level) + "  ->  " + Enchantment::describe(id, level + 1);
}

void Game::buyEnchant(int id)
{
    int cost = enchantCost(id);
    if (cost < 0)
    {
        m_shopMessage = "Niveau maximum";
        return;
    }

    if (!m_player.spendGold(cost))
    {
        m_shopMessage = "Pas assez d'or";
        return;
    }

    m_player.upgradeEnchant(id);
    m_shopMessage = "Enchantement acheté";
}

// ---------------------------------------------------------------- affichage

void Game::render()
{
    refreshMenus();
    m_window.clear(sf::Color::Black);

    sf::Vector2f screen(m_window.getSize());
    const float cx = screen.x / 2.f;
    const float cy = screen.y / 2.f;

    // derrière le menu principal (et ses options), on montre juste la carte
    bool mapBackground = (m_state == State::MainMenu)
                      || ((m_state == State::Options || m_state == State::Controls) && m_optionsReturn == State::MainMenu);

    if (mapBackground)
    {
        float tile = static_cast<float>(m_map.getTileSize());
        m_camera.follow({m_map.getWidth() * tile / 2.f, m_map.getHeight() * tile / 2.f});
        m_camera.apply(m_window);
        m_map.draw(m_window);
        m_window.setView(m_window.getDefaultView());
    }
    else
    {
        drawWorld();
        m_window.setView(m_window.getDefaultView());     // l'interface reste fixe à l'écran
        drawHud();
    }

    switch (m_state)
    {
    case State::MainMenu:
        drawShade();
        drawText("MON JEU", {cx, cy - 280.f}, 120, Align::Center);
        drawText("Défends ton village", {cx, cy - 170.f}, 32, Align::Center, sf::Color(200, 200, 200));
        drawMenu(m_mainMenu, cy - 40.f, 44, 70.f);
        drawText("Haut / Bas : choisir     Entrée : valider", {cx, screen.y - 50.f}, 22, Align::Center, sf::Color(200, 200, 200));
        break;

    case State::Paused:
        drawShade();
        drawTitle("PAUSE");
        drawMenu(m_pauseMenu, cy - 30.f, 40, 64.f);
        break;

    case State::Shop:
        drawShop();
        break;

    case State::Options:
        drawShade();
        drawTitle("OPTIONS");
        drawMenu(m_optionsMenu, cy - 60.f, 40, 70.f);
        drawText("Haut / Bas : choisir     Gauche / Droite : modifier     Entrée : valider     Échap : retour",
                 {cx, screen.y - 50.f}, 22, Align::Center, sf::Color(200, 200, 200));
        break;

    case State::Controls:
        drawShade();
        drawTitle("TOUCHES");
        drawMenu(m_controlsMenu, cy - 300.f, 32, 54.f);
        drawText("Entrée : changer la touche     Échap pendant la saisie : annuler     Un conflit échange les deux touches",
                 {cx, screen.y - 50.f}, 22, Align::Center, sf::Color(200, 200, 200));
        break;

    case State::GameOver:
        drawShade();
        drawTitle("GAME OVER",
                  "Vague atteinte : " + std::to_string(m_wave) + "     Or : " + std::to_string(m_player.getGold()));
        drawMenu(m_gameOverMenu, cy + 40.f, 40, 64.f);
        break;

    case State::Playing:
        break;
    }

    m_window.display();
}

void Game::drawWorld()
{
    m_camera.apply(m_window);
    m_map.draw(m_window);

    if (m_merchantActive)
    {
        // zone d'interaction, puis le marchand (silhouette provisoire en attendant un sprite)
        sf::CircleShape ring(MERCHANT_RANGE);
        ring.setOrigin({MERCHANT_RANGE, MERCHANT_RANGE});
        ring.setPosition(m_merchantPos);
        ring.setFillColor(sf::Color::Transparent);
        ring.setOutlineThickness(2.f);
        ring.setOutlineColor(sf::Color(255, 255, 255, 50));
        m_window.draw(ring);

        sf::RectangleShape body({22.f, 30.f});
        body.setOrigin({11.f, 15.f});
        body.setPosition(m_merchantPos);
        body.setFillColor(sf::Color(150, 60, 170));
        m_window.draw(body);

        sf::CircleShape head(8.f);
        head.setOrigin({8.f, 8.f});
        head.setPosition(m_merchantPos + sf::Vector2f(0.f, -22.f));
        head.setFillColor(sf::Color(230, 190, 150));
        m_window.draw(head);
    }

    sf::CircleShape coinShape(6.f);
    coinShape.setOrigin({6.f, 6.f});
    coinShape.setFillColor(sf::Color(255, 215, 0));
    coinShape.setOutlineThickness(1.5f);
    coinShape.setOutlineColor(sf::Color(160, 110, 0));
    for (const auto& c : m_coins)
    {
        coinShape.setPosition(c.position);
        m_window.draw(coinShape);
    }

    for (auto& e : m_ennemies) e.draw(m_window);

    // éclairs de l'enchantement Foudre
    for (const auto& b : m_bolts)
    {
        sf::Vector2f d = b.to - b.from;
        float len = d.length();
        if (len < 0.001f)
            continue;

        sf::RectangleShape line({len, 3.f});
        line.setOrigin({0.f, 1.5f});
        line.setPosition(b.from);
        line.setRotation(d.angle());
        line.setFillColor(sf::Color(255, 240, 120, static_cast<std::uint8_t>(255.f * b.timer / Enchantment::BOLT_TIME)));
        m_window.draw(line);
    }

    for (const auto& p : m_projectiles) p.draw(m_window);
    m_player.drawAttack(m_window);
    m_player.draw(m_window);
}

void Game::drawHud()
{
    sf::Vector2f screen(m_window.getSize());

    // barre de vie
    sf::RectangleShape back({300.f, 24.f});
    back.setPosition({20.f, 20.f});
    back.setFillColor(sf::Color(60, 60, 60));
    m_window.draw(back);

    float ratio = std::max(0.f, m_player.getHealth() / m_player.getMaxHealth());
    sf::RectangleShape front({300.f * ratio, 24.f});
    front.setPosition({20.f, 20.f});
    front.setFillColor(sf::Color::Red);
    m_window.draw(front);

    // indicateur d'arme : un carré par arme, celui de l'arme équipée a un contour blanc
    // (épée grise, lance bleue, marteau orange)
    const sf::Color weaponColors[Player::WEAPON_COUNT] = {
        sf::Color(170, 170, 170),
        sf::Color(90, 160, 230),
        sf::Color(230, 140, 40)
    };

    for (int i = 0; i < Player::WEAPON_COUNT; i++)
    {
        sf::RectangleShape icon({36.f, 36.f});
        icon.setPosition({20.f + i * 46.f, 56.f});

        if (i == m_player.getWeaponIndex())
        {
            icon.setFillColor(weaponColors[i]);
            icon.setOutlineThickness(3.f);
            icon.setOutlineColor(sf::Color::White);
        }
        else
        {
            // arme non équipée : teinte assombrie
            icon.setFillColor(sf::Color(weaponColors[i].r / 3, weaponColors[i].g / 3, weaponColors[i].b / 3));
        }
        m_window.draw(icon);
    }

    // textes (affichés seulement si une police a été trouvée)
    drawText("Or : " + std::to_string(m_player.getGold()), {20.f, 104.f}, 28, Align::Left, sf::Color(255, 215, 0));

    // flèches restantes (en rouge quand le carquois est vide)
    sf::Color arrowColor = (m_player.getArrows() == 0) ? sf::Color(230, 70, 70) : sf::Color::White;
    drawText("Flèches : " + std::to_string(m_player.getArrows()) + " / " + std::to_string(m_player.getMaxArrows()),
             {20.f, 142.f}, 26, Align::Left, arrowColor);

    // enchantements actifs
    std::string enchants;
    for (int id = 0; id < Enchantment::COUNT; id++)
        if (m_player.getEnchantLevel(id) > 0)
            enchants += std::string(Enchantment::name(id)) + " " + std::to_string(m_player.getEnchantLevel(id)) + "    ";
    drawText(enchants, {20.f, 178.f}, 20, Align::Left, sf::Color(200, 170, 255));

    std::string waveText;
    if (m_phase == WavePhase::Fight)
    {
        std::size_t remaining = m_ennemies.size() + m_spawnQueue.size();
        waveText = "Vague " + std::to_string(m_wave) + "  -  " + std::to_string(remaining) + " ennemis";
    }
    else
    {
        int seconds = static_cast<int>(std::ceil(std::max(0.f, m_phaseTimer)));
        waveText = "Vague " + std::to_string(m_wave + 1) + " dans " + std::to_string(seconds) + " s";
    }
    drawText(waveText, {screen.x - 20.f, 20.f}, 32, Align::Right);

    // invitation à parler au marchand
    if (m_state == State::Playing && m_phase == WavePhase::Break && nearMerchant())
        drawText(m_settings.keyName(Action::Interact) + " : parler au marchand",
                 {screen.x / 2.f, screen.y - 140.f}, 32, Align::Center, sf::Color(255, 215, 0));

    // rappel des commandes, construit avec les touches actuelles
    std::string moveKeys = m_settings.keyName(Action::MoveUp) + " / " + m_settings.keyName(Action::MoveLeft) + " / "
                         + m_settings.keyName(Action::MoveDown) + " / " + m_settings.keyName(Action::MoveRight);
    drawText(moveKeys + " : bouger   " + m_settings.keyName(Action::Attack) + " / clic gauche : attaque   "
             + m_settings.keyName(Action::Bow) + " / clic droit : arc   " + m_settings.keyName(Action::Dodge) + " : esquive   "
             + "1 2 3 / molette : armes   " + m_settings.keyName(Action::Interact) + " : marchand",
             {20.f, screen.y - 40.f}, 20, Align::Left, sf::Color(200, 200, 200));
}

void Game::drawShop()
{
    sf::Vector2f screen(m_window.getSize());
    float cx = screen.x / 2.f;
    float cy = screen.y / 2.f;

    drawShade();

    // panneau
    sf::RectangleShape panel({900.f, 740.f});
    panel.setOrigin({450.f, 370.f});
    panel.setPosition({cx, cy});
    panel.setFillColor(sf::Color(30, 25, 40, 245));
    panel.setOutlineThickness(3.f);
    panel.setOutlineColor(sf::Color(150, 60, 170));
    m_window.draw(panel);

    drawText("MARCHAND", {cx, cy - 335.f}, 44, Align::Center);
    drawText("Or : " + std::to_string(m_player.getGold()), {cx + 420.f, cy - 325.f}, 28, Align::Right, sf::Color(255, 215, 0));

    // onglets
    const char* tabNames[2] = {"Équipement", "Enchantements"};
    for (int t = 0; t < 2; t++)
    {
        float x = cx + (t == 0 ? -170.f : 170.f);
        bool active = (t == m_shopTab);

        drawText(tabNames[t], {x, cy - 275.f}, 30, Align::Center, active ? sf::Color(255, 215, 0) : sf::Color(140, 140, 140));

        if (active)
        {
            sf::RectangleShape underline({260.f, 3.f});
            underline.setOrigin({130.f, 1.5f});
            underline.setPosition({x, cy - 232.f});
            underline.setFillColor(sf::Color(255, 215, 0));
            m_window.draw(underline);
        }
    }

    drawText(m_shopTab == 0 ? "Améliorez vos armes, soignez-vous, faites le plein de flèches"
                            : "Les enchantements s'appliquent à toutes vos armes, y compris l'arc",
             {cx, cy - 215.f}, 19, Align::Center, sf::Color(170, 170, 170));

    // les articles de l'onglet ouvert
    const float rowHeight = 62.f;
    const float top = cy - 185.f;

    for (int i = 0; i < shopItemCount(); i++)
    {
        float y = top + i * rowHeight;

        if (i == m_shopSelection)
        {
            sf::RectangleShape highlight({860.f, rowHeight - 6.f});
            highlight.setPosition({cx - 430.f, y});
            highlight.setFillColor(sf::Color(255, 255, 255, 40));
            m_window.draw(highlight);
        }

        int cost         = (m_shopTab == 0) ? itemCost(i)    : enchantCost(i);
        std::string name = (m_shopTab == 0) ? itemLabel(i)   : enchantLabel(i);
        std::string info = (m_shopTab == 0) ? itemDetail(i)  : enchantDetail(i);
        bool affordable  = (cost >= 0 && m_player.getGold() >= cost);

        drawText(name, {cx - 410.f, y + 2.f}, 26, Align::Left);
        drawText(info, {cx - 410.f, y + 32.f}, 19, Align::Left, sf::Color(180, 180, 180));

        std::string price = (cost < 0) ? "--" : std::to_string(cost) + " or";
        sf::Color priceColor = (cost < 0) ? sf::Color(120, 120, 120)
                             : affordable ? sf::Color(255, 215, 0)
                                          : sf::Color(220, 80, 80);     // trop cher : rouge
        drawText(price, {cx + 410.f, y + 10.f}, 26, Align::Right, priceColor);
    }

    drawText(m_shopMessage, {cx, cy + 318.f}, 24, Align::Center, sf::Color(150, 220, 150));
    drawText("Haut / Bas : choisir     Gauche / Droite : onglet     Entrée : acheter     "
             + m_settings.keyName(Action::Interact) + " / Échap : fermer",
             {cx, cy + 348.f}, 19, Align::Center, sf::Color(200, 200, 200));
}

void Game::drawShade()
{
    sf::RectangleShape shade(sf::Vector2f(m_window.getSize()));
    shade.setFillColor(sf::Color(0, 0, 0, 170));
    m_window.draw(shade);
}

void Game::drawTitle(const std::string& title, const std::string& subtitle)
{
    sf::Vector2f screen(m_window.getSize());
    drawText(title, {screen.x / 2.f, screen.y / 2.f - 190.f}, 80, Align::Center);
    drawText(subtitle, {screen.x / 2.f, screen.y / 2.f - 100.f}, 32, Align::Center);
}

void Game::drawMenu(const Menu& menu, float topY, unsigned int size, float spacing)
{
    float cx = m_window.getSize().x / 2.f;
    const auto& items = menu.getItems();

    for (int i = 0; i < menu.size(); i++)
    {
        bool selected = (i == menu.getSelected());
        std::string text = selected ? "> " + items[i] + " <" : items[i];
        sf::Color color = selected ? sf::Color(255, 215, 0) : sf::Color::White;
        drawText(text, {cx, topY + i * spacing}, size, Align::Center, color);
    }
}

void Game::drawText(const std::string& str, sf::Vector2f position, unsigned int size,
                    Align align, sf::Color color)
{
    if (!m_fontLoaded || str.empty())
        return;

    // fromUtf8 : pour que les accents (é, ê...) s'affichent correctement
    sf::Text text(m_font, sf::String::fromUtf8(str.begin(), str.end()), size);
    text.setFillColor(color);
    text.setOutlineColor(sf::Color::Black);
    text.setOutlineThickness(2.f);

    // l'origine dépend de l'alignement demandé
    sf::FloatRect b = text.getLocalBounds();
    float originX = b.position.x;
    if (align == Align::Center)
        originX += b.size.x / 2.f;
    else if (align == Align::Right)
        originX += b.size.x;

    text.setOrigin({originX, b.position.y});
    text.setPosition(position);
    m_window.draw(text);
}