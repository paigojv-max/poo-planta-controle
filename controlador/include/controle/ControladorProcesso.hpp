/*
 * Coordena um ciclo completo do controlador: obtém a aquisição por
 * LeitorPlanta e ValidadorAquisicao, consulta RastreadorCiclo e
 * GerenciadorComando, aplica a PoliticaControle (só pela interface), usa
 * AnalisadorAlarmes e aciona os publicadores de comando e de telemetria.
 * Concentra a lógica do processo fora do main, para que possa ser testada.
 * Não implementa algoritmos de controle, validação nem escrita de arquivos.
 *
 * Ordem de gravação num ciclo novo: estado, comando e telemetria. Se o
 * processo cair entre o estado e o comando, o ciclo já consta como
 * processado e o comando não emitido expira; nunca há dois ids para o
 * mesmo ciclo.
 */
#ifndef CONTROLADOR_PROCESSO_HPP
#define CONTROLADOR_PROCESSO_HPP

#include <filesystem>
#include <string>
#include <vector>

#include "aquisicao/LeitorPlanta.hpp"
#include "aquisicao/ValidadorAquisicao.hpp"
#include "comunicacao/ArmazenamentoEstado.hpp"
#include "comunicacao/PublicadorComando.hpp"
#include "comunicacao/PublicadorTelemetria.hpp"
#include "configuracao/ConfiguracaoControle.hpp"
#include "controle/GerenciadorComando.hpp"
#include "controle/PoliticaControle.hpp"
#include "controle/RastreadorCiclo.hpp"
#include "monitoramento/AnalisadorAlarmes.hpp"
#include "tempo/Relogio.hpp"

/** @resumo Resultado de um ciclo, usado pela CLI. */
struct ResultadoCiclo {
    int codigo;                       ///< 0 sucesso; ver constantes de ControladorProcesso
    std::string diagnostico;          ///< ok, obsoleta, ausente, invalida, repetido, antigo ou escrita
    std::string mensagem;             ///< resumo legível
    std::vector<std::string> avisos;  ///< problemas recuperados (ex.: estado corrompido)
};

class ControladorProcesso {
public:
    static constexpr int SUCESSO = 0;
    static constexpr int ENTRADA_AUSENTE = 1;
    static constexpr int ENTRADA_INVALIDA = 2;
    static constexpr int FALHA_ESCRITA = 3;

    /**
     * @parametro diretorio Diretório com planta.json, comando_planta.json,
     *            telemetria.json e controlador_estado.json.
     * @parametro configuracao Parâmetros (copiados).
     * @parametro politica Estratégia de controle; deve viver mais que o controlador.
     * @parametro relogio Fonte do instante atual; deve viver mais que o controlador.
     * @parametro timeoutComando Ciclos até um comando sem confirmação expirar.
     */
    ControladorProcesso(const std::filesystem::path& diretorio, const ConfiguracaoControle& configuracao,
                        const PoliticaControle& politica, const Relogio& relogio,
                        int timeoutComando = GerenciadorComando::TIMEOUT_PADRAO);

    /**
     * @resumo Executa um ciclo. Entrada ausente ou inválida não altera nenhum
     *         arquivo; ciclo repetido ou antigo não emite comando nem republica
     *         telemetria; aquisição obsoleta gera telemetria com alarme, sem comando.
     * @retorno Código, diagnóstico e mensagens do ciclo. Não lança exceções.
     */
    ResultadoCiclo executarCiclo();

private:
    LeitorPlanta leitor_;
    ValidadorAquisicao validador_;
    ArmazenamentoEstado armazenamento_;
    PublicadorComando publicadorComando_;
    PublicadorTelemetria publicadorTelemetria_;
    RastreadorCiclo rastreador_;
    GerenciadorComando gerenciador_;
    AnalisadorAlarmes analisador_;
    const PoliticaControle& politica_;
    int prazoObsolescencia_;
};

#endif
