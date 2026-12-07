/*
 * Disponibiliza uma função utilitária para realizar a escrita atômica
 * de arquivos, utilizando um arquivo temporário no mesmo diretório
 * do destino e sua posterior substituição.
 * É utilizada pelos publicadores para evitar a duplicação desse mecanismo,
 * não sendo responsável por preparar ou interpretar o conteúdo JSON.
 */
#ifndef ESCRITA_ATOMICA_HPP
#define ESCRITA_ATOMICA_HPP

#include <filesystem>
#include <string>

/**
 * @resumo Publica o conteúdo completo em `destino`: grava em um temporário no
 *         mesmo diretório, fecha-o e renomeia sobre o destino. Um leitor vê o
 *         documento anterior inteiro ou o novo inteiro, nunca um parcial.
 * @parametro destino Caminho final do arquivo.
 * @parametro conteudo Texto completo a publicar.
 * @excecao ErroControlador (Escrita) se o temporário não puder ser gravado ou a
 *          substituição falhar; o temporário é removido e o destino anterior é preservado.
 */
void escreverAtomicamente(const std::filesystem::path& destino, const std::string& conteudo);

#endif
