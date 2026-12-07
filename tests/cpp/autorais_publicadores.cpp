#include "ajuda_teste.hpp"
#include "comunicacao/ConversorJson.hpp"
#include "comunicacao/PublicadorComando.hpp"
#include "comunicacao/PublicadorTelemetria.hpp"
#include "dados_teste.hpp"
#include "pasta_teste.hpp"

using nlohmann::json;

int main() {
    return executar("PublicadorComando, PublicadorTelemetria e ConversorJson, formato do contrato", [] {
        PastaTeste pasta("poo_publicadores");

        // Comando: exatamente versao, sessao, id e os dois atuadores.
        const ComandoAtuacao comando("s1", 7, Atuadores(75.0, 0.0), 3);
        PublicadorComando(pasta / "comando_planta.json").publicar(comando);
        const json c = json::parse(lerTexto(pasta / "comando_planta.json"));
        verificar(c == json::parse(R"({"versao":1,"sessao":"s1","id":7,"atuadores":{"bomba":75.0,"aquecedor":0.0}})"),
                  "comando fora do contrato: " + c.dump());
        verificar(c.at("id").is_number_integer() && !c.at("versao").is_boolean(), "tipos do comando");

        // Telemetria: preserva a origem e acrescenta alarmes e informacoes do controlador.
        DadosPlanta dados(1, "s1", 12, "2026-10-21T18:00:00Z", 1792605600,
                          {Leitura("LT-01", "nivel", 15.25, "%", "operando"),
                           Leitura("TT-01", "temperatura", 26.2, "C", "operando")},
                          Atuadores(10, 20), 6, std::string("id antigo"), std::string("comando_expirado"));
        ComandoAtuacao avaliado("s1", 6, Atuadores(10, 20), 11);
        avaliado.confirmar();
        const Telemetria telemetria(dados, {Alarme("NIVEL_BAIXO", "Nivel baixo", "aviso")}, DiagnosticoAquisicao::Ok,
                                    2, 10, "proporcional", avaliado, comando);
        PublicadorTelemetria(pasta / "telemetria.json").publicar(telemetria);
        const json t = json::parse(lerTexto(pasta / "telemetria.json"));
        verificar(t.at("versao") == 1 && t.at("sessao") == "s1" && t.at("ciclo") == 12 &&
                      t.at("timestamp") == "2026-10-21T18:00:00Z" && t.at("ultimo_comando") == 6,
                  "identificacao da origem");
        verificar(t.at("leituras") == json::parse(R"([
            {"tag":"LT-01","tipo":"nivel","valor":15.25,"unidade":"%","status":"operando"},
            {"tag":"TT-01","tipo":"temperatura","valor":26.2,"unidade":"C","status":"operando"}])"),
                  "leituras preservadas");
        verificar(t.at("atuadores") == json::parse(R"({"bomba":10.0,"aquecedor":20.0})"), "atuacao observada");
        verificar(t.at("erro_comando") == "id antigo" && t.at("motivo_seguro") == "comando_expirado", "campos de seguranca");
        verificar(t.at("alarmes") == json::parse(R"([{"codigo":"NIVEL_BAIXO","mensagem":"Nivel baixo","severidade":"aviso"}])"),
                  "alarmes");
        verificar(t.at("diagnostico") == "ok" && t.at("idade_s") == 2 && t.at("prazo_obsolescencia_s") == 10 &&
                      t.at("politica") == "proporcional",
                  "diagnostico, idade e politica");
        verificar(t.at("comando_avaliado").at("id") == 6 && t.at("comando_avaliado").at("estado") == "confirmado",
                  "confirmacao do comando anterior");
        verificar(t.at("comando_emitido").at("id") == 7 && t.at("comando_emitido").at("estado") == "pendente" &&
                      t.at("comando_emitido").at("ciclo_emissao") == 3,
                  "comando emitido");

        // Fronteira: sem alarmes, opcionais nulos e sem comandos.
        const Telemetria vazia(dadosTeste(50, 30), {}, DiagnosticoAquisicao::Obsoleta, 11, 10, "ligadesliga",
                               std::nullopt, std::nullopt);
        const json v = conversor_json::telemetria(vazia);
        verificar(v.at("alarmes").is_array() && v.at("alarmes").empty(), "alarmes vazios continuam lista");
        verificar(v.at("erro_comando").is_null() && v.at("motivo_seguro").is_null(), "opcionais nulos");
        verificar(v.at("comando_avaliado").is_null() && v.at("comando_emitido").is_null(), "sem comandos");
        verificar(v.at("diagnostico") == "obsoleta", "diagnostico obsoleta");

        // Falha: diretorio inexistente nao cria nada.
        esperarErro([&] { PublicadorTelemetria(pasta / "x/telemetria.json").publicar(vazia); }, CategoriaErro::Escrita,
                    "telemetria sem diretorio");
        esperarErro([&] { PublicadorComando(pasta / "x/comando.json").publicar(comando); }, CategoriaErro::Escrita,
                    "comando sem diretorio");
    });
}
