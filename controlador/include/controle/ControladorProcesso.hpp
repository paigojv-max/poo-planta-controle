/*
 * Coordena um ciclo completo do controlador: obtém a aquisição por
 * LeitorPlanta e ValidadorAquisicao, consulta RastreadorCiclo e
 * GerenciadorComando, aplica a PoliticaControle, usa AnalisadorAlarmes e
 * aciona os publicadores de comando e de telemetria.
 * Concentra a lógica do processo fora do main, para que possa ser testada.
 * Não implementa algoritmos de controle, validação nem escrita de arquivos.
 */
