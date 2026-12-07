"""Modelos de dados da telemetria já validada (contrato, seção 4).

LeituraTelemetria: tag, tipo, valor, unidade e status de uma medição.
AlarmeTelemetria: código, mensagem e severidade de um alarme ativo.
RegistroTelemetria: um snapshot completo, identificado por sessão e ciclo,
com leituras, atuadores observados, confirmação do comando e alarmes.
Apenas representam dados; não leem arquivos nem validam entradas.
"""
