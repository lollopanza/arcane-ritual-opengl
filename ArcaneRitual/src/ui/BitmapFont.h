#pragma once

#include "graphics/MeshData.h"
#include <string_view>

/**
 * Responsabilità: genera mesh di testo per Hud usando glifi originali a matrice 5x7. Ogni cella
 * accesa è un quad con due triangoli; non vengono caricate texture o font esterni.
 *
 * Ogni riga del glifo è una maschera di bit: 1u << (4-colonna) seleziona la cella. Il carattere
 * avanza di 6 unità, lasciando una colonna vuota; una stringa non vuota larga n caratteri misura
 * 6*n-1 unità.
 *
 * Le mesh vengono preparate per le etichette e i contatori dell'interfaccia. Hud ne modifica
 * posizione, scala, colore e visibilità; Renderer le disegna nell'overlay dopo il post processing.
 */
namespace arcane::BitmapFont
{
    // Original 5 x 7 uppercase glyphs, built from quads. No texture or font file.
    MeshData text(std::string_view value);
    float width(std::string_view value);
}
