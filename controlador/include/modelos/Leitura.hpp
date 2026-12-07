/*
 * Representa uma leitura individual realizada por um sensor da planta.
 * Esta classe armazena as informações de uma medição, não sendo responsável
 * por buscar dados dos sensores ou realizar a leitura do arquivo JSON.
 * A validade (unidade, faixa, status) é verificada por ValidadorAquisicao.
 */
#ifndef LEITURA_HPP
#define LEITURA_HPP

#include <string>

class Leitura {
public:
    /**
     * @resumo Cria uma leitura imutável.
     * @parametro tag Identificador do instrumento (ex.: LT-01).
     * @parametro tipo Grandeza (ex.: nivel, temperatura).
     * @parametro valor Valor medido.
     * @parametro unidade Unidade do valor (ex.: %, C).
     * @parametro status Estado do sensor (ex.: operando).
     */
    Leitura(std::string tag, std::string tipo, double valor, std::string unidade, std::string status);

    const std::string& tag() const noexcept;
    const std::string& tipo() const noexcept;
    double valor() const noexcept;
    const std::string& unidade() const noexcept;
    const std::string& status() const noexcept;

private:
    std::string tag_;
    std::string tipo_;
    double valor_;
    std::string unidade_;
    std::string status_;
};

#endif
