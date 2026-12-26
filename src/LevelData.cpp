#include "LevelData.hpp"
#include <algorithm>
#include <fstream>
#include <iterator>
#include <nlohmann/json.hpp>
#include "FileUtil.hpp"

using json = nlohmann::json;

namespace
{
    json rectToJson(const sf::FloatRect& r)
    {
        return {{"x", r.position.x}, {"y", r.position.y}, {"w", r.size.x}, {"h", r.size.y}};
    }

    sf::FloatRect rectFromJson(const json& j)
    {
        return sf::FloatRect({j.value("x", 0.f), j.value("y", 0.f)}, {j.value("w", 0.f), j.value("h", 0.f)});
    }

    // lit chaque élément d'un tableau JSON ; un élément abîmé est ignoré sans empêcher de lire les autres
    template <typename Fn>
    void forEachEntry(const json& j, const char* key, Fn fn)
    {
        if (!j.contains(key) || !j[key].is_array())
            return;

        for (const auto& entry : j[key])
        {
            try
            {
                fn(entry);
            }
            catch (const json::exception&)
            {
                // entrée malformée : ignorée
            }
        }
    }
}

std::string LevelData::toJsonString() const
{
    json j;
    j["version"] = 1;
    j["playerStart"] = {playerStart.x, playerStart.y};
    j["music"] = music;

    j["tiles"] = json::array();
    for (const auto& t : tiles)
        j["tiles"].push_back({{"x", t.x}, {"y", t.y}, {"solid", t.solid}});

    j["props"] = json::array();
    for (const auto& p : props)
        j["props"].push_back({{"def", p.def}, {"x", p.position.x}, {"y", p.position.y}});

    j["colliders"] = json::array();
    for (const auto& c : colliders)
        j["colliders"].push_back(rectToJson(c.rect));

    j["spawns"] = json::array();
    for (const auto& s : spawns)
        j["spawns"].push_back({{"x", s.position.x}, {"y", s.position.y}});

    j["doors"] = json::array();
    for (const auto& d : doors)
    {
        json e = rectToJson(d.zone);
        e["target"] = d.target;
        e["ax"] = d.arrival.x;
        e["ay"] = d.arrival.y;
        j["doors"].push_back(e);
    }

    j["triggers"] = json::array();
    for (const auto& t : triggers)
    {
        json e = rectToJson(t.zone);
        e["cinematic"] = t.cinematic;
        e["once"] = t.once;
        j["triggers"].push_back(e);
    }

    j["models"] = json::array();
    for (const auto& m : models)
        j["models"].push_back({{"model", m.model}, {"x", m.position.x}, {"y", m.position.y},
                               {"radius", m.radius}, {"spin", m.spinDegPerSec}, {"tilt", m.tiltDeg},
                               {"color", {m.color.r, m.color.g, m.color.b}}});

    return j.dump(2) + "\n";
}

bool LevelData::fromJsonString(const std::string& text)
{
    json j;
    try
    {
        j = json::parse(text);
    }
    catch (const json::exception&)
    {
        return false;
    }

    if (!j.is_object())
        return false;

    LevelData fresh;        // on lit dans un objet neuf : un fichier à moitié valide ne laisse pas un mélange

    if (j.contains("playerStart") && j["playerStart"].is_array() && j["playerStart"].size() == 2)
        fresh.playerStart = {j["playerStart"][0].get<float>(), j["playerStart"][1].get<float>()};
    fresh.music = j.value("music", std::string());

    forEachEntry(j, "tiles", [&](const json& e)
    {
        fresh.setTileOverride(e.at("x").get<int>(), e.at("y").get<int>(), e.value("solid", true));
    });

    forEachEntry(j, "props", [&](const json& e)
    {
        PropInstance p;
        p.def = e.at("def").get<std::string>();
        p.position = {e.at("x").get<float>(), e.at("y").get<float>()};
        fresh.props.push_back(p);
    });

    forEachEntry(j, "colliders", [&](const json& e) { fresh.colliders.push_back({rectFromJson(e)}); });

    forEachEntry(j, "spawns", [&](const json& e)
    {
        fresh.spawns.push_back({{e.at("x").get<float>(), e.at("y").get<float>()}});
    });

    forEachEntry(j, "doors", [&](const json& e)
    {
        Door d;
        d.zone = rectFromJson(e);
        d.target = e.at("target").get<std::string>();
        d.arrival = {e.value("ax", -1.f), e.value("ay", -1.f)};
        fresh.doors.push_back(d);
    });

    forEachEntry(j, "triggers", [&](const json& e)
    {
        Trigger t;
        t.zone = rectFromJson(e);
        t.cinematic = e.at("cinematic").get<std::string>();
        t.once = e.value("once", true);
        fresh.triggers.push_back(t);
    });

    forEachEntry(j, "models", [&](const json& e)
    {
        ModelProp m;
        m.model = e.at("model").get<std::string>();
        m.position = {e.at("x").get<float>(), e.at("y").get<float>()};
        m.radius = e.value("radius", 40.f);
        m.spinDegPerSec = e.value("spin", 45.f);
        m.tiltDeg = e.value("tilt", 40.f);
        if (e.contains("color") && e["color"].is_array() && e["color"].size() == 3)
            m.color = sf::Color(e["color"][0].get<std::uint8_t>(), e["color"][1].get<std::uint8_t>(), e["color"][2].get<std::uint8_t>());
        fresh.models.push_back(m);
    });

    *this = std::move(fresh);
    return true;
}

bool LevelData::load(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
        return false;

    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return fromJsonString(text);
}

bool LevelData::save(const std::string& path) const
{
    return FileUtil::writeAtomic(path, toJsonString());
}

void LevelData::setTileOverride(int x, int y, bool solid)
{
    for (auto& t : tiles)
    {
        if (t.x == x && t.y == y)
        {
            t.solid = solid;
            return;
        }
    }
    tiles.push_back({x, y, solid});
}

void LevelData::removeTileOverride(int x, int y)
{
    tiles.erase(std::remove_if(tiles.begin(), tiles.end(),
                               [&](const TileOverride& t) { return t.x == x && t.y == y; }),
                tiles.end());
}
