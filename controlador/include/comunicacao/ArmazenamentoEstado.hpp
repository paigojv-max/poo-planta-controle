/*
 * Responsável por carregar e salvar EstadoControlador no arquivo
 * controlador_estado.json (padrão Repository), utilizando EscritaAtomica
 * para a gravação. Trata arquivo ausente como estado inicial e sinaliza
 * conteúdo inválido por meio de ErroControlador.
 * Não é responsável por interpretar o estado nem por decidir comandos.
 */
#ifndef ARMAZENAMENTO_ESTADO_HPP
#define ARMAZENAMENTO_ESTADO_HPP

#include <filesystem>

#include "modelos/EstadoControlador.hpp"

class ArmazenamentoEstado {
public:
    /** @parametro caminho Caminho de controlador_estado.json. */
    explicit ArmazenamentoEstado(std::filesystem::path caminho);

    /**
     * @resumo Carrega o estado persistido.
     * @retorno Estado salvo, ou o estado inicial se o arquivo não existir.
     * @excecao ErroControlador (Estado) se o arquivo existir mas estiver corrompido.
     */
    EstadoControlador carregar() const;

    /**
     * @resumo Salva o estado atomicamente.
     * @parametro estado Estado a gravar.
     * @excecao ErroControlador (Escrita) se a gravação falhar.
     */
    void salvar(const EstadoControlador& estado) const;

private:
    std::filesystem::path caminho_;
};

#endif
