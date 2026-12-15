#pragma once

#include "GeometryInstance.h"
#include "graphics/Geometry.h"

#include <memory>
#include <vector>

namespace arcane
{
    // Owns GPU meshes. Instance IDs remain valid when vectors grow;
    // callers retain IDs rather than references across insertions.
    /**
     * Responsabilità: possiede le mesh GPU e la lista delle loro istanze. Game e i componenti creano
     * o modificano le istanze; Renderer legge la scena. Hud utilizza una Scene separata per
     * l'overlay.
     *
     * Una Geometry può essere richiamata da molte GeometryInstance: stessi vertici e indici, ma
     * matrici, colori e materiali differenti. Il vertice sullo schermo deriva da pClip = P * Mistanza
     * * pLocale.
     *
     * GeometryId e InstanceId sono indici nei rispettivi vector, non puntatori OpenGL. Restano
     * stabili con le sole aggiunte; un riferimento a un elemento del vector può invece diventare
     * invalido quando il contenitore rialloca.
     *
     * unique_ptr assegna a Scene il possesso esclusivo di ciascuna Geometry. La distruzione della
     * scena libera le mesh; per questo Scene deve essere distrutta prima del contesto OpenGL.
     */
    class Scene final
    {
    public:
        GeometryId addGeometry(const MeshData& mesh);
        InstanceId addInstance(const GeometryInstance& instance);

        const Geometry& geometry(GeometryId id) const;
        GeometryInstance& instance(InstanceId id);
        const GeometryInstance& instance(InstanceId id) const;
        const std::vector<GeometryInstance>& instances() const;

    private:
        std::vector<std::unique_ptr<Geometry>> geometries_;
        std::vector<GeometryInstance> instances_;
    };
}
