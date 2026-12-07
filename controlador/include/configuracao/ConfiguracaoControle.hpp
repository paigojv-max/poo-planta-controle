/*
 * Reúne os parâmetros locais do controlador. Nesta etapa: o prazo de
 * obsolescência da aquisição, em segundos (diferente do timeout de atuação,
 * que conta ciclos). Valores inválidos são recusados, preservando o anterior.
 * Esta classe apenas armazena e fornece esses valores, não sendo responsável
 * por aplicar as regras de controle ou de alarme.
 */
#ifndef CONFIGURACAO_CONTROLE_HPP
#define CONFIGURACAO_CONTROLE_HPP

#include <cstdint>

class ConfiguracaoControle {
public:
    /** Prazo padrão: 10 s, equivalente a 10 ciclos da planta com --intervalo 1. */
    static constexpr int PRAZO_OBSOLESCENCIA_PADRAO = 10;

    /** @resumo Cria a configuração com os valores padrão documentados. */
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

private:
    int prazoObsolescencia_;
};

#endif
