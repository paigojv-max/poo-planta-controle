/*
 * Representa o conjunto de informações disponibilizadas pelo controlador
 * ao supervisório, reunindo os dados da planta e os alarmes identificados,
 * o diagnóstico e a idade da aquisição, a política em uso e a situação dos
 * comandos (o avaliado nesta aquisição e o emitido, se houver).
 * Esta classe utiliza DadosPlanta para representar as informações do ciclo,
 * sem duplicar seus atributos, e não é responsável pela leitura, validação
 * ou publicação dos dados.
 */
#ifndef TELEMETRIA_HPP
#define TELEMETRIA_HPP

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "modelos/Alarme.hpp"
#include "modelos/ComandoAtuacao.hpp"
#include "modelos/DadosPlanta.hpp"
#include "monitoramento/DiagnosticoAquisicao.hpp"

class Telemetria {
public:
    /**
     * @parametro dados Aquisição de origem (preservada integralmente).
     * @parametro alarmes Alarmes ativos.
     * @parametro diagnostico Ok ou Obsoleta.
     * @parametro idadeSegundos Idade da aquisição no instante do processamento.
     * @parametro prazoObsolescencia Prazo usado no diagnóstico, em segundos.
     * @parametro politica Nome da política de controle.
     * @parametro comandoAvaliado Comando anterior com o estado observado nesta aquisição.
     * @parametro comandoEmitido Comando emitido nesta aquisição, se houver.
     */
    Telemetria(DadosPlanta dados, std::vector<Alarme> alarmes, DiagnosticoAquisicao diagnostico,
               std::int64_t idadeSegundos, int prazoObsolescencia, std::string politica,
               std::optional<ComandoAtuacao> comandoAvaliado, std::optional<ComandoAtuacao> comandoEmitido);

    const DadosPlanta& dados() const noexcept;
    const std::vector<Alarme>& alarmes() const noexcept;
    DiagnosticoAquisicao diagnostico() const noexcept;
    std::int64_t idadeSegundos() const noexcept;
    int prazoObsolescencia() const noexcept;
    const std::string& politica() const noexcept;
    const std::optional<ComandoAtuacao>& comandoAvaliado() const noexcept;
    const std::optional<ComandoAtuacao>& comandoEmitido() const noexcept;

private:
    DadosPlanta dados_;
    std::vector<Alarme> alarmes_;
    DiagnosticoAquisicao diagnostico_;
    std::int64_t idadeSegundos_;
    int prazoObsolescencia_;
    std::string politica_;
    std::optional<ComandoAtuacao> comandoAvaliado_;
    std::optional<ComandoAtuacao> comandoEmitido_;
};

#endif
