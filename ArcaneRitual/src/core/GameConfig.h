#pragma once

#include <glm/vec4.hpp>
#include <glm/vec2.hpp>
#include <array>
#include <cstddef>

/**
 * Responsabilità: raccoglie i parametri condivisi da Application, Game, Player, Projectile, Spirit,
 * Rune, Ritual e Hud. Non contiene aggiornamenti né chiamate OpenGL.
 *
 * Unità: dimensioni finestra in pixel; posizioni e raggi in unità del mondo; velocità in
 * unità/secondo; durate in secondi. Cambiare il viewport non modifica i limiti dell'arena.
 *
 * inline consente di definire queste costanti nell'header incluso da più file; constexpr richiede un
 * valore determinabile in compilazione. Il suffisso f dei letterali indica float: non è un prefisso
 * del numero.
 *
 * Il raggio di collisione descrive il contatto logico. PlayerVisualHalfExtents comprende invece
 * cappello, piedi e bastone: viene sottratto ai limiti dell'arena per mantenere visibile l'intero
 * personaggio.
 */
namespace arcane::config
{
    inline constexpr int WindowWidth = 1280;
    inline constexpr int WindowHeight = 720;
    inline constexpr int OpenGLMajor = 3;
    inline constexpr int OpenGLMinor = 3;
    inline constexpr const char* WindowTitle = "Arcane Ritual";
    inline constexpr const char* ShaderDirectory = "shaders";
    inline constexpr float WorldWidth = 1280.0f;
    inline constexpr float WorldHeight = 720.0f;
    // Movimento del mago in unità del mondo al secondo; MaxDeltaTime limita il passo della simulazione
    // dopo pause prolungate.
    inline constexpr float PlayerSpeed = 220.0f;
    inline constexpr float MaxDeltaTime = 0.1f;
    // Cooldown di 0.3 s fra lanci; la posa dura 0.18 s e non determina da sola quando si può sparare
    // di nuovo.
    inline constexpr float AttackCooldown = 0.3f;
    inline constexpr float AttackAnimationDuration = 0.18f;
    // I colpi viaggiano a 520 unità/s, vivono al massimo 2.5 s e hanno collider di raggio 7; il pool
    // contiene 16 oggetti.
    inline constexpr float ProjectileSpeed = 520.0f;
    inline constexpr float ProjectileLifetime = 2.5f;
    inline constexpr float ProjectileRadius = 7.0f;
    inline constexpr unsigned int ProjectilePoolSize = 16;
    inline constexpr std::size_t RuneCount = 5;
    // La raccolta confronta i cerchi di raggio 24 (mago) e 18 (runa). RuneSize=36 è la scala visiva
    // della sagoma.
    inline constexpr float PlayerPickupRadius = 24.0f;
    inline constexpr float RuneRadius = 18.0f;
    inline constexpr float RuneSize = 36.0f;
    inline constexpr float RitualColorTransition = 0.35f;
    inline constexpr float FlameWidth = 28.0f;
    inline constexpr float FlameHeight = 46.0f;
    inline const glm::vec2 RitualPosition{0.0f, 0.0f};
    inline constexpr float RitualRadius = 130.0f;
    // Il raggio 60 delimita l'interazione con E; RitualRadius=130 determina invece la dimensione
    // grafica del pentacolo.
    inline constexpr float RitualInteractionRadius = 60.0f;
    inline constexpr float RitualWaveDuration = 2.2f;
    inline const std::array<glm::vec2, RuneCount> CandlePositions{{
        {-520.0f, -235.0f}, {-520.0f, 205.0f}, {0.0f, 235.0f},
        {520.0f, 205.0f}, {520.0f, -235.0f}
    }};
    inline constexpr int InitialLives = 3;
    // Collider del mago di raggio 22; dopo un danno PlayerInvulnerability protegge per 1.2 secondi.
    inline constexpr float PlayerCollisionRadius = 22.0f;
    inline constexpr float PlayerInvulnerability = 1.2f;
    inline constexpr float SpiritSize = 56.0f;
    inline constexpr float SpiritCollisionRadius = 27.0f;
    // Ritorno dopo almeno 5 secondi, con distanza dal mago >=90; poi 0.8 secondi senza danno. La
    // dissolvenza iniziale dura 0.45 secondi.
    inline constexpr float SpiritRespawnDelay = 5.0f;
    inline constexpr float SpiritSafeDistance = 90.0f;
    inline constexpr float SpiritDamageGrace = 0.8f;
    inline constexpr float SpiritDissolveDuration = 0.45f;
    inline const std::array<glm::vec2, RuneCount> RunePositions{{
        {0.0f, 180.0f}, {-390.0f, 120.0f}, {-300.0f, -180.0f},
        {300.0f, -180.0f}, {390.0f, 120.0f}
    }};
    inline const glm::vec2 ArenaHalfSize{580.0f, 300.0f};
    // Includes the full staff extension when aiming horizontally during a cast.
    inline const glm::vec2 PlayerVisualHalfExtents{110.0f, 94.0f};

    inline const glm::vec4 ClearColor{0.045f, 0.025f, 0.075f, 1.0f};
}
