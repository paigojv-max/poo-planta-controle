/*
 * Implementa a construção e a consulta da mensagem de erro.
 */
#include "erros/ErroControlador.hpp"

#include <utility>

ErroControlador::ErroControlador(std::string mensagem) : mensagem_(std::move(mensagem)) {}

const char* ErroControlador::what() const noexcept {
    return mensagem_.c_str();
}

const std::string& ErroControlador::mensagem() const noexcept {
    return mensagem_;
}
