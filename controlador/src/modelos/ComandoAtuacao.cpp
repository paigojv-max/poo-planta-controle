/*
 * Implementa o comando de atuação e as transições de estado.
 */
#include "modelos/ComandoAtuacao.hpp"

#include <utility>

#include "erros/ErroControlador.hpp"

std::string textoEstadoComando(EstadoComando estado) {
    switch (estado) {
        case EstadoComando::Pendente:
            return "pendente";
        case EstadoComando::Confirmado:
            return "confirmado";
        case EstadoComando::Expirado:
            break;
    }
    return "expirado";
}

EstadoComando estadoComandoDeTexto(const std::string& texto) {
    if (texto == "pendente") {
        return EstadoComando::Pendente;
    }
    if (texto == "confirmado") {
        return EstadoComando::Confirmado;
    }
    if (texto == "expirado") {
        return EstadoComando::Expirado;
    }
    throw ErroControlador("estado de comando desconhecido: " + texto, CategoriaErro::Estado);
}

ComandoAtuacao::ComandoAtuacao(std::string sessao, std::int64_t id, Atuadores atuadores, std::int64_t cicloEmissao,
                               EstadoComando estado)
    : sessao_(std::move(sessao)), id_(id), atuadores_(atuadores), cicloEmissao_(cicloEmissao), estado_(estado) {
    if (sessao_.empty() || id_ <= 0 || cicloEmissao_ <= 0) {
        throw ErroControlador("comando invalido: sessao vazia, id ou ciclo nao positivo");
    }
}

const std::string& ComandoAtuacao::sessao() const noexcept { return sessao_; }
std::int64_t ComandoAtuacao::id() const noexcept { return id_; }
const Atuadores& ComandoAtuacao::atuadores() const noexcept { return atuadores_; }
std::int64_t ComandoAtuacao::cicloEmissao() const noexcept { return cicloEmissao_; }
EstadoComando ComandoAtuacao::estado() const noexcept { return estado_; }

bool ComandoAtuacao::confirmar() noexcept {
    if (estado_ != EstadoComando::Pendente) {
        return false;
    }
    estado_ = EstadoComando::Confirmado;
    return true;
}

bool ComandoAtuacao::expirar() noexcept {
    if (estado_ != EstadoComando::Pendente) {
        return false;
    }
    estado_ = EstadoComando::Expirado;
    return true;
}
