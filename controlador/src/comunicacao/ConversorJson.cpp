/*
 * Implementa a conversão entre modelos e JSON.
 */
#include "comunicacao/ConversorJson.hpp"

#include <optional>
#include <string>

#include "erros/ErroControlador.hpp"

namespace conversor_json {

using nlohmann::json;

namespace {

json textoOuNulo(const std::optional<std::string>& texto) {
    return texto ? json(*texto) : json(nullptr);
}

json comandoOuNulo(const std::optional<ComandoAtuacao>& comando) {
    return comando ? comandoDetalhado(*comando) : json(nullptr);
}

}  // namespace

json atuadores(const Atuadores& valores) {
    return {{"bomba", valores.bomba()}, {"aquecedor", valores.aquecedor()}};
}

json comandoPlanta(const ComandoAtuacao& comando) {
    return {{"versao", 1}, {"sessao", comando.sessao()}, {"id", comando.id()},
            {"atuadores", atuadores(comando.atuadores())}};
}

json comandoDetalhado(const ComandoAtuacao& comando) {
    return {{"id", comando.id()},
            {"atuadores", atuadores(comando.atuadores())},
            {"ciclo_emissao", comando.cicloEmissao()},
            {"estado", textoEstadoComando(comando.estado())}};
}

json telemetria(const Telemetria& t) {
    const DadosPlanta& d = t.dados();
    json leituras = json::array();
    for (const Leitura& l : d.leituras()) {
        leituras.push_back({{"tag", l.tag()}, {"tipo", l.tipo()}, {"valor", l.valor()},
                            {"unidade", l.unidade()}, {"status", l.status()}});
    }
    json alarmes = json::array();
    for (const Alarme& a : t.alarmes()) {
        alarmes.push_back({{"codigo", a.codigo()}, {"mensagem", a.mensagem()}, {"severidade", a.severidade()}});
    }
    return {{"versao", d.versao()},
            {"sessao", d.sessao()},
            {"ciclo", d.ciclo()},
            {"timestamp", d.timestamp()},
            {"leituras", leituras},
            {"atuadores", atuadores(d.atuadores())},
            {"ultimo_comando", d.ultimoComando()},
            {"erro_comando", textoOuNulo(d.erroComando())},
            {"motivo_seguro", textoOuNulo(d.motivoSeguro())},
            {"alarmes", alarmes},
            {"diagnostico", textoDiagnostico(t.diagnostico())},
            {"idade_s", t.idadeSegundos()},
            {"prazo_obsolescencia_s", t.prazoObsolescencia()},
            {"politica", t.politica()},
            {"comando_avaliado", comandoOuNulo(t.comandoAvaliado())},
            {"comando_emitido", comandoOuNulo(t.comandoEmitido())}};
}

json estado(const EstadoControlador& e) {
    return {{"versao", 1}, {"sessao", e.sessao()}, {"ultimo_ciclo", e.ultimoCiclo()},
            {"comando", comandoOuNulo(e.comando())}};
}

EstadoControlador estadoDeJson(const json& documento) {
    // Erros de tipo da biblioteca e de invariantes dos modelos viram erro de estado.
    try {
        if (!documento.is_object() || documento.at("versao") != 1) {
            throw ErroControlador("estado com versao invalida", CategoriaErro::Estado);
        }
        const std::string sessao = documento.at("sessao").get<std::string>();
        const json& ciclo = documento.at("ultimo_ciclo");
        if (!ciclo.is_number_integer()) {
            throw ErroControlador("ultimo_ciclo deve ser inteiro", CategoriaErro::Estado);
        }
        std::optional<ComandoAtuacao> comando;
        const json& c = documento.at("comando");
        if (!c.is_null()) {
            const json& id = c.at("id");
            const json& emissao = c.at("ciclo_emissao");
            const json& a = c.at("atuadores");
            if (!id.is_number_integer() || !emissao.is_number_integer() || !a.at("bomba").is_number() ||
                !a.at("aquecedor").is_number()) {
                throw ErroControlador("comando persistido com tipos invalidos", CategoriaErro::Estado);
            }
            comando.emplace(sessao, id.get<std::int64_t>(),
                            Atuadores(a.at("bomba").get<double>(), a.at("aquecedor").get<double>()),
                            emissao.get<std::int64_t>(), estadoComandoDeTexto(c.at("estado").get<std::string>()));
        }
        return EstadoControlador(sessao, ciclo.get<std::int64_t>(), comando);
    } catch (const json::exception& erro) {
        throw ErroControlador(std::string("estado do controlador invalido: ") + erro.what(), CategoriaErro::Estado);
    } catch (const ErroControlador& erro) {
        throw ErroControlador("estado do controlador invalido: " + erro.mensagem(), CategoriaErro::Estado);
    }
}

}  // namespace conversor_json
