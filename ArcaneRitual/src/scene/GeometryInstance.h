#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>

#include <cstddef>
#include <limits>

namespace arcane
{
    using GeometryId = std::size_t;
    using InstanceId = std::size_t;
    // Material sceglie lo shader; RenderLayer sceglie la fase dell'ordine del pittore. Sono due
    // decisioni indipendenti.
    enum class Material { Basic, Flame, Spirit, Ritual, Shockwave };
    enum class RenderLayer { Ground, World, Effects };

    /**
     * Responsabilità: descrive una singola copia visiva di una geometria posseduta da Scene. Player,
     * Rune, Spirit, Ritual e Hud aggiornano questi dati; Renderer sceglie lo shader ed esegue il
     * draw.
     *
     * model trasforma coordinate locali in coordinate del mondo: per M=T*R*S, scala prima, ruota poi
     * e trasla alla fine. La proiezione P del Renderer completa pClip=P*M*pLocale.
     *
     * visible controlla il disegno; material seleziona il programma GLSL; layer controlla l'ordine
     * fra suolo, attori ed effetti. Questi valori non definiscono automaticamente le collisioni del
     * gioco.
     *
     * animationPhase sfasa le animazioni; effectProgress assume significati specifici del materiale
     * (dissolvenza, attivazione, onda); emission alimenta il bloom del materiale Basic. Non vengono
     * duplicati VAO o buffer.
     */
    struct GeometryInstance
    {
        // Il massimo size_t è un valore sentinella invalido; addInstance richiede l'ID di una Geometry
        // già registrata.
        GeometryId geometry = std::numeric_limits<GeometryId>::max();
        // Il costruttore mat4{1.0f} produce la matrice identità: nessuna trasformazione iniziale.
        glm::mat4 model{1.0f};
        // Il costruttore vec4{1.0f} imposta tutte le componenti a 1: bianco completamente opaco.
        glm::vec4 color{1.0f};
        bool visible = true;
        Material material = Material::Basic;
        RenderLayer layer = RenderLayer::World;
        float animationPhase = 0.0f;
        float effectProgress = 0.0f;
        float emission = 0.0f;
    };
}
