#include "Cinematic.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

namespace
{
    float lerp(float a, float b, float t) { return a + (b - a) * t; }
    float smooth(float t) { return t * t * (3.f - 2.f * t); }       // démarre et finit en douceur

    // nombre d'octets des `count` premiers caractères UTF-8 d'un texte (sans couper un caractère en deux)
    std::size_t utf8Prefix(const std::string& s, std::size_t count)
    {
        std::size_t i = 0;
        while (i < s.size() && count > 0)
        {
            unsigned char c = static_cast<unsigned char>(s[i]);
            std::size_t len = (c < 0x80) ? 1 : (c >> 5) == 0x6 ? 2 : (c >> 4) == 0xE ? 3 : (c >> 3) == 0x1E ? 4 : 1;
            i = std::min(s.size(), i + len);
            count--;
        }
        return i;
    }

    std::size_t utf8Length(const std::string& s)
    {
        std::size_t n = 0;
        for (unsigned char c : s)
            if ((c & 0xC0) != 0x80)
                n++;
        return n;
    }
}

bool Cinematic::loadFromFile(const std::string& path)
{
    std::ifstream file(path);
    if (!file.is_open())
        return false;

    std::string text((std::istreambuf_iterator<char>(file)), std::istreambuf_iterator<char>());
    return loadFromString(text);
}

bool Cinematic::loadFromString(const std::string& jsonText)
{
    json j;
    try
    {
        j = json::parse(jsonText);
    }
    catch (const json::exception&)
    {
        return false;
    }

    if (!j.is_object() || !j.contains("steps") || !j["steps"].is_array())
        return false;

    std::vector<Step> steps;
    for (const auto& e : j["steps"])
    {
        try
        {
            Step s;
            std::string type = e.at("type").get<std::string>();
            s.duration = std::max(0.f, e.value("duration", 0.f));

            if (type == "wait")
                s.type = Step::Type::Wait;
            else if (type == "fade")
            {
                s.type = Step::Type::Fade;
                s.hasFrom = e.contains("from");
                s.from = e.value("from", 0.f);
                s.to = e.value("to", 1.f);
            }
            else if (type == "camera")
            {
                s.type = Step::Type::Camera;
                s.position = {e.at("x").get<float>(), e.at("y").get<float>()};
                s.zoom = e.value("zoom", 0.f);
            }
            else if (type == "text")
            {
                s.type = Step::Type::Text;
                s.speaker = e.value("speaker", std::string());
                s.text = e.at("text").get<std::string>();
                if (!e.contains("duration"))
                    s.duration = std::max(2.f, 0.05f * static_cast<float>(utf8Length(s.text)));   // durée de lecture par défaut
            }
            else if (type == "sound")
            {
                s.type = Step::Type::Sound;
                s.name = e.at("name").get<std::string>();
            }
            else if (type == "music")
            {
                s.type = Step::Type::Music;
                s.name = e.value("name", std::string());
            }
            else if (type == "shake")
            {
                s.type = Step::Type::Shake;
                s.intensity = e.value("intensity", 5.f);
            }
            else if (type == "letterbox")
            {
                s.type = Step::Type::Letterbox;
                s.to = e.value("amount", 1.f);
            }
            else
            {
                std::cerr << "Cinematique : etape inconnue ignoree (" << type << ")\n";
                continue;
            }

            steps.push_back(s);
        }
        catch (const json::exception&)
        {
            std::cerr << "Cinematique : etape mal formee ignoree\n";
        }
    }

    if (steps.empty())
        return false;

    m_steps = std::move(steps);
    m_skippable = j.value("skippable", true);
    m_finished = true;          // jusqu'à l'appel de start()
    return true;
}

bool Cinematic::isInstant(const Step& step)
{
    return step.type == Step::Type::Sound || step.type == Step::Type::Music;
}

void Cinematic::start(sf::Vector2f cameraCenter, float cameraZoom)
{
    m_index = 0;
    m_started = false;
    m_elapsed = 0.f;
    m_finished = m_steps.empty();

    m_fade = m_fadeFrom = 0.f;
    m_bars = m_barsFrom = 0.f;

    m_hasCamera = false;
    m_camCenter = m_camFrom = cameraCenter;
    m_camZoom = m_camZoomFrom = cameraZoom;

    m_shakeIntensity = 0.f;
    m_shakeProgress = 1.f;
    m_time = 0.f;

    m_textActive = false;
    m_speaker.clear();
    m_text.clear();
    m_events.clear();
}

void Cinematic::skip()
{
    if (m_skippable)
        m_finished = true;
}

void Cinematic::beginStep(const Step& step)
{
    switch (step.type)
    {
    case Step::Type::Fade:
        m_fadeFrom = step.hasFrom ? step.from : m_fade;
        m_fade = m_fadeFrom;
        break;

    case Step::Type::Camera:
        m_camFrom = m_camCenter;
        m_camZoomFrom = m_camZoom;
        m_hasCamera = true;
        break;

    case Step::Type::Text:
        m_speaker = step.speaker;
        m_text = step.text;
        m_textActive = true;
        break;

    case Step::Type::Shake:
        m_shakeIntensity = step.intensity;
        m_shakeProgress = 0.f;
        break;

    case Step::Type::Letterbox:
        m_barsFrom = m_bars;
        break;

    case Step::Type::Sound:
        m_events.push_back({CinematicEvent::Type::Sound, step.name});
        break;

    case Step::Type::Music:
        if (step.name.empty() || step.name == "stop")
            m_events.push_back({CinematicEvent::Type::StopMusic, ""});
        else
            m_events.push_back({CinematicEvent::Type::Music, step.name});
        break;

    case Step::Type::Wait:
        break;
    }
}

void Cinematic::applyStep(const Step& step, float t)
{
    switch (step.type)
    {
    case Step::Type::Fade:
        m_fade = lerp(m_fadeFrom, step.to, t);
        break;

    case Step::Type::Camera:
    {
        float s = smooth(t);
        m_camCenter = {lerp(m_camFrom.x, step.position.x, s), lerp(m_camFrom.y, step.position.y, s)};
        if (step.zoom > 0.f)
            m_camZoom = lerp(m_camZoomFrom, step.zoom, s);
        break;
    }

    case Step::Type::Shake:
        m_shakeProgress = t;
        break;

    case Step::Type::Letterbox:
        m_bars = lerp(m_barsFrom, step.to, smooth(t));
        break;

    default:
        break;
    }
}

void Cinematic::finishStep(const Step& step)
{
    applyStep(step, 1.f);

    if (step.type == Step::Type::Text)
    {
        m_textActive = false;
        m_text.clear();
        m_speaker.clear();
    }
}

void Cinematic::update(float dt)
{
    if (m_finished)
        return;

    m_time += dt;

    // les étapes instantanées s'enchaînent dans la même image ; une étape qui dure consomme `dt` et on s'arrête là
    for (int guard = 0; guard < 10000 && !m_finished; guard++)
    {
        if (m_index >= m_steps.size())
        {
            m_finished = true;
            break;
        }

        const Step& step = m_steps[m_index];

        if (!m_started)
        {
            beginStep(step);
            m_started = true;
            m_elapsed = 0.f;
        }

        if (isInstant(step) || step.duration <= 0.f)
        {
            finishStep(step);
            m_index++;
            m_started = false;
            continue;
        }

        m_elapsed += dt;
        applyStep(step, std::min(1.f, m_elapsed / step.duration));

        if (m_elapsed >= step.duration)
        {
            finishStep(step);
            m_index++;
            m_started = false;
        }
        break;
    }
}

sf::Vector2f Cinematic::shakeOffset() const
{
    if (m_shakeProgress >= 1.f || m_shakeIntensity <= 0.f)
        return {0.f, 0.f};

    float amplitude = m_shakeIntensity * (1.f - m_shakeProgress);       // le tremblement s'éteint
    return {std::sin(m_time * 97.f) * amplitude, std::cos(m_time * 83.f) * amplitude};
}

std::string Cinematic::visibleText() const
{
    if (!m_textActive)
        return "";

    // effet machine à écrire : 45 caractères par seconde
    const Step& step = m_steps[std::min(m_index, m_steps.size() - 1)];
    std::size_t count = static_cast<std::size_t>(m_elapsed * 45.f);
    if (step.type != Step::Type::Text)
        return m_text;

    return m_text.substr(0, utf8Prefix(m_text, count));
}

std::vector<CinematicEvent> Cinematic::takeEvents()
{
    std::vector<CinematicEvent> out;
    out.swap(m_events);
    return out;
}
