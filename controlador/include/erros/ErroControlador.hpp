/*
 * Representa uma falha identificada pelo controlador, como arquivo ausente,
 * JSON inválido, dados incompatíveis ou estado corrompido.
 * Carrega uma mensagem de diagnóstico para que a CLI retorne código diferente
 * de zero sem sobrescrever a telemetria válida anterior.
 * Não é responsável por tratar ou recuperar a falha.
 */
#ifndef ERRO_CONTROLADOR_HPP
#define ERRO_CONTROLADOR_HPP

#include <exception>
#include <string>

class ErroControlador : public std::exception {
public:
    /**
     * @resumo Cria o erro com a mensagem de diagnóstico.
     * @parametro mensagem Texto que descreve a falha (pode ser vazio).
     */
    explicit ErroControlador(std::string mensagem);

    /**
     * @resumo Devolve a mensagem para captura via std::exception.
     * @retorno Ponteiro para o texto, válido enquanto o erro existir.
     */
    const char* what() const noexcept override;

    /**
     * @resumo Consulta a mensagem de diagnóstico.
     * @retorno Referência à mensagem informada na construção.
     */
    const std::string& mensagem() const noexcept;

private:
    std::string mensagem_;
};

#endif
