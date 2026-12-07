/*
 * Implementa a construção e a consulta da mensagem e da categoria do erro.
 */
#include "erros/ErroControlador.hpp"

#include <utility>

ErroControlador::ErroControlador(std::string mensagem, CategoriaErro categoria)
    : mensagem_(std::move(mensagem)), categoria_(categoria) {}

const char* ErroControlador::what() const noexcept {
    return mensagem_.c_str();
}

const std::string& ErroControlador::mensagem() const noexcept {
    return mensagem_;
}

CategoriaErro ErroControlador::categoria() const noexcept {
    return categoria_;
}
