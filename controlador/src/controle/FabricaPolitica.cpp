/*
 * Implementa a seleção da política de controle pelo nome.
 */
#include "controle/FabricaPolitica.hpp"

#include "controle/ControleLigaDesliga.hpp"
#include "controle/ControleProporcional.hpp"
#include "erros/ErroControlador.hpp"

std::unique_ptr<PoliticaControle> criarPolitica(const std::string& nome, const ConfiguracaoControle& configuracao) {
    if (nome == "ligadesliga") {
        return std::make_unique<ControleLigaDesliga>(configuracao);
    }
    if (nome == "proporcional") {
        return std::make_unique<ControleProporcional>(configuracao);
    }
    throw ErroControlador("politica desconhecida: " + nome + " (use ligadesliga ou proporcional)");
}
