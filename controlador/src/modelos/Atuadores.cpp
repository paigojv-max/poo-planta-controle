/*
 * Implementa a validação e a consulta dos níveis de atuação.
 */
#include "modelos/Atuadores.hpp"

#include <cmath>

#include "erros/ErroControlador.hpp"

namespace {
void validar(double valor, const char* nome) {
    if (!std::isfinite(valor) || valor < 0.0 || valor > 100.0) {
        throw ErroControlador(std::string("atuador ") + nome + " fora de [0,100]");
    }
}
}  // namespace

Atuadores::Atuadores(double bomba, double aquecedor) : bomba_(bomba), aquecedor_(aquecedor) {
    validar(bomba, "bomba");
    validar(aquecedor, "aquecedor");
}

Atuadores Atuadores::zerados() { return Atuadores(0.0, 0.0); }

double Atuadores::bomba() const noexcept { return bomba_; }
double Atuadores::aquecedor() const noexcept { return aquecedor_; }

bool Atuadores::operator==(const Atuadores& outro) const noexcept {
    return bomba_ == outro.bomba_ && aquecedor_ == outro.aquecedor_;
}

bool Atuadores::operator!=(const Atuadores& outro) const noexcept { return !(*this == outro); }
