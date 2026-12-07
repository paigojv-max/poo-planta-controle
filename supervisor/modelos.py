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

    def para_documento(self):
        """Reconstrói o JSON da telemetria (formato do contrato e extensões).

        Usado para persistir o registro e relê-lo com ValidadorTelemetria.

        Retorno:
            Dicionário serializável em JSON.
        """
        def comando(c):
            return None if c is None else {"id": c.id, "atuadores": {"bomba": c.bomba, "aquecedor": c.aquecedor},
                                           "ciclo_emissao": c.ciclo_emissao, "estado": c.estado}

        return {
            "versao": 1, "sessao": self.sessao, "ciclo": self.ciclo, "timestamp": self.timestamp,
            "leituras": [{"tag": l.tag, "tipo": l.tipo, "valor": l.valor, "unidade": l.unidade, "status": l.status}
                         for l in self.leituras],
            "atuadores": {"bomba": self.bomba, "aquecedor": self.aquecedor},
            "ultimo_comando": self.ultimo_comando, "erro_comando": self.erro_comando,
            "motivo_seguro": self.motivo_seguro,
            "alarmes": [{"codigo": a.codigo, "mensagem": a.mensagem, "severidade": a.severidade}
                        for a in self.alarmes],
            "diagnostico": self.diagnostico_controlador, "politica": self.politica,
            "comando_avaliado": comando(self.comando_avaliado), "comando_emitido": comando(self.comando_emitido),
        }

    def leitura(self, tipo):
        """Busca a leitura de uma grandeza.

        Parametros:
            tipo: "nivel" ou "temperatura".

        Retorno:
            LeituraTelemetria correspondente, ou None se não existir.
        """
        return next((leitura for leitura in self.leituras if leitura.tipo == tipo), None)
