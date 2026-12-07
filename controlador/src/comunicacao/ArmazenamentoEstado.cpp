/*
 * Implementa a persistência do estado do controlador.
 */
#include "comunicacao/ArmazenamentoEstado.hpp"

#include <fstream>
#include <utility>

#include "comunicacao/ConversorJson.hpp"
#include "comunicacao/EscritaAtomica.hpp"
#include "erros/ErroControlador.hpp"

ArmazenamentoEstado::ArmazenamentoEstado(std::filesystem::path caminho) : caminho_(std::move(caminho)) {}

EstadoControlador ArmazenamentoEstado::carregar() const {
    std::ifstream arquivo(caminho_);
    if (!arquivo) {
        return EstadoControlador();
    }
    nlohmann::json documento;
    try {
        documento = nlohmann::json::parse(arquivo);
    } catch (const nlohmann::json::parse_error&) {
        throw ErroControlador("controlador_estado.json com JSON invalido", CategoriaErro::Estado);
    }
    return conversor_json::estadoDeJson(documento);
}

void ArmazenamentoEstado::salvar(const EstadoControlador& estado) const {
    escreverAtomicamente(caminho_, conversor_json::estado(estado).dump(2) + "\n");
}
