"""Leitura de telemetria.json.

LeitorTelemetria lê o arquivo produzido pelo controlador e entrega o conteúdo
JSON interpretado, sem converter campos para os modelos. Sinaliza arquivo
ausente ou JSON inválido por meio de ErroSupervisor. Não valida o conteúdo
(ValidadorTelemetria) e consome apenas telemetria.json, nunca planta.json.
"""
