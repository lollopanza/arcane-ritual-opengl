#include "Triangulation.h"

#include <glm/geometric.hpp>
#include <algorithm>
#include <cmath>
#include <limits>
#include <numeric>
#include <stdexcept>

namespace
{
    // Work in normalized double coordinates so tolerances do not depend on units.
    constexpr double Epsilon = 1.0e-9;
    /**
     * Coppia di coordinate del triangolatore: original conserva la posizione da restituire nella
     * mesh; normalized è una dvec2 usata per orientamento, intersezioni e tolleranze numeriche.
     */
    struct Point
    {
        glm::vec2 original;
        glm::dvec2 normalized;
    };

    // Determinante 2D di AB e AC: positivo per svolta antioraria, negativo per oraria, circa zero per
    // allineamento.
    double cross(glm::dvec2 a, glm::dvec2 b, glm::dvec2 c)
    {
        const auto ab = b - a;
        const auto ac = c - a;
        return ab.x * ac.y - ab.y * ac.x;
    }

    // Due punti sono considerati coincidenti se la distanza al quadrato è entro Epsilon².
    bool samePoint(glm::dvec2 a, glm::dvec2 b)
    {
        const auto delta = a - b;
        return glm::dot(delta, delta) <= Epsilon * Epsilon;
    }

    // Richiede collinearità e posizione fra gli estremi: (p-a)·(p-b)<=0 nel caso ideale.
    bool onSegment(glm::dvec2 a, glm::dvec2 b, glm::dvec2 p)
    {
        return std::abs(cross(a, b, p)) <= Epsilon
            && glm::dot(p - a, p - b) <= Epsilon;
    }

    // Controlla estremi su lati opposti delle rette e anche contatti collineari: i tocchi fra bordi
    // non adiacenti non sono ammessi.
    bool intersects(glm::dvec2 a, glm::dvec2 b, glm::dvec2 c, glm::dvec2 d)
    {
        const double ac = cross(a, b, c);
        const double ad = cross(a, b, d);
        const double ca = cross(c, d, a);
        const double cb = cross(c, d, b);
        const bool oppositeAB = (ac > Epsilon && ad < -Epsilon) || (ac < -Epsilon && ad > Epsilon);
        const bool oppositeCD = (ca > Epsilon && cb < -Epsilon) || (ca < -Epsilon && cb > Epsilon);
        return (oppositeAB && oppositeCD) || onSegment(a, b, c) || onSegment(a, b, d)
            || onSegment(c, d, a) || onSegment(c, d, b);
    }

    // Con triangolo antiorario, un punto interno sta nel semipiano sinistro di ciascun lato. La
    // tolleranza include il bordo.
    bool inTriangle(glm::dvec2 a, glm::dvec2 b, glm::dvec2 c, glm::dvec2 p)
    {
        return cross(a, b, p) >= -Epsilon && cross(b, c, p) >= -Epsilon
            && cross(c, a, p) >= -Epsilon;
    }
}

/**
 * Responsabilità: riempie un contorno semplice, anche concavo, con triangoli mediante ear clipping.
 * ShapeGenerator passa il contorno Hermite; Geometry riceve la MeshData risultante. Non supporta fori
 * né contorni che si intersecano.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane::Triangulation
{
    // Prepara e valida il contorno, poi stacca un triangolo valido per iterazione fino all'ultimo
    // triangolo.
    MeshData triangulate(const std::vector<glm::vec2>& contour)
    {
        if (contour.size() < 3 || contour.size() > std::numeric_limits<std::uint32_t>::max())
        {
            throw std::invalid_argument("Triangulation: numero di vertici non valido.");
        }
        glm::dvec2 minimum{std::numeric_limits<double>::max()};
        glm::dvec2 maximum{std::numeric_limits<double>::lowest()};
        for (const auto& vertex : contour)
        {
            if (!std::isfinite(vertex.x) || !std::isfinite(vertex.y))
            {
                throw std::invalid_argument("Triangulation: coordinate non finite.");
            }
            minimum = glm::min(minimum, glm::dvec2{vertex});
            maximum = glm::max(maximum, glm::dvec2{vertex});
        }
        // La massima estensione del bounding box dà una scala comune ai due assi; una scala nulla
        // indica un contorno collassato.
        const double scale = std::max(maximum.x - minimum.x, maximum.y - minimum.y);
        if (scale <= 0.0) throw std::invalid_argument("Triangulation: contorno senza estensione.");

        std::vector<Point> points;
        for (const auto& vertex : contour)
        {
            // Trasla rispetto al minimo e divide per una sola scala: preserva forma e orientamento
            // mentre rende utilizzabile una tolleranza comune.
            const glm::dvec2 normalized = (glm::dvec2{vertex} - minimum) / scale;
            if (points.empty() || !samePoint(points.back().normalized, normalized))
            {
                points.push_back({vertex, normalized});
            }
        }
        if (points.size() > 1 && samePoint(points.front().normalized, points.back().normalized)) points.pop_back();

        // Ripete la pulizia perché rimuovere un punto collineare può rendere ridondante un nuovo
        // vicino.
        bool removed = true;
        while (removed && points.size() >= 3)
        {
            removed = false;
            for (std::size_t i = 0; i < points.size(); ++i)
            {
                if (onSegment(points[(i + points.size() - 1) % points.size()].normalized,
                    points[(i + 1) % points.size()].normalized, points[i].normalized))
                {
                    points.erase(points.begin() + static_cast<std::ptrdiff_t>(i));
                    removed = true;
                    break;
                }
            }
        }
        if (points.size() < 3) throw std::invalid_argument("Triangulation: contorno degenere.");

        // Reject self intersections and non-adjacent touching edges before clipping.
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            const auto nextI = (i + 1) % points.size();
            for (std::size_t j = i + 1; j < points.size(); ++j)
            {
                const auto nextJ = (j + 1) % points.size();
                if (nextI == j || nextJ == i) continue;
                if (intersects(points[i].normalized, points[nextI].normalized,
                    points[j].normalized, points[nextJ].normalized))
                {
                    throw std::invalid_argument("Triangulation: il contorno deve essere semplice e senza intersezioni.");
                }
            }
        }

        // Formula shoelace: la somma x_i*y_(i+1)-y_i*x_(i+1) restituisce due volte l'area orientata.
        double areaTwice = 0.0;
        for (std::size_t i = 0; i < points.size(); ++i)
        {
            const auto a = points[i].normalized;
            const auto b = points[(i + 1) % points.size()].normalized;
            areaTwice += a.x * b.y - a.y * b.x;
        }
        if (std::abs(areaTwice) <= Epsilon) throw std::invalid_argument("Triangulation: area nulla.");
        // Inverte il contorno orario: i successivi test di convessità e appartenenza assumono verso
        // antiorario.
        if (areaTwice < 0.0) std::reverse(points.begin(), points.end());

        MeshData mesh;
        // La mesh mantiene le coordinate originali; solo i test geometrici usano quelle normalizzate.
        for (const auto& point : points) mesh.vertices.push_back(point.original);
        std::vector<std::uint32_t> remaining(points.size());
        // Inizializza gli indici ancora attivi a 0,1,...,N-1. Rimuovere da remaining non cambia gli
        // indici dei vertici nella mesh.
        std::iota(remaining.begin(), remaining.end(), 0u);
        // Un poligono semplice di N vertici viene suddiviso in N-2 triangoli, quindi servono 3*(N-2)
        // indici.
        mesh.indices.reserve((points.size() - 2) * 3);
        // Cerca un orecchio fra i vertici ancora nel contorno, non fra quelli già eliminati.
        while (remaining.size() > 3)
        {
            bool foundEar = false;
            for (std::size_t i = 0; i < remaining.size(); ++i)
            {
                const auto a = remaining[(i + remaining.size() - 1) % remaining.size()];
                const auto b = remaining[i];
                const auto c = remaining[(i + 1) % remaining.size()];
                // Scarta angoli concavi o quasi piatti: un orecchio valido deve avere area orientata
                // positiva.
                if (cross(points[a].normalized, points[b].normalized, points[c].normalized) <= Epsilon) continue;
                bool containsVertex = false;
                for (const auto index : remaining)
                {
                    // I tre vertici del candidato non contano come punti che lo occupano; vengono
                    // controllati soltanto gli altri.
                    if (index == a || index == b || index == c) continue;
                    if (inTriangle(points[a].normalized, points[b].normalized, points[c].normalized, points[index].normalized))
                    {
                        containsVertex = true;
                        break;
                    }
                }
                // Un triangolo che contiene altri vertici non può essere staccato senza attraversare o
                // coprire parti del poligono.
                if (containsVertex) continue;
                mesh.indices.insert(mesh.indices.end(), {a, b, c});
                // Elimina soltanto il vertice centrale dell'orecchio dalla frontiera; il triangolo
                // appena prodotto resta nella mesh.
                remaining.erase(remaining.begin() + static_cast<std::ptrdiff_t>(i));
                foundEar = true;
                break;
            }
            // La mancanza di avanzamento segnala un contorno numericamente problematico o non valido,
            // invece di lasciare un ciclo infinito.
            if (!foundEar) throw std::invalid_argument("Triangulation: nessun orecchio valido nel contorno.");
        }
        if (cross(points[remaining[0]].normalized, points[remaining[1]].normalized,
            points[remaining[2]].normalized) <= Epsilon)
        {
            throw std::invalid_argument("Triangulation: triangolo finale degenere.");
        }
        mesh.indices.insert(mesh.indices.end(), remaining.begin(), remaining.end());
        mesh.validate();
        return mesh;
    }
}
