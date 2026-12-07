/*
 * Implementa o armazenamento do estado do controlador.
 */
#include "modelos/EstadoControlador.hpp"

#include <utility>

#include "erros/ErroControlador.hpp"

EstadoControlador::EstadoControlador(std::string sessao, std::int64_t ultimoCiclo,
                                     std::optional<ComandoAtuacao> comando)
    : sessao_(std::move(sessao)), ultimoCiclo_(ultimoCiclo), comando_(std::move(comando)) {
    if (ultimoCiclo_ < 0 || (comando_ && comando_->sessao() != sessao_)) {
        throw ErroControlador("estado do controlador inconsistente", CategoriaErro::Estado);
    }
}

const std::string& EstadoControlador::sessao() const noexcept { return sessao_; }
std::int64_t EstadoControlador::ultimoCiclo() const noexcept { return ultimoCiclo_; }
const std::optional<ComandoAtuacao>& EstadoControlador::comando() const noexcept { return comando_; }

void EstadoControlador::reiniciarSessao(const std::string& sessao) {
    sessao_ = sessao;
    ultimoCiclo_ = 0;
    comando_.reset();
}

void EstadoControlador::registrarCiclo(std::int64_t ciclo) noexcept { ultimoCiclo_ = ciclo; }

void EstadoControlador::definirComando(const ComandoAtuacao& comando) { comando_ = comando; }
