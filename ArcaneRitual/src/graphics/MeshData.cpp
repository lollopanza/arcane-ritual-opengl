#include "MeshData.h"

#include <cmath>
#include <stdexcept>

/**
 * Responsabilità: trasporta una mesh sulla CPU, separando generazione geometrica e risorse OpenGL.
 * ShapeGenerator, HermiteCurve/Triangulation e BitmapFont producono questi dati; Geometry li carica
 * nella GPU.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Controlla invarianti necessarie a glDrawElements: triangoli completi, coordinate finite e
    // riferimenti a vertici esistenti.
    void MeshData::validate() const
    {
        if (vertices.empty() || indices.empty() || indices.size() % 3 != 0)
        {
            throw std::invalid_argument("MeshData: sono necessari vertici e triangoli indicizzati completi.");
        }

        for (const auto& vertex : vertices)
        {
            if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y))
            {
                throw std::invalid_argument("MeshData: coordinate non finite.");
            }
        }
        for (const auto index : indices)
        {
            if (index >= vertices.size())
            {
                throw std::invalid_argument("MeshData: indice fuori dai limiti dei vertici.");
            }
        }
    }
}
