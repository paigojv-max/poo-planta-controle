/*
 * Implementa a classificação e o registro das aquisições processadas.
 */
#include "controle/RastreadorCiclo.hpp"

#include "erros/ErroControlador.hpp"

ClassificacaoCiclo RastreadorCiclo::classificar(const EstadoControlador& estado, const DadosPlanta& dados) const {
    if (dados.sessao() != estado.sessao()) {
        return ClassificacaoCiclo::NovaSessao;
    }
    if (dados.ciclo() > estado.ultimoCiclo()) {
        return ClassificacaoCiclo::NovoCiclo;
    }
    return dados.ciclo() == estado.ultimoCiclo() ? ClassificacaoCiclo::Repetido : ClassificacaoCiclo::Antigo;
}

ClassificacaoCiclo RastreadorCiclo::registrar(EstadoControlador& estado, const DadosPlanta& dados) const {
    const ClassificacaoCiclo classificacao = classificar(estado, dados);
    if (classificacao == ClassificacaoCiclo::Repetido || classificacao == ClassificacaoCiclo::Antigo) {
        throw ErroControlador("aquisicao ja processada ou antiga nao pode ser registrada");
    }
    if (classificacao == ClassificacaoCiclo::NovaSessao) {
        estado.reiniciarSessao(dados.sessao());
    }
    estado.registrarCiclo(dados.ciclo());
    return classificacao;
}
