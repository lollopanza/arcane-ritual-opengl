#pragma once

#include <glm/vec2.hpp>

/**
 * Responsabilità: esegue soltanto test geometrici. Game interpreta i risultati per applicare danni,
 * raccogliere rune e disattivare oggetti. Queste funzioni non modificano Scene né chiamano OpenGL.
 *
 * Contatto statico: due cerchi si sovrappongono se dot(A-B,A-B) <= (rA+rB)^2. Il confronto tra
 * quadrati evita il calcolo della radice della distanza.
 *
 * Contatto continuo: s=A0-B0, v=(A1-A0)-(B1-B0), R=rA+rB. Si cerca il primo t in [0,1] per cui
 * |s+t*v|^2=R^2, cioè a*t^2+b*t+c=0 con a=dot(v,v), b=2*dot(s,v), c=dot(s,s)-R^2.
 *
 * t è una frazione dell'intervallo del frame, non un tempo assoluto in secondi. Il moto è
 * approssimato con segmenti lineari; il calcolo in double riduce gli errori nei prodotti e nel
 * discriminante.
 */
namespace arcane::Collision
{
    // Detection only; collecting objects and changing game state belong to Game.
    bool circlesOverlap(const glm::vec2& a, float radiusA, const glm::vec2& b, float radiusB);
    // Linear relative motion over one interval. hitTime is the first contact in [0, 1].
    bool sweptCircles(const glm::vec2& startA, const glm::vec2& endA, float radiusA,
        const glm::vec2& startB, const glm::vec2& endB, float radiusB, float& hitTime);
}
