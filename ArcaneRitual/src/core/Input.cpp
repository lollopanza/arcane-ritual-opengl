#include "Input.h"

#include <GLFW/glfw3.h>

/**
 * Responsabilità: traduce i tasti GLFW in richieste di gioco. Application conserva InputHistory tra i
 * frame e passa InputState a Game; Player e Ritual decidono se eseguire le azioni richieste.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane::Input
{
    // Legge la finestra corrente e aggiorna lo storico passato per riferimento; non usa uno storico
    // statico condiviso fra finestre.
    InputState poll(GLFWwindow* window, InputHistory& history)
    {
        InputState state;
        // Il focus limita le azioni della finestra; lo storico permette di distinguere una nuova
        // pressione dal ritorno a una finestra con tasto già tenuto.
        const bool focused = glfwGetWindowAttrib(window, GLFW_FOCUSED) == GLFW_TRUE;
        const bool spaceDown = glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS;
        const bool eDown = glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS;
        // Repeats and focus restoration cannot create extra attack edges.
        state.attackPressed = focused && history.hadFocus && spaceDown && !history.spaceWasDown;
        state.ritualPressed = focused && history.hadFocus && eDown && !history.eWasDown;
        // Lo storico viene aggiornato anche quando la finestra non ha focus, evitando di generare
        // falsi fronti al successivo poll.
        history.spaceWasDown = spaceDown;
        history.eWasDown = eDown;
        history.hadFocus = focused;
        if (!focused) return state;

        const auto down = [window](int key)
        {
            return glfwGetKey(window, key) == GLFW_PRESS ? 1.0f : 0.0f;
        };
        state.movement = {down(GLFW_KEY_D) - down(GLFW_KEY_A),
                          down(GLFW_KEY_W) - down(GLFW_KEY_S)};
        state.closeRequested = glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS;
        return state;
    }
}
