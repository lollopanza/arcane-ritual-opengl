#include "Renderer.h"
#include "scene/Scene.h"

#include <glad/gl.h>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <stdexcept>

/**
 * Responsabilità: converte Scene in un'immagine. Application gli passa dimensioni del framebuffer,
 * tempo e intensità del danno; usa Shader, Geometry, BackgroundRenderer e PostProcessor senza
 * decidere le regole di gioco.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Compila i programmi una volta e configura il disegno 2D: trasparenze ordinate, senza test di
    // profondità o eliminazione delle facce.
    Renderer::Renderer(const std::filesystem::path& shaderDirectory, float worldWidth, float worldHeight)
        : basicShader_(shaderDirectory / "basic.vert", shaderDirectory / "basic.frag"),
          flameShader_(shaderDirectory / "flame.vert", shaderDirectory / "flame.frag"),
          spiritShader_(shaderDirectory / "effect.vert", shaderDirectory / "spirit.frag"),
          ritualShader_(shaderDirectory / "effect.vert", shaderDirectory / "ritual.frag"),
          shockwaveShader_(shaderDirectory / "effect.vert", shaderDirectory / "shockwave.frag"),
          background_(shaderDirectory, worldHeight),
          postProcessor_(shaderDirectory),
          worldWidth_(worldWidth), worldHeight_(worldHeight)
    {
        if (!std::isfinite(worldWidth_) || !std::isfinite(worldHeight_)
            || worldWidth_ <= 0.0f || worldHeight_ <= 0.0f)
        {
            throw std::invalid_argument("Renderer: dimensioni del mondo positive e finite richieste.");
        }

        glDisable(GL_DEPTH_TEST);
        glDisable(GL_CULL_FACE);
        glEnable(GL_BLEND);
        // Per RGB, miscela sorgente e destinazione usando alphaS e 1-alphaS; l'ordine di disegno è
        // quindi significativo.
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    // Aggiorna viewport e proiezione solo al cambio di dimensioni. render() esclude in anticipo
    // framebuffer nulli o minimizzati.
    void Renderer::resize(int width, int height)
    {
        if (width == framebufferWidth_ && height == framebufferHeight_) return;

        framebufferWidth_ = width;
        framebufferHeight_ = height;
        glViewport(0, 0, width, height);

        // La divisione in float produce width/height reale. La proiezione deve avere lo stesso
        // rapporto per non deformare cerchi e personaggi.
        const float aspect = static_cast<float>(width) / static_cast<float>(height);
        float halfWidth = worldWidth_ * 0.5f;
        float halfHeight = worldHeight_ * 0.5f;
        // Expand the visible world on one axis: shapes keep their proportions
        // and the entire reference arena remains visible at every window aspect.
        if (aspect > worldWidth_ / worldHeight_) halfWidth = halfHeight * aspect;
        else halfHeight = halfWidth / aspect;

        // Mappa il rettangolo visibile del mondo in [-1,1] di clip. In 2D i vertici sono sul piano
        // z=0.
        projection_ = glm::ortho(-halfWidth, halfWidth, -halfHeight, halfHeight, -1.0f, 1.0f);
        // L'inversa ricostruisce coordinate del mondo da quelle di clip; viene passata allo sfondo
        // procedurale.
        inverseProjection_ = glm::inverse(projection_);
    }

    // Disegna la Scene dell'HUD direttamente dopo il compositore: testo e icone non attraversano il
    // filtro bloom.
    void Renderer::renderOverlay(const Scene& overlay, int width, int height, const glm::vec2& canvasSize)
    {
        if (width <= 0 || height <= 0) return;
        glViewport(0, 0, width, height);
        basicShader_.use();
        basicShader_.setFloat("uEmission", 0.0f);
        // Invertendo top e bottom si ottiene un asse Y crescente verso il basso, adatto al layout
        // dell'interfaccia.
        basicShader_.setMat4("uProjection", glm::ortho(0.0f, canvasSize.x, canvasSize.y, 0.0f, -1.0f, 1.0f));
        for (const auto& instance : overlay.instances())
        {
            if (!instance.visible) continue;
            basicShader_.setMat4("uModel", instance.model);
            basicShader_.setVec4("uColor", instance.color);
            overlay.geometry(instance.geometry).draw();
        }
        glBindVertexArray(0);
        glUseProgram(0);
#ifndef NDEBUG
        const auto error = glGetError();
        if (error != GL_NO_ERROR)
            throw std::runtime_error("Errore OpenGL durante il rendering HUD: " + std::to_string(error));
#endif
    }

    // Apre il target HDR, disegna sfondo e livelli della scena, poi compone l'immagine sul target
    // precedente.
    void Renderer::render(const Scene& scene, int width, int height, const glm::vec4& clearColor,
        float elapsedSeconds, float damageIntensity)
    {
        if (width <= 0 || height <= 0) return;
        resize(width, height);
        postProcessor_.begin(width, height, clearColor);

        // The opaque background is drawn first; scene instances remain on top.
        background_.render(inverseProjection_, elapsedSeconds);
        // Ground decorations precede all actors, regardless of insertion order.
        // Within a layer the scene retains its painter's order for transparency.
        for (const auto layer : {RenderLayer::Ground, RenderLayer::World, RenderLayer::Effects})
        {
            // Cache del programma già attivo nel livello: cambia shader soltanto quando serve; non
            // riordina gli oggetti trasparenti.
            Shader* currentShader = nullptr;
            for (const auto& instance : scene.instances())
            {
                if (!instance.visible || instance.layer != layer) continue;
                Shader* selected = &basicShader_;
                // Il materiale sceglie il programma GLSL; tutte le istanze continuano a condividere
                // l'interfaccia Geometry per il disegno.
                switch (instance.material)
                {
                case Material::Flame: selected = &flameShader_; break;
                case Material::Spirit: selected = &spiritShader_; break;
                case Material::Ritual: selected = &ritualShader_; break;
                case Material::Shockwave: selected = &shockwaveShader_; break;
                default: break;
                }
                auto& shader = *selected;
                // Proiezione e tempo sono comuni alle istanze che usano lo stesso programma; vengono
                // inviati al cambio di programma.
                if (currentShader != &shader)
                {
                    shader.use();
                    shader.setMat4("uProjection", projection_);
                    if (instance.material == Material::Flame || instance.material == Material::Spirit
                        || instance.material == Material::Ritual) shader.setFloat("uTime", elapsedSeconds);
                    currentShader = &shader;
                }
                // La matrice per istanza completa pClip=P*M*pLocale: gli stessi buffer producono copie
                // in posizioni e dimensioni diverse.
                shader.setMat4("uModel", instance.model);
                shader.setVec4(instance.material == Material::Flame ? "uFlameColor" : "uColor", instance.color);
                switch (instance.material)
                {
                case Material::Basic: shader.setFloat("uEmission", instance.emission); break;
                case Material::Flame: shader.setFloat("uPhase", instance.animationPhase); break;
                case Material::Spirit:
                    shader.setFloat("uPhase", instance.animationPhase);
                    shader.setFloat("uDissolve", instance.effectProgress);
                    break;
                case Material::Ritual:
                case Material::Shockwave: shader.setFloat("uProgress", instance.effectProgress); break;
                }
                scene.geometry(instance.geometry).draw();
            }
        }
        // Compone scena, emissione sfocata e feedback del danno prima dell'overlay.
        postProcessor_.finish(damageIntensity);
        glBindVertexArray(0);
        glUseProgram(0);

#ifndef NDEBUG
        // Controllo diagnostico presente soltanto in Debug: intercetta errori OpenGL accumulati nel
        // passaggio.
        const GLenum error = glGetError();
        if (error != GL_NO_ERROR)
        {
            throw std::runtime_error("Errore OpenGL durante il rendering: " + std::to_string(error));
        }
#endif
    }
}
