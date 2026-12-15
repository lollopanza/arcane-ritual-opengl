#pragma once

#include "MeshData.h"

/**
 * Responsabilità: riempie un contorno semplice, anche concavo, con triangoli mediante ear clipping.
 * ShapeGenerator passa il contorno Hermite; Geometry riceve la MeshData risultante. Non supporta fori
 * né contorni che si intersecano.
 *
 * I test usano coordinate double normalizzate rispetto alla massima estensione del bounding box. Le
 * coordinate originali rimangono nei vertici restituiti: la normalizzazione migliora i confronti,
 * senza ridimensionare la mesh finale.
 *
 * cross(A,B,C)=(Bx-Ax)*(Cy-Ay)-(By-Ay)*(Cx-Ax). Il segno distingue orientamento e convessità; la
 * somma shoelace determina il verso del contorno, riportato ad antiorario prima del taglio.
 *
 * Un orecchio è un triangolo formato da tre vertici consecutivi, convesso e privo di altri vertici
 * del contorno al suo interno o sul bordo. Dopo averlo aggiunto si rimuove il vertice centrale dalla
 * lista ancora da triangolare.
 *
 * Prima del taglio si eliminano duplicati consecutivi e punti collineari ridondanti, poi si rifiutano
 * intersezioni. Con N vertici validi restano N-2 triangoli. I controlli di degenerazione impediscono
 * cicli senza avanzamento.
 */
namespace arcane::Triangulation
{
    // A simple closed contour without holes; either winding is accepted.
    // Consecutive duplicates and redundant collinear samples are removed.
    MeshData triangulate(const std::vector<glm::vec2>& contour);
}
