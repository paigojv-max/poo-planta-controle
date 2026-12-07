#include "ajuda_teste.hpp"
#include "modelos/ComandoAtuacao.hpp"

int main() {
    return executar("ComandoAtuacao, estados, transicoes e recusas", [] {
        ComandoAtuacao c("s1", 3, Atuadores(75, 20), 12);
        verificar(c.sessao() == "s1" && c.id() == 3 && c.cicloEmissao() == 12 && c.atuadores() == Atuadores(75, 20),
                  "campos do comando");
        verificar(c.estado() == EstadoComando::Pendente, "comando nasce pendente");
        // Transicoes so partem de pendente.
        verificar(c.confirmar() && c.estado() == EstadoComando::Confirmado, "pendente -> confirmado");
        verificar(!c.expirar() && c.estado() == EstadoComando::Confirmado, "confirmado nao expira");
        verificar(!c.confirmar(), "confirmar de novo nao muda");
        ComandoAtuacao e("s1", 4, Atuadores::zerados(), 13);
        verificar(e.expirar() && e.estado() == EstadoComando::Expirado, "pendente -> expirado");
        verificar(!e.confirmar() && e.estado() == EstadoComando::Expirado, "expirado nao volta a confirmado");
        // Fronteira: menores valores validos.
        ComandoAtuacao minimo("x", 1, Atuadores::zerados(), 1, EstadoComando::Confirmado);
        verificar(minimo.estado() == EstadoComando::Confirmado, "estado inicial explicito");
        // Falhas na construcao.
        esperarErro([] { ComandoAtuacao("", 1, Atuadores::zerados(), 1); }, CategoriaErro::Invalida, "sessao vazia");
        esperarErro([] { ComandoAtuacao("s", 0, Atuadores::zerados(), 1); }, CategoriaErro::Invalida, "id zero");
        esperarErro([] { ComandoAtuacao("s", 1, Atuadores::zerados(), 0); }, CategoriaErro::Invalida, "ciclo zero");
        // Texto <-> estado.
        for (EstadoComando estado : {EstadoComando::Pendente, EstadoComando::Confirmado, EstadoComando::Expirado}) {
            verificar(estadoComandoDeTexto(textoEstadoComando(estado)) == estado, "ida e volta do texto");
        }
        verificar(textoEstadoComando(EstadoComando::Expirado) == "expirado", "texto expirado");
        esperarErro([] { estadoComandoDeTexto("aplicado"); }, CategoriaErro::Estado, "texto desconhecido");
    });
}
