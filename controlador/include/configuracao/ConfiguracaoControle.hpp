/*
 * Reúne os parâmetros locais do controlador: setpoints, faixas e ganhos das
 * duas malhas (nível/bomba e temperatura/aquecedor), limites dos alarmes e o prazo de
 * obsolescência da aquisição, em segundos (diferente do timeout de atuação,
 * que conta ciclos). Valores inválidos são recusados, preservando o anterior.
 * Esta classe apenas armazena e fornece esses valores, não sendo responsável
 * por aplicar as regras de controle ou de alarme.
 */
#ifndef CONFIGURACAO_CONTROLE_HPP
#define CONFIGURACAO_CONTROLE_HPP

#include <cstdint>

/**
 * @resumo Parâmetros de uma malha grandeza -> atuador.
 *
 * - setpoint: valor desejado da grandeza, em [0,100].
 * - banda: meia-largura da histerese do liga/desliga (>= 0).
 * - ganho: pontos percentuais de atuação por unidade de erro (> 0), usado pelo proporcional.
 * - base: atuação quando o erro é zero (alimentação direta, em [0,100]); compensa
 *   a perda natural da planta, para que o proporcional não estabilize longe do setpoint.
 */
struct ParametrosMalha {
    double setpoint;
    double banda;
    double ganho;
    double base;
};

/**
 * @resumo Limites dos alarmes de processo. Regra de fronteira: o alarme só
 *         dispara quando o valor ultrapassa estritamente o limite.
 *
 * - nivelBaixo: NIVEL_BAIXO se nível < nivelBaixo (risco de a bomba operar a seco).
 * - nivelAlto: NIVEL_ALTO se nível > nivelAlto (risco de transbordar).
 * - temperaturaAlta: TEMPERATURA_ALTA se temperatura > temperaturaAlta (superaquecimento).
 */
struct LimitesAlarme {
    double nivelBaixo;
    double nivelAlto;
    double temperaturaAlta;
};

class ConfiguracaoControle {
public:
    /** Prazo padrão: 10 s, equivalente a 10 ciclos da planta com --intervalo 1. */
    static constexpr int PRAZO_OBSOLESCENCIA_PADRAO = 10;

    /**
     * @resumo Cria a configuração com os valores padrão documentados no README:
     *         nível 60 % (banda 5, ganho 10, base 33.3) e temperatura 40 C
     *         (banda 2, ganho 10, base 53.3).
     */
    ConfiguracaoControle();

    /**
     * @resumo Define o prazo de obsolescência.
     * @parametro segundos Inteiro positivo.
     * @excecao ErroControlador (Invalida) se segundos <= 0; o valor anterior é mantido.
     */
    void definirPrazoObsolescencia(int segundos);

    /** @retorno Prazo, em segundos, acima do qual a aquisição é considerada antiga. */
    int prazoObsolescencia() const noexcept;

    /**
     * @resumo Aplica a regra de fronteira: obsoleta somente se idade > prazo.
     * @parametro idadeSegundos Idade da aquisição (agora - timestamp); negativa
     *            (relógio adiantado da planta) não é obsoleta.
     * @retorno true se a aquisição deve ser tratada como antiga.
     */
    bool obsoleta(std::int64_t idadeSegundos) const noexcept;

    /**
     * @resumo Substitui os parâmetros da malha de nível (bomba).
     * @parametro malha Parâmetros validados conforme ParametrosMalha.
     * @excecao ErroControlador (Invalida) se algum valor for inválido; a malha anterior é mantida.
     */
    void definirMalhaNivel(const ParametrosMalha& malha);

    /**
     * @resumo Substitui os parâmetros da malha de temperatura (aquecedor).
     * @parametro malha Parâmetros validados conforme ParametrosMalha.
     * @excecao ErroControlador (Invalida) se algum valor for inválido; a malha anterior é mantida.
     */
    void definirMalhaTemperatura(const ParametrosMalha& malha);

    /**
     * @resumo Substitui os limites dos alarmes.
     * @parametro limites Valores em [0,100], com nivelBaixo < nivelAlto.
     * @excecao ErroControlador (Invalida) se inválidos; os limites anteriores são mantidos.
     */
    void definirLimitesAlarme(const LimitesAlarme& limites);

    /** @retorno Limites padrão (20 %, 90 %, 60 C) ou os definidos. */
    const LimitesAlarme& limitesAlarme() const noexcept;

    const ParametrosMalha& malhaNivel() const noexcept;
    const ParametrosMalha& malhaTemperatura() const noexcept;

private:
    int prazoObsolescencia_;
    ParametrosMalha malhaNivel_;
    ParametrosMalha malhaTemperatura_;
    LimitesAlarme limitesAlarme_;
};

#endif
