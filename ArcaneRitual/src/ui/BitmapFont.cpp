#include "BitmapFont.h"

#include <array>
#include <stdexcept>

namespace
{
    /**
     * Descrizione di un carattere mediante sette righe di bit. BitmapFont interpreta i cinque bit
     * utili di ciascuna riga come celle da disegnare.
     */
    struct Glyph { char character; std::array<unsigned char, 7> rows; };
    constexpr Glyph Glyphs[]{
        {'A', {14,17,17,31,17,17,17}}, {'B', {30,17,17,30,17,17,30}},
        {'C', {14,17,16,16,16,17,14}}, {'D', {30,17,17,17,17,17,30}},
        {'E', {31,16,16,30,16,16,31}}, {'F', {31,16,16,30,16,16,16}},
        {'G', {14,17,16,23,17,17,15}}, {'H', {17,17,17,31,17,17,17}},
        {'I', {31,4,4,4,4,4,31}}, {'J', {7,2,2,2,18,18,12}},
        {'K', {17,18,20,24,20,18,17}}, {'L', {16,16,16,16,16,16,31}},
        {'M', {17,27,21,21,17,17,17}}, {'N', {17,25,25,21,19,19,17}},
        {'O', {14,17,17,17,17,17,14}}, {'P', {30,17,17,30,16,16,16}},
        {'Q', {14,17,17,17,21,18,13}}, {'R', {30,17,17,30,20,18,17}},
        {'S', {15,16,16,14,1,1,30}}, {'T', {31,4,4,4,4,4,4}},
        {'U', {17,17,17,17,17,17,14}}, {'V', {17,17,17,17,17,10,4}},
        {'W', {17,17,17,21,21,21,10}}, {'X', {17,17,10,4,10,17,17}},
        {'Y', {17,17,10,4,4,4,4}}, {'Z', {31,1,2,4,8,16,31}},
        {'0', {14,17,19,21,25,17,14}}, {'1', {4,12,4,4,4,4,14}},
        {'2', {14,17,1,2,4,8,31}}, {'3', {30,1,1,14,1,1,30}},
        {'4', {2,6,10,18,31,2,2}}, {'5', {31,16,16,30,1,1,30}},
        {'6', {14,16,16,30,17,17,14}}, {'7', {31,1,2,4,8,8,8}},
        {'8', {14,17,17,14,17,17,14}}, {'9', {14,17,17,15,1,1,14}},
        {'/', {1,1,2,4,8,16,16}}, {'-', {0,0,0,31,0,0,0}},
        {'[', {14,8,8,8,8,8,14}}, {']', {14,2,2,2,2,2,14}},
        {'!', {4,4,4,4,4,0,4}}
    };

    const Glyph& glyph(char character)
    {
        for (const auto& candidate : Glyphs)
            if (candidate.character == character) return candidate;
        throw std::invalid_argument("BitmapFont: carattere non supportato.");
    }
}

/**
 * Responsabilità: genera mesh di testo per Hud usando glifi originali a matrice 5x7. Ogni cella
 * accesa è un quad con due triangoli; non vengono caricate texture o font esterni.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane::BitmapFont
{
    // Restituisce la larghezza locale per il layout: 6 unità per carattere meno la colonna finale
    // vuota, oppure zero per stringa vuota.
    float width(std::string_view value)
    {
        return value.empty() ? 0.0f : static_cast<float>(value.size() * 6 - 1);
    }

    // Converte la stringa in quad per i bit accesi dei glifi. Ogni quad aggiunge quattro vertici e sei
    // indici, relativi alla mesh completa.
    MeshData text(std::string_view value)
    {
        MeshData mesh;
        float origin = 0.0f;
        for (const char character : value)
        {
            if (character != ' ')
            {
                const auto& shape = glyph(character);
                for (std::size_t row = 0; row < shape.rows.size(); ++row)
                {
                    for (unsigned int column = 0; column < 5; ++column)
                    {
                        // Lo shift seleziona la colonna del glifo partendo dal bit più significativo
                        // dei cinque utilizzati: il test bit a bit decide se creare la cella.
                        if ((shape.rows[row] & (1u << (4 - column))) == 0) continue;
                        const float x = origin + static_cast<float>(column);
                        const float y = static_cast<float>(row);
                        const auto offset = static_cast<std::uint32_t>(mesh.vertices.size());
                        mesh.vertices.insert(mesh.vertices.end(), {{x,y},{x+1,y},{x+1,y+1},{x,y+1}});
                        mesh.indices.insert(mesh.indices.end(),
                            {offset,offset+1,offset+2,offset,offset+2,offset+3});
                    }
                }
            }
            origin += 6.0f;
        }
        return mesh;
    }
}
