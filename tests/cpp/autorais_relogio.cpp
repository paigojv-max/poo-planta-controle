#include "ajuda_teste.hpp"
#include "tempo/Relogio.hpp"
#include "tempo/RelogioSistema.hpp"

namespace {
// Relógio controlado: é o que os testes de regra devem usar.
class RelogioFixo : public Relogio {
public:
    explicit RelogioFixo(std::int64_t agora) : agora_(agora) {}
    std::int64_t agoraEpoch() const override { return agora_; }
private:
    std::int64_t agora_;
};
}  // namespace

int main() {
    return executar("Relogio, substituicao polimorfica e RelogioSistema", [] {
        RelogioFixo fixo(1792605600);
        const Relogio& interface = fixo;
        verificar(interface.agoraEpoch() == 1792605600, "relogio fixo deve devolver o valor injetado");
        verificar(interface.agoraEpoch() == interface.agoraEpoch(), "relogio fixo nao pode avancar");

        // RelogioSistema: valor plausivel (apos 2025) e monotonico entre duas leituras.
        RelogioSistema real;
        const std::int64_t a = real.agoraEpoch();
        const std::int64_t b = real.agoraEpoch();
        verificar(a > 1735689600, "hora do sistema deve ser posterior a 2025-01-01");
        verificar(b >= a, "hora do sistema nao deve regredir entre leituras consecutivas");
    });
}
