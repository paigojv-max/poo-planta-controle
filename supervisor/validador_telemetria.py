"""Validação da telemetria recebida.

ValidadorTelemetria confere estrutura, tipos, unidades e consistência do JSON
entregue por LeitorTelemetria e, se válido, converte-o em RegistroTelemetria.
Dados inválidos geram ErroSupervisor e nunca viram medições novas. Não lê
arquivos nem decide ações de controle.
"""
