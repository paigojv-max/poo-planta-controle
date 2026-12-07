"""Interface do repositório de histórico (padrão Repository).

RepositorioHistorico define o contrato de persistência: registrar um
RegistroTelemetria sem duplicar a identidade (sessão, ciclo), consultar
registros e listar sessões. Isola a persistência da tela e permite testar o
histórico sem Streamlit. Não implementa armazenamento específico.
"""
