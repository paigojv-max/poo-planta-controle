/*
 * Responsável por acompanhar a sequência de aquisições recebidas da planta,
 * identificando sessões novas, ciclos repetidos e aquisições antigas
 * (ciclo menor que o já processado).
 * Mantém o registro da última aquisição processada em EstadoControlador,
 * permitindo que ele sobreviva entre execuções com --uma-vez.
 * Não é responsável pela leitura, validação dos dados, persistência do
 * estado em arquivo ou execução das decisões de controle.
 */
#ifndef RASTREADOR_CICLO_HPP
#define RASTREADOR_CICLO_HPP

#include "modelos/DadosPlanta.hpp"
#include "modelos/EstadoControlador.hpp"

enum class ClassificacaoCiclo { NovaSessao, NovoCiclo, Repetido, Antigo };

class RastreadorCiclo {
public:
    /**
     * @resumo Compara a aquisição com a última processada.
     * @parametro estado Estado atual do controlador.
     * @parametro dados Aquisição validada.
     * @retorno NovaSessao se a sessão difere (mesmo com ciclo menor); NovoCiclo se
     *          o ciclo é maior; Repetido se igual; Antigo se menor na mesma sessão.
     */
    ClassificacaoCiclo classificar(const EstadoControlador& estado, const DadosPlanta& dados) const;

    /**
     * @resumo Registra a aquisição como processada; em nova sessão, reinicia o
     *         estado (abandona ciclo e comando anteriores) antes de registrar.
     * @parametro estado Estado a atualizar.
     * @parametro dados Aquisição classificada como NovaSessao ou NovoCiclo.
     * @retorno Classificação aplicada.
     * @excecao ErroControlador (Invalida) se a aquisição for repetida ou antiga; o estado não muda.
     */
    ClassificacaoCiclo registrar(EstadoControlador& estado, const DadosPlanta& dados) const;
};

#endif
