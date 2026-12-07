/*
 * Implementa o armazenamento e a consulta da telemetria.
 */
#include "modelos/Telemetria.hpp"

#include <utility>

Telemetria::Telemetria(DadosPlanta dados, std::vector<Alarme> alarmes, DiagnosticoAquisicao diagnostico,
                       std::int64_t idadeSegundos, int prazoObsolescencia, std::string politica,
                       std::optional<ComandoAtuacao> comandoAvaliado, std::optional<ComandoAtuacao> comandoEmitido)
    : dados_(std::move(dados)),
      alarmes_(std::move(alarmes)),
      diagnostico_(diagnostico),
      idadeSegundos_(idadeSegundos),
      prazoObsolescencia_(prazoObsolescencia),
      politica_(std::move(politica)),
      comandoAvaliado_(std::move(comandoAvaliado)),
      comandoEmitido_(std::move(comandoEmitido)) {}

const DadosPlanta& Telemetria::dados() const noexcept { return dados_; }
const std::vector<Alarme>& Telemetria::alarmes() const noexcept { return alarmes_; }
DiagnosticoAquisicao Telemetria::diagnostico() const noexcept { return diagnostico_; }
std::int64_t Telemetria::idadeSegundos() const noexcept { return idadeSegundos_; }
int Telemetria::prazoObsolescencia() const noexcept { return prazoObsolescencia_; }
const std::string& Telemetria::politica() const noexcept { return politica_; }
const std::optional<ComandoAtuacao>& Telemetria::comandoAvaliado() const noexcept { return comandoAvaliado_; }
const std::optional<ComandoAtuacao>& Telemetria::comandoEmitido() const noexcept { return comandoEmitido_; }
