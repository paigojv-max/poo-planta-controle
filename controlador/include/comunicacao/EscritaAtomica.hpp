/*
 * Disponibiliza uma função utilitária para realizar a escrita atômica
 * de arquivos, utilizando um arquivo temporário no mesmo diretório
 * do destino e sua posterior substituição.
 * É utilizada pelos publicadores para evitar a duplicação desse mecanismo,
 * não sendo responsável por preparar ou interpretar o conteúdo JSON.
 */