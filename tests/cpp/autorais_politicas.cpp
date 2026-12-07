#include <memory>

#include "ajuda_teste.hpp"
#include "configuracao/ConfiguracaoControle.hpp"
#include "controle/ControleLigaDesliga.hpp"
#include "controle/ControleProporcional.hpp"
#include "controle/FabricaPolitica.hpp"
#include "dados_teste.hpp"

namespace {
bool igual(double a, double b) { return a - b < 1e-9 && b - a < 1e-9; }

// Configuração escolhida: nível 60±5 (ganho 10, base 30); temperatura 40±2 (ganho 5, base 50).
ConfiguracaoControle configuracaoTeste() {
    ConfiguracaoControle c;
    c.definirMalhaNivel({60.0, 5.0, 10.0, 30.0});
    c.definirMalhaTemperatura({40.0, 2.0, 5.0, 50.0});
    return c;
}

void testarLigaDesliga(const PoliticaControle& p) {
    verificar(p.nome() == "ligadesliga", "nome da politica liga/desliga");
    // Abaixo da banda liga; acima desliga (independe do estado observado).
    verificar(p.decidir(dadosTeste(54.9, 37.9, 0, 0)) == Atuadores(100, 100), "abaixo da banda deve ligar");
    verificar(p.decidir(dadosTeste(65.1, 42.1, 100, 100)) == Atuadores(0, 0), "acima da banda deve desligar");
    // Fronteira: exatamente nos limites da banda mantem o estado observado.
    verificar(p.decidir(dadosTeste(55.0, 38.0, 0, 0)) == Atuadores(0, 0), "limite inferior mantem desligado");
    verificar(p.decidir(dadosTeste(65.0, 42.0, 100, 100)) == Atuadores(100, 100), "limite superior mantem ligado");
    // Histerese: dentro da banda, a decisao depende do estado observado.
    verificar(p.decidir(dadosTeste(60.0, 40.0, 0, 0)) == Atuadores(0, 0), "na banda, desligado permanece");
    verificar(p.decidir(dadosTeste(60.0, 40.0, 100, 100)) == Atuadores(100, 100), "na banda, ligado permanece");
    verificar(p.decidir(dadosTeste(60.0, 40.0, 0.5, 0)) == Atuadores(100, 0), "atuacao parcial conta como ligada");
    // Extremos da faixa de medicao.
    verificar(p.decidir(dadosTeste(0.0, 0.0)) == Atuadores(100, 100), "medicao 0 liga");
    verificar(p.decidir(dadosTeste(100.0, 100.0, 100, 100)) == Atuadores(0, 0), "medicao 100 desliga");
}

void testarProporcional(const PoliticaControle& p) {
    verificar(p.nome() == "proporcional", "nome da politica proporcional");
    // Comum: erro zero devolve a base; erro positivo/negativo soma ganho*erro.
    Atuadores a = p.decidir(dadosTeste(60.0, 40.0));
    verificar(igual(a.bomba(), 30.0) && igual(a.aquecedor(), 50.0), "erro zero deve devolver a base");
    a = p.decidir(dadosTeste(57.0, 44.0));
    verificar(igual(a.bomba(), 60.0) && igual(a.aquecedor(), 30.0), "base + ganho*erro");
    // Fronteira da saturacao: exatamente 100 e 0, e alem deles fica saturado.
    a = p.decidir(dadosTeste(53.0, 30.0));
    verificar(igual(a.bomba(), 100.0) && igual(a.aquecedor(), 100.0), "saida exatamente 100");
    a = p.decidir(dadosTeste(63.0, 50.0));
    verificar(igual(a.bomba(), 0.0) && igual(a.aquecedor(), 0.0), "saida exatamente 0");
    a = p.decidir(dadosTeste(0.0, 100.0));
    verificar(igual(a.bomba(), 100.0) && igual(a.aquecedor(), 0.0), "saturacao em 100 e em 0");
    // Sem memoria: a atuacao observada nao altera a decisao.
    verificar(p.decidir(dadosTeste(57.0, 44.0, 100, 100)) == p.decidir(dadosTeste(57.0, 44.0, 0, 0)),
              "proporcional nao depende da atuacao observada");
}
}  // namespace

int main() {
    return executar("Politicas liga/desliga e proporcional, decisoes distintas e fronteiras", [] {
        const ConfiguracaoControle config = configuracaoTeste();
        const ControleLigaDesliga ligaDesliga(config);
        const ControleProporcional proporcional(config);
        testarLigaDesliga(ligaDesliga);
        testarProporcional(proporcional);

        // Mesma entrada conhecida, decisoes diferentes (nivel 57, temp 41, ambos desligados).
        const DadosPlanta mesma = dadosTeste(57.0, 41.0, 0, 0);
        const Atuadores ld = ligaDesliga.decidir(mesma);
        const Atuadores pr = proporcional.decidir(mesma);
        verificar(ld == Atuadores(0, 0), "liga/desliga dentro da banda mantem desligado");
        verificar(igual(pr.bomba(), 60.0) && igual(pr.aquecedor(), 45.0), "proporcional modula a saida");
        verificar(ld != pr, "as duas politicas devem decidir diferente para a mesma entrada");

        // Substituicao polimorfica pela fabrica: o uso so conhece PoliticaControle.
        const std::unique_ptr<PoliticaControle> p1 = criarPolitica("ligadesliga", config);
        const std::unique_ptr<PoliticaControle> p2 = criarPolitica("proporcional", config);
        verificar(p1->decidir(mesma) == ld && p2->decidir(mesma) == pr, "fabrica deve criar as politicas certas");
        esperarErro([&] { criarPolitica("pid", config); }, CategoriaErro::Invalida, "politica desconhecida");
        esperarErro([&] { criarPolitica("", config); }, CategoriaErro::Invalida, "nome vazio");

        // Falha: aquisicao sem temperatura e recusada sem decidir parcialmente.
        const DadosPlanta incompleta(1, "s1", 1, "2026-10-21T18:00:00Z", 0,
                                     {Leitura("LT-01", "nivel", 50, "%", "operando")}, Atuadores::zerados(), 0,
                                     std::nullopt, std::nullopt);
        esperarErro([&] { ligaDesliga.decidir(incompleta); }, CategoriaErro::Invalida, "liga/desliga sem temperatura");
        esperarErro([&] { proporcional.decidir(incompleta); }, CategoriaErro::Invalida, "proporcional sem temperatura");

        // Preservacao: a politica copia a configuracao; alterar a original depois nao a afeta.
        ConfiguracaoControle mutavel = configuracaoTeste();
        const ControleProporcional fixa(mutavel);
        mutavel.definirMalhaNivel({10.0, 1.0, 1.0, 0.0});
        verificar(igual(fixa.decidir(dadosTeste(60.0, 40.0)).bomba(), 30.0), "politica deve preservar sua configuracao");
    });
}
