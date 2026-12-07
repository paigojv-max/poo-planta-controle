/*
 * Implementa a emissão, a confirmação e a expiração de comandos.
 */
#include "controle/GerenciadorComando.hpp"

#include <algorithm>

#include "erros/ErroControlador.hpp"

GerenciadorComando::GerenciadorComando(int timeoutCiclos) : timeoutCiclos_(timeoutCiclos) {
    if (timeoutCiclos_ <= 0) {
        throw ErroControlador("timeout de comando deve ser positivo");
    }
}

int GerenciadorComando::timeoutCiclos() const noexcept { return timeoutCiclos_; }

std::optional<ComandoAtuacao> GerenciadorComando::avaliar(EstadoControlador& estado, const DadosPlanta& dados) const {
    if (!estado.comando()) {
        return std::nullopt;
    }
    ComandoAtuacao comando = *estado.comando();
    if (dados.ultimoComando() >= comando.id()) {
        comando.confirmar();
    } else if (dados.ciclo() - comando.cicloEmissao() >= timeoutCiclos_) {
        comando.expirar();
    }
    estado.definirComando(comando);
    return comando;
}

bool GerenciadorComando::podeEmitir(const EstadoControlador& estado, const DadosPlanta& dados) const {
    const std::optional<ComandoAtuacao>& anterior = estado.comando();
    if (!anterior) {
        return true;
    }
    return anterior->cicloEmissao() < dados.ciclo() && anterior->estado() != EstadoComando::Pendente;
}

ComandoAtuacao GerenciadorComando::emitir(EstadoControlador& estado, const DadosPlanta& dados,
                                          const Atuadores& atuacao) const {
    if (estado.sessao() != dados.sessao()) {
        throw ErroControlador("sessao do estado difere da aquisicao");
    }
    if (!podeEmitir(estado, dados)) {
        throw ErroControlador("comando anterior pendente ou ja emitido neste ciclo");
    }
    // Reconcilia com a planta: nunca reutiliza um id que ela já aceitou.
    const std::int64_t ultimoEmitido = estado.comando() ? estado.comando()->id() : 0;
    const ComandoAtuacao comando(dados.sessao(), std::max(ultimoEmitido, dados.ultimoComando()) + 1, atuacao,
                                 dados.ciclo());
    estado.definirComando(comando);
    return comando;
}
