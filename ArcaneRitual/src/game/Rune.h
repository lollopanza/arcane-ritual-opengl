#pragma once

#include "scene/GeometryInstance.h"
#include <glm/vec2.hpp>

namespace arcane
{
    class Scene;

    /**
     * Responsabilità: anima e nasconde una runa raccoglibile. Game confronta il suo centro con il
     * raggio di raccolta del mago; Ritual registra l'indice raccolto; Scene conserva l'istanza
     * disegnata.
     *
     * L'animazione usa un'oscillazione verticale e una pulsazione: y = yBase + 4*sin(fase), scala =
     * RuneSize*(1 + 0.10*sin(fase)). La posizione restituita ai controlli di raccolta segue
     * l'oscillazione.
     *
     * La matrice model combina traslazione, rotazione e scala senza cambiare i vertici GPU. collect()
     * è idempotente: soltanto la prima raccolta restituisce true, così il conteggio non può aumentare
     * più volte per la stessa runa.
     */
    class Rune final
    {
    public:
        Rune(Scene& scene, GeometryId geometry, const glm::vec2& position, float phase);
        void update(float deltaTime, Scene& scene);
        bool collect(Scene& scene);
        bool collected() const;
        const glm::vec2& position() const;
        const glm::mat4& model() const;

    private:
        InstanceId instance_;
        glm::vec2 basePosition_;
        glm::vec2 position_;
        glm::mat4 model_{1.0f};
        float phase_;
        float animationTime_ = 0.0f;
        bool collected_ = false;
    };
}
