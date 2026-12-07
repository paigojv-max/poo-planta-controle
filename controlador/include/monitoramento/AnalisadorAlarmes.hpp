/*
 * Responsável por analisar os dados da planta e identificar condições
 * que correspondam às regras de alarme do sistema, com limites definidos
 * em ConfiguracaoControle.
 * Também diagnostica aquisição indisponível ou obsoleta, comparando o
 * timestamp da aquisição com o instante informado por Relogio.
 * Produz os alarmes identificados, não sendo responsável por modificar
 * os dados recebidos ou executar decisões de controle.
 */
