#pragma once

#include "MeshData.h"
#include <array>

/**
 * Responsabilità: costruisce MeshData locali sulla CPU per Game, Player, Ritual e i renderer. Non
 * crea direttamente buffer OpenGL; posizione e dimensione delle copie dipendono dalle matrici delle
 * istanze.
 *
 * Rettangoli e tratti sono quad divisi in due triangoli; il cerchio è un ventaglio dal centro a punti
 * r*(cos(theta),sin(theta)). Il ventaglio è corretto per questa forma convessa, ma non per una sagoma
 * concava generica.
 *
 * Fiamma e fantasma sono contorni Hermite chiusi, campionati da HermiteCurve e riempiti con ear
 * clipping da Triangulation. I nodi definiscono la forma; il numero di campioni definisce la
 * precisione dell'approssimazione.
 *
 * Il pentacolo collega cinque punti della circonferenza saltando un vertice ogni volta. I suoi tratti
 * incrociati sono quad indipendenti: non vengono presentati al triangolatore come un contorno
 * semplice.
 */
namespace arcane::ShapeGenerator
{
    // All shapes are centered at the local origin; instances provide world placement.
    MeshData rectangle(float width = 1.0f, float height = 1.0f);
    MeshData triangle();
    MeshData circle(float radius = 0.5f, unsigned int segments = 64);
    MeshData rune();
    MeshData spirit();
    MeshData flame();
    std::array<glm::vec2, 5> pentacleVertices();
    MeshData pentacle();
}
