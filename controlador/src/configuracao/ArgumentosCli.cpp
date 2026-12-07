/*
 * Implementa a interpretação dos argumentos da CLI.
 */
#include "configuracao/ArgumentosCli.hpp"

#include <cmath>
#include <cstddef>
#include <stdexcept>

#include "erros/ErroControlador.hpp"

namespace {

const std::string& valor(const std::vector<std::string>& argumentos, std::size_t& i) {
    if (i + 1 >= argumentos.size()) {
        throw ErroControlador("valor ausente para " + argumentos[i]);
    }
    return argumentos[++i];
}

double segundos(const std::string& texto) {
    std::size_t lidos = 0;
    double numero = 0.0;
    try {
        numero = std::stod(texto, &lidos);
    } catch (const std::logic_error&) {
        lidos = 0;
    }
    if (lidos != texto.size() || !std::isfinite(numero) || numero <= 0.0 || numero > 3600.0) {
        throw ErroControlador("intervalo deve ser numero em (0, 3600]: " + texto);
    }
    return numero;
}

}  // namespace

ArgumentosCli analisarArgumentos(const std::vector<std::string>& argumentos) {
    ArgumentosCli opcoes;
    for (std::size_t i = 0; i < argumentos.size(); ++i) {
        const std::string& opcao = argumentos[i];
        if (opcao == "--dados") {
            opcoes.dados = valor(argumentos, i);
        } else if (opcao == "--uma-vez") {
            opcoes.umaVez = true;
        } else if (opcao == "--politica") {
            opcoes.politica = valor(argumentos, i);
        } else if (opcao == "--intervalo") {
            opcoes.intervalo = segundos(valor(argumentos, i));
        } else if (opcao == "--ajuda") {
            opcoes.ajuda = true;
        } else {
            throw ErroControlador("opcao desconhecida: " + opcao);
        }
    }
    return opcoes;
}

std::string textoAjuda() {
    return "Uso: controlador [--dados DIR] [--uma-vez] [--politica ligadesliga|proporcional]\n"
           "                 [--intervalo SEGUNDOS] [--ajuda]\n"
           "  --dados       diretorio dos arquivos JSON (padrao: dados)\n"
           "  --uma-vez     processa um ciclo e termina (codigo != 0 em entrada ausente/invalida)\n"
           "  --politica    estrategia de controle (padrao: proporcional)\n"
           "  --intervalo   espera entre ciclos no modo continuo, em segundos (padrao: 1)\n";
}
