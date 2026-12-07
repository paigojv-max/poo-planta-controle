/*
 * Interpreta a linha de comando do controlador:
 *   controlador [--dados DIR] [--uma-vez] [--politica ligadesliga|proporcional]
 *               [--intervalo SEGUNDOS] [--ajuda]
 * Mantém o main.cpp curto e permite testar a interpretação sem executar o processo.
 */
#ifndef ARGUMENTOS_CLI_HPP
#define ARGUMENTOS_CLI_HPP

#include <filesystem>
#include <string>
#include <vector>

struct ArgumentosCli {
    std::filesystem::path dados = "dados";
    bool umaVez = false;
    std::string politica = "proporcional";
    double intervalo = 1.0;
    bool ajuda = false;
};

/**
 * @resumo Interpreta os argumentos (sem o nome do programa).
 * @parametro argumentos Lista de argumentos.
 * @retorno Opções com os padrões preenchidos.
 * @excecao ErroControlador (Invalida) para opção desconhecida, valor ausente ou
 *          intervalo fora de (0, 3600].
 */
ArgumentosCli analisarArgumentos(const std::vector<std::string>& argumentos);

/** @retorno Texto de uso exibido por --ajuda. */
std::string textoAjuda();

#endif
