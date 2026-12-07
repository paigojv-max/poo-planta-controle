/*
 * Ponto de entrada do controlador: interpreta a CLI, monta os objetos e
 * executa um ciclo (--uma-vez) ou repete ciclos até SIGINT/SIGTERM.
 * A lógica fica em ControladorProcesso, testada sem este arquivo.
 */
#include <chrono>
#include <csignal>
#include <iostream>
#include <memory>
#include <string>
#include <thread>
#include <vector>

#include "configuracao/ArgumentosCli.hpp"
#include "configuracao/ConfiguracaoControle.hpp"
#include "controle/ControladorProcesso.hpp"
#include "controle/FabricaPolitica.hpp"
#include "erros/ErroControlador.hpp"
#include "tempo/RelogioSistema.hpp"

namespace {

volatile std::sig_atomic_t continuar = 1;

void encerrar(int) { continuar = 0; }

void relatar(const ResultadoCiclo& resultado) {
    for (const std::string& aviso : resultado.avisos) {
        std::cerr << "AVISO: " << aviso << '\n';
    }
    std::ostream& saida = resultado.codigo == 0 ? std::cout : std::cerr;
    saida << "[" << resultado.diagnostico << "] " << resultado.mensagem << std::endl;
}

}  // namespace

int main(int argc, char* argv[]) {
    ArgumentosCli opcoes;
    std::unique_ptr<PoliticaControle> politica;
    const ConfiguracaoControle configuracao;
    try {
        opcoes = analisarArgumentos(std::vector<std::string>(argv + 1, argv + argc));
        if (opcoes.ajuda) {
            std::cout << textoAjuda();
            return 0;
        }
        politica = criarPolitica(opcoes.politica, configuracao);
    } catch (const ErroControlador& erro) {
        std::cerr << "ERRO: " << erro.mensagem() << '\n' << textoAjuda();
        return 64;
    }
    const RelogioSistema relogio;
    ControladorProcesso controlador(opcoes.dados, configuracao, *politica, relogio);
    if (opcoes.umaVez) {
        const ResultadoCiclo resultado = controlador.executarCiclo();
        relatar(resultado);
        return resultado.codigo;
    }
    std::signal(SIGINT, encerrar);
    std::signal(SIGTERM, encerrar);
    std::cout << "Controlador em execucao (politica " << politica->nome() << "). Ctrl+C encerra." << std::endl;
    while (continuar) {
        relatar(controlador.executarCiclo());
        std::this_thread::sleep_for(std::chrono::duration<double>(opcoes.intervalo));
    }
    return 0;
}
