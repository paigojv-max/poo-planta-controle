#include "ajuda_teste.hpp"
#include "controle/GerenciadorComando.hpp"
#include "controle/RastreadorCiclo.hpp"
#include "dados_teste.hpp"

namespace {
// Aquisicao da sessao s1 no ciclo indicado, com o ultimo_comando informado pela planta.
DadosPlanta ciclo(std::int64_t numero, std::int64_t ultimoComando) {
    return dadosTeste(50, 30, 0, 0, "s1", numero, ultimoComando);
}
}  // namespace

int main() {
    return executar("GerenciadorComando, emissao, confirmacao, expiracao e ids", [] {
        const GerenciadorComando g;
        verificar(g.timeoutCiclos() == 5, "timeout padrao igual ao da planta");
        esperarErro([] { GerenciadorComando(0); }, CategoriaErro::Invalida, "timeout zero");

        EstadoControlador estado;
        estado.reiniciarSessao("s1");
        // Emissao: id 1, pendente, um por aquisicao.
        verificar(!g.avaliar(estado, ciclo(1, 0)), "sem comando nada a avaliar");
        verificar(g.podeEmitir(estado, ciclo(1, 0)), "pode emitir sem comando anterior");
        const ComandoAtuacao c1 = g.emitir(estado, ciclo(1, 0), Atuadores(70, 30));
        verificar(c1.id() == 1 && c1.sessao() == "s1" && c1.cicloEmissao() == 1 && c1.atuadores() == Atuadores(70, 30),
                  "primeiro comando");
        verificar(!g.podeEmitir(estado, ciclo(1, 0)), "no maximo um comando por aquisicao");
        esperarErro([&] { g.emitir(estado, ciclo(1, 0), Atuadores(1, 1)); }, CategoriaErro::Invalida, "segundo no mesmo ciclo");
        verificar(estado.comando()->id() == 1, "recusa preserva o comando anterior");

        // Aguarda: planta ainda nao confirmou -> pendente, sem novo comando.
        verificar(g.avaliar(estado, ciclo(2, 0))->estado() == EstadoComando::Pendente, "pendente no ciclo 2");
        verificar(!g.podeEmitir(estado, ciclo(2, 0)), "aguarda confirmacao antes de emitir outro");
        // Confirmacao: ultimo_comando >= id.
        verificar(g.avaliar(estado, ciclo(3, 1))->estado() == EstadoComando::Confirmado, "confirmado");
        const ComandoAtuacao c2 = g.emitir(estado, ciclo(3, 1), Atuadores(10, 10));
        verificar(c2.id() == 2, "id crescente apos confirmacao");

        // Expiracao: fronteira em ciclo - emissao == 5.
        verificar(g.avaliar(estado, ciclo(7, 1))->estado() == EstadoComando::Pendente, "4 ciclos ainda pendente");
        verificar(g.avaliar(estado, ciclo(8, 1))->estado() == EstadoComando::Expirado, "5 ciclos expira");
        verificar(g.podeEmitir(estado, ciclo(8, 1)), "apos expirar pode emitir");
        // Expirado nao volta a confirmado, mesmo que a planta informe o id depois.
        verificar(g.avaliar(estado, ciclo(8, 2))->estado() == EstadoComando::Expirado, "expirado e definitivo");
        const ComandoAtuacao c3 = g.emitir(estado, ciclo(8, 1), Atuadores::zerados());
        verificar(c3.id() == 3, "id apos expiracao continua crescendo");

        // Reconciliacao: planta ja aceitou id maior (ex.: comissionamento manual) -> nunca reutiliza.
        g.avaliar(estado, ciclo(9, 10));
        verificar(g.emitir(estado, ciclo(9, 10), Atuadores::zerados()).id() == 11, "id acima do ultimo_comando");

        // Reinicio do processo sem estado: id parte do ultimo_comando da planta.
        EstadoControlador vazio;
        vazio.reiniciarSessao("s1");
        verificar(g.emitir(vazio, ciclo(20, 4), Atuadores::zerados()).id() == 5, "reinicio reconcilia com a planta");

        // Sessao divergente e recusada.
        EstadoControlador outro;
        outro.reiniciarSessao("s2");
        esperarErro([&] { g.emitir(outro, ciclo(1, 0), Atuadores::zerados()); }, CategoriaErro::Invalida, "sessao divergente");

        // Timeout configuravel: 1 ciclo.
        const GerenciadorComando rapido(1);
        EstadoControlador e1;
        e1.reiniciarSessao("s1");
        rapido.emitir(e1, ciclo(1, 0), Atuadores::zerados());
        verificar(rapido.avaliar(e1, ciclo(2, 0))->estado() == EstadoComando::Expirado, "timeout 1 expira no ciclo seguinte");
    });
}
