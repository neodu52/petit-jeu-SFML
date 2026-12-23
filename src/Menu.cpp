#include "Menu.hpp"
#include <algorithm>
#include <utility>

Menu::Menu(std::vector<std::string> items) : m_items(std::move(items))
{
}

void Menu::setItems(std::vector<std::string> items)
{
    m_items = std::move(items);
    m_selected = std::clamp(m_selected, 0, std::max(0, size() - 1));
}

const std::vector<std::string>& Menu::getItems() const
{
    return m_items;
}

int Menu::size() const
{
    return static_cast<int>(m_items.size());
}

int Menu::getSelected() const
{
    return m_selected;
}

void Menu::setSelected(int index)
{
    m_selected = std::clamp(index, 0, std::max(0, size() - 1));
}

void Menu::moveUp()
{
    if (size() > 0)
        m_selected = (m_selected + size() - 1) % size();
}

void Menu::moveDown()
{
    if (size() > 0)
        m_selected = (m_selected + 1) % size();
}
