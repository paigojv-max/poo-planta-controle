/*
 * Responsável por gerenciar o ciclo de vida dos comandos de atuação:
 * gerar ids crescentes, registrar o comando pendente, reconhecer sua
 * confirmação por ultimo_comando e identificar sua expiração após o prazo
 * configurado. Garante no máximo um novo comando por aquisição e aguarda a
 * confirmação (ou expiração) do comando anterior antes de emitir outro.
 * Mantém seu estado em EstadoControlador.
 * Não decide os valores de atuação, não publica arquivos e não valida
 * os dados da planta.
 */
#ifndef GERENCIADOR_COMANDO_HPP
#define GERENCIADOR_COMANDO_HPP

#include <optional>

#include "modelos/Atuadores.hpp"
#include "modelos/ComandoAtuacao.hpp"
#include "modelos/DadosPlanta.hpp"
#include "modelos/EstadoControlador.hpp"

class GerenciadorComando {
public:
    /** Mesmo prazo padrão da planta (--timeout-comando 5). */
    static constexpr int TIMEOUT_PADRAO = 5;

    /**
     * @parametro timeoutCiclos Ciclos sem confirmação até o comando expirar (> 0).
     * @excecao ErroControlador (Invalida) se timeoutCiclos <= 0.
     */
    explicit GerenciadorComando(int timeoutCiclos = TIMEOUT_PADRAO);

    int timeoutCiclos() const noexcept;

    /**
     * @resumo Atualiza o último comando com a observação da planta: confirmado
     *         se ultimo_comando >= id; expirado se ainda pendente e
     *         ciclo - cicloEmissao >= timeout.
     * @parametro estado Estado com o último comando (alterado no lugar).
     * @parametro dados Aquisição atual, da mesma sessão do estado.
     * @retorno Cópia do comando avaliado, ou vazio se não houver comando.
     */
    std::optional<ComandoAtuacao> avaliar(EstadoControlador& estado, const DadosPlanta& dados) const;

    /**
     * @resumo Indica se um novo comando pode ser emitido para esta aquisição:
     *         nenhum comando foi emitido neste ciclo e o anterior não está pendente.
     * @parametro estado Estado já avaliado com avaliar().
     * @parametro dados Aquisição atual.
     * @retorno true se pode emitir.
     */
    bool podeEmitir(const EstadoControlador& estado, const DadosPlanta& dados) const;

    /**
     * @resumo Cria e registra o próximo comando, com
     *         id = max(último id emitido, ultimo_comando da planta) + 1.
     * @parametro estado Estado a atualizar.
     * @parametro dados Aquisição que motivou a emissão.
     * @parametro atuacao Percentuais decididos pela política.
     * @retorno Comando pendente emitido.
     * @excecao ErroControlador (Invalida) se podeEmitir() for falso ou a sessão
     *          do estado diferir da aquisição; o estado não muda.
     */
    ComandoAtuacao emitir(EstadoControlador& estado, const DadosPlanta& dados, const Atuadores& atuacao) const;

private:
    int timeoutCiclos_;
};

#endif
