#pragma once

#include "MeshData.h"

namespace arcane
{
    // Construct and destroy only while an OpenGL context is current.
    /**
     * Responsabilità: carica MeshData dalla CPU alla GPU e disegna la mesh indicizzata. Scene
     * possiede gli oggetti Geometry; Renderer e i passaggi di post processing chiamano draw().
     *
     * VBO contiene le posizioni vec2; EBO contiene gli indici uint32; VAO conserva la descrizione
     * dell'attributo 0 e il collegamento all'EBO. Byte trasferiti = numeroElementi * sizeof(tipo).
     *
     * glDrawElements interpreta ogni terna di indici come un triangolo: il numero passato è il numero
     * degli indici, non dei triangoli. L'attributo 0 legge due float per vertice, con passo
     * sizeof(glm::vec2).
     *
     * RAII: il costruttore acquisisce gli oggetti OpenGL e il distruttore li rilascia. Copia e
     * spostamento sono vietati per mantenere un unico proprietario degli handle; costruzione e
     * distruzione richiedono un contesto corrente.
     */
    class Geometry final
    {
    public:
        explicit Geometry(const MeshData& mesh);
        ~Geometry();

        // L'oggetto possiede gli handle: vietare le copie impedisce che due distruttori cancellino gli
        // stessi buffer.
        Geometry(const Geometry&) = delete;
        Geometry& operator=(const Geometry&) = delete;
        Geometry(Geometry&&) = delete;
        Geometry& operator=(Geometry&&) = delete;

        void draw() const;

    private:
        void release();

        // Descrive come leggere le posizioni e quale EBO usare; l'ID zero rappresenta l'assenza di
        // risorsa.
        unsigned int vao_ = 0;
        // Buffer GPU delle coordinate locali dei vertici.
        unsigned int vbo_ = 0;
        // Buffer GPU degli indici dei triangoli.
        unsigned int ebo_ = 0;
        // Numero degli indici da passare a glDrawElements, pari a tre volte il numero dei triangoli.
        int indexCount_ = 0;
    };
}
