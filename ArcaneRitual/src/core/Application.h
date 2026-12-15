#pragma once

struct GLFWwindow;

namespace arcane
{
    // Owns GLFW and its window. Future GPU resources must be released before
    // the window is destroyed, while the OpenGL context is still current.
    /**
     * Responsabilità: crea la finestra GLFW e il contesto OpenGL, esegue il ciclo principale e
     * garantisce la chiusura delle risorse. È il punto di collegamento fra sistema operativo, Input,
     * Game, Hud e Renderer.
     *
     * Ordine del frame: eventi -> input -> simulazione -> HUD -> rendering del mondo -> overlay ->
     * presentazione. Game modifica Scene; Renderer legge le istanze aggiornate e invia i comandi alla
     * GPU.
     *
     * Tempo: dt = min(tempoCorrente - tempoPrecedente, MaxDeltaTime). Il limite evita grandi salti
     * dopo una pausa; gli spostamenti usano velocità * dt. Gli shader ricevono invece il tempo
     * trascorso dall'avvio.
     *
     * Durata delle risorse: gli oggetti locali di run() vengono distrutti prima della finestra.
     * Geometry e Shader devono liberare gli oggetti GPU mentre il contesto è ancora corrente. Le
     * copie di Application sono vietate perché duplicare il puntatore non duplicherebbe la finestra.
     */
    class Application final
    {
    public:
        Application() = default;
        ~Application();

        Application(const Application&) = delete;
        Application& operator=(const Application&) = delete;
        Application(Application&&) = delete;
        Application& operator=(Application&&) = delete;

        void run();

    private:
        void initialize();
        static void onFramebufferResize(GLFWwindow* window, int width, int height);

        GLFWwindow* window_ = nullptr;
        bool glfwInitialized_ = false;
        int framebufferWidth_ = 0;
        int framebufferHeight_ = 0;
    };
}
