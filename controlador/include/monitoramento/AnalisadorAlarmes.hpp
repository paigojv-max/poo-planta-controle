/*
 * Responsável por analisar os dados da planta e identificar condições
 * que correspondam às regras de alarme do sistema, com limites definidos
 * em ConfiguracaoControle (ver LimitesAlarme).
 * Também diagnostica aquisição obsoleta, comparando o timestamp da
 * aquisição com o instante informado por Relogio; nesse caso acrescenta
 * o alarme AQUISICAO_OBSOLETA.
 * Produz os alarmes identificados, não sendo responsável por modificar
 * os dados recebidos ou executar decisões de controle.
 */
#ifndef ANALISADOR_ALARMES_HPP
#define ANALISADOR_ALARMES_HPP

#include <cstdint>
#include <vector>

#include "configuracao/ConfiguracaoControle.hpp"
#include "modelos/Alarme.hpp"
#include "modelos/DadosPlanta.hpp"
#include "monitoramento/DiagnosticoAquisicao.hpp"
#include "tempo/Relogio.hpp"

class AnalisadorAlarmes {
public:
    /**
     * @parametro configuracao Limites e prazo (copiados na construção).
     * @parametro relogio Fonte do instante atual; deve viver mais que o analisador.
     */
    AnalisadorAlarmes(const ConfiguracaoControle& configuracao, const Relogio& relogio);

    /**
     * @resumo Calcula a idade da aquisição.
     * @parametro dados Aquisição validada.
     * @retorno agora - timestamp, em segundos (pode ser negativa se o relógio da planta estiver adiantado).
     */
    std::int64_t idadeSegundos(const DadosPlanta& dados) const;

    /**
     * @resumo Diagnostica uma aquisição válida.
     * @parametro dados Aquisição validada.
     * @retorno Obsoleta se a idade ultrapassar o prazo; Ok caso contrário.
     */
    DiagnosticoAquisicao diagnosticar(const DadosPlanta& dados) const;

    /**
     * @resumo Avalia as regras de alarme na ordem NIVEL_BAIXO, NIVEL_ALTO,
     *         TEMPERATURA_ALTA e AQUISICAO_OBSOLETA.
     * @parametro dados Aquisição validada.
     * @retorno Alarmes ativos (lista vazia se nenhum).
     * @excecao ErroControlador se faltar a leitura de nível ou temperatura.
     */
    std::vector<Alarme> analisar(const DadosPlanta& dados) const;

private:
    ConfiguracaoControle configuracao_;
    const Relogio& relogio_;
};

#endif
