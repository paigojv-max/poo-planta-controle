"""Diagnóstico da aquisição apresentada.

DiagnosticoAquisicao calcula a idade da aquisição a partir do timestamp UTC
e classifica o estado: ok, obsoleta, ausente ou inválida, conforme o prazo
de ConfiguracaoSupervisor. O relógio é injetável, para testes sem depender
da hora real. Não lê arquivos nem persiste dados.
"""
