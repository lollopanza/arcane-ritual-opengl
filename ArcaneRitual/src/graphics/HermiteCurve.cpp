#include "HermiteCurve.h"

#include <cmath>
#include <stdexcept>

namespace
{
    // Rifiuta NaN e infinito sia nelle posizioni sia nelle tangenti: una sola componente non valida
    // contaminerebbe l'intera cubica.
    void validate(const arcane::HermiteCurve::Knot& knot)
    {
        if (!std::isfinite(knot.position.x) || !std::isfinite(knot.position.y)
            || !std::isfinite(knot.tangent.x) || !std::isfinite(knot.tangent.y))
        {
            throw std::invalid_argument("Hermite: punti e tangenti devono essere finiti.");
        }
    }

    // Il tratto viene interpolato soltanto nel dominio [0,1]; i chiamanti non devono passare un tempo
    // assoluto.
    void validateParameter(float t)
    {
        if (!std::isfinite(t) || t < 0.0f || t > 1.0f)
        {
            throw std::invalid_argument("Hermite: parametro t richiesto in [0, 1].");
        }
    }
}

/**
 * Responsabilità: valuta e campiona curve cubiche di Hermite sulla CPU. ShapeGenerator fornisce nodi
 * di fiamme e fantasmi; il contorno risultante viene riempito da Triangulation e caricato dalla
 * classe Geometry.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane::HermiteCurve
{
    // Valuta un punto della cubica usando i quattro vincoli agli estremi: due posizioni e due
    // derivate.
    glm::vec2 evaluate(const Knot& start, const Knot& end, float t)
    {
        validate(start);
        validate(end);
        validateParameter(t);
        // Riusa t² e t³ invece di ricalcolare le stesse potenze nelle quattro basi polinomiali.
        const float t2 = t * t;
        const float t3 = t2 * t;
        // h00 pesa P0: vale 1 all'inizio e 0 alla fine, con derivata nulla a entrambi gli estremi.
        const float h00 = 2.0f * t3 - 3.0f * t2 + 1.0f;
        // h10 pesa T0: si annulla agli estremi ma ha derivata 1 in t=0 e 0 in t=1.
        const float h10 = t3 - 2.0f * t2 + t;
        // h01 pesa P1: vale 0 all'inizio e 1 alla fine, con derivata nulla agli estremi.
        const float h01 = -2.0f * t3 + 3.0f * t2;
        // h11 pesa T1: si annulla agli estremi ma ha derivata 0 in t=0 e 1 in t=1.
        const float h11 = t3 - t2;
        // Somma vettoriale pesata: ogni coefficiente scalare moltiplica entrambe le componenti x e y
        // del proprio dato.
        return h00 * start.position + h10 * start.tangent
            + h01 * end.position + h11 * end.tangent;
    }

    // Deriva analiticamente le quattro basi: restituisce H'(t), utile per giustificare tangenti e
    // continuità dei raccordi.
    glm::vec2 derivative(const Knot& start, const Knot& end, float t)
    {
        validate(start);
        validate(end);
        validateParameter(t);
        const float t2 = t * t;
        return (6.0f * t2 - 6.0f * t) * start.position
            + (3.0f * t2 - 4.0f * t + 1.0f) * start.tangent
            + (-6.0f * t2 + 6.0f * t) * end.position
            + (3.0f * t2 - 2.0f * t) * end.tangent;
    }

    // Restituisce knots.size()*samplesPerSegment punti, prima della pulizia del triangolatore. Nessuna
    // chiamata OpenGL.
    std::vector<glm::vec2> sampleClosed(const std::vector<Knot>& knots, unsigned int samplesPerSegment)
    {
        if (knots.size() < 3 || samplesPerSegment < 2)
        {
            throw std::invalid_argument("Hermite: almeno tre nodi e due campioni per tratto richiesti.");
        }
        std::vector<glm::vec2> contour;
        // Controlla il prodotto prima di eseguirlo: evita overflow nel numero totale di campioni da
        // riservare.
        if (knots.size() > contour.max_size() / samplesPerSegment)
        {
            throw std::length_error("Hermite: troppi campioni richiesti.");
        }
        // Prenota la capacità finale per evitare riallocazioni mentre vengono aggiunti i punti; non
        // crea ancora elementi.
        contour.reserve(knots.size() * samplesPerSegment);
        // Ciclo esterno: sceglie il nodo iniziale di ciascun tratto. Il nodo seguente è (i+1) modulo
        // il numero di nodi.
        for (std::size_t i = 0; i < knots.size(); ++i)
        {
            // Ciclo interno: N iterazioni, da sample=0 fino a N-1. Con N=16 valuta 16 parametri per
            // questo tratto.
            for (unsigned int sample = 0; sample < samplesPerSegment; ++sample)
            {
                // Qui t viene inizializzato a ogni iterazione: con N=16 vale 0/16, 1/16, ..., 15/16. I
                // cast evitano la divisione intera. Il punto di t=1 coincide con quello di t=0 del
                // tratto successivo.
                const float t = static_cast<float>(sample) / static_cast<float>(samplesPerSegment);
                // evaluate restituisce il punto H(t); push_back lo conserva nel contorno. Il modulo
                // chiude l'ultimo tratto sul primo nodo.
                contour.push_back(evaluate(knots[i], knots[(i + 1) % knots.size()], t));
            }
        }
        return contour;
    }
}
