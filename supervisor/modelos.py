"""Modelos de dados da telemetria já validada (contrato, seção 4).

LeituraTelemetria: tag, tipo, valor, unidade e status de uma medição.
AlarmeTelemetria: código, mensagem e severidade de um alarme ativo.
ComandoTelemetria: comando solicitado pelo controlador e seu estado.
RegistroTelemetria: um snapshot completo, identificado por sessão e ciclo,
com leituras, atuadores observados, confirmação do comando e alarmes.
Apenas representam dados; não leem arquivos nem validam entradas.
"""

from dataclasses import dataclass
from datetime import datetime
from typing import Optional, Tuple


@dataclass(frozen=True)
class LeituraTelemetria:
    """Uma medição validada."""

    tag: str
    tipo: str
    valor: float
    unidade: str
    status: str


@dataclass(frozen=True)
class AlarmeTelemetria:
    """Um alarme ativo informado pelo controlador."""

    codigo: str
    mensagem: str
    severidade: str


@dataclass(frozen=True)
class ComandoTelemetria:
    """Atuação solicitada pelo controlador (extensão da telemetria)."""

    id: int
    bomba: float
    aquecedor: float
    ciclo_emissao: int
    estado: str


@dataclass(frozen=True)
class RegistroTelemetria:
    """Snapshot da telemetria; a identidade é o par (sessao, ciclo)."""

    sessao: str
    ciclo: int
    timestamp: str
    instante: datetime
    leituras: Tuple[LeituraTelemetria, ...]
    bomba: float
    aquecedor: float
    ultimo_comando: int
    erro_comando: Optional[str]
    motivo_seguro: Optional[str]
    alarmes: Tuple[AlarmeTelemetria, ...]
    diagnostico_controlador: Optional[str] = None
    politica: Optional[str] = None
    comando_avaliado: Optional[ComandoTelemetria] = None
    comando_emitido: Optional[ComandoTelemetria] = None

    def leitura(self, tipo):
        """Busca a leitura de uma grandeza.

        Parametros:
            tipo: "nivel" ou "temperatura".

        Retorno:
            LeituraTelemetria correspondente, ou None se não existir.
        """
        return next((leitura for leitura in self.leituras if leitura.tipo == tipo), None)
