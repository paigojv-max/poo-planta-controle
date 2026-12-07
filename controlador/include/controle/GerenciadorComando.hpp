/*
 * Responsável por gerenciar o ciclo de vida dos comandos de atuação:
 * gerar ids crescentes, registrar o comando pendente, reconhecer sua
 * confirmação por ultimo_comando e identificar sua expiração após o prazo
 * configurado. Garante no máximo um novo comando por aquisição e mantém seu
 * estado em EstadoControlador.
 * Não decide os valores de atuação, não publica arquivos e não valida
 * os dados da planta.
 */
