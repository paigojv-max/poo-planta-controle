"""Exportação do histórico em CSV.

ExportadorCsv gera o conteúdo CSV a partir dos registros consultados no
repositório, mantendo os mesmos dados exibidos ao operador. Não consulta o
banco nem escreve na planta.
"""

import csv
import io

COLUNAS = ["sessao", "ciclo", "timestamp_utc", "nivel_pct", "temperatura_C", "bomba_pct", "aquecedor_pct",
           "ultimo_comando", "erro_comando", "motivo_seguro", "alarmes"]


class ExportadorCsv:
    """Converte registros em linhas tabulares e em CSV."""

    def linhas(self, registros):
        """Prepara as linhas exibidas na tela e exportadas.

        Parametros:
            registros: lista de RegistroTelemetria (resultado da consulta).

        Retorno:
            Lista de dicionários com as chaves de COLUNAS, na mesma ordem dos registros.
        """
        return [{"sessao": r.sessao, "ciclo": r.ciclo, "timestamp_utc": r.timestamp,
                 "nivel_pct": r.leitura("nivel").valor, "temperatura_C": r.leitura("temperatura").valor,
                 "bomba_pct": r.bomba, "aquecedor_pct": r.aquecedor, "ultimo_comando": r.ultimo_comando,
                 "erro_comando": r.erro_comando or "", "motivo_seguro": r.motivo_seguro or "",
                 "alarmes": ";".join(a.codigo for a in r.alarmes)} for r in registros]

    def gerar(self, registros):
        """Gera o CSV (UTF-8, separador vírgula, cabeçalho com unidades).

        Parametros:
            registros: lista de RegistroTelemetria.

        Retorno:
            Texto CSV; só o cabeçalho se a lista estiver vazia.
        """
        saida = io.StringIO()
        escritor = csv.DictWriter(saida, fieldnames=COLUNAS, lineterminator="\n")
        escritor.writeheader()
        escritor.writerows(self.linhas(registros))
        return saida.getvalue()
