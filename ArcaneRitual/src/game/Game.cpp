#include "Game.h"
#include "core/GameConfig.h"
#include "graphics/ShapeGenerator.h"
#include "scene/Scene.h"
#include "Collision.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>

/**
 * Responsabilità: coordina lo stato della partita e possiede Player, pool di Projectile, Rune, Spirit
 * e Ritual. Usa Collision per rilevare contatti e Scene per creare o aggiornare le rappresentazioni
 * visive.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Crea le mesh condivise, assembla il mago e prepara arena, rituale, pool di colpi, rune e quattro
    // orbite dei fantasmi.
    Game::Game(Scene& scene)
        : geometry_{scene.addGeometry(ShapeGenerator::rectangle()),
                    scene.addGeometry(ShapeGenerator::triangle()),
                    scene.addGeometry(ShapeGenerator::circle())},
          player_(scene, geometry_)
    {
        const auto border = [this, &scene](float x, float y, float width, float height)
        {
            auto model = glm::translate(glm::mat4{1.0f}, glm::vec3{x, y, 0.0f});
            model = glm::scale(model, glm::vec3{width, height, 1.0f});
            scene.addInstance({geometry_.rectangle, model, {0.31f, 0.20f, 0.43f, 1.0f}});
        };
        const auto half = config::ArenaHalfSize;
        constexpr float thickness = 3.0f;
        border(0.0f, -half.y, half.x * 2.0f, thickness);
        border(0.0f, half.y, half.x * 2.0f, thickness);
        border(-half.x, 0.0f, thickness, half.y * 2.0f);
        border(half.x, 0.0f, thickness, half.y * 2.0f);
        ritual_.initializeScene(scene, geometry_.rectangle, geometry_.circle);

        // Il pool viene costruito all'avvio: gli attacchi successivi riattivano un oggetto inattivo
        // invece di creare geometrie.
        projectiles_.reserve(config::ProjectilePoolSize);
        for (unsigned int i = 0; i < config::ProjectilePoolSize; ++i)
        {
            projectiles_.emplace_back(scene, geometry_.circle);
        }
        const auto runeGeometry = scene.addGeometry(ShapeGenerator::rune());
        runes_.reserve(config::RuneCount);
        for (std::size_t i = 0; i < config::RuneCount; ++i)
        {
            runes_.emplace_back(scene, runeGeometry, config::RunePositions[i], static_cast<float>(i) * 1.1f);
        }
        const auto spiritGeometry = scene.addGeometry(ShapeGenerator::spirit());
        // Questi quattro gruppi definiscono centro, semiassi, velocità angolare e fase iniziale. Sono
        // parametri fissi: il movimento non è randomico.
        const std::array<SpiritMotion, 4> motions{{
            {{260.0f, -6.0f}, {45.0f, 55.0f}, 0.8f, 0.0f},
            {{-260.0f, 20.0f}, {75.0f, 85.0f}, 0.65f, 1.1f},
            {{20.0f, -125.0f}, {140.0f, 55.0f}, 0.8f, 3.14159265f},
            {{30.0f, 125.0f}, {105.0f, 65.0f}, 0.7f, -0.6f}
        }};
        spirits_.reserve(motions.size());
        for (const auto& motion : motions) spirits_.emplace_back(scene, spiritGeometry, geometry_.circle, motion);
    }

    // Esegue le regole nell'ordine documentato in Game.h e poi sincronizza la rappresentazione visiva.
    void Game::update(float deltaTime, const glm::vec2& movementInput, Scene& scene,
        bool attackPressed, bool ritualPressed)
    {
        // Negli stati finali proseguono posa, dissolvenza e rituale; non vengono eseguiti movimento,
        // nuovi colpi, raccolte o danni.
        if (state_ != GameState::Playing)
        {
            for (auto& spirit : spirits_) spirit.updateVisual(deltaTime, scene);
            player_.updateAnimation(deltaTime);
            player_.synchronize(scene);
            ritual_.update(deltaTime);
            ritual_.synchronize(scene);
            return;
        }
        // Fixed world bounds are independent of the window size. Visual padding
        // keeps the hat, feet and staff inside the border as well as the body.
        // Il centro del mago resta fra -ArenaHalfSize+ingombro e ArenaHalfSize-ingombro: anche le
        // parti estese rimangono nell'arena.
        const auto minimum = -config::ArenaHalfSize + config::PlayerVisualHalfExtents;
        const auto maximum = config::ArenaHalfSize - config::PlayerVisualHalfExtents;
        player_.update(deltaTime, movementInput, minimum, maximum);
        for (auto& spirit : spirits_) spirit.update(deltaTime, player_.position(), scene);
        for (auto& projectile : projectiles_)
        {
            if (!projectile.active()) continue;
            projectile.update(deltaTime, config::ArenaHalfSize, scene);
            // Puntatore non proprietario al bersaglio più vicino lungo il segmento. firstTime=2 parte
            // fuori dal dominio [0,1] e accetta il primo contatto valido.
            Spirit* firstHit = nullptr;
            float firstTime = 2.0f;
            for (auto& spirit : spirits_)
            {
                if (!spirit.active()) continue;
                // Se il colpo esiste solo per una frazione del frame, interpola anche il moto del
                // bersaglio sulla stessa frazione prima del test continuo.
                const auto spiritEnd = glm::mix(spirit.previousPosition(), spirit.position(), projectile.travelFraction());
                float hitTime = 0.0f;
                // Conserva il minimo hitTime: l'ordine degli spiriti nel vector non determina quale
                // venga colpito per primo.
                if (Collision::sweptCircles(projectile.previousPosition(), projectile.position(), projectile.radius(),
                    spirit.previousPosition(), spiritEnd, spirit.radius(), hitTime) && hitTime < firstTime)
                {
                    firstHit = &spirit;
                    firstTime = hitTime;
                }
            }
            // Even if the projectile expires at this frame's end, it can have
            // hit earlier along the valid segment before reaching the boundary.
            if (firstHit != nullptr)
            {
                projectile.deactivate(scene);
                firstHit->deactivate(scene);
            }
        }
        // Il nuovo colpo nasce dopo l'aggiornamento dei precedenti. L'origine usa la posa di lancio
        // già aggiornata, senza un avanzamento retroattivo.
        if (attackPressed)
        {
            const auto available = std::find_if(projectiles_.begin(), projectiles_.end(),
                [](const Projectile& projectile) { return !projectile.active(); });
            if (available != projectiles_.end() && player_.tryAttack())
            {
                // Movement and casting pose are updated before sampling the tip.
                // The new projectile starts here and advances from the next update.
                available->launch(player_.staffTipWorld(), player_.lastMovementDirection(), scene);
            }
        }
        for (const auto& spirit : spirits_)
        {
            if (spirit.canDamage() && Collision::circlesOverlap(player_.position(), config::PlayerCollisionRadius,
                spirit.position(), spirit.radius())) player_.receiveDamage();
        }
        player_.synchronize(scene);
        // La sconfitta ha priorità su rune e vittoria in questo frame; il return impedisce di
        // completare il rituale dopo la morte.
        if (player_.lives() == 0)
        {
            state_ = GameState::Lost;
            for (auto& projectile : projectiles_) projectile.deactivate(scene);
            return;
        }
        for (std::size_t i = 0; i < runes_.size(); ++i)
        {
            auto& rune = runes_[i];
            rune.update(deltaTime, scene);
            if (!rune.collected() && Collision::circlesOverlap(player_.position(), config::PlayerPickupRadius,
                rune.position(), config::RuneRadius))
            {
                // collect restituisce true una sola volta. Il medesimo indice accende il vertice
                // corrispondente nel rituale.
                if (rune.collect(scene)) ritual_.collectRune(i);
            }
        }
        ritual_.update(deltaTime);
        // La vittoria richiede la pressione nuova di E e i vincoli del rituale, non la sola raccolta
        // della quinta runa.
        if (ritualPressed && ritual_.tryComplete(player_.position()))
        {
            state_ = GameState::Won;
            player_.stopActions();
            player_.synchronize(scene);
            for (auto& projectile : projectiles_) projectile.deactivate(scene);
        }
        ritual_.synchronize(scene);
    }

    const Player& Game::player() const
    {
        return player_;
    }

    const std::vector<Projectile>& Game::projectiles() const
    {
        return projectiles_;
    }

    const std::vector<Rune>& Game::runes() const { return runes_; }
    const Ritual& Game::ritual() const { return ritual_; }
    const std::vector<Spirit>& Game::spirits() const { return spirits_; }
    GameState Game::state() const { return state_; }
}
