/*
 * Implementa o cálculo proporcional dos níveis de atuação, respeitando
 * os limites de 0 a 100 por cento dos atuadores.
 */
#include "controle/ControleProporcional.hpp"

#include <algorithm>

namespace {

double proporcional(double medido, const ParametrosMalha& malha) {
    const double saida = malha.base + malha.ganho * (malha.setpoint - medido);
    return std::clamp(saida, 0.0, 100.0);
}

}  // namespace

ControleProporcional::ControleProporcional(const ConfiguracaoControle& configuracao)
    : nivel_(configuracao.malhaNivel()), temperatura_(configuracao.malhaTemperatura()) {}

Atuadores ControleProporcional::decidir(const DadosPlanta& dados) const {
    return Atuadores(proporcional(dados.leituraPorTipo("nivel").valor(), nivel_),
                     proporcional(dados.leituraPorTipo("temperatura").valor(), temperatura_));
}

std::string ControleProporcional::nome() const { return "proporcional"; }
