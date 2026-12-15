#include "Application.h"
#include "GameConfig.h"
#include "Input.h"
#include "graphics/Renderer.h"
#include "scene/Scene.h"
#include "game/Game.h"
#include "ui/Hud.h"

#include <glad/gl.h>
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>
#include <algorithm>
#include <string>

namespace
{
    void onGlfwError(int code, const char* description)
    {
        std::cerr << "GLFW [" << code << "]: " << description << '\n';
    }

}

/**
 * Responsabilità: crea la finestra GLFW e il contesto OpenGL, esegue il ciclo principale e garantisce
 * la chiusura delle risorse. È il punto di collegamento fra sistema operativo, Input, Game, Hud e
 * Renderer.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // La finestra viene distrutta dopo il ritorno da run(): gli oggetti locali che possiedono risorse
    // GPU sono già stati rilasciati.
    Application::~Application()
    {
        if (window_ != nullptr)
        {
            glfwDestroyWindow(window_);
        }
        if (glfwInitialized_)
        {
            glfwTerminate();
        }
    }

    // Richiede OpenGL 3.3 Core, crea la finestra e rende corrente il contesto prima di caricare le
    // funzioni con GLAD.
    void Application::initialize()
    {
        if (glfwInitialized_)
        {
            throw std::logic_error("Application e' gia' inizializzata.");
        }

        glfwSetErrorCallback(onGlfwError);
        if (glfwInit() != GLFW_TRUE)
        {
            throw std::runtime_error("Inizializzazione GLFW non riuscita.");
        }
        glfwInitialized_ = true;

        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, config::OpenGLMajor);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, config::OpenGLMinor);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

        window_ = glfwCreateWindow(config::WindowWidth, config::WindowHeight,
            config::WindowTitle, nullptr, nullptr);
        if (window_ == nullptr)
        {
            throw std::runtime_error(
                "Creazione finestra fallita. Sono necessari driver con OpenGL 3.3 Core.");
        }

        // GLAD can resolve functions only after a context is current on this thread.
        glfwMakeContextCurrent(window_);
        if (gladLoadGL(glfwGetProcAddress) == 0 || !GLAD_GL_VERSION_3_3)
        {
            throw std::runtime_error("Caricamento delle funzioni OpenGL 3.3 non riuscito.");
        }

        // Richiede la sincronizzazione verticale al driver: lo scambio dei buffer viene sincronizzato
        // con il refresh quando supportato.
        glfwSwapInterval(1);
        // Associa this alla finestra: il callback statico potrà recuperare l'Application senza una
        // variabile globale.
        glfwSetWindowUserPointer(window_, this);
        glfwSetFramebufferSizeCallback(window_, onFramebufferResize);

        // Framebuffer dimensions are in pixels and may differ from window dimensions.
        glfwGetFramebufferSize(window_, &framebufferWidth_, &framebufferHeight_);

        std::cout << "OpenGL: " << glGetString(GL_VERSION) << '\n'
                  << "Renderer: " << glGetString(GL_RENDERER) << '\n'
                  << "GLSL: " << glGetString(GL_SHADING_LANGUAGE_VERSION) << '\n'
                  << "WASD: movimento | SPACE: incantesimo | E: rituale al centro con 5 rune | ESC: chiudi\n";
    }

    // Le variabili locali vengono distrutte in ordine inverso alla costruzione, anche in caso di
    // eccezione, mentre il contesto è ancora valido.
    void Application::run()
    {
        initialize();

        // These locals are destroyed on return or exception, before Application's
        // destructor destroys the window/context. Meshes are uploaded only once.
        Renderer renderer{config::ShaderDirectory, config::WorldWidth, config::WorldHeight};
        Scene scene;
        Game game{scene};
        Hud hud;
        const double startTime = glfwGetTime();
        double previousTime = startTime;
        InputHistory inputHistory;
        std::size_t displayedRunes = 0;
        int displayedLives = game.player().lives();
        GameState displayedState = game.state();
        bool displayedInteraction = false;
        const auto updateStatus = [this, &game]()
        {
            const auto progress = std::to_string(game.ritual().collectedRunes()) + "/" + std::to_string(config::RuneCount);
            auto title = std::string{config::WindowTitle} + " | Rune: " + progress
                + " | Vite: " + std::to_string(game.player().lives());
            if (game.state() == GameState::Lost) title += " | SCONFITTA";
            else if (game.state() == GameState::Won) title += " | VITTORIA";
            else if (game.ritual().fullyActivated())
            {
                title += game.ritual().canComplete(game.player().position())
                    ? " | PREMI E PER IL RITUALE" : " | TORNA AL PENTACOLO";
            }
            glfwSetWindowTitle(window_, title.c_str());
            std::cout << title << '\n';
        };
        updateStatus();

        while (glfwWindowShouldClose(window_) == GLFW_FALSE)
        {
            glfwPollEvents();
            const double currentTime = glfwGetTime();
            // Bound recovery after a debugger pause or a blocking window event.
            // Differenza fra letture dell'orologio, limitata a MaxDeltaTime. Si usa float perché le
            // API della simulazione e GLM lavorano in float.
            const float deltaTime = std::min(static_cast<float>(currentTime - previousTime), config::MaxDeltaTime);
            previousTime = currentTime;
            const auto input = Input::poll(window_, inputHistory);
            if (input.closeRequested)
            {
                glfwSetWindowShouldClose(window_, GLFW_TRUE);
            }
            if (glfwWindowShouldClose(window_) == GLFW_TRUE)
            {
                break;
            }

            if (glfwGetWindowAttrib(window_, GLFW_ICONIFIED) == GLFW_TRUE
                || framebufferWidth_ <= 0 || framebufferHeight_ <= 0)
            {
                // Con finestra minimizzata non avanza il tempo della simulazione; il successivo reset
                // dell'orologio evita di recuperare tutta l'attesa con un salto.
                game.update(0.0f, glm::vec2{0.0f}, scene);
                glfwWaitEventsTimeout(0.1);
                previousTime = glfwGetTime();
                continue;
            }

            // Use elapsed seconds rather than frame count. The graphics module
            // receives time explicitly and does not depend on GLFW.
            const float elapsedSeconds = static_cast<float>(currentTime - startTime);
            game.update(deltaTime, input.movement, scene, input.attackPressed, input.ritualPressed);
            const auto collectedRunes = game.ritual().collectedRunes();
            const bool canInteract = game.state() == GameState::Playing
                && game.ritual().canComplete(game.player().position());
            if (collectedRunes != displayedRunes || game.player().lives() != displayedLives
                || game.state() != displayedState || canInteract != displayedInteraction)
            {
                displayedRunes = collectedRunes;
                displayedLives = game.player().lives();
                displayedState = game.state();
                displayedInteraction = canInteract;
                updateStatus();
            }
            // L'HUD legge il risultato della simulazione corrente, così vite, contatori e feedback non
            // arrivano con un frame di ritardo.
            hud.update(deltaTime, game, framebufferWidth_, framebufferHeight_);
            renderer.render(scene, framebufferWidth_, framebufferHeight_, config::ClearColor,
                elapsedSeconds, hud.damageIntensity());
            // L'overlay segue la composizione degli effetti del mondo; il testo resta nitido e sopra
            // gli attori.
            renderer.renderOverlay(hud.scene(), framebufferWidth_, framebufferHeight_, hud.canvasSize());
            // Presenta il back buffer completato: il double buffering evita di mostrare un frame
            // mentre viene ancora disegnato.
            glfwSwapBuffers(window_);
        }
    }

    // Callback statico compatibile con GLFW: recupera l'oggetto dalla finestra e memorizza le
    // dimensioni reali in pixel.
    void Application::onFramebufferResize(GLFWwindow* window, int width, int height)
    {
        auto* application = static_cast<Application*>(glfwGetWindowUserPointer(window));
        application->framebufferWidth_ = width;
        application->framebufferHeight_ = height;
    }
}
