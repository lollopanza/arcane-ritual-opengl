#pragma once

#include "scene/GeometryInstance.h"
#include <glm/vec2.hpp>

namespace arcane
{
    class Scene;

    /**
     * Parametri dell'ellisse forniti da Game: center è il centro, amplitude contiene i due semiassi,
     * angularSpeed è in radianti/secondo e phase è lo sfasamento iniziale in radianti.
     */
    struct SpiritMotion
    {
        glm::vec2 center;
        glm::vec2 amplitude;
        float angularSpeed;
        float phase;
    };

    /**
     * Responsabilità: aggiorna un fantasma, la sua orbita, il ritorno dopo un colpo e la dissolvenza.
     * Game sceglie SpiritMotion e rileva i contatti; Scene conserva corpo e occhi; Renderer applica
     * il materiale Spirit.
     *
     * Moto deterministico ellittico: theta = fase + velocitàAngolare * tempo; p = centro +
     * (ampiezza.x*cos(theta), ampiezza.y*sin(theta)). Non viene estratto alcun numero casuale a ogni
     * frame.
     *
     * Un colpo disattiva subito le collisioni, nasconde gli occhi e congela il corpo nella posa
     * dell'impatto durante la dissolvenza. L'orbita logica continua a scorrere anche mentre il
     * fantasma è assente.
     *
     * Il ritorno avviene dopo almeno SpiritRespawnDelay secondi e soltanto a distanza >=
     * SpiritSafeDistance dal mago. La grazia SpiritDamageGrace ritarda il danno dopo il ritorno;
     * previousPosition viene riallineata per evitare un segmento attraverso il percorso invisibile.
     */
    class Spirit final
    {
    public:
        Spirit(Scene& scene, GeometryId silhouette, GeometryId circle, const SpiritMotion& motion);
        void update(float deltaTime, const glm::vec2& playerPosition, Scene& scene);
        void deactivate(Scene& scene);
        void updateVisual(float deltaTime, Scene& scene);
        bool active() const;
        bool canDamage() const;
        float respawnRemaining() const;
        float radius() const;
        const glm::vec2& position() const;
        const glm::vec2& previousPosition() const;
        const glm::mat4& model() const;

    private:
        void synchronize(Scene& scene);

        SpiritMotion motion_;
        InstanceId body_;
        InstanceId leftEye_;
        InstanceId rightEye_;
        glm::vec2 position_{0.0f};
        glm::vec2 previousPosition_{0.0f};
        glm::mat4 model_{1.0f};
        // Tempo usato nell'ellisse; continua a scorrere durante l'assenza per determinare il punto di
        // ritorno.
        float orbitTime_ = 0.0f;
        // Ritardo minimo residuo: zero non garantisce ancora il ritorno, perché viene controllata
        // anche la distanza dal mago.
        float respawnRemaining_ = 0.0f;
        // Protezione del mago dal danno di contatto appena dopo la ricomparsa.
        float damageGraceRemaining_ = 0.0f;
        // Tempo visivo del corpo congelato dopo il colpo, distinto dal ritardo del respawn.
        float dissolveRemaining_ = 0.0f;
        bool active_ = true;
    };
}
