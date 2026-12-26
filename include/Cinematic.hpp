#pragma once
#include <SFML/System/Vector2.hpp>
#include <string>
#include <vector>

// Un événement à jouer par le jeu pendant la cinématique (la classe Cinematic ne gère pas le son elle-même).
struct CinematicEvent
{
    enum class Type { Sound, Music, StopMusic };
    Type type = Type::Sound;
    std::string name;
};

// Une cinématique est une suite d'étapes, lues dans un fichier JSON (assets/cinematics/<nom>.json) :
//
//   {
//     "skippable": true,
//     "steps": [
//       { "type": "fade",      "from": 1, "to": 0, "duration": 1.5 },            // fondu depuis / vers le noir
//       { "type": "camera",    "x": 320, "y": 240, "zoom": 2.5, "duration": 2 }, // déplace la caméra
//       { "type": "text",      "speaker": "Narrateur", "text": "...", "duration": 4 },
//       { "type": "wait",      "duration": 1 },
//       { "type": "sound",     "name": "horn" },                                 // instantané
//       { "type": "music",     "name": "battle" },                               // "" ou "stop" : coupe la musique
//       { "type": "shake",     "intensity": 6, "duration": 0.6 },                // tremblement de l'écran
//       { "type": "letterbox", "amount": 1, "duration": 0.5 }                    // bandes noires (0 = retire)
//     ]
//   }
//
// Les étapes se jouent l'une après l'autre. Cette classe ne dessine rien : le jeu lit son état
// (fondu, caméra, texte...) à chaque image et s'occupe de l'affichage et du son.
class Cinematic
{
public:
    bool loadFromFile(const std::string& path);
    bool loadFromString(const std::string& jsonText);       // utile pour les tests

    // `cameraCenter` et `cameraZoom` : la caméra au moment où la cinématique commence
    void start(sf::Vector2f cameraCenter, float cameraZoom);
    void update(float dt);
    void skip();                                            // sans effet si "skippable" vaut false

    bool isLoaded() const    { return !m_steps.empty(); }
    bool isFinished() const  { return m_finished; }
    bool isSkippable() const { return m_skippable; }

    // état à afficher
    float fadeAlpha() const { return m_fade; }              // 0 = rien, 1 = écran noir
    float letterbox() const { return m_bars; }              // 0 = aucune bande, 1 = bandes maximales

    bool hasCamera() const             { return m_hasCamera; }      // false tant qu'aucune étape "camera" n'a commencé
    sf::Vector2f cameraCenter() const  { return m_camCenter; }
    float cameraZoom() const           { return m_camZoom; }
    sf::Vector2f shakeOffset() const;

    bool hasText() const                { return m_textActive; }
    const std::string& speaker() const  { return m_speaker; }
    std::string visibleText() const;                        // texte "machine à écrire"
    const std::string& fullText() const { return m_text; }

    std::vector<CinematicEvent> takeEvents();               // vide la file d'événements

private:
    struct Step
    {
        enum class Type { Wait, Fade, Camera, Text, Sound, Music, Shake, Letterbox };
        Type type = Type::Wait;
        float duration = 0.f;
        bool hasFrom = false;
        float from = 0.f;
        float to = 0.f;                 // fondu : alpha visé ; bandes : quantité visée
        sf::Vector2f position{0.f, 0.f};
        float zoom = 0.f;               // 0 = ne pas changer
        std::string speaker;
        std::string text;
        std::string name;
        float intensity = 0.f;
    };

    static bool isInstant(const Step& step);
    void beginStep(const Step& step);
    void applyStep(const Step& step, float t);              // t de 0 à 1
    void finishStep(const Step& step);

    std::vector<Step> m_steps;
    bool m_skippable = true;

    std::size_t m_index = 0;
    bool m_started = false;             // l'étape courante a-t-elle commencé ?
    float m_elapsed = 0.f;              // temps passé dans l'étape courante
    bool m_finished = true;

    float m_fade = 0.f, m_fadeFrom = 0.f;
    float m_bars = 0.f, m_barsFrom = 0.f;

    bool m_hasCamera = false;
    sf::Vector2f m_camCenter{0.f, 0.f}, m_camFrom{0.f, 0.f};
    float m_camZoom = 1.f, m_camZoomFrom = 1.f;

    float m_shakeIntensity = 0.f;
    float m_shakeProgress = 1.f;        // 0..1 : 1 = fini
    float m_time = 0.f;                 // pour faire varier le tremblement

    bool m_textActive = false;
    std::string m_speaker, m_text;

    std::vector<CinematicEvent> m_events;
};
