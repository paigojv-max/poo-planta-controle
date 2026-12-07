/*
 * Responsável por publicar os comandos de atuação destinados à planta,
 * convertendo suas informações para JSON e realizando a escrita
 * no arquivo de comunicação.
 * Garante a publicação atômica dos comandos, não sendo responsável
 * por decidir ou gerenciar as solicitações de atuação.
 */

 /*
 * IMPORTANTE:
 * A publicação do conteúdo deve utilizar a função compartilhada
 * de escrita atômica, evitando implementar seu próprio mecanismo
 * de criação de arquivo temporário e substituição do destino.
 */