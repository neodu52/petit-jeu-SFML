#include "Model3D.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <sstream>
#include "FileUtil.hpp"

namespace
{
    constexpr float PI = 3.14159265358979f;
    float rad(float deg) { return deg * PI / 180.f; }
}

bool Model3D::loadFromFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
        return false;

    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return loadFromString(text);
}

bool Model3D::loadFromString(const std::string& objText)
{
    std::vector<sf::Vector3f> vertices;
    std::vector<std::array<int, 3>> faces;

    std::istringstream stream(objText);
    std::string line;

    while (std::getline(stream, line))
    {
        std::istringstream words(line);
        std::string tag;
        words >> tag;

        if (tag == "v")
        {
            sf::Vector3f v;
            if (words >> v.x >> v.y >> v.z)
                vertices.push_back(v);
        }
        else if (tag == "f")
        {
            // une face : "1 2 3", "1/1/1 2/2/2 3/3/3", "1//1 ...", indices négatifs = relatifs à la fin
            std::vector<int> indices;
            std::string token;
            while (words >> token)
            {
                int index = 0;
                try
                {
                    index = std::stoi(token.substr(0, token.find('/')));
                }
                catch (const std::exception&)
                {
                    indices.clear();
                    break;
                }

                if (index < 0)
                    index = static_cast<int>(vertices.size()) + index;
                else
                    index -= 1;                     // le format OBJ compte à partir de 1

                if (index < 0 || index >= static_cast<int>(vertices.size()))
                {
                    indices.clear();
                    break;
                }
                indices.push_back(index);
            }

            // un polygone à n côtés devient n - 2 triangles (éventail autour du premier sommet)
            for (std::size_t i = 2; i < indices.size(); i++)
                faces.push_back({indices[0], indices[i - 1], indices[i]});
        }
    }

    if (vertices.empty() || faces.empty())
        return false;

    // on centre le modèle et on le ramène à un rayon de 1
    sf::Vector3f minV = vertices[0];
    sf::Vector3f maxV = vertices[0];
    for (const auto& v : vertices)
    {
        minV = {std::min(minV.x, v.x), std::min(minV.y, v.y), std::min(minV.z, v.z)};
        maxV = {std::max(maxV.x, v.x), std::max(maxV.y, v.y), std::max(maxV.z, v.z)};
    }

    sf::Vector3f center = (minV + maxV) / 2.f;
    float maxDist = 0.f;
    for (auto& v : vertices)
    {
        v -= center;
        maxDist = std::max(maxDist, std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z));
    }

    if (maxDist <= 0.f)
        return false;                               // tous les sommets au même endroit

    for (auto& v : vertices)
        v /= maxDist;

    m_vertices = std::move(vertices);
    m_faces = std::move(faces);
    return true;
}

std::vector<Model3D::Triangle2D> Model3D::project(sf::Vector2f center, float radius, float yawDeg, float tiltDeg) const
{
    const float cy = std::cos(rad(yawDeg)),  sy = std::sin(rad(yawDeg));
    const float ct = std::cos(rad(tiltDeg)), st = std::sin(rad(tiltDeg));

    // 1. rotation autour de Y (le modèle tourne sur lui-même), 2. rotation autour de X (inclinaison de la caméra)
    // On regarde depuis +Z : une valeur de z plus grande est plus proche de la caméra.
    auto transform = [&](const sf::Vector3f& v)
    {
        float x1 =  v.x * cy + v.z * sy;
        float z1 = -v.x * sy + v.z * cy;
        float y2 =  v.y * ct - z1 * st;
        float z2 =  v.y * st + z1 * ct;
        return sf::Vector3f(x1, y2, z2);
    };

    const sf::Vector3f lightDir = sf::Vector3f(-0.4f, 0.6f, 0.7f) / std::sqrt(0.16f + 0.36f + 0.49f);

    std::vector<Triangle2D> result;
    result.reserve(m_faces.size());

    for (const auto& f : m_faces)
    {
        sf::Vector3f a = transform(m_vertices[f[0]]);
        sf::Vector3f b = transform(m_vertices[f[1]]);
        sf::Vector3f c = transform(m_vertices[f[2]]);

        // normale de la face, orientée vers la caméra (le sens des faces dans le fichier n'est pas supposé fiable)
        sf::Vector3f u = b - a;
        sf::Vector3f v = c - a;
        sf::Vector3f n(u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x);
        float len = std::sqrt(n.x * n.x + n.y * n.y + n.z * n.z);
        if (len > 1e-6f)
            n /= len;
        if (n.z < 0.f)
            n = -n;

        float diffuse = std::max(0.f, n.x * lightDir.x + n.y * lightDir.y + n.z * lightDir.z);

        Triangle2D t;
        auto toScreen = [&](const sf::Vector3f& p) { return sf::Vector2f(center.x + p.x * radius, center.y - p.y * radius); };
        t.points[0] = toScreen(a);
        t.points[1] = toScreen(b);
        t.points[2] = toScreen(c);
        t.depth = (a.z + b.z + c.z) / 3.f;
        t.light = 0.35f + 0.65f * diffuse;
        result.push_back(t);
    }

    std::sort(result.begin(), result.end(), [](const Triangle2D& l, const Triangle2D& r) { return l.depth < r.depth; });
    return result;
}

void Model3D::draw(sf::RenderTarget& target, sf::Vector2f center, float radius,
                   float yawDeg, float tiltDeg, sf::Color color) const
{
    if (empty())
        return;

    std::vector<Triangle2D> triangles = project(center, radius, yawDeg, tiltDeg);

    sf::VertexArray vertices(sf::PrimitiveType::Triangles, triangles.size() * 3);
    std::size_t i = 0;
    for (const auto& t : triangles)
    {
        sf::Color shaded(static_cast<std::uint8_t>(color.r * t.light),
                         static_cast<std::uint8_t>(color.g * t.light),
                         static_cast<std::uint8_t>(color.b * t.light),
                         color.a);
        for (int k = 0; k < 3; k++)
        {
            vertices[i].position = t.points[k];
            vertices[i].color = shaded;
            i++;
        }
    }

    target.draw(vertices);
}

// ---------------------------------------------------------------- ModelLibrary

void ModelLibrary::init(const std::string& folder)
{
    m_folder = folder;
    m_models.clear();
    m_failed.clear();
}

void ModelLibrary::rescan()
{
    m_models.clear();
    m_failed.clear();
}

const Model3D* ModelLibrary::get(const std::string& name)
{
    auto it = m_models.find(name);
    if (it != m_models.end())
        return &it->second;

    if (m_failed.count(name))
        return nullptr;

    Model3D model;
    if (!model.loadFromFile(m_folder + "/" + name + ".obj"))
    {
        std::cerr << "Modele 3D introuvable ou illisible : " << name << ".obj\n";
        m_failed.insert(name);
        return nullptr;
    }

    return &(m_models[name] = std::move(model));
}

std::vector<std::string> ModelLibrary::names() const
{
    return FileUtil::listStems(m_folder, {".obj"});
}
