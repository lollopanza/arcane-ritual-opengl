#pragma once

#include "scene/GeometryInstance.h"
#include <glm/vec2.hpp>

namespace arcane
{
    class Scene;

    /**
     * Responsabilità: rappresenta un incantesimo riutilizzabile del pool gestito da Game. Possiede lo
     * stato del moto e gli ID di nucleo e alone; Scene possiede le relative geometrie GPU condivise.
     *
     * launch() copia origine e direzione normalizzata. Da quel momento il colpo si muove
     * indipendentemente dal mago: pNuova = pVecchia + direzione * velocità * durataValida *
     * frazioneConsentita.
     *
     * durataValida = min(dt, vitaResidua); frazioneConsentita taglia il segmento al bordo dell'arena.
     * travelFraction = durataValida * frazioneConsentita / dt serve ad allineare il moto dello
     * spirito allo stesso intervallo temporale.
     *
     * previousPosition e position conservano il segmento utile alle collisioni continue. Un colpo
     * appena scaduto può avere colpito prima della fine del frame: Game controlla ancora quel
     * segmento. Il riuso del pool evita nuove allocazioni GPU durante gli attacchi.
     */
    class Projectile final
    {
    public:
        Projectile(Scene& scene, GeometryId geometry);
        void launch(const glm::vec2& origin, const glm::vec2& direction, Scene& scene);
        void update(float deltaTime, const glm::vec2& arenaHalfSize, Scene& scene);
        void deactivate(Scene& scene);

        bool active() const;
        const glm::vec2& initialPosition() const;
        const glm::vec2& position() const;
        const glm::vec2& previousPosition() const;
        float travelFraction() const;
        const glm::vec2& direction() const;
        const glm::mat4& model() const;
        float radius() const;

    private:
        void synchronize(Scene& scene);

        InstanceId glow_;
        InstanceId core_;
        // Origine copiata al lancio e conservata per ispezione; non viene aggiornata quando il mago si
        // muove.
        glm::vec2 initialPosition_{0.0f};
        glm::vec2 position_{0.0f};
        // Estremo iniziale dell'ultimo segmento percorso, utilizzato nella collisione continua.
        glm::vec2 previousPosition_{0.0f};
        // Frazione del frame effettivamente percorsa prima di scadenza o bordo; può essere minore di 1
        // anche se dt è positivo.
        float travelFraction_ = 0.0f;
        // Direzione unitaria fissata al lancio; la velocità scalare è definita in GameConfig.
        glm::vec2 direction_{1.0f, 0.0f};
        glm::mat4 model_{1.0f};
        float lifetimeRemaining_ = 0.0f;
        bool active_ = false;
    };
}
