#include <limits>

#include "ajuda_teste.hpp"
#include "aquisicao/ValidadorAquisicao.hpp"

using nlohmann::json;

namespace {
json valido() {
    return json::parse(R"({
      "versao": 1, "sessao": "s1", "ciclo": 12, "timestamp": "2026-10-21T18:00:00Z",
      "leituras": [
        {"tag": "LT-01", "tipo": "nivel", "valor": 48.5, "unidade": "%", "status": "operando"},
        {"tag": "TT-01", "tipo": "temperatura", "valor": 26.2, "unidade": "C", "status": "operando"}],
      "atuadores": {"bomba": 0.0, "aquecedor": 0.0},
      "ultimo_comando": 0, "erro_comando": null, "motivo_seguro": "sem_arquivo"})");
}

void recusa(const ValidadorAquisicao& v, const json& doc, const std::string& caso) {
    esperarErro([&] { v.validar(doc); }, CategoriaErro::Invalida, caso);
}
}  // namespace

int main() {
    return executar("ValidadorAquisicao, conversao, fronteiras e recusas", [] {
        const ValidadorAquisicao v;

        // Comum: todos os campos convertidos.
        const DadosPlanta d = v.validar(valido());
        verificar(d.sessao() == "s1" && d.ciclo() == 12 && d.ultimoComando() == 0 && d.versao() == 1,
                  "campos de identificacao");
        verificar(d.instanteEpoch() == 1792605600 && d.timestamp() == "2026-10-21T18:00:00Z", "timestamp");
        verificar(d.leituraPorTipo("nivel").valor() == 48.5 && d.leituraPorTipo("temperatura").unidade() == "C",
                  "leituras");
        verificar(!d.erroComando() && d.motivoSeguro() == std::string("sem_arquivo"), "campos opcionais");

        // Fronteiras: 0 e 100 aceitos (inclusive inteiros JSON), erro_comando textual, sem motivo seguro.
        json f = valido();
        f["leituras"][0]["valor"] = 0;
        f["leituras"][1]["valor"] = 100;
        f["atuadores"] = {{"bomba", 100}, {"aquecedor", 0}};
        f["erro_comando"] = "id repetido";
        f["motivo_seguro"] = nullptr;
        const DadosPlanta df = v.validar(f);
        verificar(df.leituraPorTipo("nivel").valor() == 0.0 && df.leituraPorTipo("temperatura").valor() == 100.0,
                  "extremos 0 e 100");
        verificar(df.atuadores().bomba() == 100.0 && *df.erroComando() == "id repetido" && !df.motivoSeguro(),
                  "atuadores/erro/motivo");
        json inicial = valido();
        inicial["motivo_seguro"] = "sem_comando";  // valor inicial do simulador fornecido
        verificar(*v.validar(inicial).motivoSeguro() == "sem_comando", "sem_comando aceito");
        json extra = valido();
        extra["campo_futuro"] = 1;  // campos desconhecidos no topo sao ignorados
        v.validar(extra);

        // Falhas: tipos de documento.
        for (const json& ruim : {json(nullptr), json::array(), json::object(), json(3), json("x")}) {
            recusa(v, ruim, "documento nao objeto ou vazio: " + ruim.dump());
        }
        // Falhas: campos de envelope (cada mutacao parte de um documento valido).
        struct Caso { const char* nome; const char* chave; json valor; };
        const Caso casos[] = {
            {"versao booleana", "versao", json(true)}, {"versao 2", "versao", json(2)},
            {"versao decimal", "versao", json(1.0)}, {"sessao vazia", "sessao", json("")},
            {"sessao numerica", "sessao", json(5)}, {"ciclo zero", "ciclo", json(0)},
            {"ciclo negativo", "ciclo", json(-1)}, {"ciclo texto", "ciclo", json("12")},
            {"ciclo decimal", "ciclo", json(12.5)}, {"ciclo gigante", "ciclo", json(18446744073709551615ULL)},
            {"timestamp com fuso", "timestamp", json("2026-10-21T18:00:00+00:00")},
            {"timestamp numerico", "timestamp", json(1)}, {"leituras nao lista", "leituras", json::object()},
            {"leituras vazias", "leituras", json::array()}, {"atuadores nulo", "atuadores", json(nullptr)},
            {"ultimo_comando negativo", "ultimo_comando", json(-1)},
            {"ultimo_comando booleano", "ultimo_comando", json(false)},
            {"erro_comando numerico", "erro_comando", json(3)},
            {"motivo desconhecido", "motivo_seguro", json("outro")},
        };
        for (const Caso& c : casos) {
            json doc = valido();
            doc[c.chave] = c.valor;
            recusa(v, doc, c.nome);
        }
        for (const char* ausente : {"versao", "sessao", "ciclo", "timestamp", "leituras", "atuadores",
                                    "ultimo_comando", "erro_comando", "motivo_seguro"}) {
            json doc = valido();
            doc.erase(ausente);
            recusa(v, doc, std::string("campo ausente: ") + ausente);
        }
        // Falhas: leituras (unidade/tipo incompativel, faixa, status, duplicata, falta de grandeza).
        auto mutar = [&](const std::function<void(json&)>& alterar, const std::string& caso) {
            json doc = valido();
            alterar(doc);
            recusa(v, doc, caso);
        };
        mutar([](json& j) { j["leituras"][0]["unidade"] = "C"; }, "nivel em graus");
        mutar([](json& j) { j["leituras"][1]["unidade"] = "%"; }, "temperatura em percentual");
        mutar([](json& j) { j["leituras"][0]["valor"] = "48.5"; }, "valor textual");
        mutar([](json& j) { j["leituras"][0]["valor"] = true; }, "valor booleano");
        mutar([](json& j) { j["leituras"][0]["valor"] = nullptr; }, "valor nulo");
        mutar([](json& j) { j["leituras"][0]["valor"] = -0.01; }, "valor abaixo de 0");
        mutar([](json& j) { j["leituras"][1]["valor"] = 100.01; }, "valor acima de 100");
        mutar([](json& j) { j["leituras"][0]["valor"] = std::numeric_limits<double>::infinity(); }, "valor infinito");
        mutar([](json& j) { j["leituras"][0]["status"] = "falha"; j["leituras"][0]["valor"] = nullptr; }, "sensor em falha");
        mutar([](json& j) { j["leituras"][0]["tipo"] = "pressao"; }, "tipo desconhecido");
        mutar([](json& j) { j["leituras"][0]["tag"] = ""; }, "tag vazia");
        mutar([](json& j) { j["leituras"][1] = j["leituras"][0]; }, "grandeza repetida");
        mutar([](json& j) { j["leituras"].erase(1); }, "falta temperatura");
        mutar([](json& j) { j["leituras"][0] = "x"; }, "leitura nao objeto");
        mutar([](json& j) { j["leituras"][0].erase("unidade"); }, "leitura sem unidade");
        // Falhas: atuadores.
        mutar([](json& j) { j["atuadores"]["bomba"] = 100.5; }, "bomba acima de 100");
        mutar([](json& j) { j["atuadores"]["aquecedor"] = -1; }, "aquecedor negativo");
        mutar([](json& j) { j["atuadores"]["bomba"] = "10"; }, "bomba textual");
        mutar([](json& j) { j["atuadores"]["extra"] = 1; }, "atuador desconhecido");
        mutar([](json& j) { j["atuadores"].erase("aquecedor"); }, "falta aquecedor");
    });
}
