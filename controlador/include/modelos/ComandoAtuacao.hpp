/*
 * Representa uma solicitação de atuação enviada pelo controlador à planta
 * (padrão Command). Organiza o id, a sessão, os valores solicitados para os
 * atuadores e o estado do comando: pendente, confirmado ou expirado.
 * Permite associar a solicitação à confirmação observada na planta, pois
 * a emissão do comando não prova sua aplicação.
 * Não é responsável por decidir, publicar ou gerenciar o ciclo de vida
 * dos comandos; isso cabe a PoliticaControle, PublicadorComando e
 * GerenciadorComando.
 */
