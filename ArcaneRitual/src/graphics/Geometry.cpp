#include "Geometry.h"

#include <glad/gl.h>

#include <limits>
#include <stdexcept>

/**
 * Responsabilità: carica MeshData dalla CPU alla GPU e disegna la mesh indicizzata. Scene possiede
 * gli oggetti Geometry; Renderer e i passaggi di post processing chiamano draw().
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Valida la mesh e i limiti dei tipi OpenGL prima di convertire dimensioni e trasferire dati alla
    // GPU.
    Geometry::Geometry(const MeshData& mesh)
    {
        mesh.validate();
        if (mesh.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizei>::max())
            || mesh.vertices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(glm::vec2)
            || mesh.indices.size() > static_cast<std::size_t>(std::numeric_limits<GLsizeiptr>::max()) / sizeof(std::uint32_t))
        {
            throw std::invalid_argument("Geometry: mesh troppo grande per OpenGL.");
        }

        indexCount_ = static_cast<GLsizei>(mesh.indices.size());
        // Genera il VAO che conserverà la configurazione di lettura degli attributi e l'associazione
        // al buffer degli indici.
        glGenVertexArrays(1, &vao_);
        glGenBuffers(1, &vbo_);
        glGenBuffers(1, &ebo_);
        if (vao_ == 0 || vbo_ == 0 || ebo_ == 0)
        {
            release();
            throw std::runtime_error("Geometry: allocazione VAO/VBO/EBO non riuscita.");
        }

        glBindVertexArray(vao_);
        glBindBuffer(GL_ARRAY_BUFFER, vbo_);
        // Copia le posizioni locali nel VBO: dimensione in byte, puntatore ai dati CPU, utilizzo
        // statico perché i vertici non cambiano nei frame.
        glBufferData(GL_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh.vertices.size() * sizeof(glm::vec2)),
            mesh.vertices.data(), GL_STATIC_DRAW);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
        // Copia gli indici nell'EBO; ogni indice uint32 seleziona un vertice del VBO per formare i
        // triangoli.
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, static_cast<GLsizeiptr>(mesh.indices.size() * sizeof(std::uint32_t)),
            mesh.indices.data(), GL_STATIC_DRAW);

        glEnableVertexAttribArray(0);
        // Attributo 0: due float non normalizzati, passo sizeof(vec2), offset iniziale nullo. nullptr
        // qui indica un offset nel buffer, non dati CPU.
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(glm::vec2), nullptr);
        // The element buffer binding remains part of this VAO's state.
        glBindVertexArray(0);
        glBindBuffer(GL_ARRAY_BUFFER, 0);

        if (glGetError() != GL_NO_ERROR)
        {
            release();
            throw std::runtime_error("Geometry: errore durante il caricamento dei buffer GPU.");
        }
    }

    Geometry::~Geometry()
    {
        release();
    }

    // Rilascio tollerante agli handle nulli, usato anche nei percorsi d'errore del costruttore.
    // Azzerare gli ID impedisce una seconda cancellazione.
    void Geometry::release()
    {
        if (ebo_ != 0) glDeleteBuffers(1, &ebo_);
        if (vbo_ != 0) glDeleteBuffers(1, &vbo_);
        if (vao_ != 0) glDeleteVertexArrays(1, &vao_);
        ebo_ = vbo_ = vao_ = 0;
    }

    // Seleziona il VAO e disegna indexCount indici. Con EBO associato, nullptr indica offset zero nel
    // buffer degli indici.
    void Geometry::draw() const
    {
        glBindVertexArray(vao_);
        glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    }
}
