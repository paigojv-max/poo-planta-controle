/*
 * Responsável por publicar os dados de telemetria destinados ao supervisório,
 * convertendo as informações representadas por Telemetria para JSON
 * e realizando a escrita no arquivo de comunicação.
 * Garante a publicação atômica dos dados, não sendo responsável por coletar,
 * validar ou modificar as informações recebidas.
 */