#pragma once

#include "Geometry.h"
#include "Shader.h"

namespace arcane
{
    // Owns the background program and a static quad in clip coordinates.
    /**
     * Responsabilità: disegna lo sfondo procedurale prima delle istanze della scena. Renderer lo
     * chiama; Shader possiede il programma background e Geometry possiede il quad statico. Non legge
     * input o stato della partita.
     *
     * Il quad largo e alto 2 copre [-1,1] su entrambi gli assi di clip. Il vertex shader ricostruisce
     * pMondo = inversa(P) * pClip e passa le coordinate al fragment shader tramite interpolazione. La
     * proiezione ortografica mantiene w=1, quindi non serve una divisione prospettica.
     *
     * worldHeight è la dimensione verticale di riferimento del mondo, non l'altezza in pixel del
     * viewport. Serve a normalizzare le coordinate per i motivi procedurali. elapsedSeconds alimenta
     * le variazioni temporali calcolate nello shader.
     *
     * Principi del fragment shader: p=pMondo/worldHeight, r²=dot(p,p), alone=exp(-4*r²). La caduta
     * gaussiana illumina il centro; seno e coseno modulano colore e foschia, mentre smoothstep sfuma
     * l'oscuramento ai bordi. L'emissione dello sfondo resta nulla.
     *
     * Il disegno usa un'unica mesh e un unico programma: le variazioni di colore del fondo vengono
     * calcolate per frammento sulla GPU, senza rigenerare vertici o caricare immagini a ogni frame.
     */
    class BackgroundRenderer final
    {
    public:
        // shaderDirectory individua i due sorgenti GLSL; worldHeight stabilisce la scala di
        // riferimento dei motivi del fondo.
        BackgroundRenderer(const std::filesystem::path& shaderDirectory, float worldHeight);
        // inverseProjection è P^-1 calcolata da Renderer; elapsedSeconds è il tempo assoluto
        // trascorso, espresso in secondi.
        void render(const glm::mat4& inverseProjection, float elapsedSeconds);

    private:
        // Programma background.vert + background.frag; viene compilato una volta e riusato a ogni
        // frame.
        Shader shader_;
        // Quad a schermo intero: il frammento viene generato su tutta l'area del viewport.
        Geometry quad_;
        // Altezza di riferimento del mondo conservata fra i frame: non coincide necessariamente con i
        // pixel della finestra.
        float worldHeight_;
    };
}
