#pragma once
#include <string>
#include <vector>

// Une liste d'entrées avec une sélection (retour au début / à la fin quand on dépasse).
// Le Menu ne gère ni l'affichage ni les entrées : c'est Game qui s'en charge.
class Menu
{
public:
    Menu() = default;
    explicit Menu(std::vector<std::string> items);

    void setItems(std::vector<std::string> items);      // remplace les textes, en gardant la sélection
    const std::vector<std::string>& getItems() const;

    int size() const;
    int getSelected() const;
    void setSelected(int index);
    void moveUp();
    void moveDown();

private:
    std::vector<std::string> m_items;
    int m_selected = 0;
};
