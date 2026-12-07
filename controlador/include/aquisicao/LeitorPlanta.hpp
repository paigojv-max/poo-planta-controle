/*
 * Responsável por ler o arquivo planta.json e entregar seu conteúdo JSON
 * interpretado, sem converter os campos para os modelos do controlador.
 * Sinaliza arquivo ausente ou JSON malformado por meio de ErroControlador.
 * A validação dos campos e a conversão para DadosPlanta são
 * responsabilidades de ValidadorAquisicao.
 */
#ifndef LEITOR_PLANTA_HPP
#define LEITOR_PLANTA_HPP

#include <filesystem>

#include <nlohmann/json.hpp>

class LeitorPlanta {
public:
    /**
     * @parametro caminho Caminho do arquivo planta.json.
     */
    explicit LeitorPlanta(std::filesystem::path caminho);

    /**
     * @resumo Lê e interpreta o arquivo (qualquer valor JSON, inclusive null).
     * @retorno Documento JSON interpretado.
     * @excecao ErroControlador (Ausente) se o arquivo não existir ou não puder ser aberto.
     * @excecao ErroControlador (Invalida) se o conteúdo não for JSON bem formado.
     */
    nlohmann::json ler() const;

private:
    std::filesystem::path caminho_;
};

#endif
