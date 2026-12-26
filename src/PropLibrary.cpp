#include "PropLibrary.hpp"
#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>
#include "FileUtil.hpp"

using json = nlohmann::json;
namespace fs = std::filesystem;

namespace
{
    bool isImage(const fs::path& p)
    {
        std::string ext = p.extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
        return ext == ".png" || ext == ".jpg" || ext == ".jpeg" || ext == ".bmp" || ext == ".tga";
    }
}

void PropLibrary::init(const std::string& defsPath, const std::string& folder)
{
    m_defsPath = defsPath;
    m_folder = folder;
    m_defs.clear();

    std::ifstream file(defsPath);
    if (file.is_open())
    {
        try
        {
            json j = json::parse(file);
            for (auto it = j["props"].begin(); it != j["props"].end(); ++it)
            {
                try
                {
                    const json& e = it.value();
                    PropDef d;
                    d.id = it.key();
                    d.image = e.at("image").get<std::string>();
                    d.scale = e.value("scale", 1.f);
                    if (e.contains("anchor") && e["anchor"].is_array() && e["anchor"].size() == 2)
                        d.anchor = {e["anchor"][0].get<float>(), e["anchor"][1].get<float>()};
                    if (e.contains("collider"))
                    {
                        const json& c = e["collider"];
                        d.collider = sf::FloatRect({c.value("x", 0.f), c.value("y", 0.f)}, {c.value("w", 0.f), c.value("h", 0.f)});
                    }
                    d.hasCollider = e.value("hasCollider", true);
                    d.foreground = e.value("foreground", false);
                    m_defs[d.id] = d;
                }
                catch (const json::exception&)
                {
                    std::cerr << "Decor illisible ignore : " << it.key() << "\n";
                }
            }
        }
        catch (const json::exception&)
        {
            std::cerr << "props.json illisible : definitions par defaut\n";
        }
    }

    addMissingDefs();
}

void PropLibrary::rescan()
{
    m_textures.clear();         // les images modifiées sur le disque sont rechargées à la prochaine utilisation
    m_failed.clear();
    addMissingDefs();
}

PropDef PropLibrary::makeDefaultDef(const std::string& id, const std::string& image)
{
    PropDef d;
    d.id = id;
    d.image = image;

    // collision par défaut : le bas de l'image (80 % de la largeur, 30 % de la hauteur)
    sf::Vector2f size(64.f, 64.f);
    m_defs[id] = d;                             // nécessaire pour que texture(id) trouve le nom de fichier
    if (const sf::Texture* tex = texture(id))
        size = sf::Vector2f(tex->getSize());

    d.collider = sf::FloatRect({-0.4f * size.x, -0.3f * size.y}, {0.8f * size.x, 0.3f * size.y});
    return d;
}

void PropLibrary::addMissingDefs()
{
    std::error_code ec;
    if (!fs::is_directory(m_folder, ec))
        return;

    for (const auto& entry : fs::directory_iterator(m_folder, ec))
    {
        if (!entry.is_regular_file() || !isImage(entry.path()))
            continue;

        std::string id = entry.path().stem().string();
        if (m_defs.count(id))
            continue;

        m_defs[id] = makeDefaultDef(id, entry.path().filename().string());
        m_dirty = true;                         // une nouvelle définition est à enregistrer
    }
}

bool PropLibrary::save()
{
    json j;
    j["props"] = json::object();
    for (const auto& [id, d] : m_defs)
    {
        j["props"][id] = {
            {"image", d.image},
            {"scale", d.scale},
            {"anchor", {d.anchor.x, d.anchor.y}},
            {"collider", {{"x", d.collider.position.x}, {"y", d.collider.position.y},
                          {"w", d.collider.size.x}, {"h", d.collider.size.y}}},
            {"hasCollider", d.hasCollider},
            {"foreground", d.foreground}
        };
    }

    if (!FileUtil::writeAtomic(m_defsPath, j.dump(2) + "\n"))
        return false;

    m_dirty = false;
    return true;
}

const PropDef* PropLibrary::get(const std::string& id) const
{
    auto it = m_defs.find(id);
    return it == m_defs.end() ? nullptr : &it->second;
}

PropDef* PropLibrary::getMutable(const std::string& id)
{
    auto it = m_defs.find(id);
    return it == m_defs.end() ? nullptr : &it->second;
}

std::vector<std::string> PropLibrary::ids() const
{
    std::vector<std::string> result;
    for (const auto& [id, d] : m_defs)
        result.push_back(id);
    return result;
}

const sf::Texture* PropLibrary::texture(const std::string& id)
{
    auto cached = m_textures.find(id);
    if (cached != m_textures.end())
        return &cached->second;

    if (m_failed.count(id))
        return nullptr;

    auto def = m_defs.find(id);
    if (def == m_defs.end())
        return nullptr;

    sf::Texture tex;
    if (!tex.loadFromFile(m_folder + "/" + def->second.image))
    {
        std::cerr << "Image de decor introuvable : " << def->second.image << "\n";
        m_failed.insert(id);
        return nullptr;
    }

    return &(m_textures[id] = std::move(tex));
}

sf::FloatRect PropLibrary::worldBounds(const PropDef& def, sf::Vector2f position)
{
    const sf::Texture* tex = texture(def.id);
    sf::Vector2f size = tex ? sf::Vector2f(tex->getSize()) : sf::Vector2f(32.f, 32.f);
    size *= def.scale;

    sf::Vector2f topLeft(position.x - def.anchor.x * size.x, position.y - def.anchor.y * size.y);
    return sf::FloatRect(topLeft, size);
}

sf::FloatRect PropLibrary::worldCollider(const PropDef& def, sf::Vector2f position) const
{
    return sf::FloatRect(position + def.collider.position * def.scale, def.collider.size * def.scale);
}

void PropLibrary::draw(sf::RenderTarget& target, const PropDef& def, sf::Vector2f position, std::uint8_t alpha)
{
    const sf::Texture* tex = texture(def.id);
    if (!tex)
    {
        sf::RectangleShape missing({32.f, 32.f});       // image absente : carré magenta bien visible
        missing.setOrigin({16.f, 32.f});
        missing.setPosition(position);
        missing.setFillColor(sf::Color(255, 0, 255, alpha));
        target.draw(missing);
        return;
    }

    sf::Vector2f size(tex->getSize());
    sf::Sprite sprite(*tex);
    sprite.setOrigin({def.anchor.x * size.x, def.anchor.y * size.y});
    sprite.setPosition(position);
    sprite.setScale({def.scale, def.scale});
    sprite.setColor(sf::Color(255, 255, 255, alpha));
    target.draw(sprite);
}
