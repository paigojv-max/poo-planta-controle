"""Erros do supervisório.

ErroSupervisor representa falhas de leitura, validação ou persistência, com
mensagem de diagnóstico para a tela. Não trata nem recupera a falha.
"""

AUSENTE = "ausente"
INVALIDA = "invalida"
PERSISTENCIA = "persistencia"


class ErroSupervisor(Exception):
    """Falha identificada pelo supervisório.

    Parametros:
        mensagem: texto de diagnóstico para o operador.
        categoria: "ausente", "invalida" ou "persistencia" (padrão: "invalida").
    """

    def __init__(self, mensagem, categoria=INVALIDA):
        super().__init__(mensagem)
        self.mensagem = mensagem
        self.categoria = categoria
