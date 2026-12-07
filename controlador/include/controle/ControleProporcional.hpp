/*
 * Implementa uma estratégia de controle proporcional, na qual a potência dos
 * atuadores varia de forma contínua conforme a distância entre as leituras e
 * os setpoints definidos em ConfiguracaoControle.
 * Segue a interface definida por PoliticaControle e, por isso, produz
 * decisões distintas das de ControleLigaDesliga para as mesmas entradas.
 * Não é responsável pela coordenação do controlador ou publicação dos comandos.
 */
