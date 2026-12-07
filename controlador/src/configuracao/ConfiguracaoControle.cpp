/*
 * Implementa o armazenamento e a validação dos parâmetros do controlador.
 */
#include "configuracao/ConfiguracaoControle.hpp"

#include <cmath>
#include <string>

#include "erros/ErroControlador.hpp"

namespace {

bool percentual(double valor) {
    return std::isfinite(valor) && valor >= 0.0 && valor <= 100.0;
}

void validarMalha(const ParametrosMalha& malha, const char* nome) {
    const bool valida = percentual(malha.setpoint) && std::isfinite(malha.banda) && malha.banda >= 0.0 &&
                        std::isfinite(malha.ganho) && malha.ganho > 0.0 && percentual(malha.base);
    if (!valida) {
        throw ErroControlador(std::string("parametros invalidos na malha de ") + nome);
    }
}

}  // namespace

ConfiguracaoControle::ConfiguracaoControle()
    : prazoObsolescencia_(PRAZO_OBSOLESCENCIA_PADRAO),
      // Base 33.3: a bomba repõe 3 pontos/ciclo a 100 %, e o consumo retira 1 ponto/ciclo.
      malhaNivel_{60.0, 5.0, 10.0, 33.3},
      // Base 53.3: equilíbrio de 1.5*a/100 = 0.04*(40-20) para manter 40 C.
      malhaTemperatura_{40.0, 2.0, 10.0, 53.3},
      limitesAlarme_{20.0, 90.0, 60.0} {}

void ConfiguracaoControle::definirPrazoObsolescencia(int segundos) {
    if (segundos <= 0) {
        throw ErroControlador("prazo de obsolescencia deve ser positivo");
    }
    prazoObsolescencia_ = segundos;
}

int ConfiguracaoControle::prazoObsolescencia() const noexcept {
    return prazoObsolescencia_;
}

bool ConfiguracaoControle::obsoleta(std::int64_t idadeSegundos) const noexcept {
    return idadeSegundos > prazoObsolescencia_;
}

void ConfiguracaoControle::definirMalhaNivel(const ParametrosMalha& malha) {
    validarMalha(malha, "nivel");
    malhaNivel_ = malha;
}

void ConfiguracaoControle::definirMalhaTemperatura(const ParametrosMalha& malha) {
    validarMalha(malha, "temperatura");
    malhaTemperatura_ = malha;
}

void ConfiguracaoControle::definirLimitesAlarme(const LimitesAlarme& limites) {
    if (!percentual(limites.nivelBaixo) || !percentual(limites.nivelAlto) ||
        !percentual(limites.temperaturaAlta) || !(limites.nivelBaixo < limites.nivelAlto)) {
        throw ErroControlador("limites de alarme invalidos");
    }
    limitesAlarme_ = limites;
}

const LimitesAlarme& ConfiguracaoControle::limitesAlarme() const noexcept { return limitesAlarme_; }

const ParametrosMalha& ConfiguracaoControle::malhaNivel() const noexcept { return malhaNivel_; }
const ParametrosMalha& ConfiguracaoControle::malhaTemperatura() const noexcept { return malhaTemperatura_; }
