#include "Rune.h"
#include "core/GameConfig.h"
#include "scene/Scene.h"

#include <glm/gtc/matrix_transform.hpp>
#include <cmath>

/**
 * Responsabilità: anima e nasconde una runa raccoglibile. Game confronta il suo centro con il raggio
 * di raccolta del mago; Ritual registra l'indice raccolto; Scene conserva l'istanza disegnata.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Conserva posizione di base e fase individuale e registra un'istanza della mesh condivisa; il
    // tempo zero inizializza la posa.
    Rune::Rune(Scene& scene, GeometryId geometry, const glm::vec2& position, float phase)
        : instance_(scene.addInstance({geometry, glm::mat4{1.0f}, {0.38f, 0.88f, 1.0f, 1.0f}})),
          basePosition_(position), position_(position), phase_(phase)
    {
        scene.instance(instance_).emission = 1.15f;
        update(0.0f, scene);
    }

    // Le rune raccolte non vengono più animate. Per le altre la posizione logica segue il bob
    // verticale e la matrice aggiunge rotazione e pulsazione.
    void Rune::update(float deltaTime, Scene& scene)
    {
        if (collected_) return;
        animationTime_ += deltaTime;
        const float phase = animationTime_ * 2.0f + phase_;
        position_ = basePosition_ + glm::vec2{0.0f, 4.0f * std::sin(phase)};
        const float scale = config::RuneSize * (1.0f + 0.10f * std::sin(phase));
        model_ = glm::translate(glm::mat4{1.0f}, glm::vec3{position_, 0.0f});
        model_ = glm::rotate(model_, 0.12f * std::sin(phase * 0.6f), glm::vec3{0.0f, 0.0f, 1.0f});
        model_ = glm::scale(model_, glm::vec3{scale, scale, 1.0f});
        scene.instance(instance_).model = model_;
    }

    // La guardia collected_ impedisce raccolte ripetute. La prima raccolta nasconde l'istanza e
    // autorizza Game ad attivare il vertice corrispondente.
    bool Rune::collect(Scene& scene)
    {
        if (collected_) return false;
        collected_ = true;
        scene.instance(instance_).visible = false;
        return true;
    }

    bool Rune::collected() const { return collected_; }
    const glm::vec2& Rune::position() const { return position_; }
    const glm::mat4& Rune::model() const { return model_; }
}
