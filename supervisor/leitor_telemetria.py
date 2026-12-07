"""Leitura de telemetria.json.

LeitorTelemetria lê o arquivo produzido pelo controlador e entrega o conteúdo
JSON interpretado, sem converter campos para os modelos. Sinaliza arquivo
ausente ou JSON inválido por meio de ErroSupervisor. Não valida o conteúdo
(ValidadorTelemetria) e consome apenas telemetria.json, nunca planta.json.
"""

import json
from pathlib import Path

from supervisor.erros import AUSENTE, INVALIDA, ErroSupervisor


def _recusar_constante(nome):
    raise ValueError(f"constante JSON não permitida: {nome}")


class LeitorTelemetria:
    """Lê telemetria.json somente para leitura.

    Parametros:
        caminho: caminho de telemetria.json.
    """

    def __init__(self, caminho):
        self.caminho = Path(caminho)

    def ler(self):
        """Lê e interpreta o arquivo.

        Retorno:
            Valor JSON interpretado (qualquer tipo).

        Excecoes:
            ErroSupervisor: categoria "ausente" se o arquivo não existir;
                "invalida" se não for UTF-8 ou JSON válido (inclui NaN/Infinity).
        """
        try:
            texto = self.caminho.read_text(encoding="utf-8")
        except FileNotFoundError as erro:
            raise ErroSupervisor(f"telemetria ausente: {self.caminho}", AUSENTE) from erro
        except (OSError, UnicodeDecodeError) as erro:
            raise ErroSupervisor(f"telemetria ilegível: {erro}", INVALIDA) from erro
        try:
            return json.loads(texto, parse_constant=_recusar_constante)
        except ValueError as erro:
            raise ErroSupervisor(f"telemetria com JSON inválido: {erro}", INVALIDA) from erro
