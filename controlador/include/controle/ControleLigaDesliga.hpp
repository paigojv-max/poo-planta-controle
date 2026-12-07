/*
 * Implementa uma estratégia de controle liga/desliga com histerese: cada
 * atuador vai a 100 % abaixo de (setpoint - banda), a 0 % acima de
 * (setpoint + banda) e, dentro da banda, mantém o estado observado na
 * planta (ligado se a atuação aplicada for > 0). Usar a atuação observada
 * como memória dispensa estado interno e sobrevive a execuções --uma-vez.
 * Segue a interface definida por PoliticaControle, não sendo responsável
 * pela coordenação do controlador ou publicação dos comandos.
 */
#ifndef CONTROLE_LIGA_DESLIGA_HPP
#define CONTROLE_LIGA_DESLIGA_HPP

#include "configuracao/ConfiguracaoControle.hpp"
#include "controle/PoliticaControle.hpp"

class ControleLigaDesliga : public PoliticaControle {
public:
    /**
     * @parametro configuracao Setpoints e bandas das malhas (copiados na construção).
     */
    explicit ControleLigaDesliga(const ConfiguracaoControle& configuracao);

    Atuadores decidir(const DadosPlanta& dados) const override;
    std::string nome() const override;

private:
    ParametrosMalha nivel_;
    ParametrosMalha temperatura_;
};

#endif
