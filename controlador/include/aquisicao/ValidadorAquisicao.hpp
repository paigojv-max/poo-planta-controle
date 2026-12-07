/*
 * Responsável por verificar a consistência do JSON recebido de LeitorPlanta,
 * conferindo sua estrutura, tipos, unidades e regras definidas pelo sistema.
 * Quando os dados são válidos, converte-os para DadosPlanta; caso contrário,
 * sinaliza o problema por meio de ErroControlador, sem produzir medições.
 * Não realiza a leitura do arquivo e não executa decisões de controle.
 *
 * Regras (contrato v1): versao inteiro 1 (não booleano); sessao texto não
 * vazio; ciclo inteiro > 0; timestamp UTC válido; leituras com exatamente
 * uma grandeza "nivel" (unidade %) e uma "temperatura" (unidade C), valor
 * numérico finito em [0,100] e status "operando"; atuadores bomba e
 * aquecedor em [0,100]; ultimo_comando inteiro >= 0; erro_comando nulo ou
 * texto; motivo_seguro nulo, um dos motivos do contrato ou "sem_comando"
 * (valor inicial do simulador fornecido).
 */
#ifndef VALIDADOR_AQUISICAO_HPP
#define VALIDADOR_AQUISICAO_HPP

#include <nlohmann/json.hpp>

#include "modelos/DadosPlanta.hpp"

class ValidadorAquisicao {
public:
    /**
     * @resumo Valida o documento e o converte em DadosPlanta.
     * @parametro documento JSON entregue por LeitorPlanta.
     * @retorno Dados validados do ciclo.
     * @excecao ErroControlador (Invalida) na primeira violação encontrada; nenhuma
     *          leitura parcial é devolvida.
     */
    DadosPlanta validar(const nlohmann::json& documento) const;
};

#endif
