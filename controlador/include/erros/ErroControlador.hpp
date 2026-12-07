/*
 * Representa uma falha identificada pelo controlador, como arquivo ausente,
 * JSON inválido, dados incompatíveis ou estado corrompido.
 * Carrega uma mensagem de diagnóstico e uma categoria, para que a CLI retorne
 * código diferente de zero sem sobrescrever a telemetria válida anterior e
 * para que o diagnóstico de aquisição distinga "ausente" de "inválida".
 * Não é responsável por tratar ou recuperar a falha.
 */
#ifndef ERRO_CONTROLADOR_HPP
#define ERRO_CONTROLADOR_HPP

#include <exception>
#include <string>

/** @resumo Natureza da falha, usada no diagnóstico de aquisição. */
enum class CategoriaErro {
    Ausente,   ///< arquivo esperado não existe
    Invalida,  ///< conteúdo malformado, tipo/unidade incompatível ou fora da faixa
    Estado,    ///< estado persistido do controlador corrompido
    Escrita    ///< falha ao publicar um arquivo
};

class ErroControlador : public std::exception {
public:
    /**
     * @resumo Cria o erro com a mensagem de diagnóstico.
     * @parametro mensagem Texto que descreve a falha (pode ser vazio).
     * @parametro categoria Natureza da falha; padrão: Invalida.
     */
    explicit ErroControlador(std::string mensagem, CategoriaErro categoria = CategoriaErro::Invalida);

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

    /**
     * @resumo Consulta a categoria da falha.
     * @retorno Categoria informada na construção.
     */
    CategoriaErro categoria() const noexcept;

private:
    std::string mensagem_;
    CategoriaErro categoria_;
};

#endif
