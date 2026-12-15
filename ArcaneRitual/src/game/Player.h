#pragma once

#include "scene/GeometryInstance.h"

#include <glm/vec2.hpp>
#include <vector>

namespace arcane
{
    class Scene;

    /**
     * ID delle tre primitive condivise usate per assemblare il mago. Gli ID individuano geometrie
     * possedute da Scene; ciascuna parte ne riusa una con matrice e colore propri.
     */
    struct PlayerGeometry
    {
        GeometryId rectangle;
        GeometryId triangle;
        GeometryId circle;
    };

    enum class PlayerAnimation { Idle, Walking };

    /**
     * Responsabilità: conserva movimento, vite, timer e posa del mago. Game fornisce input e danni;
     * Scene conserva le istanze delle parti; Projectile nasce dalla punta del bastone trasformata in
     * coordinate del mondo.
     *
     * Moto: pNuova = clamp(pVecchia + normalize(input) * velocità * dt, minimo, massimo). La
     * normalizzazione è ammessa solo per input non nullo; la direzione dell'ultimo movimento viene
     * ricordata per il lancio da fermo.
     *
     * Gerarchia grafica: Mparte = Mpadre * Mlocale. Con vettori colonna il fattore più a destra
     * agisce per primo. Corpo, bastone, ombra e piedi usano padri diversi; la mesh locale resta
     * invariata.
     *
     * Bastone: Mbastone = Mcorpo * T(impugnatura) * R(angolo). Le parti sono già espresse rispetto
     * all'impugnatura. PuntaMondo = Mbastone * vec4(PuntaLocale, 0, 1): w=1 include la traslazione.
     *
     * Le oscillazioni sinusoidali e il lampeggio sono visivi; non spostano il centro del collider.
     * Angoli in radianti e timer in secondi. Cooldown, animazione di lancio e invulnerabilità sono
     * tre durate indipendenti.
     */
    class Player final
    {
    public:
        Player(Scene& scene, const PlayerGeometry& geometry);

        // Aggiorna posizione e animazione; minimumPosition e maximumPosition sono limiti del centro
        // già corretti per l'ingombro visivo.
        void update(float deltaTime, const glm::vec2& movementInput,
            const glm::vec2& minimumPosition, const glm::vec2& maximumPosition);
        void updateAnimation(float deltaTime);
        // Scrive le matrici finali nelle istanze di Scene; non modifica la posizione logica del mago.
        void synchronize(Scene& scene) const;
        bool tryAttack();
        bool attacking() const;
        float attackCooldownRemaining() const;
        bool receiveDamage();
        int lives() const;
        bool invulnerable() const;
        void stopActions();
        // Punto di nascita del proiettile calcolato dalla stessa gerarchia usata per disegnare il
        // bastone.
        glm::vec2 staffTipWorld() const;
        const glm::vec2& position() const;
        const glm::vec2& movementDirection() const;
        const glm::vec2& lastMovementDirection() const;
        PlayerAnimation animation() const;

    private:
        enum class PartSpace { Body, Staff, Shadow, LeftFoot, RightFoot };
        /**
         * Collegamento di una parte del mago alla sua istanza in Scene. localModel è la
         * trasformazione rispetto al padre scelto da space; color conserva il colore originale da
         * ripristinare dopo il feedback del danno.
         */
        struct Part
        {
            InstanceId instance;
            glm::mat4 localModel;
            PartSpace space;
            glm::vec4 color;
        };

        void addPart(Scene& scene, GeometryId geometry, const glm::mat4& localModel,
            const glm::vec4& color, PartSpace space = PartSpace::Body);
        glm::mat4 bodyModel() const;
        glm::mat4 staffModel() const;
        void updateStaffAngle();

        std::vector<Part> parts_;
        glm::vec2 position_{0.0f};
        glm::vec2 movementDirection_{0.0f};
        // Direzione persistente: parte verso destra e resta disponibile quando il mago si ferma.
        glm::vec2 lastMovementDirection_{1.0f, 0.0f};
        float speed_;
        PlayerAnimation animation_ = PlayerAnimation::Idle;
        // Tempo della posa corrente; viene azzerato quando cambia Idle/Walking per ripartire
        // dall'inizio del ciclo.
        float animationTime_ = 0.0f;
        float staffAngle_ = -0.12f;
        // Tempo che impedisce un nuovo lancio, indipendente dalla durata della posa di attacco.
        float attackCooldownRemaining_ = 0.0f;
        // Tempo residuo della posa di lancio: determina attacking() e il progresso della rotazione del
        // bastone.
        float attackAnimationRemaining_ = 0.0f;
        glm::vec2 castDirection_{1.0f, 0.0f};
        int lives_;
        float invulnerabilityRemaining_ = 0.0f;
    };
}
