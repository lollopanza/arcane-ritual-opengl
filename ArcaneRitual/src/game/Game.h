#pragma once

#include "Player.h"
#include "Projectile.h"
#include "Rune.h"
#include "Ritual.h"
#include "Spirit.h"

namespace arcane
{
    enum class GameState { Playing, Lost, Won };
    /**
     * Responsabilità: coordina lo stato della partita e possiede Player, pool di Projectile, Rune,
     * Spirit e Ritual. Usa Collision per rilevare contatti e Scene per creare o aggiornare le
     * rappresentazioni visive.
     *
     * Playing abilita le regole; Lost e Won conservano gli aggiornamenti cosmetici necessari a
     * dissolvenze e onda finale. Hud legge lo stato attraverso accessori const, senza decidere danni
     * o vittoria.
     *
     * Priorità nel frame: movimento, colpi già esistenti, nuovo attacco, danni al giocatore, raccolta
     * rune, completamento del rituale. La perdita dell'ultima vita interrompe il frame prima della
     * raccolta.
     *
     * Per ogni proiettile si cerca il minimo tempo di collisione t in [0,1] fra tutti gli spiriti
     * attivi: viene colpito il primo bersaglio lungo il percorso. Le primitive GPU sono condivise
     * tramite GeometryId.
     */
    class Game final
    {
    public:
        explicit Game(Scene& scene);
        void update(float deltaTime, const glm::vec2& movementInput, Scene& scene,
            bool attackPressed = false, bool ritualPressed = false);
        const Player& player() const;
        const std::vector<Projectile>& projectiles() const;
        const std::vector<Rune>& runes() const;
        const Ritual& ritual() const;
        const std::vector<Spirit>& spirits() const;
        GameState state() const;

    private:
        PlayerGeometry geometry_;
        Player player_;
        std::vector<Projectile> projectiles_;
        std::vector<Rune> runes_;
        Ritual ritual_;
        std::vector<Spirit> spirits_;
        GameState state_ = GameState::Playing;
    };
}
