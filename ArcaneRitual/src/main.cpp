#include "core/Application.h"

#include <cstdlib>
#include <exception>
#include <iostream>

/**
 * Ingresso del programma: costruisce Application e avvia run(). Le eccezioni attraversano lo stack
 * liberando le risorse RAII; il gestore finale mostra l'errore e restituisce un codice di uscita non
 * nullo.
 */
int main()
{
    try
    {
        arcane::Application application;
        application.run();
        return EXIT_SUCCESS;
    }
    catch (const std::exception& error)
    {
        std::cerr << "Arcane Ritual: " << error.what() << '\n';
        return EXIT_FAILURE;
    }
}
