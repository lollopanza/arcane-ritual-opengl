#pragma once

#include "Shader.h"
#include "Geometry.h"
#include <array>

namespace arcane
{
    // Two full-size HDR attachments, two half-size blur targets, one shared quad.
    /**
     * Responsabilità: raccoglie il mondo in texture HDR, calcola il bloom e compone l'immagine
     * finale. Renderer racchiude il disegno della scena fra begin() e finish(); l'HUD viene disegnato
     * dopo questi passaggi.
     *
     * Il framebuffer della scena ha due attachment RGBA16F a piena risoluzione: colore ed emissione.
     * Due texture a mezza risoluzione si alternano nel blur; il formato float conserva valori
     * luminosi superiori a 1.
     *
     * Il filtro sfoca prima lungo X e poi lungo Y: ogni risultato è una somma pesata dei campioni
     * vicini. Sei passaggi alternati realizzano tre coppie orizzontale/verticale. Separare il filtro
     * 2D riduce il numero di letture texture.
     *
     * Il ping-pong legge una texture e scrive sull'altra, evitando di campionare il target che si sta
     * modificando. Dopo sei passaggi il risultato è nella texture 0. Il compositore combina scena,
     * bloom e feedback del danno.
     *
     * Framebuffer e viewport vengono ripristinati per la composizione; il blending viene riattivato
     * prima dell'overlay. Le texture vengono riallocate soltanto quando cambiano le dimensioni del
     * framebuffer.
     */
    class PostProcessor final
    {
    public:
        explicit PostProcessor(const std::filesystem::path& shaderDirectory);
        ~PostProcessor();
        PostProcessor(const PostProcessor&) = delete;
        PostProcessor& operator=(const PostProcessor&) = delete;

        void begin(int width, int height, const glm::vec4& clearColor);
        void finish(float damageIntensity, float bloomStrength = 0.65f);

    private:
        void resize(int width, int height);
        void restoreTarget() const;
        Shader extractShader_;
        Shader blurShader_;
        Shader compositeShader_;
        Geometry quad_;
        unsigned int sceneFramebuffer_ = 0;
        // Indice 0: colore HDR. Indice 1: emissione usata per estrarre il bloom.
        std::array<unsigned int, 2> sceneTextures_{};
        // Due target alternati per il filtro: ciascuno ha la propria texture a mezza risoluzione.
        std::array<unsigned int, 2> blurFramebuffers_{};
        std::array<unsigned int, 2> blurTextures_{};
        int width_ = 0, height_ = 0, blurWidth_ = 0, blurHeight_ = 0;
        // Stato del chiamante da ripristinare: lettura e scrittura possono riferirsi a framebuffer
        // diversi.
        int previousDrawFramebuffer_ = 0, previousReadFramebuffer_ = 0;
    };
}
