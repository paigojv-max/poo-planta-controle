/*
 * Representa o estado que o controlador precisa preservar entre execuções:
 * sessão e ciclo da última aquisição processada, id do último comando emitido,
 * id do último comando confirmado e ciclo em que o comando foi emitido.
 * Esta classe apenas armazena esses valores, não sendo responsável por
 * gravá-los em arquivo nem por decidir quando são atualizados.
 */
