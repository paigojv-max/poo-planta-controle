/*
 * Implementa a validação e a consulta dos campos de um alarme.
 */
#include "modelos/Alarme.hpp"

#include <utility>

#include "erros/ErroControlador.hpp"

Alarme::Alarme(std::string codigo, std::string mensagem, std::string severidade)
    : codigo_(std::move(codigo)), mensagem_(std::move(mensagem)), severidade_(std::move(severidade)) {
    if (codigo_.empty() || mensagem_.empty() || (severidade_ != "aviso" && severidade_ != "critico")) {
        throw ErroControlador("alarme invalido: " + codigo_);
    }
}

const std::string& Alarme::codigo() const noexcept { return codigo_; }
const std::string& Alarme::mensagem() const noexcept { return mensagem_; }
const std::string& Alarme::severidade() const noexcept { return severidade_; }
