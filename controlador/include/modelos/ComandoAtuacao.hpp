/*
 * Representa uma solicitação de atuação enviada pelo controlador à planta
 * (padrão Command). Organiza o id, a sessão, os valores solicitados para os
 * atuadores, o ciclo da aquisição que motivou a emissão e o estado do
 * comando: pendente, confirmado ou expirado.
 * Permite associar a solicitação à confirmação observada na planta, pois
 * a emissão do comando não prova sua aplicação. Transições só partem de
 * pendente: um comando confirmado ou expirado não muda mais.
 * Não é responsável por decidir, publicar ou gerenciar o ciclo de vida
 * dos comandos; isso cabe a PoliticaControle, PublicadorComando e
 * GerenciadorComando.
 */
#ifndef COMANDO_ATUACAO_HPP
#define COMANDO_ATUACAO_HPP

#include <cstdint>
#include <string>

#include "modelos/Atuadores.hpp"

enum class EstadoComando { Pendente, Confirmado, Expirado };

/**
 * @resumo Converte o estado para texto ("pendente", "confirmado", "expirado").
 * @parametro estado Valor a converter.
 * @retorno Texto usado na telemetria e no estado persistido.
 */
std::string textoEstadoComando(EstadoComando estado);

/**
 * @resumo Converte texto para EstadoComando.
 * @parametro texto "pendente", "confirmado" ou "expirado".
 * @retorno Estado correspondente.
 * @excecao ErroControlador (Estado) se o texto for desconhecido.
 */
EstadoComando estadoComandoDeTexto(const std::string& texto);

class ComandoAtuacao {
public:
    /**
     * @resumo Cria um comando.
     * @parametro sessao Sessão da planta à qual o comando se destina (não vazia).
     * @parametro id Identificador positivo, crescente na sessão.
     * @parametro atuadores Percentuais solicitados.
     * @parametro cicloEmissao Ciclo da aquisição que motivou a emissão (> 0).
     * @parametro estado Estado inicial (padrão: pendente).
     * @excecao ErroControlador (Invalida) se sessão vazia, id <= 0 ou ciclo <= 0.
     */
    ComandoAtuacao(std::string sessao, std::int64_t id, Atuadores atuadores, std::int64_t cicloEmissao,
                   EstadoComando estado = EstadoComando::Pendente);

    const std::string& sessao() const noexcept;
    std::int64_t id() const noexcept;
    const Atuadores& atuadores() const noexcept;
    std::int64_t cicloEmissao() const noexcept;
    EstadoComando estado() const noexcept;

    /**
     * @resumo Marca como confirmado pela planta.
     * @retorno true se mudou (estava pendente); false se já estava confirmado ou expirado.
     */
    bool confirmar() noexcept;

    /**
     * @resumo Marca como expirado (prazo de confirmação esgotado).
     * @retorno true se mudou (estava pendente); false caso contrário.
     */
    bool expirar() noexcept;

private:
    std::string sessao_;
    std::int64_t id_;
    Atuadores atuadores_;
    std::int64_t cicloEmissao_;
    EstadoComando estado_;
};

#endif
