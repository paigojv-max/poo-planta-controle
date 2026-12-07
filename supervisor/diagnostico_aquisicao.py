"""Diagnóstico da aquisição apresentada.

DiagnosticoAquisicao calcula a idade da aquisição a partir do timestamp UTC
e classifica o estado: ok, obsoleta, ausente ou inválida, conforme o prazo
de ConfiguracaoSupervisor. O relógio é injetável, para testes sem depender
da hora real. Não lê arquivos nem persiste dados.
"""

from dataclasses import dataclass
from datetime import datetime, timezone
from typing import Optional

from supervisor.erros import AUSENTE

OK = "ok"
OBSOLETA = "obsoleta"
AUSENTE_DIAG = "ausente"
INVALIDA = "invalida"


def relogio_sistema():
    """Retorno:
        Instante atual em UTC (datetime com fuso).
    """
    return datetime.now(timezone.utc)


@dataclass(frozen=True)
class Diagnostico:
    """Resultado do diagnóstico.

    Parametros:
        estado: "ok", "obsoleta", "ausente" ou "invalida".
        idade_s: idade da aquisição em segundos, ou None se não houver aquisição.
        mensagem: texto para o operador.
    """

    estado: str
    idade_s: Optional[float]
    mensagem: str


class DiagnosticoAquisicao:
    """Classifica a aquisição pela idade ou pela falha de leitura.

    Parametros:
        prazo_s: idade máxima, em segundos; acima dele (estritamente) é obsoleta.
        relogio: função sem argumentos que devolve o instante atual em UTC.
    """

    def __init__(self, prazo_s, relogio=relogio_sistema):
        self.prazo_s = prazo_s
        self.relogio = relogio

    def avaliar(self, registro):
        """Diagnostica um registro válido.

        Parametros:
            registro: RegistroTelemetria validado.

        Retorno:
            Diagnostico "ok" ou "obsoleta", com a idade calculada.
        """
        idade = (self.relogio() - registro.instante).total_seconds()
        if idade > self.prazo_s:
            return Diagnostico(OBSOLETA, idade, f"Aquisição obsoleta: {idade:.0f} s (prazo {self.prazo_s:g} s). "
                                                "A planta ou o controlador pode ter parado.")
        return Diagnostico(OK, idade, f"Aquisição recente: {idade:.0f} s.")

    def de_falha(self, erro):
        """Diagnostica uma falha de leitura ou validação.

        Parametros:
            erro: ErroSupervisor lançado pelo leitor ou validador.

        Retorno:
            Diagnostico "ausente" ou "invalida", sem idade.
        """
        if erro.categoria == AUSENTE:
            return Diagnostico(AUSENTE_DIAG, None, "Aquisição indisponível: telemetria.json ausente. "
                                                   "Execute a planta e o controlador.")
        return Diagnostico(INVALIDA, None, f"Telemetria recusada: {erro.mensagem}")
