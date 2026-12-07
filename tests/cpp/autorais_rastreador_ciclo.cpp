#include "ajuda_teste.hpp"
#include "controle/RastreadorCiclo.hpp"
#include "dados_teste.hpp"

int main() {
    return executar("EstadoControlador e RastreadorCiclo, sessao, repeticao e regressao", [] {
        const RastreadorCiclo r;
        EstadoControlador estado;
        verificar(estado.sessao().empty() && estado.ultimoCiclo() == 0 && !estado.comando(), "estado inicial");

        // Primeira aquisicao e sempre nova sessao.
        verificar(r.classificar(estado, dadosTeste(50, 30, 0, 0, "A", 5)) == ClassificacaoCiclo::NovaSessao, "inicial");
        verificar(r.registrar(estado, dadosTeste(50, 30, 0, 0, "A", 5)) == ClassificacaoCiclo::NovaSessao, "registrar");
        verificar(estado.sessao() == "A" && estado.ultimoCiclo() == 5, "estado registrado");
        // Repetido, antigo e novo na mesma sessao.
        verificar(r.classificar(estado, dadosTeste(50, 30, 0, 0, "A", 5)) == ClassificacaoCiclo::Repetido, "repetido");
        verificar(r.classificar(estado, dadosTeste(50, 30, 0, 0, "A", 4)) == ClassificacaoCiclo::Antigo, "antigo");
        verificar(r.classificar(estado, dadosTeste(50, 30, 0, 0, "A", 6)) == ClassificacaoCiclo::NovoCiclo, "novo");
        // Repetido/antigo nao podem ser registrados e preservam o estado.
        esperarErro([&] { r.registrar(estado, dadosTeste(50, 30, 0, 0, "A", 5)); }, CategoriaErro::Invalida, "registrar repetido");
        esperarErro([&] { r.registrar(estado, dadosTeste(50, 30, 0, 0, "A", 1)); }, CategoriaErro::Invalida, "registrar antigo");
        verificar(estado.ultimoCiclo() == 5, "estado preservado apos recusa");
        // Ciclo com salto (snapshots perdidos) e aceito.
        verificar(r.registrar(estado, dadosTeste(50, 30, 0, 0, "A", 9)) == ClassificacaoCiclo::NovoCiclo, "salto");

        // Nova sessao com ciclo menor: reconhecida e estado reiniciado (comando abandonado).
        estado.definirComando(ComandoAtuacao("A", 7, Atuadores(10, 10), 9));
        verificar(r.registrar(estado, dadosTeste(50, 30, 0, 0, "B", 1)) == ClassificacaoCiclo::NovaSessao, "reinicio");
        verificar(estado.sessao() == "B" && estado.ultimoCiclo() == 1 && !estado.comando(), "estado reiniciado");

        // EstadoControlador persistido: consistencia exigida.
        EstadoControlador restaurado("C", 3, ComandoAtuacao("C", 2, Atuadores::zerados(), 3));
        verificar(restaurado.comando()->id() == 2, "comando restaurado");
        esperarErro([] { EstadoControlador("C", -1, std::nullopt); }, CategoriaErro::Estado, "ciclo negativo");
        esperarErro([] { EstadoControlador("C", 1, ComandoAtuacao("D", 1, Atuadores::zerados(), 1)); },
                    CategoriaErro::Estado, "comando de outra sessao");
    });
}
