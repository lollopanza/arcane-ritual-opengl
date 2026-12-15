#include "Spirit.h"
#include "core/GameConfig.h"
#include "scene/Scene.h"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/geometric.hpp>
#include <algorithm>
#include <cmath>

/**
 * Responsabilità: aggiorna un fantasma, la sua orbita, il ritorno dopo un colpo e la dissolvenza.
 * Game sceglie SpiritMotion e rileva i contatti; Scene conserva corpo e occhi; Renderer applica il
 * materiale Spirit.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Crea un corpo con materiale Spirit e due occhi con la geometria circolare condivisa; update(0)
    // imposta la posizione iniziale senza avanzare il tempo.
    Spirit::Spirit(Scene& scene, GeometryId silhouette, GeometryId circle, const SpiritMotion& motion)
        : motion_(motion),
          body_(scene.addInstance({silhouette, glm::mat4{1.0f}, {0.63f, 0.78f, 0.96f, 0.85f}})),
          leftEye_(scene.addInstance({circle, glm::mat4{1.0f}, {0.055f, 0.025f, 0.12f, 1.0f}})),
          rightEye_(scene.addInstance({circle, glm::mat4{1.0f}, {0.055f, 0.025f, 0.12f, 1.0f}}))
    {
        scene.instance(body_).material = Material::Spirit;
        scene.instance(body_).animationPhase = motion.phase;
        update(0.0f, glm::vec2{0.0f}, scene);
        previousPosition_ = position_;
    }

    // Salva la posizione precedente e aggiorna l'ellisse anche mentre il fantasma è inattivo. La
    // dissolvenza conserva invece la matrice dell'impatto.
    void Spirit::update(float deltaTime, const glm::vec2& playerPosition, Scene& scene)
    {
        previousPosition_ = position_;
        orbitTime_ += deltaTime;
        // theta=fase+omega*t: fase distingue il punto iniziale, omega controlla il verso e la velocità
        // angolare in radianti/secondo.
        const float angle = motion_.phase + motion_.angularSpeed * orbitTime_;
        // La moltiplicazione fra vec2 è componente per componente: ax*cos(theta) su X e ay*sin(theta)
        // su Y descrivono un'ellisse.
        position_ = motion_.center + motion_.amplitude * glm::vec2{std::cos(angle), std::sin(angle)};
        if (!active_)
        {
            updateVisual(deltaTime, scene);
            respawnRemaining_ = std::max(0.0f, respawnRemaining_ - deltaTime);
            // Devono essere soddisfatte entrambe le condizioni di ritorno: timer concluso e distanza
            // dal mago almeno SpiritSafeDistance.
            if (respawnRemaining_ > 0.000001f
                || glm::distance(position_, playerPosition) < config::SpiritSafeDistance) return;
            active_ = true;
            // Il fantasma è nuovamente attivo, ma canDamage resterà falso durante la grazia iniziale.
            damageGraceRemaining_ = config::SpiritDamageGrace;
            // No swept segment through the positions occupied while hidden.
            previousPosition_ = position_;
        }
        else
        {
            damageGraceRemaining_ = std::max(0.0f, damageGraceRemaining_ - deltaTime);
        }
        synchronize(scene);
    }

    // Disabilita immediatamente la logica di contatto e avvia due timer indipendenti: ritorno del
    // fantasma e dissolvenza della sagoma.
    void Spirit::deactivate(Scene& scene)
    {
        if (!active_) return;
        active_ = false;
        respawnRemaining_ = config::SpiritRespawnDelay;
        damageGraceRemaining_ = 0.0f;
        dissolveRemaining_ = config::SpiritDissolveDuration;
        scene.instance(body_).effectProgress = 0.0f;
        scene.instance(leftEye_).visible = false;
        scene.instance(rightEye_).visible = false;
    }

    // Negli stati finali Game chiama solo questo metodo: la dissolvenza termina senza far ripartire
    // l'orbita o il respawn.
    void Spirit::updateVisual(float deltaTime, Scene& scene)
    {
        if (active_) return;
        dissolveRemaining_ = std::max(0.0f, dissolveRemaining_ - deltaTime);
        auto& body = scene.instance(body_);
        // Keep the model frozen at impact while logical motion continues unseen.
        // Il progresso va da 0 a 1 mentre il tempo residuo scende a zero. La matrice non viene
        // aggiornata, quindi la sagoma si dissolve ferma.
        body.effectProgress = 1.0f - dissolveRemaining_ / config::SpiritDissolveDuration;
        body.visible = dissolveRemaining_ > 0.0f;
    }

    // Applica T*R*S al corpo; gli occhi ereditano la stessa matrice e aggiungono traslazione e scala
    // locali.
    void Spirit::synchronize(Scene& scene)
    {
        const float phase = motion_.phase + orbitTime_ * 2.2f;
        const float size = config::SpiritSize * (1.0f + 0.03f * std::sin(phase));
        model_ = glm::translate(glm::mat4{1.0f}, glm::vec3{position_, 0.0f});
        model_ = glm::rotate(model_, 0.05f * std::sin(phase), glm::vec3{0.0f, 0.0f, 1.0f});
        model_ = glm::scale(model_, glm::vec3{size, size, 1.0f});
        auto& body = scene.instance(body_);
        body.model = model_;
        body.visible = true;
        body.effectProgress = 0.0f;
        const auto eye = [this, &scene](InstanceId id, float x)
        {
            auto& instance = scene.instance(id);
            const auto translated = glm::translate(model_, glm::vec3{x, 0.18f, 0.0f});
            instance.model = glm::scale(translated, glm::vec3{0.10f, 0.16f, 1.0f});
            instance.visible = true;
        };
        eye(leftEye_, -0.15f);
        eye(rightEye_, 0.15f);
    }

    bool Spirit::active() const { return active_; }
    // Contatto pericoloso solo quando attivo e fuori dalla grazia: essere visibile durante una
    // dissolvenza non basta a infliggere danno.
    bool Spirit::canDamage() const { return active_ && damageGraceRemaining_ <= 0.0f; }
    float Spirit::respawnRemaining() const { return respawnRemaining_; }
    float Spirit::radius() const { return config::SpiritCollisionRadius; }
    const glm::vec2& Spirit::position() const { return position_; }
    const glm::vec2& Spirit::previousPosition() const { return previousPosition_; }
    const glm::mat4& Spirit::model() const { return model_; }
}
