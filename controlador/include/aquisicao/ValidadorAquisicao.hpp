/*
 * Responsável por verificar a consistência do JSON recebido de LeitorPlanta,
 * conferindo sua estrutura, tipos, unidades e regras definidas pelo sistema.
 * Quando os dados são válidos, converte-os para DadosPlanta; caso contrário,
 * sinaliza o problema por meio de ErroControlador, sem produzir medições.
 * Não realiza a leitura do arquivo e não executa decisões de controle.
 */
