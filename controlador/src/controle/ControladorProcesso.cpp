/*
 * Implementa a coordenação de um ciclo do controlador.
 */
#include "controle/ControladorProcesso.hpp"

#include <optional>

#include "erros/ErroControlador.hpp"
#include "modelos/Telemetria.hpp"

ControladorProcesso::ControladorProcesso(const std::filesystem::path& diretorio,
                                         const ConfiguracaoControle& configuracao,
                                         const PoliticaControle& politica, const Relogio& relogio,
                                         int timeoutComando)
    : leitor_(diretorio / "planta.json"),
      armazenamento_(diretorio / "controlador_estado.json"),
      publicadorComando_(diretorio / "comando_planta.json"),
      publicadorTelemetria_(diretorio / "telemetria.json"),
      gerenciador_(timeoutComando),
      analisador_(configuracao, relogio),
      politica_(politica),
      prazoObsolescencia_(configuracao.prazoObsolescencia()) {}

ResultadoCiclo ControladorProcesso::executarCiclo() {
    ResultadoCiclo resultado{SUCESSO, "", "", {}};

    // 1. Aquisição: falha aqui não toca em nenhum arquivo.
    std::optional<DadosPlanta> lidos;
    try {
        lidos.emplace(validador_.validar(leitor_.ler()));
    } catch (const ErroControlador& erro) {
        const DiagnosticoAquisicao diagnostico = diagnosticoDeFalha(erro);
        resultado.codigo = diagnostico == DiagnosticoAquisicao::Ausente ? ENTRADA_AUSENTE : ENTRADA_INVALIDA;
        resultado.diagnostico = textoDiagnostico(diagnostico);
        resultado.mensagem = erro.mensagem();
        return resultado;
    }
    const DadosPlanta& dados = *lidos;

    // 2. Estado: corrompido é recuperado como inicial; ids são reconciliados com a planta.
    EstadoControlador estado;
    try {
        estado = armazenamento_.carregar();
    } catch (const ErroControlador& erro) {
        resultado.avisos.push_back(erro.mensagem() + "; estado reiniciado");
    }

    // 3. Repetição e regressão de ciclo: nada a fazer.
    const ClassificacaoCiclo classificacao = rastreador_.classificar(estado, dados);
    if (classificacao == ClassificacaoCiclo::Repetido || classificacao == ClassificacaoCiclo::Antigo) {
        const bool repetido = classificacao == ClassificacaoCiclo::Repetido;
        resultado.diagnostico = repetido ? "repetido" : "antigo";
        resultado.mensagem = std::string(repetido ? "ciclo ja processado" : "ciclo anterior ao ultimo processado") +
                             ": " + dados.sessao() + "/" + std::to_string(dados.ciclo()) + "; nenhum comando novo";
        return resultado;
    }
    rastreador_.registrar(estado, dados);
    if (classificacao == ClassificacaoCiclo::NovaSessao) {
        resultado.avisos.push_back("nova sessao da planta: " + dados.sessao());
    }

    // 4. Confirmação, diagnóstico, alarmes e decisão.
    const std::optional<ComandoAtuacao> avaliado = gerenciador_.avaliar(estado, dados);
    const DiagnosticoAquisicao diagnostico = analisador_.diagnosticar(dados);
    std::optional<ComandoAtuacao> emitido;
    // Dados antigos não fundamentam uma nova atuação.
    if (diagnostico == DiagnosticoAquisicao::Ok && gerenciador_.podeEmitir(estado, dados)) {
        emitido = gerenciador_.emitir(estado, dados, politica_.decidir(dados));
    }
    const Telemetria telemetria(dados, analisador_.analisar(dados), diagnostico, analisador_.idadeSegundos(dados),
                                prazoObsolescencia_, politica_.nome(), avaliado, emitido);

    // 5. Publicação.
    try {
        armazenamento_.salvar(estado);
        if (emitido) {
            publicadorComando_.publicar(*emitido);
        }
        publicadorTelemetria_.publicar(telemetria);
    } catch (const ErroControlador& erro) {
        resultado.codigo = FALHA_ESCRITA;
        resultado.diagnostico = "escrita";
        resultado.mensagem = erro.mensagem();
        return resultado;
    }
    resultado.diagnostico = textoDiagnostico(diagnostico);
    resultado.mensagem = "ciclo " + std::to_string(dados.ciclo()) + " processado; " +
                         (emitido ? "comando " + std::to_string(emitido->id()) + " emitido"
                                  : std::string("aguardando confirmacao ou dados recentes"));
    return resultado;
}
