#pragma once
#include <SFML/Graphics.hpp>

class Camera
{
private:
    sf::View m_view;

public:
    // size : taille de la fenêtre / zoom : 1 = normal, 2 = tout apparaît deux fois plus gros
    Camera(sf::Vector2f size, float zoom = 1.f);
    void setSize(sf::Vector2f windowSize, float zoom);      // à appeler si la fenêtre ou le zoom change
    void follow(sf::Vector2f target);       // place le centre de la vue sur la cible
    void apply(sf::RenderWindow& window);   // appelle window.setView(m_view)
};