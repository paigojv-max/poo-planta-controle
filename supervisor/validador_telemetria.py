"""Validação da telemetria recebida.

ValidadorTelemetria confere estrutura, tipos, unidades e consistência do JSON
entregue por LeitorTelemetria e, se válido, converte-o em RegistroTelemetria.
Dados inválidos geram ErroSupervisor e nunca viram medições novas. Não lê
arquivos nem decide ações de controle.

Campos obrigatórios seguem o contrato (seção 4). Os campos acrescentados pelo
controlador da equipe (diagnostico, politica, comando_avaliado,
comando_emitido) são opcionais, mas validados quando presentes.
"""

from datetime import datetime, timezone
import math

from supervisor.erros import ErroSupervisor
from supervisor.modelos import AlarmeTelemetria, ComandoTelemetria, LeituraTelemetria, RegistroTelemetria

UNIDADES = {"nivel": "%", "temperatura": "C"}
SEVERIDADES = {"aviso", "critico"}
ESTADOS_COMANDO = {"pendente", "confirmado", "expirado"}


def _falhar(mensagem):
    raise ErroSupervisor(f"telemetria inválida: {mensagem}")


def _campo(objeto, nome):
    if not isinstance(objeto, dict) or nome not in objeto:
        _falhar(f"campo ausente: {nome}")
    return objeto[nome]


def _inteiro(valor, nome, minimo):
    # bool é subclasse de int em Python: precisa ser excluído explicitamente.
    if type(valor) is not int or valor < minimo:
        _falhar(f"{nome} deve ser inteiro >= {minimo}")
    return valor


def _texto(valor, nome, vazio=False):
    if not isinstance(valor, str) or (not vazio and not valor):
        _falhar(f"{nome} deve ser texto não vazio")
    return valor


def _texto_opcional(valor, nome):
    return None if valor is None else _texto(valor, nome, vazio=True)


def _percentual(valor, nome):
    if isinstance(valor, bool) or not isinstance(valor, (int, float)) \
            or not math.isfinite(valor) or not 0 <= valor <= 100:
        _falhar(f"{nome} deve ser número finito em [0,100]")
    return float(valor)


def _instante(texto):
    try:
        instante = datetime.strptime(_texto(texto, "timestamp"), "%Y-%m-%dT%H:%M:%SZ")
    except ValueError:
        _falhar(f"timestamp fora do formato AAAA-MM-DDTHH:MM:SSZ: {texto}")
    return instante.replace(tzinfo=timezone.utc)


def _atuadores(objeto):
    if not isinstance(objeto, dict) or set(objeto) != {"bomba", "aquecedor"}:
        _falhar("atuadores deve conter somente bomba e aquecedor")
    return _percentual(objeto["bomba"], "bomba"), _percentual(objeto["aquecedor"], "aquecedor")


def _leituras(lista):
    if not isinstance(lista, list):
        _falhar("leituras deve ser lista")
    leituras = []
    for item in lista:
        tipo = _texto(_campo(item, "tipo"), "tipo")
        unidade = _texto(_campo(item, "unidade"), "unidade")
        status = _texto(_campo(item, "status"), "status")
        if tipo not in UNIDADES:
            _falhar(f"tipo desconhecido: {tipo}")
        if unidade != UNIDADES[tipo]:
            _falhar(f"unidade incompatível para {tipo}: {unidade}")
        if status != "operando":
            _falhar(f"leitura {tipo} com status {status}")
        leituras.append(LeituraTelemetria(_texto(_campo(item, "tag"), "tag"), tipo,
                                          _percentual(_campo(item, "valor"), f"valor de {tipo}"),
                                          unidade, status))
    tipos = [leitura.tipo for leitura in leituras]
    if sorted(tipos) != sorted(UNIDADES):
        _falhar("leituras devem conter exatamente nivel e temperatura")
    return tuple(leituras)


def _alarmes(lista):
    if not isinstance(lista, list):
        _falhar("alarmes deve ser lista")
    alarmes = []
    for item in lista:
        severidade = _texto(_campo(item, "severidade"), "severidade")
        if severidade not in SEVERIDADES:
            _falhar(f"severidade desconhecida: {severidade}")
        alarmes.append(AlarmeTelemetria(_texto(_campo(item, "codigo"), "codigo"),
                                        _texto(_campo(item, "mensagem"), "mensagem"), severidade))
    return tuple(alarmes)


def _comando(objeto, nome):
    if objeto is None:
        return None
    estado = _texto(_campo(objeto, "estado"), f"{nome}.estado")
    if estado not in ESTADOS_COMANDO:
        _falhar(f"{nome}.estado desconhecido: {estado}")
    bomba, aquecedor = _atuadores(_campo(objeto, "atuadores"))
    return ComandoTelemetria(_inteiro(_campo(objeto, "id"), f"{nome}.id", 1), bomba, aquecedor,
                             _inteiro(_campo(objeto, "ciclo_emissao"), f"{nome}.ciclo_emissao", 1), estado)


class ValidadorTelemetria:
    """Converte o JSON da telemetria em RegistroTelemetria."""

    def validar(self, documento):
        """Valida e converte a telemetria.

        Parametros:
            documento: valor JSON lido por LeitorTelemetria.

        Retorno:
            RegistroTelemetria imutável.

        Excecoes:
            ErroSupervisor: na primeira violação (categoria "invalida").
        """
        if not isinstance(documento, dict):
            _falhar("documento deve ser objeto")
        if type(_campo(documento, "versao")) is not int or documento["versao"] != 1:
            _falhar("versao deve ser o inteiro 1")
        bomba, aquecedor = _atuadores(_campo(documento, "atuadores"))
        timestamp = _texto(_campo(documento, "timestamp"), "timestamp")
        diagnostico = documento.get("diagnostico")
        if diagnostico is not None and diagnostico not in ("ok", "obsoleta"):
            _falhar(f"diagnostico desconhecido: {diagnostico}")
        return RegistroTelemetria(
            sessao=_texto(_campo(documento, "sessao"), "sessao"),
            ciclo=_inteiro(_campo(documento, "ciclo"), "ciclo", 1),
            timestamp=timestamp,
            instante=_instante(timestamp),
            leituras=_leituras(_campo(documento, "leituras")),
            bomba=bomba,
            aquecedor=aquecedor,
            ultimo_comando=_inteiro(_campo(documento, "ultimo_comando"), "ultimo_comando", 0),
            erro_comando=_texto_opcional(_campo(documento, "erro_comando"), "erro_comando"),
            motivo_seguro=_texto_opcional(_campo(documento, "motivo_seguro"), "motivo_seguro"),
            alarmes=_alarmes(_campo(documento, "alarmes")),
            diagnostico_controlador=diagnostico,
            politica=_texto_opcional(documento.get("politica"), "politica"),
            comando_avaliado=_comando(documento.get("comando_avaliado"), "comando_avaliado"),
            comando_emitido=_comando(documento.get("comando_emitido"), "comando_emitido"),
        )
