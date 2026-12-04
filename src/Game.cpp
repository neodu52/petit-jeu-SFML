#include "Game.hpp"
#include <algorithm>

Game::Game() : m_window(sf::VideoMode({1920, 1080}), "mon jeu"), m_camera(sf::Vector2f(m_window.getSize()))
{
    m_window.setFramerateLimit(120);
    if (!m_goblinTexture.loadFromFile("assets/textures/gobelin.png"))
        std::cerr << "Texture gobelin introuvable\n";

    m_ennemies.emplace_back(m_goblinTexture, sf::Vector2f{300.f, 100.f}, 30.f, 120.f, 10.f);
    m_ennemies.emplace_back(m_goblinTexture, sf::Vector2f{100.f, 100.f}, 30.f, 120.f, 10.f);
}

void Game::run()
{
    sf::Clock clock;    // avant la boucle while
    while (m_window.isOpen())
    {
        float dt = clock.restart().asSeconds();   // au début de chaque tour
        // restart() remet le chrono à zéro et renvoie le temps écoulé depuis le dernier appel, ce qui est exactement ce qu’on veut.

        processEvents();
        update(dt);
        render();

    }
}

void Game::update(float dt)
{
    m_player.update(dt, m_map);
    m_camera.follow(m_player.getPosition());

    for (auto& e : m_ennemies)
        if (e.update(dt, m_player.getPosition(), m_map))
            m_player.takeDamage(e.getDegat());

    if (m_player.tryAttack())
        playerAttack();

    m_ennemies.erase(
        std::remove_if(m_ennemies.begin(), m_ennemies.end(),
                       [](const Ennemies& e) { return e.isDead(); }),
        m_ennemies.end());

    if (m_player.isDead())
        m_window.close();       // provisoire, un game over viendra avec les menus
}

void Game::processEvents()
{
    while(const std::optional event = m_window.pollEvent())
    {
        if (event->is<sf::Event::Closed>())
            m_window.close();

        else if (const auto* keyPresse = event->getIf<sf::Event::KeyPressed>())
        {
            if (keyPresse->code == sf::Keyboard::Key::Escape)
                m_window.close();
        }
        
    }
}

void Game::render()
{
    m_window.clear(sf::Color::Black);
    m_camera.apply(m_window);
    m_map.draw(m_window);
    for (auto& e : m_ennemies) e.draw(m_window);
    m_player.drawAttack(m_window);
    m_player.draw(m_window);

    // interface : vue par défaut, fixe à l'écran
    m_window.setView(m_window.getDefaultView());

    sf::RectangleShape back({300.f, 24.f});
    back.setPosition({20.f, 20.f});
    back.setFillColor(sf::Color(60, 60, 60));
    m_window.draw(back);

    float ratio = std::max(0.f, m_player.getHealth() / m_player.getMaxHealth());
    sf::RectangleShape front({300.f * ratio, 24.f});
    front.setPosition({20.f, 20.f});
    front.setFillColor(sf::Color::Red);
    m_window.draw(front);

    m_window.display();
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
        if (dist < 0.001f || dist > w.range)
            continue;                       // trop loin (ou pile sur le joueur)

        // à toi : calculer l'angle entre facing et v
        // float angle = std::abs(facing.angleTo(v).asDegrees());
        float angle = std::abs(facing.angleTo(v).asDegrees());
        // à toi : si angle <= w.arcDegrees / 2.f, alors e.takeDamage(w.damage);
        if (angle <= w.arcDegrees / 2.f)
        {
            sf::Vector2f dir = v.normalized();
            e.takeDamage(w.damage, dir * w.knockback);
        }
    }
}