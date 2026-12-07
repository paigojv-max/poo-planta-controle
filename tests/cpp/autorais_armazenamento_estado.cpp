#include "ajuda_teste.hpp"
#include "comunicacao/ArmazenamentoEstado.hpp"
#include "comunicacao/ConversorJson.hpp"
#include "pasta_teste.hpp"

using nlohmann::json;

int main() {
    return executar("ArmazenamentoEstado e ConversorJson do estado, ida e volta e corrupcao", [] {
        PastaTeste pasta("poo_armazenamento_estado");
        const ArmazenamentoEstado armazenamento(pasta / "controlador_estado.json");

        // Ausente -> estado inicial.
        const EstadoControlador inicial = armazenamento.carregar();
        verificar(inicial.sessao().empty() && inicial.ultimoCiclo() == 0 && !inicial.comando(), "ausente vira inicial");

        // Ida e volta com comando.
        ComandoAtuacao comando("s1", 4, Atuadores(12.5, 99.75), 8);
        comando.confirmar();
        armazenamento.salvar(EstadoControlador("s1", 9, comando));
        const EstadoControlador lido = armazenamento.carregar();
        verificar(lido.sessao() == "s1" && lido.ultimoCiclo() == 9, "sessao e ciclo restaurados");
        verificar(lido.comando() && lido.comando()->id() == 4 && lido.comando()->cicloEmissao() == 8 &&
                      lido.comando()->atuadores() == Atuadores(12.5, 99.75) &&
                      lido.comando()->estado() == EstadoComando::Confirmado,
                  "comando restaurado");
        // Ida e volta sem comando.
        armazenamento.salvar(EstadoControlador("s2", 1, std::nullopt));
        verificar(!armazenamento.carregar().comando(), "comando nulo restaurado");

        // Corrupcao: JSON invalido e documentos fora do formato.
        escreverTexto(pasta / "controlador_estado.json", "{");
        esperarErro([&] { armazenamento.carregar(); }, CategoriaErro::Estado, "JSON truncado");
        const json valido = conversor_json::estado(EstadoControlador("s1", 9, comando));
        const auto mutar = [&](const std::function<void(json&)>& alterar, const std::string& caso) {
            json doc = valido;
            alterar(doc);
            esperarErro([&] { conversor_json::estadoDeJson(doc); }, CategoriaErro::Estado, caso);
        };
        esperarErro([] { conversor_json::estadoDeJson(json::array()); }, CategoriaErro::Estado, "lista");
        mutar([](json& d) { d["versao"] = 2; }, "versao");
        mutar([](json& d) { d.erase("sessao"); }, "sem sessao");
        mutar([](json& d) { d["ultimo_ciclo"] = "9"; }, "ciclo texto");
        mutar([](json& d) { d["ultimo_ciclo"] = -1; }, "ciclo negativo");
        mutar([](json& d) { d["comando"]["id"] = 0; }, "id zero");
        mutar([](json& d) { d["comando"]["id"] = 1.5; }, "id decimal");
        mutar([](json& d) { d["comando"]["estado"] = "aplicado"; }, "estado desconhecido");
        mutar([](json& d) { d["comando"]["atuadores"]["bomba"] = 150; }, "bomba fora da faixa");
        mutar([](json& d) { d["comando"]["atuadores"]["bomba"] = "x"; }, "bomba texto");
        mutar([](json& d) { d["comando"].erase("ciclo_emissao"); }, "sem ciclo_emissao");
        // Recuperacao: depois de salvar de novo, volta a carregar.
        armazenamento.salvar(EstadoControlador("s3", 2, std::nullopt));
        verificar(armazenamento.carregar().sessao() == "s3", "recupera apos regravar");
    });
}
