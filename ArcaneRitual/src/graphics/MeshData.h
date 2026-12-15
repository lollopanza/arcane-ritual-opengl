#pragma once

#include <glm/vec2.hpp>

#include <cstdint>
#include <vector>

namespace arcane
{
    // CPU data only: indices describe triangles in local coordinates.
    /**
     * Responsabilità: trasporta una mesh sulla CPU, separando generazione geometrica e risorse
     * OpenGL. ShapeGenerator, HermiteCurve/Triangulation e BitmapFont producono questi dati; Geometry
     * li carica nella GPU.
     *
     * vertices contiene posizioni locali bidimensionali; ogni gruppo di tre elementi di indices
     * identifica un triangolo. Un indice deve essere minore di vertices.size(). Le trasformazioni
     * delle istanze saranno applicate successivamente nello shader.
     *
     * validate() richiede dati non vuoti, coordinate finite, indici in intervallo e conteggio degli
     * indici multiplo di tre. NaN o infinito renderebbero inaffidabili trasformazioni e
     * rasterizzazione.
     */
    struct MeshData
    {
        std::vector<glm::vec2> vertices;
        std::vector<std::uint32_t> indices;

        void validate() const;
    };
}
