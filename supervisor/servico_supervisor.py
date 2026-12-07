"""Coordenação do supervisório.

ServicoSupervisor encadeia leitura (LeitorTelemetria), validação
(ValidadorTelemetria), diagnóstico (DiagnosticoAquisicao) e registro no
RepositorioHistorico, devolvendo à tela um resultado pronto para apresentar.
Mantém app.py fino e testável sem Streamlit. Não desenha a interface e não
recalcula a política de controle.
"""
