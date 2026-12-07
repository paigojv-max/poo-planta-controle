// Construção de aquisições com valores escolhidos para os testes autorais C++.
#ifndef DADOS_TESTE_HPP
#define DADOS_TESTE_HPP

#include <cstdint>
#include <optional>
#include <string>

#include "modelos/DadosPlanta.hpp"

inline DadosPlanta dadosTeste(double nivel, double temperatura, double bomba = 0.0, double aquecedor = 0.0,
                              const std::string& sessao = "s1", std::int64_t ciclo = 1,
                              std::int64_t ultimoComando = 0, std::int64_t instante = 1792605600) {
    return DadosPlanta(1, sessao, ciclo, "2026-10-21T18:00:00Z", instante,
                       {Leitura("LT-01", "nivel", nivel, "%", "operando"),
                        Leitura("TT-01", "temperatura", temperatura, "C", "operando")},
                       Atuadores(bomba, aquecedor), ultimoComando, std::nullopt, std::nullopt);
}

#endif
