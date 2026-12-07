#include <cmath>

#include "ajuda_teste.hpp"
#include "modelos/Atuadores.hpp"
#include "modelos/DadosPlanta.hpp"
#include "modelos/Leitura.hpp"

int main() {
    return executar("Leitura, Atuadores e DadosPlanta, invariantes e consulta", [] {
        Leitura leitura("LT-01", "nivel", 48.5, "%", "operando");
        verificar(leitura.tag() == "LT-01" && leitura.tipo() == "nivel" && leitura.valor() == 48.5 &&
                      leitura.unidade() == "%" && leitura.status() == "operando",
                  "Leitura perdeu algum campo");

        // Atuadores: extremos aceitos, zerados, igualdade.
        Atuadores extremos(0.0, 100.0);
        verificar(extremos.bomba() == 0.0 && extremos.aquecedor() == 100.0, "extremos 0 e 100");
        verificar(Atuadores::zerados() == Atuadores(0.0, 0.0), "zerados deve ser (0,0)");
        verificar(extremos != Atuadores::zerados(), "atuadores diferentes devem diferir");
        // Falhas: fora da faixa e nao finito.
        esperarErro([] { Atuadores(-0.1, 0.0); }, CategoriaErro::Invalida, "bomba negativa");
        esperarErro([] { Atuadores(0.0, 100.1); }, CategoriaErro::Invalida, "aquecedor acima de 100");
        esperarErro([] { Atuadores(std::nan(""), 0.0); }, CategoriaErro::Invalida, "NaN");
        esperarErro([] { Atuadores(0.0, HUGE_VAL); }, CategoriaErro::Invalida, "infinito");

        DadosPlanta dados(1, "s1", 12, "2026-10-21T18:00:00Z", 1792605600,
                          {leitura, Leitura("TT-01", "temperatura", 26.2, "C", "operando")},
                          Atuadores(10.0, 20.0), 3, std::nullopt, std::string("sem_arquivo"));
        verificar(dados.sessao() == "s1" && dados.ciclo() == 12 && dados.ultimoComando() == 3 &&
                      dados.timestamp() == "2026-10-21T18:00:00Z" && dados.instanteEpoch() == 1792605600 &&
                      dados.versao() == 1 && dados.atuadores() == Atuadores(10.0, 20.0),
                  "DadosPlanta perdeu algum campo");
        verificar(!dados.erroComando().has_value(), "erro_comando deve ser nulo");
        verificar(dados.motivoSeguro() && *dados.motivoSeguro() == "sem_arquivo", "motivo_seguro perdido");
        verificar(dados.leituraPorTipo("temperatura").valor() == 26.2, "busca por tipo");
        esperarErro([&] { dados.leituraPorTipo("pressao"); }, CategoriaErro::Invalida, "tipo inexistente");
        verificar(dados.leituras().size() == 2, "busca falha nao deve alterar as leituras");
    });
}
