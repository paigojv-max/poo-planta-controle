/*
 * Implementa o armazenamento e a consulta dos dados de um ciclo da planta.
 */
#include "modelos/DadosPlanta.hpp"

#include <utility>

#include "erros/ErroControlador.hpp"

DadosPlanta::DadosPlanta(int versao, std::string sessao, std::int64_t ciclo, std::string timestamp,
                         std::int64_t instanteEpoch, std::vector<Leitura> leituras,
                         Atuadores atuadores, std::int64_t ultimoComando,
                         std::optional<std::string> erroComando,
                         std::optional<std::string> motivoSeguro)
    : versao_(versao),
      sessao_(std::move(sessao)),
      ciclo_(ciclo),
      timestamp_(std::move(timestamp)),
      instanteEpoch_(instanteEpoch),
      leituras_(std::move(leituras)),
      atuadores_(atuadores),
      ultimoComando_(ultimoComando),
      erroComando_(std::move(erroComando)),
      motivoSeguro_(std::move(motivoSeguro)) {}

int DadosPlanta::versao() const noexcept { return versao_; }
const std::string& DadosPlanta::sessao() const noexcept { return sessao_; }
std::int64_t DadosPlanta::ciclo() const noexcept { return ciclo_; }
const std::string& DadosPlanta::timestamp() const noexcept { return timestamp_; }
std::int64_t DadosPlanta::instanteEpoch() const noexcept { return instanteEpoch_; }
const std::vector<Leitura>& DadosPlanta::leituras() const noexcept { return leituras_; }
const Atuadores& DadosPlanta::atuadores() const noexcept { return atuadores_; }
std::int64_t DadosPlanta::ultimoComando() const noexcept { return ultimoComando_; }
const std::optional<std::string>& DadosPlanta::erroComando() const noexcept { return erroComando_; }
const std::optional<std::string>& DadosPlanta::motivoSeguro() const noexcept { return motivoSeguro_; }

const Leitura& DadosPlanta::leituraPorTipo(const std::string& tipo) const {
    for (const Leitura& leitura : leituras_) {
        if (leitura.tipo() == tipo) {
            return leitura;
        }
    }
    throw ErroControlador("leitura ausente para o tipo: " + tipo);
}
