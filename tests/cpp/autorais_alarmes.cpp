#include <string>
#include <vector>

#include "ajuda_teste.hpp"
#include "configuracao/ConfiguracaoControle.hpp"
#include "dados_teste.hpp"
#include "modelos/Alarme.hpp"
#include "monitoramento/AnalisadorAlarmes.hpp"
#include "monitoramento/DiagnosticoAquisicao.hpp"
#include "relogio_teste.hpp"

namespace {
constexpr std::int64_t T0 = 1792605600;  // instante da aquisicao de teste

std::vector<std::string> codigos(const std::vector<Alarme>& alarmes) {
    std::vector<std::string> saida;
    for (const Alarme& a : alarmes) {
        saida.push_back(a.codigo());
    }
    return saida;
}

using Lista = std::vector<std::string>;
}  // namespace

int main() {
    return executar("Alarme, AnalisadorAlarmes e DiagnosticoAquisicao, regras e fronteiras", [] {
        // Alarme: campos preservados e recusas.
        const Alarme a("NIVEL_BAIXO", "Nivel baixo", "aviso");
        verificar(a.codigo() == "NIVEL_BAIXO" && a.mensagem() == "Nivel baixo" && a.severidade() == "aviso",
                  "Alarme perdeu campos");
        Alarme("X", "y", "critico");
        esperarErro([] { Alarme("", "m", "aviso"); }, CategoriaErro::Invalida, "codigo vazio");
        esperarErro([] { Alarme("X", "", "aviso"); }, CategoriaErro::Invalida, "mensagem vazia");
        esperarErro([] { Alarme("X", "m", "grave"); }, CategoriaErro::Invalida, "severidade desconhecida");

        // Limites escolhidos: nivel baixo 20, alto 90, temperatura alta 60; prazo 10 s.
        ConfiguracaoControle config;
        verificar(config.limitesAlarme().nivelBaixo == 20.0 && config.limitesAlarme().nivelAlto == 90.0 &&
                      config.limitesAlarme().temperaturaAlta == 60.0,
                  "limites padrao documentados");
        RelogioFixo relogio(T0);
        const AnalisadorAlarmes analisador(config, relogio);

        // Comum: valores normais sem alarmes.
        verificar(analisador.analisar(dadosTeste(50, 30)).empty(), "valores normais nao alarmam");
        // NIVEL_BAIXO: abaixo, no limite e acima do limite.
        verificar(codigos(analisador.analisar(dadosTeste(19.99, 30))) == Lista{"NIVEL_BAIXO"}, "abaixo de 20 alarma");
        verificar(analisador.analisar(dadosTeste(20.0, 30)).empty(), "exatamente 20 nao alarma");
        verificar(analisador.analisar(dadosTeste(20.01, 30)).empty(), "acima de 20 nao alarma");
        // NIVEL_ALTO: abaixo, no limite e acima.
        verificar(analisador.analisar(dadosTeste(89.99, 30)).empty(), "abaixo de 90 nao alarma");
        verificar(analisador.analisar(dadosTeste(90.0, 30)).empty(), "exatamente 90 nao alarma");
        const auto alto = analisador.analisar(dadosTeste(90.01, 30));
        verificar(codigos(alto) == Lista{"NIVEL_ALTO"} && alto[0].severidade() == "critico", "acima de 90 alarma critico");
        // TEMPERATURA_ALTA: abaixo, no limite e acima.
        verificar(analisador.analisar(dadosTeste(50, 59.99)).empty(), "abaixo de 60 C nao alarma");
        verificar(analisador.analisar(dadosTeste(50, 60.0)).empty(), "exatamente 60 C nao alarma");
        verificar(codigos(analisador.analisar(dadosTeste(50, 60.01))) == Lista{"TEMPERATURA_ALTA"}, "acima de 60 C alarma");
        // Alarmes simultaneos, em ordem estavel.
        verificar(codigos(analisador.analisar(dadosTeste(0, 100))) == (Lista{"NIVEL_BAIXO", "TEMPERATURA_ALTA"}),
                  "alarmes simultaneos");

        // Diagnostico: idade = agora - timestamp; fronteira em 10 s.
        verificar(analisador.idadeSegundos(dadosTeste(50, 30)) == 0, "idade zero");
        relogio.ajustar(T0 + 10);
        verificar(analisador.idadeSegundos(dadosTeste(50, 30)) == 10, "idade 10");
        verificar(analisador.diagnosticar(dadosTeste(50, 30)) == DiagnosticoAquisicao::Ok, "idade == prazo e ok");
        verificar(analisador.analisar(dadosTeste(50, 30)).empty(), "idade == prazo sem alarme");
        relogio.ajustar(T0 + 11);
        verificar(analisador.diagnosticar(dadosTeste(50, 30)) == DiagnosticoAquisicao::Obsoleta, "idade > prazo e obsoleta");
        verificar(codigos(analisador.analisar(dadosTeste(50, 30))) == Lista{"AQUISICAO_OBSOLETA"}, "alarme de obsolescencia");
        relogio.ajustar(T0 - 5);
        verificar(analisador.diagnosticar(dadosTeste(50, 30)) == DiagnosticoAquisicao::Ok, "relogio da planta adiantado");

        // Diagnostico de falhas e textos.
        verificar(diagnosticoDeFalha(ErroControlador("x", CategoriaErro::Ausente)) == DiagnosticoAquisicao::Ausente, "ausente");
        verificar(diagnosticoDeFalha(ErroControlador("x", CategoriaErro::Invalida)) == DiagnosticoAquisicao::Invalida, "invalida");
        verificar(diagnosticoDeFalha(ErroControlador("x", CategoriaErro::Estado)) == DiagnosticoAquisicao::Invalida, "estado");
        verificar(textoDiagnostico(DiagnosticoAquisicao::Ok) == "ok" &&
                      textoDiagnostico(DiagnosticoAquisicao::Obsoleta) == "obsoleta" &&
                      textoDiagnostico(DiagnosticoAquisicao::Ausente) == "ausente" &&
                      textoDiagnostico(DiagnosticoAquisicao::Invalida) == "invalida",
                  "textos do diagnostico");

        // Limites configuraveis: fronteiras aceitas, recusas preservam os anteriores.
        config.definirLimitesAlarme({0.0, 100.0, 100.0});
        esperarErro([&] { config.definirLimitesAlarme({50, 50, 60}); }, CategoriaErro::Invalida, "baixo == alto");
        esperarErro([&] { config.definirLimitesAlarme({60, 50, 60}); }, CategoriaErro::Invalida, "baixo > alto");
        esperarErro([&] { config.definirLimitesAlarme({-1, 50, 60}); }, CategoriaErro::Invalida, "baixo negativo");
        esperarErro([&] { config.definirLimitesAlarme({10, 50, 101}); }, CategoriaErro::Invalida, "temperatura > 100");
        verificar(config.limitesAlarme().nivelBaixo == 0.0 && config.limitesAlarme().nivelAlto == 100.0,
                  "limites preservados apos recusa");
        // O analisador ja criado copiou a configuracao anterior.
        relogio.ajustar(T0);
        verificar(codigos(analisador.analisar(dadosTeste(10, 30))) == Lista{"NIVEL_BAIXO"},
                  "analisador preserva os limites da construcao");
        // Falha: aquisicao sem temperatura.
        const DadosPlanta incompleta(1, "s1", 1, "2026-10-21T18:00:00Z", T0,
                                     {Leitura("LT-01", "nivel", 50, "%", "operando")}, Atuadores::zerados(), 0,
                                     std::nullopt, std::nullopt);
        esperarErro([&] { analisador.analisar(incompleta); }, CategoriaErro::Invalida, "sem temperatura");
    });
}
