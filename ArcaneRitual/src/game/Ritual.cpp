#include "Ritual.h"
#include "graphics/ShapeGenerator.h"
#include "scene/Scene.h"
#include "Collision.h"

#include <glm/common.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <stdexcept>
#include <cmath>

namespace
{
    const std::array<glm::vec3, arcane::config::RuneCount + 1> FlamePalette{{
        {1.0f, 0.35f, 0.08f}, {1.0f, 0.78f, 0.20f}, {0.15f, 0.95f, 0.75f},
        {0.20f, 0.45f, 1.0f}, {0.65f, 0.25f, 1.0f}, {0.95f, 0.88f, 1.0f}
    }};
}

/**
 * Responsabilità: collega le cinque rune ai vertici del pentacolo, al colore delle candele e all'onda
 * finale. Game comunica raccolte e pressione di E; Scene conserva le istanze; Renderer legge
 * materiali, colori e progressi.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Il colore iniziale corrisponde a zero rune; previousColor parte dallo stesso valore, così la
    // prima interpolazione non crea un salto.
    Ritual::Ritual() : flameColor_(FlamePalette[0]), previousColor_(FlamePalette[0]) {}

    // Crea una sola volta pentacolo, onda, luci dei vertici e candele. Le chiamate successive a
    // synchronize cambiano solo dati delle istanze.
    void Ritual::initializeScene(Scene& scene, GeometryId rectangle, GeometryId circle)
    {
        if (sceneInitialized_) throw std::logic_error("Ritual: scena gia inizializzata.");
        const auto flameGeometry = scene.addGeometry(ShapeGenerator::flame());
        const auto model = [](const glm::vec2& position, float width, float height)
        {
            return glm::scale(glm::translate(glm::mat4{1.0f}, glm::vec3{position, 0.0f}),
                glm::vec3{width, height, 1.0f});
        };
        const auto pentacleGeometry = scene.addGeometry(ShapeGenerator::pentacle());
        GeometryInstance pentacle{pentacleGeometry, model(position_, config::RitualRadius, config::RitualRadius),
            {0.24f, 0.08f, 0.28f, 1.0f}};
        pentacle.layer = RenderLayer::Ground;
        pentacle.material = Material::Ritual;
        pentacle_ = scene.addInstance(pentacle);
        GeometryInstance wave{rectangle, model(position_, 1600.0f, 1600.0f), {0.3f,1.0f,0.85f,1.0f}, false};
        // L'onda è un quad ampio: il fragment shader isola l'anello con maschere procedurali, senza
        // costruire nuovi cerchi a ogni frame.
        wave.material = Material::Shockwave;
        wave.layer = RenderLayer::Effects;
        wave_ = scene.addInstance(wave);
        const auto points = ShapeGenerator::pentacleVertices();
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            const auto vertex = position_ + points[i] * config::RitualRadius;
            GeometryInstance halo{circle, model(vertex, 34.0f, 34.0f), {0.8f, 0.5f, 1.0f, 0.05f}};
            halo.layer = RenderLayer::Ground;
            vertexHalos_[i] = scene.addInstance(halo);
            GeometryInstance light{circle, model(vertex, 14.0f, 14.0f), {0.25f, 0.16f, 0.30f, 1.0f}};
            light.layer = RenderLayer::Ground;
            vertexLights_[i] = scene.addInstance(light);
        }
        for (std::size_t i = 0; i < config::CandlePositions.size(); ++i)
        {
            const auto position = config::CandlePositions[i];
            GeometryInstance glow{circle, model(position, 76.0f, 34.0f), glm::vec4{flameColor_, 0.14f}};
            glow.layer = RenderLayer::Ground;
            candleGlows_.push_back(scene.addInstance(glow));
            scene.addInstance({rectangle, model(position + glm::vec2{0.0f, -11.0f}, 18.0f, 4.0f),
                {0.28f, 0.19f, 0.13f, 1.0f}});
            scene.addInstance({rectangle, model(position, 12.0f, 20.0f), {0.73f, 0.63f, 0.48f, 1.0f}});
            scene.addInstance({rectangle, model(position + glm::vec2{0.0f, 12.0f}, 2.0f, 6.0f),
                {0.10f, 0.06f, 0.08f, 1.0f}});
            GeometryInstance flame{flameGeometry,
                model(position + glm::vec2{0.0f, 14.0f}, config::FlameWidth, config::FlameHeight),
                glm::vec4{flameColor_, 1.0f}};
            flame.material = Material::Flame;
            // L'offset proporzionale all'indice evita che le cinque fiamme oscillino tutte in perfetta
            // sincronia.
            flame.animationPhase = static_cast<float>(i) * 1.7f;
            flames_.push_back(scene.addInstance(flame));
        }
        sceneInitialized_ = true;
        synchronize(scene);
    }

    // Trasferisce colori, intensità e progresso alla scena. I collider e le condizioni di vittoria
    // restano indipendenti da questo passaggio visivo.
    void Ritual::synchronize(Scene& scene) const
    {
        if (!sceneInitialized_) return;
        for (const auto id : flames_) scene.instance(id).color = glm::vec4{flameColor_, 1.0f};
        for (const auto id : candleGlows_) scene.instance(id).color = glm::vec4{flameColor_, 0.14f};
        // Il rapporto runeRaccolte/5 va da 0 a 1 e controlla l'attivazione grafica del pentacolo.
        const float progress = static_cast<float>(collectedRunes_) / static_cast<float>(config::RuneCount);
        const float pulse = fullyActivated() ? 0.92f + 0.08f * std::sin(3.0f * animationTime_) : 1.0f;
        const auto starColor = completed_ ? glm::vec3{0.90f, 0.82f, 1.0f}
            : glm::mix(glm::vec3{0.24f, 0.08f, 0.28f}, glm::vec3{0.65f, 0.38f, 0.85f}, progress);
        scene.instance(pentacle_).color = glm::vec4{starColor * pulse, 1.0f};
        scene.instance(pentacle_).effectProgress = progress;
        auto& wave = scene.instance(wave_);
        // Il tempo normalizzato dell'onda alimenta uProgress; visibilità e alpha ne chiudono l'effetto
        // a fine durata.
        wave.effectProgress = std::clamp(waveElapsed_ / config::RitualWaveDuration, 0.0f, 1.0f);
        wave.visible = completed_ && waveElapsed_ < config::RitualWaveDuration;
        wave.color.a = 0.95f * (1.0f - wave.effectProgress);
        for (std::size_t i = 0; i < vertexLights_.size(); ++i)
        {
            const auto color = completed_ ? glm::vec3{0.96f, 0.90f, 1.0f} : glm::vec3{1.0f, 0.80f, 0.35f};
            scene.instance(vertexLights_[i]).color = activeVertices_[i]
                ? glm::vec4{color * pulse, 1.0f} : glm::vec4{0.25f, 0.16f, 0.30f, 1.0f};
            scene.instance(vertexHalos_[i]).color = glm::vec4{color, activeVertices_[i] ? 0.30f * pulse : 0.04f};
            scene.instance(vertexLights_[i]).emission = activeVertices_[i] ? 1.35f : 0.0f;
        }
    }

    // at(index) controlla il limite dell'array. Una runa già registrata non aumenta il conteggio e non
    // riavvia la transizione.
    bool Ritual::collectRune(std::size_t index)
    {
        if (activeVertices_.at(index)) return false;
        activeVertices_[index] = true;
        ++collectedRunes_;
        // Conserva il colore attualmente interpolato: una nuova raccolta durante una transizione
        // riparte da ciò che il giocatore vede.
        previousColor_ = flameColor_;
        transitionTime_ = 0.0f;
        return true;
    }

    // Fa avanzare animazione, transizione cromatica e, solo dopo il completamento, tempo dell'onda.
    void Ritual::update(float deltaTime)
    {
        animationTime_ += deltaTime;
        if (completed_) waveElapsed_ = std::min(config::RitualWaveDuration, waveElapsed_ + deltaTime);
        transitionTime_ = std::min(config::RitualColorTransition, transitionTime_ + deltaTime);
        // Qui t è il rapporto tempoTransizione/durata, distinto dal parametro delle curve Hermite. min
        // sulla durata mantiene t in [0,1].
        const float t = transitionTime_ / config::RitualColorTransition;
        flameColor_ = glm::mix(previousColor_, FlamePalette[collectedRunes_], t);
    }

    std::size_t Ritual::collectedRunes() const { return collectedRunes_; }
    const std::array<bool, config::RuneCount>& Ritual::activeVertices() const { return activeVertices_; }
    const glm::vec3& Ritual::flameColor() const { return flameColor_; }
    bool Ritual::fullyActivated() const { return collectedRunes_ == config::RuneCount; }

    // Richiede cinque rune, rituale non ancora completato e posizione del mago entro il raggio di
    // interazione dal centro.
    bool Ritual::canComplete(const glm::vec2& playerPosition) const
    {
        return fullyActivated() && !completed_
            && Collision::circlesOverlap(playerPosition, 0.0f, position_, config::RitualInteractionRadius);
    }

    // Controlla tutti i vincoli prima di cambiare stato; azzerare waveElapsed avvia una sola onda al
    // primo completamento valido.
    bool Ritual::tryComplete(const glm::vec2& playerPosition)
    {
        if (!canComplete(playerPosition)) return false;
        completed_ = true;
        waveElapsed_ = 0.0f;
        return true;
    }

    bool Ritual::completed() const { return completed_; }
    const glm::vec2& Ritual::position() const { return position_; }
}
