#include "Game.hpp"
#include <algorithm>
#include <cmath>

Game::Game() : m_window(sf::VideoMode({1920, 1080}), "mon jeu"), m_camera(sf::Vector2f(m_window.getSize()), 2.f)
{
    m_window.setFramerateLimit(120);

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
        std::cerr << "Aucune police trouvee : le texte ne sera pas affiche (ajoute assets/fonts/font.ttf)\n";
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

// ---------------------------------------------------------------- événements

void Game::processEvents()
{
    while (const std::optional event = m_window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
            m_window.close();

        else if (event->is<sf::Event::FocusLost>())
        {
            if (m_state == State::Playing)
                m_state = State::Paused;        // pause automatique si on quitte la fenêtre
        }

        else if (const auto* key = event->getIf<sf::Event::KeyPressed>())
        {
            if (key->code == sf::Keyboard::Key::Escape)
            {
                if (m_state == State::Playing)
                    m_state = State::Paused;
                else if (m_state == State::Paused)
                    m_state = State::Playing;
                else
                    m_window.close();           // game over : quitter
            }
            else if (m_state == State::Paused && key->code == sf::Keyboard::Key::Q)
                m_window.close();
            else if (m_state == State::GameOver && key->code == sf::Keyboard::Key::Enter)
                restart();
            else if (m_state == State::Playing)
            {
                // scancode : touches 1, 2, 3 de la rangée du haut, quelle que soit la disposition (AZERTY inclus)
                if (key->scancode == sf::Keyboard::Scancode::Num1)
                    m_player.selectWeapon(0);
                else if (key->scancode == sf::Keyboard::Scancode::Num2)
                    m_player.selectWeapon(1);
                else if (key->scancode == sf::Keyboard::Scancode::Num3)
                    m_player.selectWeapon(2);
            }
        }

        else if (const auto* wheel = event->getIf<sf::Event::MouseWheelScrolled>())
        {
            if (m_state == State::Playing)
            {
                if (wheel->delta > 0.f)
                    m_player.cycleWeapon(1);
                else if (wheel->delta < 0.f)
                    m_player.cycleWeapon(-1);
            }
        }

        else if (const auto* btn = event->getIf<sf::Event::JoystickButtonPressed>())
        {
            // 4 et 5 : souvent LB et RB / 7 : Start / 0 : A (à vérifier selon la manette)
            if (btn->button == 7)
            {
                if (m_state == State::Playing)
                    m_state = State::Paused;
                else if (m_state == State::Paused)
                    m_state = State::Playing;
            }
            else if (m_state == State::GameOver && btn->button == 0)
                restart();
            else if (m_state == State::Playing)
            {
                if (btn->button == 4)
                    m_player.cycleWeapon(-1);
                else if (btn->button == 5)
                    m_player.cycleWeapon(1);
            }
        }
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
    updateWaves(dt);

    if (m_player.isDead())
        m_state = State::GameOver;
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
            e.takeDamage(w.damage, v.normalized() * w.knockback);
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
                e.takeDamage(p.getDamage(), p.getDirection() * p.getKnockback());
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

// ---------------------------------------------------------------- vagues

void Game::spawnEnemy(EnemyType type)
{
    // petit décalage aléatoire pour que les ennemis n'apparaissent pas pile au même pixel
    std::uniform_real_distribution<float> jitter(-10.f, 10.f);
    sf::Vector2f pos = m_spawnPoint + sf::Vector2f(jitter(m_rng), jitter(m_rng));
    m_ennemies.emplace_back(type, m_goblinTexture, pos);
}

void Game::startWave()
{
    m_wave++;
    m_spawnQueue.clear();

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
    }
}

void Game::restart()
{
    m_player.reset();
    m_ennemies.clear();
    m_projectiles.clear();
    m_coins.clear();
    m_spawnQueue.clear();

    m_wave = 0;
    m_phase = WavePhase::Break;
    m_phaseTimer = FIRST_BREAK;
    m_spawnTimer = 0.f;
    m_state = State::Playing;
}

// ---------------------------------------------------------------- affichage

void Game::render()
{
    m_window.clear(sf::Color::Black);

    // le monde, avec la caméra
    m_camera.apply(m_window);
    m_map.draw(m_window);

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
    for (const auto& p : m_projectiles) p.draw(m_window);
    m_player.drawAttack(m_window);
    m_player.draw(m_window);

    // l'interface, fixe à l'écran
    m_window.setView(m_window.getDefaultView());
    drawHud();

    if (m_state == State::Paused)
        drawOverlay("PAUSE", "Échap : reprendre", "Q : quitter");
    else if (m_state == State::GameOver)
        drawOverlay("GAME OVER",
                    "Vague atteinte : " + std::to_string(m_wave) + "     Or : " + std::to_string(m_player.getGold()),
                    "Entrée : rejouer     Échap : quitter");

    m_window.display();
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

    drawText("ZQSD : bouger   Espace / clic gauche : attaque   E / clic droit : arc   Maj : esquive   1 2 3 / molette : armes",
             {20.f, screen.y - 40.f}, 20, Align::Left, sf::Color(200, 200, 200));
}

void Game::drawOverlay(const std::string& title, const std::string& line1, const std::string& line2)
{
    sf::Vector2f screen(m_window.getSize());

    sf::RectangleShape shade(screen);
    shade.setFillColor(sf::Color(0, 0, 0, 170));
    m_window.draw(shade);

    drawText(title, {screen.x / 2.f, screen.y / 2.f - 100.f}, 80, Align::Center);
    drawText(line1, {screen.x / 2.f, screen.y / 2.f}, 32, Align::Center);
    drawText(line2, {screen.x / 2.f, screen.y / 2.f + 50.f}, 32, Align::Center);
}

void Game::drawText(const std::string& str, sf::Vector2f position, unsigned int size,
                    Align align, sf::Color color)
{
    if (!m_fontLoaded)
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