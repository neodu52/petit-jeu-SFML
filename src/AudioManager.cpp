#include "AudioManager.hpp"
#include <algorithm>
#include <iostream>
#include "FileUtil.hpp"

namespace
{
    constexpr std::size_t MAX_SIMULTANEOUS_SOUNDS = 32;
    const char* const EXTENSIONS[] = {".wav", ".ogg", ".flac", ".mp3"};

    float clamp01(float v) { return std::clamp(v, 0.f, 1.f); }
}

std::string AudioManager::findFile(const std::string& folder, const std::string& name) const
{
    for (const char* ext : EXTENSIONS)
    {
        std::string path = folder + "/" + name + ext;
        if (FileUtil::exists(path))
            return path;
    }
    return "";
}

void AudioManager::setVolumes(float master, float music, float sfx)
{
    m_masterVolume = std::clamp(master, 0.f, 100.f);
    m_musicVolume  = std::clamp(music,  0.f, 100.f);
    m_sfxVolume    = std::clamp(sfx,    0.f, 100.f);
    applyMusicVolume();
}

void AudioManager::applyMusicVolume()
{
    m_musicStream.setVolume(m_masterVolume * m_musicVolume / 100.f);
}

const sf::SoundBuffer* AudioManager::buffer(const std::string& name)
{
    auto it = m_buffers.find(name);
    if (it != m_buffers.end())
        return &it->second;

    if (m_missing.count(name))
        return nullptr;

    std::string path = findFile("assets/sounds", name);
    sf::SoundBuffer buf;
    if (path.empty() || !buf.loadFromFile(path))
    {
        std::cerr << "Son introuvable : " << name << " (assets/sounds/" << name << ".wav)\n";
        m_missing.insert(name);
        return nullptr;
    }

    return &(m_buffers[name] = std::move(buf));
}

void AudioManager::play(const std::string& name, float volume, float pitch)
{
    if (m_sounds.size() >= MAX_SIMULTANEOUS_SOUNDS)
        return;                                     // trop de sons en même temps : on ignore le nouveau

    const sf::SoundBuffer* buf = buffer(name);
    if (!buf)
        return;

    m_sounds.emplace_back(*buf);
    sf::Sound& sound = m_sounds.back();
    sound.setVolume(m_masterVolume * m_sfxVolume / 100.f * clamp01(volume));
    sound.setPitch(pitch);
    sound.play();
}

void AudioManager::playMusic(const std::string& name)
{
    if (name == m_currentMusic && (m_musicStream.getStatus() == sf::SoundSource::Status::Playing
                                   || m_missing.count("music:" + name)))
        return;                                     // déjà en cours (ou absente : on ne cherche pas à chaque image)

    m_musicStream.stop();
    m_currentMusic = name;

    if (name.empty())
        return;

    std::string path = findFile("assets/music", name);
    if (path.empty() || !m_musicStream.openFromFile(path))
    {
        if (!m_missing.count("music:" + name))
        {
            std::cerr << "Musique introuvable : " << name << " (assets/music/" << name << ".wav)\n";
            m_missing.insert("music:" + name);
        }
        return;
    }

    m_musicStream.setLooping(true);
    applyMusicVolume();
    m_musicStream.play();
}

void AudioManager::stopMusic()
{
    m_musicStream.stop();
    m_currentMusic.clear();
}

void AudioManager::update()
{
    m_sounds.remove_if([](const sf::Sound& s) { return s.getStatus() == sf::SoundSource::Status::Stopped; });
}
