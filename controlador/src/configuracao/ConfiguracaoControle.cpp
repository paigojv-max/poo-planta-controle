/*
 * Implementa o armazenamento e a validação dos parâmetros do controlador.
 */
#include "configuracao/ConfiguracaoControle.hpp"

#include "erros/ErroControlador.hpp"

ConfiguracaoControle::ConfiguracaoControle() : prazoObsolescencia_(PRAZO_OBSOLESCENCIA_PADRAO) {}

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
