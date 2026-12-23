#include "Camera.hpp"

// La vue couvre une zone plus petite que la fenêtre : SFML l'étire pour remplir l'écran, ce qui donne le zoom.
Camera::Camera(sf::Vector2f size, float zoom)
    : m_view(sf::Vector2f{size.x / 2.f, size.y / 2.f}, size / zoom)
{
}

void Camera::setSize(sf::Vector2f windowSize, float zoom)
{
    m_view.setSize(windowSize / zoom);
}

void Camera::follow(sf::Vector2f target)
{
    m_view.setCenter(target);
}

void Camera::apply(sf::RenderWindow& window)
{
    window.setView(m_view);
}