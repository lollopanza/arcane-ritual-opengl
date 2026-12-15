#include "Hud.h"
#include "BitmapFont.h"
#include "game/Game.h"
#include "graphics/ShapeGenerator.h"

#include <glm/gtc/matrix_transform.hpp>
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace
{
    const glm::vec4 Paper{0.90f, 0.87f, 0.96f, 1.0f};
    const glm::vec4 Gold{1.0f, 0.78f, 0.36f, 1.0f};
    const glm::vec4 Aqua{0.30f, 0.94f, 0.80f, 1.0f};
    const glm::vec4 Red{1.0f, 0.35f, 0.43f, 1.0f};
    const glm::vec4 Muted{0.52f, 0.47f, 0.63f, 1.0f};
    const glm::vec4 Panel{0.035f, 0.018f, 0.065f, 0.94f};

    glm::mat4 model(float x, float y, float width, float height)
    {
        return glm::scale(glm::translate(glm::mat4{1.0f}, glm::vec3{x,y,0.0f}),
            glm::vec3{width,height,1.0f});
    }
}

/**
 * Responsabilità: presenta vite, rune, ricarica, suggerimenti e schermate finali. Legge Game tramite
 * riferimento const e possiede una Scene per l'overlay; Application passa questa scena a Renderer
 * dopo il mondo.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Prepara la mesh della stringa, registra l'istanza nella scena dell'HUD e conserva la larghezza
    // necessaria per il centraggio.
    Hud::Text Hud::addText(std::string_view value)
    {
        const auto geometry = scene_.addGeometry(BitmapFont::text(value));
        return {scene_.addInstance({geometry}), BitmapFont::width(value)};
    }

    // Precostruisce pannelli, icone, etichette e varianti dei contatori: update() seleziona le istanze
    // necessarie senza ricreare il testo.
    Hud::Hud()
    {
        const auto rectangleGeometry = scene_.addGeometry(ShapeGenerator::rectangle());
        const auto circleGeometry = scene_.addGeometry(ShapeGenerator::circle());
        const auto runeGeometry = scene_.addGeometry(ShapeGenerator::rune());
        const auto panel = [&]() { return scene_.addInstance({rectangleGeometry}); };
        header_ = panel(); headerLine_ = panel(); footer_ = panel();
        hintPanel_ = panel(); toastPanel_ = panel(); cooldownTrack_ = panel(); cooldownFill_ = panel();
        for (auto& id : runeIcons_) id = scene_.addInstance({runeGeometry});
        for (auto& id : lifeIcons_) id = scene_.addInstance({circleGeometry});
        const auto add = [this](Label key, std::string_view value)
        {
            labels_[static_cast<std::size_t>(key)] = addText(value);
        };
        add(Label::Title, "ARCANE RITUAL");
        add(Label::Move, "WASD  MUOVI");
        add(Label::Cast, "SPACE  INCANTESIMO");
        add(Label::Exit, "ESC  ESCI");
        add(Label::Ready, "PRONTO");
        add(Label::Casting, "LANCIO");
        add(Label::Cooldown, "RICARICA");
        add(Label::CollectHint, "RACCOGLI LE CINQUE RUNE");
        add(Label::ReturnHint, "RITUALE PRONTO - TORNA AL PENTACOLO");
        add(Label::CompleteHint, "[ E ] COMPLETA IL RITUALE");
        add(Label::RuneToast, "RUNA RECUPERATA");
        add(Label::DamageToast, "COLPITO! -1 VITA");
        add(Label::SpiritToast, "SPIRITO RESPINTO");
        for (std::size_t i = 0; i < runeCounters_.size(); ++i)
            runeCounters_[i] = addText("RUNE " + std::to_string(i) + "/" + std::to_string(config::RuneCount));
        for (std::size_t i = 0; i < lifeCounters_.size(); ++i)
            lifeCounters_[i] = addText("VITE " + std::to_string(i) + "/" + std::to_string(config::InitialLives));
        // Terminal panels and their labels are last in painter's order.
        endShade_ = panel(); endPanel_ = panel(); endAccent_ = panel();
        add(Label::Victory, "VITTORIA");
        add(Label::Defeat, "SCONFITTA");
        add(Label::VictoryCaption, "LE CINQUE RUNE HANNO SIGILLATO GLI SPIRITI");
        add(Label::DefeatCaption, "IL RITUALE SI E INTERROTTO");
        add(Label::EndExit, "ESC  CHIUDI IL GIOCO");
    }

    // Mostra un testo già presente e ne aggiorna trasformazione e colore nelle coordinate logiche del
    // canvas.
    void Hud::text(const Text& value, float x, float y, float scale, const glm::vec4& color)
    {
        auto& instance = scene_.instance(value.instance);
        instance.visible = true;
        instance.model = model(x, y, scale, scale);
        instance.color = color;
    }

    // Traduce l'enumerazione Label nell'indice della corrispondente mesh di testo precostruita.
    void Hud::label(Label value, float x, float y, float scale, const glm::vec4& color)
    {
        text(labels_[static_cast<std::size_t>(value)], x, y, scale, color);
    }

    // Allinea il centro della stringa al valore x sottraendo metà della larghezza dopo la scala.
    void Hud::centered(Label value, float x, float y, float scale, const glm::vec4& color)
    {
        const auto& entry = labels_[static_cast<std::size_t>(value)];
        text(entry, x - entry.width * scale * 0.5f, y, scale, color);
    }

    // L'interfaccia riceve angolo superiore sinistro e dimensioni; la mesh centrata richiede la
    // traslazione al centro (x+w/2,y+h/2).
    void Hud::rectangle(InstanceId id, float x, float y, float width, float height, const glm::vec4& color)
    {
        auto& instance = scene_.instance(id);
        instance.visible = width > 0.0f && height > 0.0f;
        instance.model = model(x + width * 0.5f, y + height * 0.5f, width, height);
        instance.color = color;
    }

    // Legge il risultato del frame di Game, rileva cambiamenti e aggiorna il layout. Non applica danni
    // e non modifica il gioco.
    void Hud::update(float deltaTime, const Game& game, int width, int height)
    {
        if (!std::isfinite(deltaTime) || deltaTime < 0.0f)
            throw std::invalid_argument("Hud: delta time finito e non negativo richiesto.");
        if (width <= 0 || height <= 0) return;
        // Usa il minore fra rapporto orizzontale e verticale: il canvas mantiene le proporzioni e può
        // estendersi lungo l'altro asse.
        const float scale = std::min(static_cast<float>(width) / config::WorldWidth,
            static_cast<float>(height) / config::WorldHeight);
        canvasSize_ = glm::vec2{width,height} / scale;
        const float w = canvasSize_.x;
        const float h = canvasSize_.y;
        const auto count = game.ritual().collectedRunes();
        const auto lives = game.player().lives();
        toastRemaining_ = std::max(0.0f, toastRemaining_ - deltaTime);
        damageFlash_ = std::max(0.0f, damageFlash_ - deltaTime);
        if (previousSpirits_.size() != game.spirits().size())
        {
            previousSpirits_.resize(game.spirits().size());
            for (std::size_t i = 0; i < previousSpirits_.size(); ++i)
                previousSpirits_[i] = game.spirits()[i].active();
        }
        bool spiritHit = false;
        for (std::size_t i = 0; i < previousSpirits_.size(); ++i)
        {
            spiritHit = spiritHit || (previousSpirits_[i] && !game.spirits()[i].active());
            previousSpirits_[i] = game.spirits()[i].active();
        }
        // Le notifiche nascono da cambiamenti rispetto a una lettura precedente valida. In un frame
        // con più eventi hanno priorità danno, runa, spirito.
        if (historyInitialized_)
        {
            if (lives < previousLives_)
            {
                toast_ = Toast::Damage; toastRemaining_ = 2.0f; damageFlash_ = 0.5f;
            }
            else if (count > previousRunes_)
            {
                toast_ = Toast::Rune; toastRemaining_ = 1.6f;
            }
            else if (spiritHit && (toastRemaining_ == 0.0f || toast_ == Toast::Spirit))
            {
                toast_ = Toast::Spirit; toastRemaining_ = 1.6f;
            }
        }
        historyInitialized_ = true;
        previousLives_ = lives;
        previousRunes_ = count;
        // Nasconde le varianti prima di mostrare quelle selezionate: così un vecchio numero o
        // suggerimento non resta sovrapposto al nuovo.
        for (const auto& value : labels_) scene_.instance(value.instance).visible = false;
        for (const auto& value : runeCounters_) scene_.instance(value.instance).visible = false;
        for (const auto& value : lifeCounters_) scene_.instance(value.instance).visible = false;

        rectangle(header_, 16, 12, w-32, 44, Panel);
        rectangle(headerLine_, 16, 55, w-32, 1, {0.52f,0.33f,0.66f,0.8f});
        rectangle(footer_, 16, h-58, w-32, 42, Panel);
        label(Label::Title, 32, 23, 3, Gold);
        text(runeCounters_.at(count), w*0.5f-178, 27, 2, Paper);
        text(lifeCounters_.at(static_cast<std::size_t>(lives)), w-256, 27, 2, Paper);
        for (std::size_t i = 0; i < runeIcons_.size(); ++i)
        {
            auto& icon = scene_.instance(runeIcons_[i]);
            icon.model = model(w*0.5f-44+static_cast<float>(i)*32, 34, 17, 17);
            icon.color = game.ritual().activeVertices()[i] ? glm::vec4{game.ritual().flameColor(),1.0f} : Muted;
        }
        for (std::size_t i = 0; i < lifeIcons_.size(); ++i)
        {
            auto& icon = scene_.instance(lifeIcons_[i]);
            icon.model = model(w-124+static_cast<float>(i)*32, 34, 16, 16);
            icon.color = static_cast<int>(i) < lives ? Red : glm::vec4{0.22f,0.15f,0.28f,1.0f};
        }
        const bool playing = game.state() == GameState::Playing;
        terminalTime_ = playing ? 0.0f : terminalTime_ + deltaTime;
        label(Label::Move, 32, h-43, 2, playing ? Paper : Muted);
        label(Label::Cast, 230, h-43, 2, playing ? Paper : Muted);
        label(Label::Exit, w-150, h-43, 2, Paper);
        // Ricarica normalizzata: 0 appena lanciato e 1 quando il cooldown termina. La larghezza della
        // barra è proporzionale a charge.
        const float charge = playing ? std::clamp(1.0f - game.player().attackCooldownRemaining()
            / config::AttackCooldown, 0.0f, 1.0f) : 0.0f;
        rectangle(cooldownTrack_, 230, h-24, 202, 3, {0.22f,0.14f,0.31f,1.0f});
        rectangle(cooldownFill_, 230, h-24, 202*charge, 3, Aqua);
        if (playing)
            label(game.player().attacking() ? Label::Casting : charge >= 1.0f ? Label::Ready : Label::Cooldown,
                466, h-43, 2, game.player().attacking() ? Gold : Aqua);
        rectangle(hintPanel_, w*0.5f-425, h-108, 850, 34, {0.035f,0.018f,0.065f,0.84f});
        scene_.instance(hintPanel_).visible = playing;
        if (playing)
        {
            const auto hint = game.ritual().canComplete(game.player().position()) ? Label::CompleteHint
                : game.ritual().fullyActivated() ? Label::ReturnHint : Label::CollectHint;
            centered(hint, w*0.5f, h-98, 2, hint == Label::CompleteHint ? Aqua : Gold);
        }
        const bool toastVisible = playing && toastRemaining_ > 0.0f && toast_ != Toast::None;
        rectangle(toastPanel_, w*0.5f-205, 72, 410, 34, Panel);
        scene_.instance(toastPanel_).visible = toastVisible;
        if (toastVisible)
        {
            const auto key = toast_ == Toast::Damage ? Label::DamageToast
                : toast_ == Toast::Rune ? Label::RuneToast : Label::SpiritToast;
            auto color = toast_ == Toast::Damage ? Red : toast_ == Toast::Rune ? Gold : Aqua;
            color.a *= std::min(1.0f, toastRemaining_ / 0.25f);
            centered(key, w*0.5f, 82, 2, color);
        }
        // Alla vittoria l'oscuramento cresce da 0.25 a 0.72 in 1.2 secondi per lasciare visibile
        // l'onda sotto il pannello finale.
        const float shade = game.state() == GameState::Won
            ? 0.25f + 0.47f * std::min(1.0f, terminalTime_ / 1.2f) : 0.72f;
        rectangle(endShade_, 0, 0, w, h, {0.01f,0.005f,0.025f,shade});
        rectangle(endPanel_, w*0.5f-370, h*0.5f-112, 740, 224, Panel);
        rectangle(endAccent_, w*0.5f-370, h*0.5f-112, 740, 3,
            game.state() == GameState::Won ? Aqua : Red);
        for (const auto id : {endShade_,endPanel_,endAccent_}) scene_.instance(id).visible = !playing;
        if (!playing)
        {
            const bool won = game.state() == GameState::Won;
            centered(won ? Label::Victory : Label::Defeat, w*0.5f, h*0.5f-66, 6, won ? Gold : Red);
            centered(won ? Label::VictoryCaption : Label::DefeatCaption, w*0.5f, h*0.5f+2, 2, Paper);
            centered(Label::EndExit, w*0.5f, h*0.5f+65, 2, Muted);
        }
    }

    const Scene& Hud::scene() const { return scene_; }
    const glm::vec2& Hud::canvasSize() const { return canvasSize_; }
    // Converte il flash residuo di mezzo secondo in un'intensità [0,1] letta dal compositore del
    // Renderer.
    float Hud::damageIntensity() const { return std::clamp(damageFlash_ / 0.5f, 0.0f, 1.0f); }
}
