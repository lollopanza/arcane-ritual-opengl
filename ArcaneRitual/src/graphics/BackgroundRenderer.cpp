#include "BackgroundRenderer.h"
#include "ShapeGenerator.h"

/**
 * Responsabilità: disegna lo sfondo procedurale prima delle istanze della scena. Renderer lo chiama;
 * Shader possiede il programma background e Geometry possiede il quad statico. Non legge input o
 * stato della partita.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Costruisce le risorse permanenti. Il rettangolo 2x2 è centrato nell'origine, quindi copre le
    // coordinate di clip da -1 a +1.
    BackgroundRenderer::BackgroundRenderer(const std::filesystem::path& shaderDirectory, float worldHeight)
        : shader_(shaderDirectory / "background.vert", shaderDirectory / "background.frag"),
          quad_(ShapeGenerator::rectangle(2.0f, 2.0f)), worldHeight_(worldHeight)
    {
    }

    // Ogni frame attiva il programma, trasferisce i parametri uniform e disegna il quad già presente
    // sulla GPU.
    void BackgroundRenderer::render(const glm::mat4& inverseProjection, float elapsedSeconds)
    {
        // Le uniform successive devono essere impostate sul programma attivo: use() precede ogni
        // invio.
        shader_.use();
        // Il vertex shader applica l'inversa della proiezione; le coordinate del mondo interpolate
        // arrivano poi al fragment shader per calcolare il fondo.
        shader_.setMat4("uInverseProjection", inverseProjection);
        // Normalizza la scala delle coordinate procedurali rispetto al mondo di riferimento.
        shader_.setFloat("uWorldHeight", worldHeight_);
        // Il tempo modifica il colore procedurale senza cambiare la mesh o dipendere dal numero di
        // frame.
        shader_.setFloat("uTime", elapsedSeconds);
        // Avvia la rasterizzazione dei due triangoli; background.frag determina il colore di ciascun
        // frammento.
        quad_.draw();
    }
}
