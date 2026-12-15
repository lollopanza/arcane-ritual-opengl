#include "ShapeGenerator.h"
#include "HermiteCurve.h"
#include "Triangulation.h"

#include <glm/gtc/constants.hpp>
#include <glm/geometric.hpp>

#include <cmath>
#include <limits>
#include <stdexcept>

namespace
{
    // Costruisce un tratto spesso come quad: richiede estremi distinti perché normalize(end-start) non
    // è definita sul vettore nullo.
    void appendStroke(arcane::MeshData& mesh, glm::vec2 start, glm::vec2 end, float halfThickness)
    {
        const auto direction = glm::normalize(end - start);
        // Ruota la direzione di 90°: (-dy,dx). Moltiplicare per il semispessore fornisce l'offset
        // laterale dei quattro vertici.
        const glm::vec2 normal{-direction.y * halfThickness, direction.x * halfThickness};
        // Gli indici del nuovo quad partono dal numero di vertici già nella mesh; l'offset evita di
        // riferirsi ai tratti precedenti.
        const auto offset = static_cast<std::uint32_t>(mesh.vertices.size());
        mesh.vertices.insert(mesh.vertices.end(),
            {start - normal, end - normal, end + normal, start + normal});
        mesh.indices.insert(mesh.indices.end(),
            {offset, offset + 1, offset + 2, offset, offset + 2, offset + 3});
    }
}

/**
 * Responsabilità: costruisce MeshData locali sulla CPU per Game, Player, Ritual e i renderer. Non
 * crea direttamente buffer OpenGL; posizione e dimensione delle copie dipendono dalle matrici delle
 * istanze.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane::ShapeGenerator
{
    // Quattro vertici a ±larghezza/2 e ±altezza/2 mantengono il centro nell'origine. La diagonale 0-2
    // suddivide il quad in due triangoli.
    MeshData rectangle(float width, float height)
    {
        if (!std::isfinite(width) || !std::isfinite(height) || width <= 0.0f || height <= 0.0f)
        {
            throw std::invalid_argument("Rettangolo: dimensioni positive e finite richieste.");
        }

        const float halfWidth = width * 0.5f;
        const float halfHeight = height * 0.5f;
        return {
            {{-halfWidth, -halfHeight}, {halfWidth, -halfHeight},
             {halfWidth, halfHeight}, {-halfWidth, halfHeight}},
            {0, 1, 2, 0, 2, 3}
        };
    }

    // Triangolo locale unitario usato per cappello e mantello; le istanze ne determinano dimensione,
    // rotazione e posizione.
    MeshData triangle()
    {
        return {{{0.0f, 0.5f}, {-0.5f, -0.5f}, {0.5f, -0.5f}}, {0, 1, 2}};
    }

    // Dieci nodi Hermite, ciascuno con posizione e tangente. Il valore predefinito di 16 campioni per
    // tratto produce 160 punti prima della pulizia.
    MeshData spirit()
    {
        // Shared tangents at every knot close the dome and scalloped lower edge
        // with C1 continuity. The indentations make this a concave contour.
        const std::vector<HermiteCurve::Knot> knots{
            {{0.0f, 0.60f}, {-0.90f, 0.0f}},
            {{-0.42f, 0.40f}, {-0.55f, -0.75f}},
            {{-0.50f, -0.02f}, {0.0f, -0.80f}},
            {{-0.50f, -0.52f}, {0.32f, -0.10f}},
            {{-0.25f, -0.38f}, {0.45f, 0.0f}},
            {{0.0f, -0.56f}, {0.45f, 0.0f}},
            {{0.25f, -0.38f}, {0.45f, 0.0f}},
            {{0.50f, -0.52f}, {0.32f, 0.10f}},
            {{0.50f, -0.02f}, {0.0f, 0.80f}},
            {{0.42f, 0.40f}, {-0.55f, 0.75f}}
        };
        return Triangulation::triangulate(HermiteCurve::sampleClosed(knots));
    }

    // Otto nodi Hermite producono 128 punti con il campionamento predefinito. Il nodo inferiore in
    // (0,0) permette di ancorare la fiamma allo stoppino.
    MeshData flame()
    {
        // A second closed Hermite silhouette, separate from the spirit mesh.
        // The lower knot anchors the flame to the wick at local (0, 0).
        const std::vector<HermiteCurve::Knot> knots{
            {{0.0f, 0.0f}, {-0.55f, 0.0f}},
            {{-0.34f, 0.12f}, {-0.25f, 0.35f}},
            {{-0.28f, 0.48f}, {0.35f, 0.50f}},
            {{-0.06f, 0.74f}, {0.20f, 0.48f}},
            {{0.05f, 1.0f}, {0.10f, 0.0f}},
            {{0.23f, 0.55f}, {0.30f, -0.80f}},
            {{0.36f, 0.18f}, {-0.15f, -0.60f}},
            {{0.20f, 0.02f}, {-0.45f, -0.05f}}
        };
        return Triangulation::triangulate(HermiteCurve::sampleClosed(knots));
    }

    // Il simbolo è formato da cinque tratti indipendenti. Ogni tratto è un quad convesso con due
    // triangoli, anche quando i tratti si sovrappongono.
    MeshData rune()
    {
        MeshData mesh;
        const auto stroke = [&mesh](glm::vec2 start, glm::vec2 end)
        {
            appendStroke(mesh, start, end, 0.045f);
        };
        // Each stroke is its own convex quad; no fan over a concave contour.
        stroke({0.0f, 0.5f}, {0.32f, 0.0f});
        stroke({0.32f, 0.0f}, {0.0f, -0.5f});
        stroke({0.0f, -0.5f}, {-0.32f, 0.0f});
        stroke({-0.32f, 0.0f}, {0.0f, 0.5f});
        stroke({0.0f, -0.68f}, {0.0f, 0.68f});
        return mesh;
    }

    // Cinque punti su raggio unitario: theta_i=pi/2+2*pi*i/5. Il primo punto è in alto e gli altri
    // avanzano in senso antiorario.
    std::array<glm::vec2, 5> pentacleVertices()
    {
        std::array<glm::vec2, 5> points{};
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            const float angle = glm::half_pi<float>() + glm::two_pi<float>()
                * static_cast<float>(i) / static_cast<float>(points.size());
            points[i] = {std::cos(angle), std::sin(angle)};
        }
        return points;
    }

    // Collega i punti i e (i+2)%5 per la stella; aggiunge una corona circolare con due vertici per
    // settore e due triangoli per settore.
    MeshData pentacle()
    {
        MeshData mesh;
        const auto points = pentacleVertices();
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            // Crossing strokes are independent quads, not a self-intersecting
            // polygon passed to the simple-contour triangulator.
            appendStroke(mesh, points[i], points[(i + 2) % points.size()], 0.0125f);
        }
        constexpr unsigned int segments = 96;
        const auto offset = static_cast<std::uint32_t>(mesh.vertices.size());
        for (unsigned int i = 0; i < segments; ++i)
        {
            const float angle = glm::two_pi<float>() * static_cast<float>(i) / segments;
            const glm::vec2 radial{std::cos(angle), std::sin(angle)};
            mesh.vertices.push_back(radial * 1.10f);
            mesh.vertices.push_back(radial * 1.075f);
            const auto current = offset + i * 2;
            const auto next = offset + ((i + 1) % segments) * 2;
            mesh.indices.insert(mesh.indices.end(),
                {current, next, next + 1, current, next + 1, current + 1});
        }
        return mesh;
    }

    // Per N settori genera un centro, N vertici circolari e N triangoli: il modulo chiude l'ultimo
    // settore sul primo.
    MeshData circle(float radius, unsigned int segments)
    {
        if (!std::isfinite(radius) || radius <= 0.0f || segments < 3
            || segments == std::numeric_limits<unsigned int>::max())
        {
            throw std::invalid_argument("Cerchio: raggio positivo e finito, almeno tre segmenti.");
        }

        MeshData mesh;
        mesh.vertices.reserve(static_cast<std::size_t>(segments) + 1);
        mesh.indices.reserve(static_cast<std::size_t>(segments) * 3);
        mesh.vertices.emplace_back(0.0f, 0.0f);
        for (unsigned int i = 0; i < segments; ++i)
        {
            const float angle = glm::two_pi<float>() * static_cast<float>(i) / static_cast<float>(segments);
            mesh.vertices.emplace_back(radius * std::cos(angle), radius * std::sin(angle));

            // A fan is valid here because the sampled circle is convex.
            mesh.indices.push_back(0);
            mesh.indices.push_back(i + 1);
            mesh.indices.push_back((i + 1) % segments + 1);
        }
        return mesh;
    }
}
