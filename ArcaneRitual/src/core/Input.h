#pragma once

#include <glm/vec2.hpp>

struct GLFWwindow;

/**
 * Responsabilità: traduce i tasti GLFW in richieste di gioco. Application conserva InputHistory tra i
 * frame e passa InputState a Game; Player e Ritual decidono se eseguire le azioni richieste.
 *
 * Il movimento grezzo è (D - A, W - S): tasti opposti si annullano. La normalizzazione viene eseguita
 * da Player per mantenere la stessa velocità anche in diagonale.
 *
 * Attacco e rituale sono eventi sul fronte di pressione: tasto premuto adesso e rilasciato prima. Il
 * controllo del focus corrente e precedente evita attivazioni accidentali quando si torna alla
 * finestra.
 */
namespace arcane
{
    /**
     * Dati del frame prodotti da Input e consumati da Application/Game: movement è continuo;
     * attackPressed e ritualPressed valgono soltanto sul fronte di pressione; closeRequested richiede
     * la chiusura.
     */
    struct InputState
    {
        glm::vec2 movement{0.0f};
        bool closeRequested = false;
        bool attackPressed = false;
        bool ritualPressed = false;
    };

    /**
     * Memoria della finestra tra due letture: registra tasti e focus del frame precedente. È distinta
     * da InputState perché deve sopravvivere alla singola iterazione del ciclo.
     */
    struct InputHistory
    {
        bool spaceWasDown = false;
        bool eWasDown = false;
        bool hadFocus = false;
    };

    namespace Input
    {
        InputState poll(GLFWwindow* window, InputHistory& history);
    }
}
