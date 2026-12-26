#pragma once
#include <SFML/Audio.hpp>
#include <list>
#include <map>
#include <set>
#include <string>

// Sons et musique.
//   effets : assets/sounds/<nom>.wav (ou .ogg, .flac, .mp3), chargés à la première utilisation puis gardés en mémoire
//   musique : assets/music/<nom>.wav (ou .ogg...), lue en boucle en streaming (jamais chargée entièrement)
// Un fichier absent n'est pas une erreur : un avertissement est écrit une seule fois dans la console et le jeu continue.
class AudioManager
{
public:
    // volumes de 0 à 100 ; le volume réel d'un effet est général x effets, celui de la musique général x musique
    void setVolumes(float master, float music, float sfx);

    void play(const std::string& name, float volume = 1.f, float pitch = 1.f);     // volume relatif de 0 à 1
    void playMusic(const std::string& name);                                      // sans effet si c'est déjà la musique en cours
    void stopMusic();
    const std::string& currentMusic() const { return m_currentMusic; }

    void update();                                                                // à appeler à chaque image : libère les sons terminés

private:
    const sf::SoundBuffer* buffer(const std::string& name);
    std::string findFile(const std::string& folder, const std::string& name) const;
    void applyMusicVolume();

    float m_masterVolume = 80.f;
    float m_musicVolume = 60.f;
    float m_sfxVolume = 80.f;

    std::map<std::string, sf::SoundBuffer> m_buffers;
    std::set<std::string> m_missing;                // noms déjà signalés comme absents
    std::list<sf::Sound> m_sounds;                  // sons en cours (std::list : les adresses restent stables)

    sf::Music m_musicStream;
    std::string m_currentMusic;
};
