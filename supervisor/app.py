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
from supervisor.interface import componentes  # noqa: E402
from supervisor.leitor_telemetria import LeitorTelemetria  # noqa: E402
from supervisor.repositorio_historico import RepositorioHistoricoMemoria  # noqa: E402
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


def main():
    configuracao = ConfiguracaoSupervisor.do_ambiente()
    st.title("Supervisório da planta didática")
    st.caption(f"Diretório de integração: {configuracao.diretorio_dados} · somente leitura de telemetria.json")
    if "repositorio" not in st.session_state:
        st.session_state.repositorio = RepositorioHistoricoMemoria()
    servico = criar_servico(configuracao, st.session_state.repositorio)

    @st.fragment(run_every=configuracao.intervalo_atualizacao_s)
    def painel():
        apresentar(servico.atualizar())

    painel()


if __name__ == "__main__":
    main()
