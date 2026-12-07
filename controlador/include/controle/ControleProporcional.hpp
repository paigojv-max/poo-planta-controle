/*
 * Implementa uma estratégia de controle proporcional, na qual a potência dos
 * atuadores varia de forma contínua conforme a distância entre as leituras e
 * os setpoints definidos em ConfiguracaoControle:
 *     atuacao = saturar(base + ganho * (setpoint - medido), 0, 100).
 * Não guarda estado: a mesma aquisição sempre gera a mesma decisão.
 * Segue a interface definida por PoliticaControle e, por isso, produz
 * decisões distintas das de ControleLigaDesliga para as mesmas entradas.
 * Não é responsável pela coordenação do controlador ou publicação dos comandos.
 */
#ifndef CONTROLE_PROPORCIONAL_HPP
#define CONTROLE_PROPORCIONAL_HPP

#include "configuracao/ConfiguracaoControle.hpp"
#include "controle/PoliticaControle.hpp"

class ControleProporcional : public PoliticaControle {
public:
    /**
     * @parametro configuracao Setpoints, ganhos e bases das malhas (copiados na construção).
     */
    explicit ControleProporcional(const ConfiguracaoControle& configuracao);

    Atuadores decidir(const DadosPlanta& dados) const override;
    std::string nome() const override;

private:
    ParametrosMalha nivel_;
    ParametrosMalha temperatura_;
};

#endif
