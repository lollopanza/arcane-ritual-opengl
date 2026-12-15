#pragma once

#include "Shader.h"
#include "BackgroundRenderer.h"
#include "PostProcessor.h"
#include <glm/vec2.hpp>

namespace arcane
{
    class Scene;

    /**
     * Responsabilità: converte Scene in un'immagine. Application gli passa dimensioni del
     * framebuffer, tempo e intensità del danno; usa Shader, Geometry, BackgroundRenderer e
     * PostProcessor senza decidere le regole di gioco.
     *
     * La proiezione ortografica mappa il mondo nel volume di clip. resize() espande l'asse necessario
     * a mantenere proporzioni e arena visibile: il rapporto dell'area proiettata coincide con
     * width/height del framebuffer.
     *
     * Il disegno 2D segue l'ordine del pittore: sfondo, Ground, World, Effects. Con il depth test
     * disabilitato gli oggetti successivi coprono i precedenti. Per RGB, il blending usa C =
     * Cs*alphaS + Cd*(1-alphaS).
     *
     * Il mondo viene disegnato nei target HDR e composto con il bloom; l'HUD viene disegnato dopo,
     * con proiezione schermo e origine in alto a sinistra, per mantenere nitidi caratteri e
     * indicatori.
     */
    class Renderer final
    {
    public:
        Renderer(const std::filesystem::path& shaderDirectory, float worldWidth, float worldHeight);
        // Disegna il mondo e il post processing; framebufferWidth/Height sono pixel reali,
        // elapsedSeconds alimenta gli shader.
        void render(const Scene& scene, int framebufferWidth, int framebufferHeight,
            const glm::vec4& clearColor, float elapsedSeconds, float damageIntensity = 0.0f);
        // Disegna la scena HUD dopo gli effetti; canvasSize indica dimensioni logiche, distinte dai
        // pixel del framebuffer.
        void renderOverlay(const Scene& overlay, int framebufferWidth, int framebufferHeight,
            const glm::vec2& canvasSize);

    private:
        void resize(int framebufferWidth, int framebufferHeight);

        Shader basicShader_;
        Shader flameShader_;
        Shader spiritShader_;
        Shader ritualShader_;
        Shader shockwaveShader_;
        BackgroundRenderer background_;
        PostProcessor postProcessor_;
        // P: trasforma coordinate del mondo in clip preservando il rapporto d'aspetto.
        glm::mat4 projection_{1.0f};
        // P^-1: consente allo sfondo di risalire dalle coordinate di clip a quelle del mondo.
        glm::mat4 inverseProjection_{1.0f};
        float worldWidth_;
        float worldHeight_;
        int framebufferWidth_ = 0;
        int framebufferHeight_ = 0;
    };
}
