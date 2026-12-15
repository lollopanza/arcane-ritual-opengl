#include "PostProcessor.h"
#include "ShapeGenerator.h"

#include <glad/gl.h>
#include <algorithm>
#include <stdexcept>

namespace
{
    // Alloca lo storage HDR; nullptr non carica pixel dalla CPU. GL_LINEAR interpola i campioni,
    // CLAMP_TO_EDGE impedisce di leggere dal lato opposto ai bordi.
    void allocateTexture(unsigned int texture, int width, int height)
    {
        glBindTexture(GL_TEXTURE_2D, texture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, width, height, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    }

    // Un framebuffer deve avere attachment compatibili prima di essere usato: glCheckFramebufferStatus
    // verifica questa condizione nel driver.
    void requireComplete()
    {
        const auto status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (status != GL_FRAMEBUFFER_COMPLETE)
            throw std::runtime_error("Framebuffer bloom incompleto: " + std::to_string(status));
    }
}

/**
 * Responsabilità: raccoglie il mondo in texture HDR, calcola il bloom e compone l'immagine finale.
 * Renderer racchiude il disegno della scena fra begin() e finish(); l'HUD viene disegnato dopo questi
 * passaggi.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Crea programmi, quad e identificatori delle risorse. La memoria delle texture viene allocata al
    // primo begin() o a un resize.
    PostProcessor::PostProcessor(const std::filesystem::path& directory)
        : extractShader_(directory / "postprocess.vert", directory / "bloom_extract.frag"),
          blurShader_(directory / "postprocess.vert", directory / "bloom_blur.frag"),
          compositeShader_(directory / "postprocess.vert", directory / "postprocess.frag"),
          quad_(ShapeGenerator::rectangle(2.0f, 2.0f))
    {
        glGenFramebuffers(1, &sceneFramebuffer_);
        glGenTextures(2, sceneTextures_.data());
        glGenFramebuffers(2, blurFramebuffers_.data());
        glGenTextures(2, blurTextures_.data());
    }

    // Libera framebuffer e texture; i membri Shader e Geometry liberano automaticamente le proprie
    // risorse dopo il corpo del distruttore.
    PostProcessor::~PostProcessor()
    {
        glDeleteFramebuffers(1, &sceneFramebuffer_);
        glDeleteFramebuffers(2, blurFramebuffers_.data());
        glDeleteTextures(2, sceneTextures_.data());
        glDeleteTextures(2, blurTextures_.data());
    }

    // Ripristina separatamente i framebuffer di disegno e lettura, poi riporta il viewport alle
    // dimensioni piene.
    void PostProcessor::restoreTarget() const
    {
        glBindFramebuffer(GL_DRAW_FRAMEBUFFER, static_cast<unsigned int>(previousDrawFramebuffer_));
        glBindFramebuffer(GL_READ_FRAMEBUFFER, static_cast<unsigned int>(previousReadFramebuffer_));
        glViewport(0, 0, width_, height_);
    }

    // Rialloca gli attachment al cambio di dimensioni; i target del blur hanno metà risoluzione per
    // ridurre il costo dei campionamenti.
    void PostProcessor::resize(int width, int height)
    {
        if (width == width_ && height == height_) return;
        // (dimensione+1)/2 arrotonda per eccesso; max(1,...) mantiene valida anche una finestra larga
        // o alta un solo pixel.
        const int halfWidth = std::max(1, (width + 1) / 2);
        const int halfHeight = std::max(1, (height + 1) / 2);
        try
        {
            glBindFramebuffer(GL_FRAMEBUFFER, sceneFramebuffer_);
            for (unsigned int i = 0; i < sceneTextures_.size(); ++i)
            {
                allocateTexture(sceneTextures_[i], width, height);
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0 + i,
                    GL_TEXTURE_2D, sceneTextures_[i], 0);
            }
            // MRT: il fragment shader può scrivere colore alla location 0 ed emissione alla location 1
            // nello stesso draw.
            const GLenum attachments[]{GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
            glDrawBuffers(2, attachments);
            requireComplete();
            for (std::size_t i = 0; i < blurTextures_.size(); ++i)
            {
                allocateTexture(blurTextures_[i], halfWidth, halfHeight);
                glBindFramebuffer(GL_FRAMEBUFFER, blurFramebuffers_[i]);
                glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
                    GL_TEXTURE_2D, blurTextures_[i], 0);
                glDrawBuffer(GL_COLOR_ATTACHMENT0);
                requireComplete();
            }
        }
        catch (...)
        {
            restoreTarget();
            throw;
        }
        width_ = width; height_ = height;
        blurWidth_ = halfWidth; blurHeight_ = halfHeight;
        glBindTexture(GL_TEXTURE_2D, 0);
    }

    // Memorizza il target chiamante e prepara i due attachment prima del rendering del mondo.
    void PostProcessor::begin(int width, int height, const glm::vec4& clearColor)
    {
        if (width <= 0 || height <= 0)
            throw std::invalid_argument("PostProcessor: framebuffer positivo richiesto.");
        glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &previousDrawFramebuffer_);
        glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousReadFramebuffer_);
        glActiveTexture(GL_TEXTURE0);
        resize(width, height);
        glBindFramebuffer(GL_FRAMEBUFFER, sceneFramebuffer_);
        glViewport(0, 0, width, height);
        // Il mondo e l'overlay richiedono blending per gli oggetti trasparenti; finish() lo riattiva
        // dopo i passaggi di filtro.
        glEnable(GL_BLEND);
        const float color[]{clearColor.r, clearColor.g, clearColor.b, clearColor.a};
        const float black[]{0.0f, 0.0f, 0.0f, 0.0f};
        glClearBufferfv(GL_COLOR, 0, color);
        // L'emissione parte da nero trasparente, indipendentemente dal colore con cui viene pulita
        // l'immagine della scena.
        glClearBufferfv(GL_COLOR, 1, black);
    }

    // Tre fasi: estrazione dell'emissione, blur a ping-pong, composizione a piena risoluzione.
    void PostProcessor::finish(float damageIntensity, float bloomStrength)
    {
        // Ogni passaggio deve sostituire il contenuto del target, senza miscelarlo con il frame o
        // passaggio precedente.
        glDisable(GL_BLEND);
        glViewport(0, 0, blurWidth_, blurHeight_);
        glBindFramebuffer(GL_FRAMEBUFFER, blurFramebuffers_[0]);
        extractShader_.use();
        // Il sampler contiene 0, numero dell'unità texture; sceneTextures_[1] è invece l'ID
        // dell'oggetto emissivo associato a quell'unità.
        extractShader_.setInt("uEmission", 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, sceneTextures_[1]);
        quad_.draw();

        blurShader_.use();
        blurShader_.setInt("uImage", 0);
        // Sei passaggi alternano X e Y. Con partenza in texture 0, l'ultimo risultato torna nella
        // texture 0.
        for (unsigned int pass = 0; pass < 6; ++pass)
        {
            // source e destination sono sempre diversi: si evita di leggere e scrivere la stessa
            // immagine durante il draw.
            const unsigned int source = pass % 2;
            const unsigned int destination = (pass + 1) % 2;
            glBindFramebuffer(GL_FRAMEBUFFER, blurFramebuffers_[destination]);
            glBindTexture(GL_TEXTURE_2D, blurTextures_[source]);
            // Uno spostamento di 1/larghezza o 1/altezza nelle UV equivale a un texel. Le componenti
            // distinguono filtro orizzontale e verticale.
            blurShader_.setVec4("uStep", pass % 2 == 0
                ? glm::vec4{1.0f / blurWidth_, 0.0f, 0.0f, 0.0f}
                : glm::vec4{0.0f, 1.0f / blurHeight_, 0.0f, 0.0f});
            quad_.draw();
        }
        restoreTarget();
        compositeShader_.use();
        // Il compositore legge scena dall'unità 0 e bloom dall'unità 1; entrambe devono essere
        // associate prima del draw finale.
        compositeShader_.setInt("uScene", 0);
        compositeShader_.setInt("uBloom", 1);
        compositeShader_.setFloat("uBloomStrength", std::clamp(bloomStrength, 0.0f, 2.0f));
        compositeShader_.setFloat("uDamage", std::clamp(damageIntensity, 0.0f, 1.0f));
        glBindTexture(GL_TEXTURE_2D, sceneTextures_[0]);
        glActiveTexture(GL_TEXTURE1);
        glBindTexture(GL_TEXTURE_2D, blurTextures_[0]);
        quad_.draw();
        glBindTexture(GL_TEXTURE_2D, 0);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, 0);
        glEnable(GL_BLEND);
    }
}
