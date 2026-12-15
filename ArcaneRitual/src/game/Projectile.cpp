#include "Projectile.h"
#include "core/GameConfig.h"
#include "scene/Scene.h"

#include <glm/gtc/matrix_transform.hpp>
#include <cmath>
#include <algorithm>
#include <stdexcept>

/**
 * Responsabilità: rappresenta un incantesimo riutilizzabile del pool gestito da Game. Possiede lo
 * stato del moto e gli ID di nucleo e alone; Scene possiede le relative geometrie GPU condivise.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Prepara due istanze inizialmente invisibili: alone trasparente e nucleo emissivo. Entrambe
    // riusano la mesh circolare ricevuta.
    Projectile::Projectile(Scene& scene, GeometryId geometry)
        : glow_(scene.addInstance({geometry, glm::mat4{1.0f}, {0.35f, 0.65f, 1.0f, 0.25f}, false})),
          core_(scene.addInstance({geometry, glm::mat4{1.0f}, {0.75f, 0.95f, 1.0f, 1.0f}, false}))
    {
        scene.instance(core_).emission = 1.6f;
        scene.instance(glow_).emission = 0.7f;
    }

    // Valida origine e direzione, azzera la storia del colpo precedente e riattiva l'oggetto del pool
    // per un nuovo lancio.
    void Projectile::launch(const glm::vec2& origin, const glm::vec2& direction, Scene& scene)
    {
        if (!std::isfinite(origin.x) || !std::isfinite(origin.y)
            || !std::isfinite(direction.x) || !std::isfinite(direction.y)
            || glm::dot(direction, direction) <= 0.0f)
        {
            throw std::invalid_argument("Projectile: origine finita e direzione non nulla richieste.");
        }
        initialPosition_ = position_ = origin;
        previousPosition_ = origin;
        travelFraction_ = 0.0f;
        direction_ = glm::normalize(direction);
        lifetimeRemaining_ = config::ProjectileLifetime;
        active_ = true;
        synchronize(scene);
    }

    // Calcola solo il tratto di moto permesso dalla vita residua e dai bordi; conserva gli estremi
    // anche se il colpo viene disattivato.
    void Projectile::update(float deltaTime, const glm::vec2& arenaHalfSize, Scene& scene)
    {
        if (!active_) return;
        previousPosition_ = position_;
        // Se la vita residua è più breve di dt, il proiettile non deve avanzare per il tempo in cui
        // sarebbe già scaduto.
        const float duration = std::min(deltaTime, lifetimeRemaining_);
        const auto displacement = direction_ * config::ProjectileSpeed * duration;
        // Il centro deve fermarsi a distanza di un raggio dal bordo: si sottrae il raggio ai semiassi
        // dell'arena.
        const auto limit = arenaHalfSize - glm::vec2{radius()};
        float fraction = 1.0f;
        // Per ogni asse calcola la frazione di segmento che raggiunge il bordo nella direzione di
        // moto. Il minimo limita entrambi gli assi.
        for (int axis = 0; axis < 2; ++axis)
        {
            if (displacement[axis] > 0.0f)
                fraction = std::min(fraction, (limit[axis] - position_[axis]) / displacement[axis]);
            else if (displacement[axis] < 0.0f)
                fraction = std::min(fraction, (-limit[axis] - position_[axis]) / displacement[axis]);
        }
        // Limita il segmento a una frazione fra 0 e 1: non retrocede e non avanza oltre lo spostamento
        // previsto.
        fraction = std::clamp(fraction, 0.0f, 1.0f);
        position_ += displacement * fraction;
        // Converte il tempo effettivamente percorso nella frazione del frame usata da Game per
        // interpolare il bersaglio. dt=0 evita la divisione per zero.
        travelFraction_ = deltaTime > 0.0f ? duration * fraction / deltaTime : 0.0f;
        lifetimeRemaining_ = std::max(0.0f, lifetimeRemaining_ - deltaTime);
        if (lifetimeRemaining_ <= 0.0f
            || fraction < 1.0f
            || std::abs(position_.x) + radius() > arenaHalfSize.x
            || std::abs(position_.y) + radius() > arenaHalfSize.y)
        {
            deactivate(scene);
            return;
        }
        synchronize(scene);
    }

    // Rende riutilizzabile il colpo e nasconde nucleo e alone senza distruggere le istanze o azzerare
    // il segmento già percorso.
    void Projectile::deactivate(Scene& scene)
    {
        active_ = false;
        scene.instance(glow_).visible = false;
        scene.instance(core_).visible = false;
    }

    // La mesh circolare di raggio locale 0.5 viene scalata di 2*r per il nucleo e 4*r per l'alone; il
    // raggio logico resta r.
    void Projectile::synchronize(Scene& scene)
    {
        const auto translation = glm::translate(glm::mat4{1.0f}, glm::vec3{position_, 0.0f});
        model_ = glm::scale(translation, glm::vec3{radius() * 2.0f, radius() * 2.0f, 1.0f});
        auto& glow = scene.instance(glow_);
        glow.model = glm::scale(translation, glm::vec3{radius() * 4.0f, radius() * 4.0f, 1.0f});
        glow.visible = active_;
        auto& core = scene.instance(core_);
        core.model = model_;
        core.visible = active_;
    }

    bool Projectile::active() const { return active_; }
    const glm::vec2& Projectile::initialPosition() const { return initialPosition_; }
    const glm::vec2& Projectile::position() const { return position_; }
    const glm::vec2& Projectile::previousPosition() const { return previousPosition_; }
    float Projectile::travelFraction() const { return travelFraction_; }
    const glm::vec2& Projectile::direction() const { return direction_; }
    const glm::mat4& Projectile::model() const { return model_; }
    float Projectile::radius() const { return config::ProjectileRadius; }
}
