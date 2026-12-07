/*
 * Responsável por publicar os comandos de atuação destinados à planta,
 * convertendo suas informações para JSON (ConversorJson) e realizando a
 * escrita no arquivo de comunicação por meio de escreverAtomicamente.
 * Não é responsável por decidir ou gerenciar as solicitações de atuação.
 */
#ifndef PUBLICADOR_COMANDO_HPP
#define PUBLICADOR_COMANDO_HPP

#include <filesystem>

#include "modelos/ComandoAtuacao.hpp"

class PublicadorComando {
public:
    /** @parametro caminho Caminho de comando_planta.json. */
    explicit PublicadorComando(std::filesystem::path caminho);

    /**
     * @resumo Publica o comando no formato do contrato (versao, sessao, id, atuadores).
     * @parametro comando Comando a publicar.
     * @excecao ErroControlador (Escrita) se a escrita falhar; o arquivo anterior é preservado.
     */
    void publicar(const ComandoAtuacao& comando) const;

private:
    std::filesystem::path caminho_;
};

#endif
