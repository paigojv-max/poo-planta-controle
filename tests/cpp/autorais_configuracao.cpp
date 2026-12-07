#include <cmath>

#include "ajuda_teste.hpp"
#include "configuracao/ConfiguracaoControle.hpp"

int main() {
    return executar("ConfiguracaoControle, prazo de obsolescencia, malhas e fronteiras", [] {
        ConfiguracaoControle config;
        verificar(config.prazoObsolescencia() == ConfiguracaoControle::PRAZO_OBSOLESCENCIA_PADRAO,
                  "prazo inicial deve ser o padrao");
        config.definirPrazoObsolescencia(5);
        // Fronteira: idade igual ao prazo ainda e aceita; acima e obsoleta.
        verificar(!config.obsoleta(0), "idade 0 nao e obsoleta");
        verificar(!config.obsoleta(5), "idade == prazo nao e obsoleta");
        verificar(config.obsoleta(6), "idade > prazo e obsoleta");
        verificar(!config.obsoleta(-3), "idade negativa (relogio adiantado) nao e obsoleta");
        // Falha: prazo invalido e recusado e o anterior preservado.
        esperarErro([&] { config.definirPrazoObsolescencia(0); }, CategoriaErro::Invalida, "prazo 0");
        esperarErro([&] { config.definirPrazoObsolescencia(-1); }, CategoriaErro::Invalida, "prazo negativo");
        verificar(config.prazoObsolescencia() == 5, "prazo anterior deve ser preservado apos recusa");

        // Malhas: padroes documentados no README.
        verificar(config.malhaNivel().setpoint == 60.0 && config.malhaNivel().banda == 5.0 &&
                      config.malhaNivel().ganho == 10.0 && config.malhaNivel().base == 33.3,
                  "malha de nivel padrao");
        verificar(config.malhaTemperatura().setpoint == 40.0 && config.malhaTemperatura().base == 53.3,
                  "malha de temperatura padrao");
        // Fronteiras aceitas: setpoint/base 0 e 100, banda 0.
        config.definirMalhaNivel({0.0, 0.0, 0.1, 100.0});
        config.definirMalhaTemperatura({100.0, 0.0, 50.0, 0.0});
        verificar(config.malhaNivel().setpoint == 0.0 && config.malhaNivel().base == 100.0, "extremos aceitos");
        // Falhas: cada campo invalido recusado, malha anterior preservada.
        const ParametrosMalha invalidas[] = {{-0.1, 1, 1, 0}, {100.1, 1, 1, 0}, {50, -1, 1, 0}, {50, 1, 0, 0},
                                             {50, 1, -2, 0}, {50, 1, 1, -1}, {50, 1, 1, 101},
                                             {std::nan(""), 1, 1, 0}, {50, 1, HUGE_VAL, 0}};
        for (const ParametrosMalha& m : invalidas) {
            esperarErro([&] { config.definirMalhaNivel(m); }, CategoriaErro::Invalida, "malha nivel invalida");
            esperarErro([&] { config.definirMalhaTemperatura(m); }, CategoriaErro::Invalida, "malha temp invalida");
        }
        verificar(config.malhaNivel().setpoint == 0.0 && config.malhaNivel().ganho == 0.1, "malha de nivel preservada");
        verificar(config.malhaTemperatura().setpoint == 100.0 && config.malhaTemperatura().ganho == 50.0,
                  "malha de temperatura preservada");
    });
}
