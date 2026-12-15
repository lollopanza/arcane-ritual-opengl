#pragma once

#include "core/GameConfig.h"
#include "scene/GeometryInstance.h"
#include <glm/vec3.hpp>
#include <array>
#include <vector>

namespace arcane
{
    class Scene;

    /**
     * Responsabilità: collega le cinque rune ai vertici del pentacolo, al colore delle candele e
     * all'onda finale. Game comunica raccolte e pressione di E; Scene conserva le istanze; Renderer
     * legge materiali, colori e progressi.
     *
     * Transizione cromatica lineare: C(t) = (1-t)*Cprecedente + t*Cdestinazione, con t limitato a
     * [0,1]. Una nuova raccolta riparte dal colore attualmente visibile per evitare discontinuità.
     *
     * Le cinque rune attivano il rituale; il completamento richiede inoltre una nuova pressione di E
     * e distanza dal centro <= RitualInteractionRadius. tryComplete() impedisce completamenti
     * ripetuti.
     *
     * La geometria viene creata una sola volta da initializeScene(). synchronize() cambia matrici e
     * uniform delle istanze; waveElapsed/RitualWaveDuration controlla l'espansione procedurale
     * dell'onda nello shader.
     */
    class Ritual final
    {
    public:
        Ritual();
        void initializeScene(Scene& scene, GeometryId rectangle, GeometryId circle);
        void synchronize(Scene& scene) const;
        bool collectRune(std::size_t index);
        void update(float deltaTime);
        std::size_t collectedRunes() const;
        const std::array<bool, config::RuneCount>& activeVertices() const;
        const glm::vec3& flameColor() const;
        bool fullyActivated() const;
        bool canComplete(const glm::vec2& playerPosition) const;
        bool tryComplete(const glm::vec2& playerPosition);
        bool completed() const;
        const glm::vec2& position() const;

    private:
        // Una voce per runa: impedisce duplicati e alimenta le luci dei vertici e gli indicatori
        // dell'HUD.
        std::array<bool, config::RuneCount> activeVertices_{};
        std::size_t collectedRunes_ = 0;
        glm::vec3 flameColor_;
        // Colore visibile all'inizio dell'ultima transizione, anche se una precedente interpolazione
        // era ancora in corso.
        glm::vec3 previousColor_;
        float transitionTime_ = 0.0f;
        std::vector<InstanceId> flames_;
        std::vector<InstanceId> candleGlows_;
        // Garantisce che gli ID delle istanze vengano creati una sola volta prima della
        // sincronizzazione.
        bool sceneInitialized_ = false;
        InstanceId pentacle_ = std::numeric_limits<InstanceId>::max();
        InstanceId wave_ = std::numeric_limits<InstanceId>::max();
        std::array<InstanceId, config::RuneCount> vertexLights_{};
        std::array<InstanceId, config::RuneCount> vertexHalos_{};
        glm::vec2 position_{config::RitualPosition};
        float animationTime_ = 0.0f;
        bool completed_ = false;
        // Parte già a fine durata per lasciare l'onda spenta; tryComplete() lo azzera all'avvio
        // dell'effetto.
        float waveElapsed_ = config::RitualWaveDuration;
    };
}
