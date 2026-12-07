/*
 * Representa o conjunto de informações de um determinado ciclo da planta,
 * incluindo as leituras dos sensores, os valores dos atuadores e os dados
 * de identificação e confirmação da aquisição.
 * Esta classe apenas organiza e representa os dados recebidos, não sendo
 * responsável pela leitura do arquivo JSON ou pela validação das informações.
 */
#ifndef DADOS_PLANTA_HPP
#define DADOS_PLANTA_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "modelos/Atuadores.hpp"
#include "modelos/Leitura.hpp"

class DadosPlanta {
public:
    /**
     * @resumo Cria o snapshot de um ciclo.
     * @parametro versao Versão do contrato.
     * @parametro sessao Identificador da sessão da planta.
     * @parametro ciclo Número do ciclo dentro da sessão.
     * @parametro timestamp Texto UTC original (preservado para a telemetria).
     * @parametro instanteEpoch Mesmo instante em segundos desde a época Unix.
     * @parametro leituras Leituras do ciclo.
     * @parametro atuadores Atuação efetivamente aplicada.
     * @parametro ultimoComando Maior id aceito pela planta na sessão.
     * @parametro erroComando Diagnóstico textual do comando, se houver.
     * @parametro motivoSeguro Motivo do estado seguro, se houver.
     */
    DadosPlanta(int versao, std::string sessao, std::int64_t ciclo, std::string timestamp,
                std::int64_t instanteEpoch, std::vector<Leitura> leituras, Atuadores atuadores,
                std::int64_t ultimoComando, std::optional<std::string> erroComando,
                std::optional<std::string> motivoSeguro);

    int versao() const noexcept;
    const std::string& sessao() const noexcept;
    std::int64_t ciclo() const noexcept;
    const std::string& timestamp() const noexcept;
    std::int64_t instanteEpoch() const noexcept;
    const std::vector<Leitura>& leituras() const noexcept;
    const Atuadores& atuadores() const noexcept;
    std::int64_t ultimoComando() const noexcept;
    const std::optional<std::string>& erroComando() const noexcept;
    const std::optional<std::string>& motivoSeguro() const noexcept;

    /**
     * @resumo Busca a leitura de uma grandeza.
     * @parametro tipo Grandeza procurada (ex.: "nivel").
     * @retorno Referência à leitura correspondente.
     * @excecao ErroControlador (Invalida) se não houver leitura desse tipo.
     */
    const Leitura& leituraPorTipo(const std::string& tipo) const;

private:
    int versao_;
    std::string sessao_;
    std::int64_t ciclo_;
    std::string timestamp_;
    std::int64_t instanteEpoch_;
    std::vector<Leitura> leituras_;
    Atuadores atuadores_;
    std::int64_t ultimoComando_;
    std::optional<std::string> erroComando_;
    std::optional<std::string> motivoSeguro_;
};

#endif
