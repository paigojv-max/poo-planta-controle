#include <filesystem>

#include <nlohmann/json.hpp>

#include "ajuda_teste.hpp"
#include "configuracao/ConfiguracaoControle.hpp"
#include "controle/ControladorProcesso.hpp"
#include "controle/ControleLigaDesliga.hpp"
#include "controle/ControleProporcional.hpp"
#include "pasta_teste.hpp"
#include "relogio_teste.hpp"

using nlohmann::json;
namespace fs = std::filesystem;

namespace {
constexpr std::int64_t T0 = 1792605600;  // 2026-10-21T18:00:00Z

// Grava planta.json como a planta faria (timestamp fixo em T0).
void planta(const PastaTeste& pasta, const std::string& sessao, std::int64_t ciclo, double nivel, double temperatura,
            std::int64_t ultimoComando, double bomba = 0, double aquecedor = 0) {
    const json doc = {{"versao", 1}, {"sessao", sessao}, {"ciclo", ciclo}, {"timestamp", "2026-10-21T18:00:00Z"},
                      {"leituras", json::array({{{"tag", "LT-01"}, {"tipo", "nivel"}, {"valor", nivel},
                                                 {"unidade", "%"}, {"status", "operando"}},
                                                {{"tag", "TT-01"}, {"tipo", "temperatura"}, {"valor", temperatura},
                                                 {"unidade", "C"}, {"status", "operando"}}})},
                      {"atuadores", {{"bomba", bomba}, {"aquecedor", aquecedor}}},
                      {"ultimo_comando", ultimoComando}, {"erro_comando", nullptr}, {"motivo_seguro", nullptr}};
    escreverTexto(pasta / "planta.json", doc.dump());
}

json ler(const PastaTeste& pasta, const std::string& nome) { return json::parse(lerTexto(pasta / nome)); }
}  // namespace

int main() {
    return executar("ControladorProcesso, ciclo completo, falhas, confirmacao, expiracao e reinicio", [] {
        PastaTeste pasta("poo_controlador_processo");
        const ConfiguracaoControle config;
        const ControleProporcional proporcional(config);
        RelogioFixo relogio(T0 + 1);
        ControladorProcesso controlador(pasta.caminho(), config, proporcional, relogio);

        // Falha: planta.json ausente -> codigo 1, nenhum arquivo criado.
        ResultadoCiclo r = controlador.executarCiclo();
        verificar(r.codigo == ControladorProcesso::ENTRADA_AUSENTE && r.diagnostico == "ausente", "ausente");
        verificar(contarArquivos(pasta.caminho()) == 0, "ausente nao cria arquivos");

        // Comum: ciclo 1 -> comando 1 e telemetria com a origem.
        planta(pasta, "s1", 1, 60.0, 40.0, 0);
        r = controlador.executarCiclo();
        verificar(r.codigo == 0 && r.diagnostico == "ok", "ciclo valido: " + r.mensagem);
        verificar(!r.avisos.empty(), "nova sessao deve ser avisada");
        json comando = ler(pasta, "comando_planta.json");
        verificar(comando.at("id") == 1 && comando.at("sessao") == "s1", "primeiro comando");
        // Proporcional no setpoint devolve a base (33.3 / 53.3).
        verificar(comando.at("atuadores").at("bomba") == 33.3 && comando.at("atuadores").at("aquecedor") == 53.3,
                  "decisao da politica no comando");
        json telemetria = ler(pasta, "telemetria.json");
        verificar(telemetria.at("ciclo") == 1 && telemetria.at("idade_s") == 1 && telemetria.at("politica") == "proporcional",
                  "telemetria do ciclo 1");
        verificar(telemetria.at("comando_emitido").at("id") == 1 && telemetria.at("comando_avaliado").is_null(),
                  "telemetria associa o comando emitido");
        verificar(fs::exists(pasta / "controlador_estado.json"), "estado persistido");

        // Repeticao: mesmo ciclo nao gera novo comando nem republica.
        const std::string comandoAntes = lerTexto(pasta / "comando_planta.json");
        const std::string telemetriaAntes = lerTexto(pasta / "telemetria.json");
        r = controlador.executarCiclo();
        verificar(r.codigo == 0 && r.diagnostico == "repetido", "repetido");
        verificar(lerTexto(pasta / "comando_planta.json") == comandoAntes, "repeticao nao renova o comando");
        verificar(lerTexto(pasta / "telemetria.json") == telemetriaAntes, "repeticao nao republica telemetria");

        // Falha: JSON invalido e unidade trocada -> codigo 2, telemetria anterior preservada.
        escreverTexto(pasta / "planta.json", "{");
        r = controlador.executarCiclo();
        verificar(r.codigo == ControladorProcesso::ENTRADA_INVALIDA && r.diagnostico == "invalida", "JSON invalido");
        planta(pasta, "s1", 2, 60.0, 40.0, 1);
        json trocada = ler(pasta, "planta.json");
        trocada["leituras"][0]["unidade"] = "C";
        escreverTexto(pasta / "planta.json", trocada.dump());
        r = controlador.executarCiclo();
        verificar(r.codigo == ControladorProcesso::ENTRADA_INVALIDA, "unidade incompativel");
        verificar(lerTexto(pasta / "telemetria.json") == telemetriaAntes, "invalida nao vira telemetria");
        verificar(lerTexto(pasta / "comando_planta.json") == comandoAntes, "invalida nao vira comando");

        // Recuperacao + confirmacao: ciclo 2 com ultimo_comando 1 -> confirmado e comando 2.
        planta(pasta, "s1", 2, 50.0, 40.0, 1, 33.3, 53.3);
        r = controlador.executarCiclo();
        verificar(r.codigo == 0, "recupera apos arquivo invalido");
        telemetria = ler(pasta, "telemetria.json");
        verificar(telemetria.at("comando_avaliado").at("id") == 1 &&
                      telemetria.at("comando_avaliado").at("estado") == "confirmado",
                  "confirmacao do comando 1");
        verificar(ler(pasta, "comando_planta.json").at("id") == 2, "comando 2 apos confirmacao");

        // Aguardar: a planta nao confirma o 2; ciclos 3..6 sem novo comando; no 7 expira e emite o 3.
        for (int c = 3; c <= 6; ++c) {
            planta(pasta, "s1", c, 50.0, 40.0, 1);
            verificar(controlador.executarCiclo().codigo == 0, "ciclo de espera");
            verificar(ler(pasta, "comando_planta.json").at("id") == 2, "aguarda confirmacao sem novo id");
            verificar(ler(pasta, "telemetria.json").at("comando_avaliado").at("estado") == "pendente", "pendente");
        }
        planta(pasta, "s1", 7, 50.0, 40.0, 1);
        controlador.executarCiclo();
        telemetria = ler(pasta, "telemetria.json");
        verificar(telemetria.at("comando_avaliado").at("estado") == "expirado", "expira apos 5 ciclos");
        verificar(ler(pasta, "comando_planta.json").at("id") == 3, "novo id apos expiracao");

        // Ciclo antigo (menor) na mesma sessao e ignorado.
        planta(pasta, "s1", 4, 50.0, 40.0, 3);
        r = controlador.executarCiclo();
        verificar(r.codigo == 0 && r.diagnostico == "antigo", "ciclo antigo");
        verificar(ler(pasta, "telemetria.json").at("ciclo") == 7, "antigo nao republica");

        // Dados antigos: idade > 10 s -> telemetria obsoleta com alarme e sem comando.
        planta(pasta, "s1", 8, 10.0, 40.0, 3);
        relogio.ajustar(T0 + 11);
        r = controlador.executarCiclo();
        verificar(r.codigo == 0 && r.diagnostico == "obsoleta", "obsoleta");
        telemetria = ler(pasta, "telemetria.json");
        verificar(telemetria.at("diagnostico") == "obsoleta" && telemetria.at("idade_s") == 11, "diagnostico obsoleto");
        bool temAlarme = false;
        bool temNivelBaixo = false;
        for (const json& a : telemetria.at("alarmes")) {
            temAlarme |= a.at("codigo") == "AQUISICAO_OBSOLETA";
            temNivelBaixo |= a.at("codigo") == "NIVEL_BAIXO";
        }
        verificar(temAlarme && temNivelBaixo, "alarmes de obsolescencia e de nivel na telemetria");
        verificar(telemetria.at("comando_emitido").is_null(), "dados antigos nao geram comando");
        verificar(ler(pasta, "comando_planta.json").at("id") == 3, "comando preservado com dados antigos");
        relogio.ajustar(T0 + 1);

        // Reinicio da planta: nova sessao com ciclo 1 -> estado reiniciado e id 1.
        planta(pasta, "s2", 1, 60.0, 40.0, 0);
        r = controlador.executarCiclo();
        verificar(r.codigo == 0, "nova sessao aceita com ciclo menor");
        comando = ler(pasta, "comando_planta.json");
        verificar(comando.at("sessao") == "s2" && comando.at("id") == 1, "ids reiniciados na nova sessao");

        // Estado corrompido: aviso, recuperacao e id reconciliado com a planta (ultimo_comando 1 -> id 2).
        escreverTexto(pasta / "controlador_estado.json", "lixo");
        planta(pasta, "s2", 2, 60.0, 40.0, 1);
        r = controlador.executarCiclo();
        verificar(r.codigo == 0 && r.avisos.size() >= 1, "estado corrompido gera aviso e segue");
        verificar(ler(pasta, "comando_planta.json").at("id") == 2, "id reconciliado apos estado corrompido");

        // Troca de politica pela interface: liga/desliga no mesmo cenario decide 100/100 (abaixo da banda).
        PastaTeste outra("poo_controlador_ligadesliga");
        const ControleLigaDesliga ligaDesliga(config);
        ControladorProcesso c2(outra.caminho(), config, ligaDesliga, relogio);
        planta(outra, "s9", 1, 40.0, 30.0, 0);
        verificar(c2.executarCiclo().codigo == 0, "ciclo com liga/desliga");
        verificar(ler(outra, "comando_planta.json").at("atuadores") == json::parse(R"({"bomba":100.0,"aquecedor":100.0})"),
                  "liga/desliga decide pelo mesmo fluxo");
        verificar(ler(outra, "telemetria.json").at("politica") == "ligadesliga", "politica na telemetria");

        // Falha de escrita: telemetria.json ocupado por um diretorio -> codigo 3.
        PastaTeste bloqueada("poo_controlador_escrita");
        fs::create_directories(bloqueada / "telemetria.json" / "x");
        ControladorProcesso c3(bloqueada.caminho(), config, proporcional, relogio);
        planta(bloqueada, "s1", 1, 60.0, 40.0, 0);
        r = c3.executarCiclo();
        verificar(r.codigo == ControladorProcesso::FALHA_ESCRITA && r.diagnostico == "escrita", "falha de escrita");
    });
}
