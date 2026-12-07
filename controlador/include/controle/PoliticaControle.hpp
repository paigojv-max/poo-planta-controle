/*
 * Define a interface comum para as estratégias de controle do processo
 * (padrão Strategy), estabelecendo como os dados da planta são utilizados
 * para determinar os níveis de atuação desejados.
 * O controlador conhece apenas esta interface; trocar a política não altera
 * a aquisição, os comandos nem a telemetria.
 * Não implementa um algoritmo específico de controle.
 */
#ifndef POLITICA_CONTROLE_HPP
#define POLITICA_CONTROLE_HPP

#include <string>

#include "modelos/Atuadores.hpp"
#include "modelos/DadosPlanta.hpp"

class PoliticaControle {
public:
    virtual ~PoliticaControle();

    /**
     * @resumo Decide a próxima atuação a partir de uma aquisição validada.
     * @parametro dados Aquisição atual; a atuação observada nela pode ser usada
     *            como memória da política (ex.: histerese).
     * @retorno Percentuais de bomba e aquecedor em [0,100].
     * @excecao ErroControlador se faltar a leitura de alguma grandeza necessária.
     */
    virtual Atuadores decidir(const DadosPlanta& dados) const = 0;

    /** @retorno Nome curto da política, usado na CLI e na telemetria. */
    virtual std::string nome() const = 0;
};

#endif
