#include "Scene.h"

#include <stdexcept>

/**
 * Responsabilità: possiede le mesh GPU e la lista delle loro istanze. Game e i componenti creano o
 * modificano le istanze; Renderer legge la scena. Hud utilizza una Scene separata per l'overlay.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Costruisce e possiede una Geometry tramite unique_ptr; l'ID restituito è la sua posizione nel
    // contenitore.
    GeometryId Scene::addGeometry(const MeshData& mesh)
    {
        geometries_.push_back(std::make_unique<Geometry>(mesh));
        return geometries_.size() - 1;
    }

    // Accetta solo un GeometryId esistente, copia i dati dell'istanza e restituisce l'indice stabile
    // finché la scena cresce senza rimozioni.
    InstanceId Scene::addInstance(const GeometryInstance& instance)
    {
        if (instance.geometry >= geometries_.size())
        {
            throw std::invalid_argument("Scene: l'istanza deve riferirsi a una geometria registrata.");
        }
        instances_.push_back(instance);
        return instances_.size() - 1;
    }

    // L'accesso con at() controlla il limite dell'ID; il riferimento const permette il draw senza
    // trasferire il possesso della mesh.
    const Geometry& Scene::geometry(GeometryId id) const
    {
        return *geometries_.at(id);
    }

    // Il riferimento modificabile permette ai componenti di aggiornare posa, colore e visibilità. Non
    // conservarlo attraverso addInstance: il vector può riallocare.
    GeometryInstance& Scene::instance(InstanceId id)
    {
        return instances_.at(id);
    }

    // L'overload const consente l'ispezione senza modificare la scena; viene scelto quando Scene è
    // const.
    const GeometryInstance& Scene::instance(InstanceId id) const
    {
        return instances_.at(id);
    }

    // Espone la sequenza in sola lettura: Renderer ne rispetta l'ordine all'interno di ciascun
    // livello.
    const std::vector<GeometryInstance>& Scene::instances() const
    {
        return instances_;
    }
}
