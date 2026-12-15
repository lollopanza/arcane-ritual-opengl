#pragma once

#include <glm/vec2.hpp>
#include <vector>

/**
 * Responsabilità: valuta e campiona curve cubiche di Hermite sulla CPU. ShapeGenerator fornisce nodi
 * di fiamme e fantasmi; il contorno risultante viene riempito da Triangulation e caricato dalla
 * classe Geometry.
 *
 * Ogni tratto usa P0, P1 e le tangenti T0, T1: H(t)=h00*P0+h10*T0+h01*P1+h11*T1. Le basi sono
 * h00=2t^3-3t^2+1, h10=t^3-2t^2+t, h01=-2t^3+3t^2, h11=t^3-t^2.
 *
 * Proprietà: H(0)=P0, H(1)=P1, H'(0)=T0, H'(1)=T1. Una tangente condivisa per nodo, con intervalli
 * parametrici uguali, rende continui posizione e prima derivata nei raccordi (continuità C1).
 *
 * sampleClosed usa N campioni per tratto, con t=sample/N e sample=0,...,N-1; il valore predefinito
 * N=16 è dichiarato nell'header. L'ultimo tratto torna al primo nodo tramite modulo. t=1 è escluso
 * perché coincide con t=0 del tratto successivo.
 *
 * Più campioni approssimano meglio la stessa curva e aumentano vertici, triangoli e lavoro di
 * triangolazione. La campionatura avviene durante la costruzione delle mesh, non a ogni frame di
 * animazione.
 */
namespace arcane::HermiteCurve
{
    /**
     * Nodo della spline: position è il punto attraversato; tangent è la derivata rispetto al
     * parametro locale. La stessa tangente viene usata dal tratto entrante e da quello uscente per
     * raccordarli con continuità C1.
     */
    struct Knot
    {
        glm::vec2 position;
        glm::vec2 tangent;
    };

    // Restituisce H(t), un punto del tratto fra start ed end; t deve essere finito e compreso fra 0 e
    // 1.
    glm::vec2 evaluate(const Knot& start, const Knot& end, float t);
    // Restituisce H'(t), derivata rispetto al parametro locale, non una velocità in unità/secondo.
    glm::vec2 derivative(const Knot& start, const Knot& end, float t);
    // Equal segment parameter intervals and one tangent per knot give C1 joins.
    // The closing edge is implicit: the first point is not repeated at the end.
    // Il parametro di default è qui: senza specificare il secondo argomento, la chiamata usa 16
    // valutazioni per ciascun tratto.
    std::vector<glm::vec2> sampleClosed(const std::vector<Knot>& knots, unsigned int samplesPerSegment = 16);
}
