/*
 * Responsável por acompanhar a sequência de aquisições recebidas da planta,
 * identificando sessões novas, ciclos repetidos e aquisições antigas
 * (ciclo menor que o já processado).
 * Mantém o registro da última aquisição processada em EstadoControlador,
 * permitindo que ele sobreviva entre execuções com --uma-vez.
 * Não é responsável pela leitura, validação dos dados, persistência do
 * estado em arquivo ou execução das decisões de controle.
 */
