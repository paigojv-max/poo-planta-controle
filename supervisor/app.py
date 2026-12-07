"""Interface Streamlit do supervisório.

Lê somente telemetria.json (diretório em POO_DADOS), apresenta leituras,
atuação, confirmação, alarmes, idade da aquisição e gráficos, e registra o
histórico. Não decide controle nem escreve em arquivos da planta.
"""

import sys
from pathlib import Path

import streamlit as st

# Permite `from supervisor...` sob `streamlit run supervisor/app.py` e AppTest.
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))

from supervisor.configuracao import ConfiguracaoSupervisor  # noqa: E402
from supervisor.diagnostico_aquisicao import DiagnosticoAquisicao  # noqa: E402
from supervisor.erros import ErroSupervisor  # noqa: E402
from supervisor.exportador_csv import ExportadorCsv  # noqa: E402
from supervisor.interface import componentes  # noqa: E402
from supervisor.leitor_telemetria import LeitorTelemetria  # noqa: E402
from supervisor.repositorio_historico import RepositorioHistoricoMemoria  # noqa: E402
from supervisor.repositorio_sqlite import RepositorioHistoricoSqlite  # noqa: E402
from supervisor.servico_supervisor import ServicoSupervisor  # noqa: E402
from supervisor.validador_telemetria import ValidadorTelemetria  # noqa: E402


def criar_servico(configuracao, repositorio):
    """Monta o serviço com as dependências reais.

    Parametros:
        configuracao: ConfiguracaoSupervisor.
        repositorio: RepositorioHistorico.

    Retorno:
        ServicoSupervisor.
    """
    return ServicoSupervisor(LeitorTelemetria(configuracao.caminho_telemetria), ValidadorTelemetria(),
                             DiagnosticoAquisicao(configuracao.prazo_obsolescencia_s), repositorio)


def apresentar(resultado):
    """Desenha a tela a partir de um ResultadoSupervisor."""
    componentes.mostrar_diagnostico(resultado.diagnostico)
    if resultado.registro is not None:
        componentes.mostrar_leituras(resultado.registro)
        componentes.mostrar_atuacao(resultado.registro)
        componentes.mostrar_alarmes(resultado.registro)
    componentes.mostrar_graficos(resultado.historico)


def apresentar_historico(servico, resultado):
    """Consulta o histórico persistido de uma sessão e oferece a exportação CSV.

    Parametros:
        servico: ServicoSupervisor.
        resultado: ResultadoSupervisor da atualização atual (define a sessão padrão).
    """
    st.subheader("Histórico persistido")
    try:
        sessoes = servico.sessoes()
        atual = resultado.registro.sessao if resultado.registro else None
        indice = sessoes.index(atual) if atual in sessoes else max(len(sessoes) - 1, 0)
        sessao = st.selectbox("Sessão", sessoes, index=indice) if sessoes else None
        registros = servico.consultar_historico(sessao) if sessao else []
    except ErroSupervisor as erro:
        st.error(erro.mensagem)
        return
    exportador = ExportadorCsv()
    componentes.mostrar_tabela_historico(exportador.linhas(registros), exportador.gerar(registros),
                                         f"historico_{sessao or 'vazio'}.csv")


def abrir_repositorio(configuracao):
    """Abre o histórico SQLite; se falhar, usa memória e avisa o operador.

    Parametros:
        configuracao: ConfiguracaoSupervisor.

    Retorno:
        RepositorioHistorico.
    """
    try:
        return RepositorioHistoricoSqlite(configuracao.caminho_banco)
    except ErroSupervisor as erro:
        st.error(f"{erro.mensagem}. O histórico desta tela não será persistido.")
        return RepositorioHistoricoMemoria()


def main():
    configuracao = ConfiguracaoSupervisor.do_ambiente()
    st.title("Supervisório da planta didática")
    st.caption(f"Diretório de integração: {configuracao.diretorio_dados} · somente leitura de telemetria.json · "
               f"histórico: {configuracao.caminho_banco}")
    servico = criar_servico(configuracao, abrir_repositorio(configuracao))

    @st.fragment(run_every=configuracao.intervalo_atualizacao_s)
    def painel():
        resultado = servico.atualizar()
        apresentar(resultado)
        apresentar_historico(servico, resultado)

    painel()


if __name__ == "__main__":
    main()
