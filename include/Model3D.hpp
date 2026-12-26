#pragma once
#include <SFML/Graphics.hpp>
#include <array>
#include <map>
#include <set>
#include <string>
#include <vector>

// Modèle 3D simple (fichier Wavefront .obj), dessiné par projection dans le monde 2D.
//
// Pas d'OpenGL : les triangles sont projetés par le code puis dessinés avec les primitives de SFML.
// Cela convient aux modèles légers (quelques centaines de triangles) : cristaux, sorts vus du dessus,
// objets qui tournent, effets. Pour des modèles lourds, il faudrait passer par OpenGL directement.
//
// Repère du modèle : Y vers le haut. Le modèle est recentré et ramené à un rayon de 1 au chargement,
// la taille à l'écran est donc donnée en pixels au moment de dessiner.
class Model3D
{
public:
    struct Triangle2D
    {
        sf::Vector2f points[3];     // position à l'écran
        float depth = 0.f;          // plus grand = plus près de la caméra
        float light = 1.f;          // éclairage de 0 à 1
    };

    bool loadFromFile(const std::string& path);
    bool loadFromString(const std::string& objText);        // même format qu'un fichier .obj
    bool empty() const { return m_faces.empty(); }
    std::size_t triangleCount() const { return m_faces.size(); }

    // Projection orthographique.
    //  yawDeg  : rotation du modèle sur lui-même (autour de l'axe vertical Y)
    //  tiltDeg : inclinaison de la caméra. 0 = vue de face, 90 = vue exactement du dessus
    // Les triangles sont renvoyés triés du plus loin au plus proche (algorithme du peintre).
    std::vector<Triangle2D> project(sf::Vector2f center, float radius, float yawDeg, float tiltDeg) const;

    void draw(sf::RenderTarget& target, sf::Vector2f center, float radius,
              float yawDeg, float tiltDeg, sf::Color color = sf::Color::White) const;

private:
    std::vector<sf::Vector3f> m_vertices;
    std::vector<std::array<int, 3>> m_faces;
};

// Modèles chargés à la demande depuis assets/models/<nom>.obj
class ModelLibrary
{
public:
    void init(const std::string& folder);
    const Model3D* get(const std::string& name);            // nullptr si absent ou illisible
    std::vector<std::string> names() const;                 // liste des .obj du dossier
    void rescan();

private:
    std::string m_folder = "assets/models";
    std::map<std::string, Model3D> m_models;
    std::set<std::string> m_failed;
};
