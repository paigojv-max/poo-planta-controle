/*
 * Implementa os procedimentos específicos do algoritmo
 * de controle liga/desliga com histerese.
 */
#include "controle/ControleLigaDesliga.hpp"

namespace {

// Fronteira: valores exatamente em setpoint ± banda ficam dentro da banda.
double chavear(double medido, double atual, const ParametrosMalha& malha) {
    if (medido < malha.setpoint - malha.banda) {
        return 100.0;
    }
    if (medido > malha.setpoint + malha.banda) {
        return 0.0;
    }
    return atual > 0.0 ? 100.0 : 0.0;
}

}  // namespace

ControleLigaDesliga::ControleLigaDesliga(const ConfiguracaoControle& configuracao)
    : nivel_(configuracao.malhaNivel()), temperatura_(configuracao.malhaTemperatura()) {}

Atuadores ControleLigaDesliga::decidir(const DadosPlanta& dados) const {
    return Atuadores(chavear(dados.leituraPorTipo("nivel").valor(), dados.atuadores().bomba(), nivel_),
                     chavear(dados.leituraPorTipo("temperatura").valor(), dados.atuadores().aquecedor(),
                             temperatura_));
}

std::string ControleLigaDesliga::nome() const { return "ligadesliga"; }
