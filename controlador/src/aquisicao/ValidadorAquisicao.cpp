/*
 * Implementa a validação estrutural e semântica da aquisição.
 */
#include "aquisicao/ValidadorAquisicao.hpp"

#include <cmath>
#include <cstdint>
#include <limits>
#include <set>
#include <string>
#include <vector>

#include "erros/ErroControlador.hpp"
#include "tempo/TempoUtc.hpp"

namespace {

using nlohmann::json;

[[noreturn]] void falhar(const std::string& mensagem) {
    throw ErroControlador("aquisicao invalida: " + mensagem);
}

const json& campo(const json& objeto, const char* nome) {
    if (!objeto.is_object() || !objeto.contains(nome)) {
        falhar(std::string("campo ausente: ") + nome);
    }
    return objeto.at(nome);
}

// Inteiro JSON (nunca booleano nem decimal como 1.0) dentro do intervalo de int64.
std::int64_t inteiro(const json& valor, const char* nome) {
    if (!valor.is_number_integer() ||
        (valor.is_number_unsigned() &&
         valor.get<std::uint64_t>() > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))) {
        falhar(std::string(nome) + " deve ser inteiro");
    }
    return valor.get<std::int64_t>();
}

std::string texto(const json& valor, const char* nome) {
    if (!valor.is_string()) {
        falhar(std::string(nome) + " deve ser texto");
    }
    return valor.get<std::string>();
}

double percentual(const json& valor, const std::string& nome) {
    if (!valor.is_number()) {
        falhar(nome + " deve ser numero");
    }
    const double numero = valor.get<double>();
    if (!std::isfinite(numero) || numero < 0.0 || numero > 100.0) {
        falhar(nome + " fora de [0,100]");
    }
    return numero;
}

Leitura converterLeitura(const json& item) {
    if (!item.is_object()) {
        falhar("leitura deve ser objeto");
    }
    const std::string tag = texto(campo(item, "tag"), "tag");
    const std::string tipo = texto(campo(item, "tipo"), "tipo");
    const std::string unidade = texto(campo(item, "unidade"), "unidade");
    const std::string status = texto(campo(item, "status"), "status");
    if (tag.empty()) {
        falhar("tag vazia");
    }
    const std::string esperada = tipo == "nivel" ? "%" : tipo == "temperatura" ? "C" : "";
    if (esperada.empty()) {
        falhar("tipo desconhecido: " + tipo);
    }
    if (unidade != esperada) {
        falhar("unidade incompativel em " + tag + ": " + unidade + " (esperada " + esperada + ")");
    }
    // Sensor em falha traz valor nulo: não pode virar medição nova.
    if (status != "operando") {
        falhar("leitura " + tag + " com status " + status);
    }
    return Leitura(tag, tipo, percentual(campo(item, "valor"), "valor de " + tag), unidade, status);
}

std::vector<Leitura> converterLeituras(const json& lista) {
    if (!lista.is_array()) {
        falhar("leituras deve ser lista");
    }
    std::vector<Leitura> leituras;
    std::set<std::string> tipos;
    for (const json& item : lista) {
        Leitura leitura = converterLeitura(item);
        if (!tipos.insert(leitura.tipo()).second) {
            falhar("grandeza repetida: " + leitura.tipo());
        }
        leituras.push_back(std::move(leitura));
    }
    if (tipos.count("nivel") == 0 || tipos.count("temperatura") == 0) {
        falhar("faltam as grandezas nivel e temperatura");
    }
    return leituras;
}

Atuadores converterAtuadores(const json& objeto) {
    if (!objeto.is_object() || objeto.size() != 2) {
        falhar("atuadores deve conter somente bomba e aquecedor");
    }
    return Atuadores(percentual(campo(objeto, "bomba"), "bomba"),
                     percentual(campo(objeto, "aquecedor"), "aquecedor"));
}

std::optional<std::string> textoOpcional(const json& valor, const char* nome) {
    if (valor.is_null()) {
        return std::nullopt;
    }
    return texto(valor, nome);
}

}  // namespace

DadosPlanta ValidadorAquisicao::validar(const nlohmann::json& documento) const {
    if (!documento.is_object()) {
        falhar("documento deve ser objeto");
    }
    if (inteiro(campo(documento, "versao"), "versao") != 1) {
        falhar("versao nao suportada");
    }
    const std::string sessao = texto(campo(documento, "sessao"), "sessao");
    if (sessao.empty()) {
        falhar("sessao vazia");
    }
    const std::int64_t ciclo = inteiro(campo(documento, "ciclo"), "ciclo");
    if (ciclo <= 0) {
        falhar("ciclo deve ser positivo");
    }
    const std::string timestamp = texto(campo(documento, "timestamp"), "timestamp");
    const std::int64_t instante = tempo_utc::analisar(timestamp);
    std::vector<Leitura> leituras = converterLeituras(campo(documento, "leituras"));
    const Atuadores atuadores = converterAtuadores(campo(documento, "atuadores"));
    const std::int64_t ultimoComando = inteiro(campo(documento, "ultimo_comando"), "ultimo_comando");
    if (ultimoComando < 0) {
        falhar("ultimo_comando negativo");
    }
    std::optional<std::string> erroComando = textoOpcional(campo(documento, "erro_comando"), "erro_comando");
    std::optional<std::string> motivoSeguro = textoOpcional(campo(documento, "motivo_seguro"), "motivo_seguro");
    // "sem_comando" é o valor inicial do simulador fornecido, além dos três do contrato.
    if (motivoSeguro && *motivoSeguro != "sem_arquivo" && *motivoSeguro != "comando_invalido" &&
        *motivoSeguro != "comando_expirado" && *motivoSeguro != "sem_comando") {
        falhar("motivo_seguro desconhecido: " + *motivoSeguro);
    }
    return DadosPlanta(1, sessao, ciclo, timestamp, instante, std::move(leituras), atuadores,
                       ultimoComando, std::move(erroComando), std::move(motivoSeguro));
}
