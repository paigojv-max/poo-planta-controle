"""Dados de telemetria escolhidos para os testes autorais do supervisor."""

import copy
from datetime import datetime, timedelta, timezone

INSTANTE = datetime(2026, 10, 21, 18, 0, 0, tzinfo=timezone.utc)

TELEMETRIA = {
    "versao": 1, "sessao": "s1", "ciclo": 12, "timestamp": "2026-10-21T18:00:00Z",
    "leituras": [
        {"tag": "LT-01", "tipo": "nivel", "valor": 48.5, "unidade": "%", "status": "operando"},
        {"tag": "TT-01", "tipo": "temperatura", "valor": 26.2, "unidade": "C", "status": "operando"},
    ],
    "atuadores": {"bomba": 33.3, "aquecedor": 53.3},
    "ultimo_comando": 4, "erro_comando": None, "motivo_seguro": None,
    "alarmes": [{"codigo": "NIVEL_BAIXO", "mensagem": "Nivel abaixo da faixa definida", "severidade": "aviso"}],
    "diagnostico": "ok", "idade_s": 0, "prazo_obsolescencia_s": 10, "politica": "proporcional",
    "comando_avaliado": {"id": 4, "atuadores": {"bomba": 33.3, "aquecedor": 53.3}, "ciclo_emissao": 11,
                         "estado": "confirmado"},
    "comando_emitido": {"id": 5, "atuadores": {"bomba": 40.0, "aquecedor": 50.0}, "ciclo_emissao": 12,
                        "estado": "pendente"},
}


def telemetria(**alteracoes):
    """Cópia da telemetria de referência com campos substituídos.

    Parametros:
        alteracoes: campos de topo a substituir.

    Retorno:
        Dicionário independente da referência.
    """
    documento = copy.deepcopy(TELEMETRIA)
    documento.update(alteracoes)
    return documento


def relogio_fixo(segundos_apos=0):
    """Relógio controlado.

    Parametros:
        segundos_apos: segundos após INSTANTE.

    Retorno:
        Função sem argumentos que devolve sempre o mesmo instante.
    """
    instante = INSTANTE + timedelta(seconds=segundos_apos)
    return lambda: instante
