/*
 * Representa um alarme identificado pelo controlador.
 * Esta classe armazena o código, a mensagem e a severidade do alarme,
 * não sendo responsável por identificar condições de alarme ou
 * comunicar essas ocorrências ao supervisório.
 */
#ifndef ALARME_HPP
#define ALARME_HPP

#include <string>

class Alarme {
public:
    /**
     * @resumo Cria um alarme.
     * @parametro codigo Identificador estável (ex.: NIVEL_BAIXO).
     * @parametro mensagem Texto para o operador.
     * @parametro severidade "aviso" ou "critico".
     * @excecao ErroControlador (Invalida) se código ou mensagem forem vazios ou a severidade for desconhecida.
     */
    Alarme(std::string codigo, std::string mensagem, std::string severidade);

    const std::string& codigo() const noexcept;
    const std::string& mensagem() const noexcept;
    const std::string& severidade() const noexcept;

private:
    std::string codigo_;
    std::string mensagem_;
    std::string severidade_;
};

#endif
