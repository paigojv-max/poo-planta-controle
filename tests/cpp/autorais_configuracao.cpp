#include "ajuda_teste.hpp"
#include "configuracao/ConfiguracaoControle.hpp"

int main() {
    return executar("ConfiguracaoControle, prazo de obsolescencia e fronteira", [] {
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
    });
}
