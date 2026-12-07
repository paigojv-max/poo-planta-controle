/*
 * Implementa a publicação atômica do comando.
 */
#include "comunicacao/PublicadorComando.hpp"

#include <utility>

#include "comunicacao/ConversorJson.hpp"
#include "comunicacao/EscritaAtomica.hpp"

PublicadorComando::PublicadorComando(std::filesystem::path caminho) : caminho_(std::move(caminho)) {}

void PublicadorComando::publicar(const ComandoAtuacao& comando) const {
    escreverAtomicamente(caminho_, conversor_json::comandoPlanta(comando).dump(2) + "\n");
}
