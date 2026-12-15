#include "Collision.h"

#include <glm/geometric.hpp>
#include <cmath>

/**
 * Responsabilità: esegue soltanto test geometrici. Game interpreta i risultati per applicare danni,
 * raccogliere rune e disattivare oggetti. Queste funzioni non modificano Scene né chiamano OpenGL.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane::Collision
{
    // Test statico per raccolta e contatto col mago: confronta distanza al quadrato e somma dei raggi
    // al quadrato.
    bool circlesOverlap(const glm::vec2& a, float radiusA, const glm::vec2& b, float radiusB)
    {
        const auto delta = a - b;
        const float combinedRadius = radiusA + radiusB;
        return glm::dot(delta, delta) <= combinedRadius * combinedRadius;
    }

    // Test continuo contro il tunneling: un colpo veloce può attraversare un bersaglio pur non
    // toccandolo agli estremi del frame.
    bool sweptCircles(const glm::vec2& startA, const glm::vec2& endA, float radiusA,
        const glm::vec2& startB, const glm::vec2& endB, float radiusB, float& hitTime)
    {
        // auto deduce glm::dvec2: separation è il vettore iniziale A-B a due componenti double, non un
        // singolo double.
        const auto separation = glm::dvec2{startA} - glm::dvec2{startB};
        // Non è una velocità in unità/secondo: è lo spostamento relativo nell'intervallo. Con t fra 0
        // e 1, la separazione è s+t*v.
        const auto velocity = (glm::dvec2{endA} - glm::dvec2{startA})
            - (glm::dvec2{endB} - glm::dvec2{startB});
        // La somma dei raggi trasforma il contatto fra due cerchi nel contatto di un punto con un
        // cerchio di raggio R.
        const double radius = static_cast<double>(radiusA) + radiusB;
        // c=|s|²-R². Se c<=0 i cerchi si toccano o si sovrappongono già all'inizio: hitTime=0.
        const double c = glm::dot(separation, separation) - radius * radius;
        if (c <= 0.0) { hitTime = 0.0f; return true; }
        // a=|v|². Se il moto relativo è quasi nullo e non c'è sovrapposizione iniziale, non può
        // comparire un nuovo contatto.
        const double a = glm::dot(velocity, velocity);
        if (a <= 1.0e-12) return false;
        // b=2*s·v è il termine lineare ottenuto espandendo |s+t*v|²-R².
        const double b = 2.0 * glm::dot(separation, velocity);
        // Delta=b²-4ac: se negativo la traiettoria relativa non raggiunge la circonferenza; zero
        // rappresenta un contatto tangente.
        const double discriminant = b * b - 4.0 * a * c;
        if (discriminant < 0.0) return false;
        // Si sceglie la radice minore, cioè l'ingresso nel cerchio. La guardia successiva esclude
        // contatti prima o dopo l'intervallo.
        const double t = (-b - std::sqrt(discriminant)) / (2.0 * a);
        if (t < 0.0 || t > 1.0) return false;
        // Il risultato viene scritto nel riferimento di uscita solo in caso di contatto valido; Game
        // confronta i tempi dei diversi bersagli.
        hitTime = static_cast<float>(t);
        return true;
    }
}
