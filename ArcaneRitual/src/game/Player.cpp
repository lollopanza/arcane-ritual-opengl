#include "Player.h"
#include "scene/Scene.h"
#include "core/GameConfig.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <algorithm>
#include <stdexcept>

namespace
{
    // Coordinate dell'impugnatura rispetto al corpo e della punta rispetto all'impugnatura:
    // definiscono i due spazi della gerarchia.
    const glm::vec2 StaffPivot{34.0f, -6.0f};
    const glm::vec2 StaffTip{0.0f, 58.0f};
    constexpr float StaffRestAngle = -0.12f;

    // Costruisce T*R*S per una parte: GLM postmoltiplica. Il vertice viene prima scalato, poi ruotato
    // attorno all'origine locale, infine traslato.
    glm::mat4 localModel(float x, float y, float width, float height, float angle = 0.0f)
    {
        auto matrix = glm::translate(glm::mat4{1.0f}, glm::vec3{x, y, 0.0f});
        matrix = glm::rotate(matrix, angle, glm::vec3{0.0f, 0.0f, 1.0f});
        return glm::scale(matrix, glm::vec3{width, height, 1.0f});
    }
}

/**
 * Responsabilità: conserva movimento, vite, timer e posa del mago. Game fornisce input e danni; Scene
 * conserva le istanze delle parti; Projectile nasce dalla punta del bastone trasformata in coordinate
 * del mondo.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Assembla il mago da copie delle tre primitive. Ogni addPart specifica posizione locale,
    // dimensioni, colore e, se necessario, padre diverso dal corpo.
    Player::Player(Scene& scene, const PlayerGeometry& geometry)
        : speed_(config::PlayerSpeed), lives_(config::InitialLives)
    {
        const glm::vec4 robe{0.27f, 0.13f, 0.48f, 1.0f};
        const glm::vec4 cloak{0.16f, 0.07f, 0.30f, 1.0f};
        const glm::vec4 hat{0.22f, 0.12f, 0.40f, 1.0f};
        const glm::vec4 gold{0.90f, 0.64f, 0.25f, 1.0f};
        const glm::vec4 skin{0.85f, 0.65f, 0.46f, 1.0f};
        const glm::vec4 boots{0.70f, 0.50f, 0.85f, 1.0f};

        addPart(scene, geometry.circle, localModel(0.0f, -46.0f, 66.0f, 18.0f),
            {0.005f, 0.003f, 0.015f, 0.55f}, PartSpace::Shadow);
        addPart(scene, geometry.rectangle, localModel(-13.0f, -44.0f, 17.0f, 14.0f), boots, PartSpace::LeftFoot);
        addPart(scene, geometry.rectangle, localModel(13.0f, -44.0f, 17.0f, 14.0f), boots, PartSpace::RightFoot);

        // Staff vertices are local to the grip; the whole assembly shares one pivot.
        addPart(scene, geometry.rectangle, localModel(0.0f, 23.0f, 5.0f, 70.0f),
            {0.40f, 0.24f, 0.12f, 1.0f}, PartSpace::Staff);
        addPart(scene, geometry.rectangle, localModel(0.0f, 42.0f, 8.0f, 6.0f), gold, PartSpace::Staff);
        addPart(scene, geometry.circle, localModel(StaffTip.x, StaffTip.y, 20.0f, 20.0f), gold, PartSpace::Staff);
        addPart(scene, geometry.circle, localModel(StaffTip.x, StaffTip.y, 14.0f, 14.0f),
            {0.20f, 0.90f, 0.83f, 1.0f}, PartSpace::Staff);
        addPart(scene, geometry.circle, localModel(StaffTip.x, StaffTip.y, 6.0f, 6.0f),
            {0.84f, 1.0f, 0.97f, 1.0f}, PartSpace::Staff);

        addPart(scene, geometry.triangle, localModel(0.0f, -7.0f, 70.0f, 68.0f), cloak);
        addPart(scene, geometry.rectangle, localModel(0.0f, -8.0f, 42.0f, 48.0f), robe);
        addPart(scene, geometry.rectangle, localModel(-25.0f, -1.0f, 12.0f, 29.0f, -0.18f), robe);
        addPart(scene, geometry.rectangle, localModel(27.0f, 0.0f, 12.0f, 26.0f, 0.35f), robe);
        addPart(scene, geometry.circle, localModel(-27.0f, -15.0f, 11.0f, 11.0f), skin);
        addPart(scene, geometry.circle, localModel(StaffPivot.x, StaffPivot.y, 12.0f, 12.0f), skin);
        addPart(scene, geometry.rectangle, localModel(0.0f, -12.0f, 3.0f, 43.0f), gold);
        addPart(scene, geometry.rectangle, localModel(0.0f, -23.0f, 44.0f, 6.0f), boots);
        addPart(scene, geometry.circle, localModel(0.0f, -23.0f, 10.0f, 10.0f), gold);

        addPart(scene, geometry.circle, localModel(0.0f, 22.0f, 31.0f, 31.0f), skin);
        addPart(scene, geometry.triangle, localModel(0.0f, 9.0f, 25.0f, 25.0f, glm::pi<float>()),
            {0.83f, 0.85f, 0.92f, 1.0f});
        addPart(scene, geometry.circle, localModel(-6.0f, 25.0f, 3.5f, 5.0f), boots);
        addPart(scene, geometry.circle, localModel(6.0f, 25.0f, 3.5f, 5.0f), boots);
        addPart(scene, geometry.triangle, localModel(0.0f, 61.0f, 60.0f, 50.0f), hat);
        addPart(scene, geometry.rectangle, localModel(0.0f, 42.0f, 39.0f, 6.0f), gold);
        addPart(scene, geometry.rectangle, localModel(0.0f, 34.0f, 66.0f, 8.0f), hat);
        addPart(scene, geometry.circle, localModel(0.0f, 58.0f, 7.0f, 7.0f), gold);
        synchronize(scene);
    }

    // Registra l'istanza nella scena e conserva il suo ID: localModel e colore di base restano
    // disponibili per tutti gli aggiornamenti successivi.
    void Player::addPart(Scene& scene, GeometryId geometry, const glm::mat4& model,
        const glm::vec4& color, PartSpace space)
    {
        const auto id = scene.addInstance({geometry, glm::mat4{1.0f}, color});
        parts_.push_back({id, model, space, color});
    }

    // Fa avanzare il tempo della posa e riduce i timer residui, limitandoli a zero. La posizione
    // logica viene aggiornata separatamente.
    void Player::updateAnimation(float deltaTime)
    {
        if (!std::isfinite(deltaTime) || deltaTime < 0.0f)
        {
            throw std::invalid_argument("Player: delta time finito e non negativo richiesto.");
        }
        animationTime_ += deltaTime;
        attackCooldownRemaining_ = std::max(0.0f, attackCooldownRemaining_ - deltaTime);
        attackAnimationRemaining_ = std::max(0.0f, attackAnimationRemaining_ - deltaTime);
        invulnerabilityRemaining_ = std::max(0.0f, invulnerabilityRemaining_ - deltaTime);
        updateStaffAngle();
    }

    // Durante il lancio orienta l'asta nella direzione memorizzata; a riposo applica oscillazioni
    // periodiche di ampiezza ridotta.
    void Player::updateStaffAngle()
    {
        if (attacking())
        {
            const float progress = 1.0f - attackAnimationRemaining_ / config::AttackAnimationDuration;
            // The staff extends along its local +Y axis; directions are world XY.
            // atan2 fornisce l'angolo rispetto a +X. Sottrarre pi/2 allinea l'asse locale +Y del
            // bastone; sin(pi*progress) aggiunge un arco nullo agli estremi.
            staffAngle_ = std::atan2(castDirection_.y, castDirection_.x) - glm::half_pi<float>()
                + 0.18f * std::sin(glm::pi<float>() * progress);
            return;
        }
        staffAngle_ = StaffRestAngle + 0.04f * std::sin(2.0f * animationTime_);
        if (animation_ == PlayerAnimation::Walking)
        {
            staffAngle_ += 0.06f * std::sin(10.0f * animationTime_);
        }
    }

    // Avvia cooldown e posa soltanto se il mago è vivo e la ricarica è conclusa. Memorizza la
    // direzione per non cambiarla a metà lancio.
    bool Player::tryAttack()
    {
        if (lives_ <= 0 || attackCooldownRemaining_ > 0.000001f) return false;
        attackCooldownRemaining_ = config::AttackCooldown;
        attackAnimationRemaining_ = config::AttackAnimationDuration;
        castDirection_ = lastMovementDirection_;
        updateStaffAngle();
        return true;
    }

    bool Player::attacking() const
    {
        return attackAnimationRemaining_ > 0.0f;
    }

    float Player::attackCooldownRemaining() const { return attackCooldownRemaining_; }

    // Consuma una vita solo se non è già invulnerabile; avvia la protezione temporanea e ferma
    // l'azione all'ultima vita.
    bool Player::receiveDamage()
    {
        if (lives_ <= 0 || invulnerable()) return false;
        --lives_;
        invulnerabilityRemaining_ = config::PlayerInvulnerability;
        if (lives_ == 0)
        {
            movementDirection_ = glm::vec2{0.0f};
            animation_ = PlayerAnimation::Idle;
            attackAnimationRemaining_ = 0.0f;
            updateStaffAngle();
        }
        return true;
    }

    int Player::lives() const { return lives_; }
    bool Player::invulnerable() const { return invulnerabilityRemaining_ > 0.0f; }

    // Alla vittoria elimina movimento e lancio residuo, riportando la posa allo stato Idle.
    void Player::stopActions()
    {
        movementDirection_ = glm::vec2{0.0f};
        animation_ = PlayerAnimation::Idle;
        animationTime_ = 0.0f;
        attackAnimationRemaining_ = 0.0f;
        updateStaffAngle();
    }

    // Integra il movimento con dt, applica i limiti dell'arena e sceglie Idle/Walking in base allo
    // spostamento effettivo.
    void Player::update(float deltaTime, const glm::vec2& movementInput,
        const glm::vec2& minimumPosition, const glm::vec2& maximumPosition)
    {
        if (!std::isfinite(deltaTime) || deltaTime < 0.0f
            || !std::isfinite(movementInput.x) || !std::isfinite(movementInput.y))
        {
            throw std::invalid_argument("Player: input e delta time devono essere finiti e delta time non negativo.");
        }

        // Never normalize a zero vector. Opposite keys cancel before this step.
        movementDirection_ = glm::vec2{0.0f};
        if (glm::dot(movementInput, movementInput) > 0.0f)
        {
            // Un input diagonale ha lunghezza sqrt(2): normalizzarlo evita che la diagonale sia più
            // veloce del movimento lungo un asse.
            movementDirection_ = glm::normalize(movementInput);
            lastMovementDirection_ = movementDirection_;
        }

        const auto previousPosition = position_;
        // Integrazione del moto a velocità costante nel frame: posizione += direzioneUnitaria *
        // unitàPerSecondo * secondi.
        position_ += movementDirection_ * speed_ * deltaTime;
        position_ = glm::clamp(position_, minimumPosition, maximumPosition);

        // Si misura dopo il clamp: tenere premuto contro il muro non deve continuare a produrre
        // l'animazione di cammino.
        const auto displacement = position_ - previousPosition;
        const auto nextAnimation = glm::dot(displacement, displacement) > 0.0f
            ? PlayerAnimation::Walking : PlayerAnimation::Idle;
        if (nextAnimation != animation_)
        {
            animation_ = nextAnimation;
            animationTime_ = 0.0f;
        }
        updateAnimation(deltaTime);
    }

    // La posa aggiunge respirazione verticale e inclinazione alla posizione logica, mantenendo
    // invariato il centro usato dalle collisioni.
    glm::mat4 Player::bodyModel() const
    {
        float bob = 0.6f * std::sin(3.0f * animationTime_);
        float lean = 0.0f;
        if (animation_ == PlayerAnimation::Walking)
        {
            bob += 1.8f * std::abs(std::sin(10.0f * animationTime_));
            lean = -0.025f * movementDirection_.x;
        }
        auto matrix = glm::translate(glm::mat4{1.0f}, glm::vec3{position_.x, position_.y + bob, 0.0f});
        return glm::rotate(matrix, lean, glm::vec3{0.0f, 0.0f, 1.0f});
    }

    // Compone Mcorpo*T(impugnatura)*R. Non serve T(-impugnatura): la geometria del bastone è già
    // definita rispetto a quel pivot.
    glm::mat4 Player::staffModel() const
    {
        // T(pivot) * R rotates coordinates already expressed relative to the grip.
        auto matrix = glm::translate(bodyModel(), glm::vec3{StaffPivot, 0.0f});
        return glm::rotate(matrix, staffAngle_, glm::vec3{0.0f, 0.0f, 1.0f});
    }

    // Aggiorna solo matrici e colori delle istanze esistenti; il disegno non richiede nuovi buffer né
    // nuove primitive.
    void Player::synchronize(Scene& scene) const
    {
        const auto body = bodyModel();
        const auto staff = staffModel();
        const auto root = glm::translate(glm::mat4{1.0f}, glm::vec3{position_, 0.0f});
        for (const auto& part : parts_)
        {
            // Il bastone eredita la sua rotazione; l'ombra segue solo la posizione radice; corpo e
            // piedi ereditano la posa del corpo.
            auto parent = part.space == PartSpace::Staff ? staff
                : (part.space == PartSpace::Shadow ? root : body);
            if (animation_ == PlayerAnimation::Walking
                && (part.space == PartSpace::LeftFoot || part.space == PartSpace::RightFoot))
            {
                // Segni opposti producono piedi in opposizione di fase: uno sale mentre l'altro
                // scende.
                const float sign = part.space == PartSpace::LeftFoot ? 1.0f : -1.0f;
                const float lift = sign * 2.5f * std::sin(10.0f * animationTime_);
                parent = glm::translate(parent, glm::vec3{0.0f, lift, 0.0f});
            }
            auto& instance = scene.instance(part.instance);
            // La matrice locale agisce prima del padre. Cambiare l'ordine farebbe ruotare o scalare
            // anche la traslazione con risultati diversi.
            instance.model = parent * part.localModel;
            // Riparte dal colore originale a ogni frame, evitando che rosso e trasparenza del danno si
            // accumulino progressivamente.
            instance.color = part.color;
            if (invulnerable() && part.space != PartSpace::Shadow)
            {
                if (invulnerabilityRemaining_ > config::PlayerInvulnerability - 0.12f)
                {
                    instance.color = glm::mix(part.color, glm::vec4{1.0f, 0.20f, 0.30f, part.color.a}, 0.65f);
                }
                if (std::sin(invulnerabilityRemaining_ * 32.0f) > 0.0f) instance.color.a *= 0.30f;
            }
        }
    }

    // Applica alla punta la stessa matrice usata per disegnare il bastone. w=1 la tratta come punto e
    // include tutte le traslazioni.
    glm::vec2 Player::staffTipWorld() const
    {
        return glm::vec2{staffModel() * glm::vec4{StaffTip, 0.0f, 1.0f}};
    }

    const glm::vec2& Player::position() const
    {
        return position_;
    }

    const glm::vec2& Player::movementDirection() const
    {
        return movementDirection_;
    }

    const glm::vec2& Player::lastMovementDirection() const
    {
        return lastMovementDirection_;
    }

    PlayerAnimation Player::animation() const
    {
        return animation_;
    }
}
