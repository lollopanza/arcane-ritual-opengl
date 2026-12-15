#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>

#include <filesystem>
#include <string>
#include <unordered_map>

namespace arcane
{
    // Owns one linked program. A current context is required for its lifetime.
    /**
     * Responsabilità: possiede un programma OpenGL ottenuto compilando e collegando un vertex shader
     * e un fragment shader. Renderer, BackgroundRenderer e PostProcessor lo usano per selezionare il
     * calcolo eseguito sulla GPU.
     *
     * Gli attributi cambiano per vertice; le uniform sono parametri condivisi dalle invocazioni del
     * draw. use() deve attivare il programma prima di setMat4/setVec4/setFloat/setInt.
     *
     * Le matrici GLM sono inviate con transpose=GL_FALSE; negli shader si usano vettori colonna e
     * prodotti P*M*posizione. Un sampler riceve il numero dell'unità texture, mentre glBindTexture
     * seleziona l'oggetto collegato a quell'unità.
     *
     * La cache uniformLocations_ evita ricerche ripetute dei nomi nel driver. Errori di compilazione
     * e link includono i log GLSL. Il distruttore libera il programma; le copie sono vietate per non
     * duplicarne il possesso.
     */
    class Shader final
    {
    public:
        Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath);
        ~Shader();

        Shader(const Shader&) = delete;
        Shader& operator=(const Shader&) = delete;
        Shader(Shader&&) = delete;
        Shader& operator=(Shader&&) = delete;

        void use() const;
        // Activate this program with use() before setting uniforms.
        void setMat4(const std::string& name, const glm::mat4& value);
        void setVec4(const std::string& name, const glm::vec4& value);
        void setFloat(const std::string& name, float value);
        void setInt(const std::string& name, int value);

    private:
        int uniformLocation(const std::string& name);

        // Handle del programma collegato nel driver, non un percorso o il testo GLSL.
        unsigned int program_ = 0;
        // Cache nome -> location del programma: le location non sono condivise fra programmi diversi.
        std::unordered_map<std::string, int> uniformLocations_;
    };
}
