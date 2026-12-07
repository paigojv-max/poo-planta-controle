/*
 * Implementa a leitura e a interpretação do arquivo planta.json.
 */
#include "aquisicao/LeitorPlanta.hpp"

#include <fstream>
#include <utility>

#include "erros/ErroControlador.hpp"

LeitorPlanta::LeitorPlanta(std::filesystem::path caminho) : caminho_(std::move(caminho)) {}

nlohmann::json LeitorPlanta::ler() const {
    std::ifstream arquivo(caminho_);
    if (!arquivo) {
        throw ErroControlador("planta.json ausente ou ilegivel: " + caminho_.string(),
                              CategoriaErro::Ausente);
    }
    try {
        return nlohmann::json::parse(arquivo);
    } catch (const nlohmann::json::parse_error& erro) {
        throw ErroControlador(std::string("planta.json com JSON invalido: ") + erro.what(),
                              CategoriaErro::Invalida);
    }
}
