/*
 * Responsável por publicar os dados de telemetria destinados ao supervisório,
 * convertendo as informações representadas por Telemetria para JSON
 * e realizando a escrita no arquivo de comunicação.
 * Garante a publicação atômica dos dados, não sendo responsável por coletar,
 * validar ou modificar as informações recebidas.
 */

 /*
 * IMPORTANTE:
 * A publicação do conteúdo deve utilizar a função compartilhada
 * de escrita atômica, evitando implementar seu próprio mecanismo
 * de criação de arquivo temporário e substituição do destino.
 */