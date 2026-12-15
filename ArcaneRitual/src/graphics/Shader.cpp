#include "Shader.h"

#include <glad/gl.h>
#include <glm/gtc/type_ptr.hpp>

#include <fstream>
#include <sstream>
#include <stdexcept>

namespace
{
    // Legge il sorgente GLSL da disco. Il percorso è relativo alla directory di lavoro se il chiamante
    // non fornisce un percorso assoluto.
    std::string readSource(const std::filesystem::path& path)
    {
        std::ifstream file(path, std::ios::binary);
        if (!file)
        {
            throw std::runtime_error("Shader non trovato: " + path.string()
                + ". Verificare la cartella shaders accanto all'eseguibile e la directory di lavoro.");
        }
        std::ostringstream source;
        source << file.rdbuf();
        if (file.bad())
        {
            throw std::runtime_error("Lettura shader fallita: " + path.string());
        }
        return source.str();
    }

    // Compila un singolo stadio nel driver OpenGL, distinto dalla compilazione C++ eseguita da MSVC;
    // in caso di errore restituisce il log attraverso un'eccezione.
    GLuint compileStage(GLenum type, const std::string& source, const std::filesystem::path& path)
    {
        const GLuint shader = glCreateShader(type);
        if (shader == 0)
        {
            throw std::runtime_error("Creazione shader fallita: " + path.string());
        }
        const char* text = source.c_str();
        // Fornisce il testo al driver; glCompileShader avvia poi la compilazione. Il risultato deve
        // essere verificato con GL_COMPILE_STATUS.
        glShaderSource(shader, 1, &text, nullptr);
        glCompileShader(shader);

        GLint compiled = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (compiled != GL_TRUE)
        {
            GLint length = 0;
            glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &length);
            std::string log(static_cast<std::size_t>(length > 0 ? length : 1), '\0');
            glGetShaderInfoLog(shader, static_cast<GLsizei>(log.size()), nullptr, log.data());
            glDeleteShader(shader);
            throw std::runtime_error("Compilazione shader fallita: " + path.string() + "\n" + log);
        }
        return shader;
    }
}

/**
 * Responsabilità: possiede un programma OpenGL ottenuto compilando e collegando un vertex shader e un
 * fragment shader. Renderer, BackgroundRenderer e PostProcessor lo usano per selezionare il calcolo
 * eseguito sulla GPU.
 *
 * I contratti e le formule del modulo sono descritti anche nel relativo header. Le note seguenti
 * spiegano i passaggi nel punto in cui vengono eseguiti.
 */
namespace arcane
{
    // Compila vertici e frammenti, li associa a un programma e controlla il link. Il blocco catch
    // libera anche le risorse create solo parzialmente.
    Shader::Shader(const std::filesystem::path& vertexPath, const std::filesystem::path& fragmentPath)
    {
        const auto vertexSource = readSource(vertexPath);
        const auto fragmentSource = readSource(fragmentPath);
        GLuint vertex = 0;
        GLuint fragment = 0;
        GLuint program = 0;
        try
        {
            vertex = compileStage(GL_VERTEX_SHADER, vertexSource, vertexPath);
            fragment = compileStage(GL_FRAGMENT_SHADER, fragmentSource, fragmentPath);
            program = glCreateProgram();
            if (program == 0)
            {
                throw std::runtime_error("Creazione programma shader fallita.");
            }
            glAttachShader(program, vertex);
            glAttachShader(program, fragment);
            // Collega i due stadi e verifica la compatibilità delle interfacce fra vertex e fragment
            // shader.
            glLinkProgram(program);

            GLint linked = GL_FALSE;
            glGetProgramiv(program, GL_LINK_STATUS, &linked);
            if (linked != GL_TRUE)
            {
                GLint length = 0;
                glGetProgramiv(program, GL_INFO_LOG_LENGTH, &length);
                std::string log(static_cast<std::size_t>(length > 0 ? length : 1), '\0');
                glGetProgramInfoLog(program, static_cast<GLsizei>(log.size()), nullptr, log.data());
                throw std::runtime_error("Link programma shader fallito: " + vertexPath.string()
                    + " + " + fragmentPath.string() + "\n" + log);
            }
        }
        catch (...)
        {
            if (program != 0) glDeleteProgram(program);
            if (fragment != 0) glDeleteShader(fragment);
            if (vertex != 0) glDeleteShader(vertex);
            throw;
        }

        // Dopo un link riuscito il programma conserva l'eseguibile: gli oggetti dei singoli stadi
        // possono essere scollegati e cancellati.
        glDetachShader(program, vertex);
        glDetachShader(program, fragment);
        glDeleteShader(vertex);
        glDeleteShader(fragment);
        program_ = program;
    }

    // Libera il programma collegato mentre il contesto OpenGL è ancora corrente.
    Shader::~Shader()
    {
        glDeleteProgram(program_);
    }

    // Rende program_ il programma attivo del contesto; draw e glUniform successivi useranno questo
    // stato.
    void Shader::use() const
    {
        glUseProgram(program_);
    }

    // Cerca prima nella cache. Una location negativa segnala una uniform assente o eliminata dal
    // compilatore perché non usata.
    int Shader::uniformLocation(const std::string& name)
    {
        const auto found = uniformLocations_.find(name);
        if (found != uniformLocations_.end()) return found->second;

        const GLint location = glGetUniformLocation(program_, name.c_str());
        if (location < 0)
        {
            throw std::runtime_error("Uniform shader assente o non attiva: " + name);
        }
        uniformLocations_.emplace(name, location);
        return location;
    }

    // Invia una matrice 4x4 column-major: value_ptr espone i float GLM, count=1 invia una matrice e
    // GL_FALSE evita la trasposizione.
    void Shader::setMat4(const std::string& name, const glm::mat4& value)
    {
        glUniformMatrix4fv(uniformLocation(name), 1, GL_FALSE, glm::value_ptr(value));
    }

    // Invia quattro componenti float, per esempio RGBA. La uniform appartiene al programma attivato
    // con use().
    void Shader::setVec4(const std::string& name, const glm::vec4& value)
    {
        glUniform4fv(uniformLocation(name), 1, glm::value_ptr(value));
    }

    // Invia uno scalare float, usato per tempi, intensità e progressi delle animazioni.
    void Shader::setFloat(const std::string& name, float value)
    {
        glUniform1f(uniformLocation(name), value);
    }

    // Invia uno scalare intero; per i sampler è l'indice dell'unità texture, non l'ID dell'oggetto
    // texture.
    void Shader::setInt(const std::string& name, int value)
    {
        glUniform1i(uniformLocation(name), value);
    }
}
