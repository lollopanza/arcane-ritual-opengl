#pragma once

#include "core/GameConfig.h"
#include "scene/Scene.h"
#include <array>
#include <string_view>
#include <vector>

namespace arcane
{
    class Game;

    /**
     * Responsabilità: presenta vite, rune, ricarica, suggerimenti e schermate finali. Legge Game
     * tramite riferimento const e possiede una Scene per l'overlay; Application passa questa scena a
     * Renderer dopo il mondo.
     *
     * Adattamento al viewport: s=min(W/1280,H/720), canvas=(W/s,H/s). I widget mantengono proporzioni
     * e dimensioni relative; la proiezione dell'overlay ha origine in alto a sinistra e asse Y verso
     * il basso.
     *
     * Ricarica visualizzata: charge=clamp(1-cooldownResiduo/AttackCooldown,0,1). Le notifiche
     * confrontano vite, rune e spiriti con il frame precedente; la prima lettura inizializza lo
     * storico senza inventare eventi.
     *
     * I testi vengono trasformati come mesh: per centrarli si sottrae metà della larghezza scalata.
     * L'oscuramento finale aumenta gradualmente, lasciando inizialmente visibile l'onda del rituale
     * sotto il pannello.
     */
    class Hud final
    {
    public:
        Hud();
        void update(float deltaTime, const Game& game, int framebufferWidth, int framebufferHeight);
        const Scene& scene() const;
        const glm::vec2& canvasSize() const;
        float damageIntensity() const;

    private:
        enum class Label : std::size_t
        {
            Title, Move, Cast, Exit, Ready, Casting, Cooldown,
            CollectHint, ReturnHint, CompleteHint, RuneToast, DamageToast, SpiritToast,
            Victory, Defeat, VictoryCaption, DefeatCaption, EndExit, Count
        };
        /**
         * Riferimento a una mesh di testo nell'HUD e sua larghezza locale. La larghezza permette il
         * centraggio xSinistra=xCentro-width*scala/2 senza ricostruire la stringa.
         */
        struct Text { InstanceId instance; float width; };
        enum class Toast { None, Rune, Damage, Spirit };

        Text addText(std::string_view value);
        void text(const Text& value, float x, float y, float scale, const glm::vec4& color);
        void label(Label value, float x, float y, float scale, const glm::vec4& color);
        void centered(Label value, float x, float y, float scale, const glm::vec4& color);
        void rectangle(InstanceId id, float x, float y, float width, float height, const glm::vec4& color);

        // Scena separata dal mondo: possiede le mesh del testo e le istanze dei pannelli.
        Scene scene_;
        glm::vec2 canvasSize_{config::WorldWidth, config::WorldHeight};
        std::array<Text, static_cast<std::size_t>(Label::Count)> labels_{};
        // Contiene già le sei varianti del contatore, da zero a cinque rune; update seleziona quella
        // corretta.
        std::array<Text, config::RuneCount + 1> runeCounters_{};
        std::array<Text, config::InitialLives + 1> lifeCounters_{};
        std::array<InstanceId, config::RuneCount> runeIcons_{};
        std::array<InstanceId, config::InitialLives> lifeIcons_{};
        InstanceId header_, headerLine_, footer_, hintPanel_, toastPanel_, cooldownTrack_, cooldownFill_;
        InstanceId endShade_, endPanel_, endAccent_;
        // Evita notifiche al primo frame; previousLives/Runes/Spirits memorizzano i valori per
        // confrontare i frame successivi.
        bool historyInitialized_ = false;
        int previousLives_ = config::InitialLives;
        std::size_t previousRunes_ = 0;
        std::vector<bool> previousSpirits_;
        Toast toast_ = Toast::None;
        float toastRemaining_ = 0.0f;
        float damageFlash_ = 0.0f;
        float terminalTime_ = 0.0f;
    };
}
