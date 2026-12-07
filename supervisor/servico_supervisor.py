"""Coordenação do supervisório.

ServicoSupervisor encadeia leitura (LeitorTelemetria), validação
(ValidadorTelemetria), diagnóstico (DiagnosticoAquisicao) e registro no
RepositorioHistorico, devolvendo à tela um resultado pronto para apresentar.
Mantém app.py fino e testável sem Streamlit. Não desenha a interface e não
recalcula a política de controle.
"""

from dataclasses import dataclass, field
from typing import List, Optional

from supervisor.diagnostico_aquisicao import Diagnostico
from supervisor.erros import ErroSupervisor
from supervisor.modelos import RegistroTelemetria


@dataclass(frozen=True)
class ResultadoSupervisor:
    """O que a tela apresenta após uma atualização.

    Parametros:
        diagnostico: situação da aquisição.
        registro: telemetria atual válida, ou None se ausente/inválida.
        historico: registros da sessão atual (ou de todas, sem telemetria válida).
        novo_registro: True se esta atualização acrescentou um registro ao histórico.
    """

    diagnostico: Diagnostico
    registro: Optional[RegistroTelemetria] = None
    historico: List[RegistroTelemetria] = field(default_factory=list)
    novo_registro: bool = False


class ServicoSupervisor:
    """Executa uma atualização completa do supervisório.

    Parametros:
        leitor: LeitorTelemetria.
        validador: ValidadorTelemetria.
        diagnostico: DiagnosticoAquisicao.
        repositorio: RepositorioHistorico.
        limite_historico: máximo de registros devolvidos para os gráficos.
    """

    def __init__(self, leitor, validador, diagnostico, repositorio, limite_historico=500):
        self.leitor = leitor
        self.validador = validador
        self.diagnostico = diagnostico
        self.repositorio = repositorio
        self.limite_historico = limite_historico

    def atualizar(self):
        """Lê, valida, diagnostica e registra a telemetria atual.

        Retorno:
            ResultadoSupervisor. Telemetria ausente ou inválida não é registrada
            e não substitui o histórico; leituras obsoletas são registradas
            (são a última aquisição válida), mas marcadas pelo diagnóstico.
        """
        try:
            registro = self.validador.validar(self.leitor.ler())
        except ErroSupervisor as erro:
            return ResultadoSupervisor(self.diagnostico.de_falha(erro),
                                       historico=self.repositorio.consultar(limite=self.limite_historico))
        novo = self.repositorio.registrar(registro)
        historico = self.repositorio.consultar(sessao=registro.sessao, limite=self.limite_historico)
        return ResultadoSupervisor(self.diagnostico.avaliar(registro), registro, historico, novo)
