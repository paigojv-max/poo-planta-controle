"""Componentes visuais do supervisório.

Funções de apresentação: tabela de leituras com unidades, gráficos das duas
grandezas, atuação observada e confirmação do comando, alarmes, idade da
aquisição e botão de exportação CSV. Apenas exibem o resultado recebido de
ServicoSupervisor; não leem arquivos, não acessam o banco e não decidem controle.

As funções `tabela_*` e `serie_*` só preparam dados (testáveis sem Streamlit);
as funções `mostrar_*` desenham.
"""

import pandas as pd
import streamlit as st

from supervisor.diagnostico_aquisicao import AUSENTE_DIAG, INVALIDA, OBSOLETA

ROTULOS = {"nivel": "Nível (%)", "temperatura": "Temperatura (C)"}


def tabela_leituras(registro):
    """Prepara a tabela de leituras.

    Parametros:
        registro: RegistroTelemetria.

    Retorno:
        DataFrame com tag, grandeza, valor, unidade e status.
    """
    return pd.DataFrame([{"tag": l.tag, "grandeza": l.tipo, "valor": l.valor, "unidade": l.unidade,
                          "status": l.status} for l in registro.leituras])


def serie_grandeza(historico, tipo):
    """Prepara a série de uma grandeza para o gráfico.

    Parametros:
        historico: lista de RegistroTelemetria (mesma sessão).
        tipo: "nivel" ou "temperatura".

    Retorno:
        DataFrame indexado por ciclo com uma coluna rotulada com a unidade.
    """
    linhas = [{"ciclo": r.ciclo, ROTULOS[tipo]: r.leitura(tipo).valor} for r in historico if r.leitura(tipo)]
    return pd.DataFrame(linhas, columns=["ciclo", ROTULOS[tipo]]).set_index("ciclo")


def texto_comando(comando):
    """Descreve um comando solicitado.

    Parametros:
        comando: ComandoTelemetria ou None.

    Retorno:
        Texto curto, ou "—" se não houver comando.
    """
    if comando is None:
        return "—"
    return (f"id {comando.id}: bomba {comando.bomba:.1f} %, aquecedor {comando.aquecedor:.1f} % "
            f"(ciclo {comando.ciclo_emissao}, {comando.estado})")


def mostrar_diagnostico(diagnostico):
    """Mostra a situação da aquisição (erro, aviso ou sucesso) e sua idade."""
    if diagnostico.estado in (AUSENTE_DIAG, INVALIDA):
        st.error(diagnostico.mensagem)
    elif diagnostico.estado == OBSOLETA:
        st.warning(diagnostico.mensagem)
    else:
        st.success(diagnostico.mensagem)
    if diagnostico.idade_s is not None:
        st.metric("Idade da aquisição", f"{diagnostico.idade_s:.0f} s")


def mostrar_leituras(registro):
    """Mostra a origem do snapshot e a tabela de leituras com unidades."""
    st.subheader("Leituras")
    st.caption(f"Sessão {registro.sessao} · ciclo {registro.ciclo} · {registro.timestamp} (UTC)")
    st.dataframe(tabela_leituras(registro), hide_index=True)


def mostrar_atuacao(registro):
    """Mostra a atuação observada na planta e a confirmação dos comandos."""
    st.subheader("Atuação e confirmação")
    colunas = st.columns(3)
    colunas[0].metric("Bomba (observada)", f"{registro.bomba:.1f} %")
    colunas[1].metric("Aquecedor (observado)", f"{registro.aquecedor:.1f} %")
    colunas[2].metric("Último comando confirmado", registro.ultimo_comando)
    st.write(f"**Comando avaliado:** {texto_comando(registro.comando_avaliado)}")
    st.write(f"**Comando solicitado neste ciclo:** {texto_comando(registro.comando_emitido)}")
    if registro.politica:
        st.caption(f"Política de controle: {registro.politica}")
    if registro.erro_comando:
        st.warning(f"Planta recusou o comando: {registro.erro_comando}")
    if registro.motivo_seguro:
        st.warning(f"Planta em estado seguro (atuadores zerados): {registro.motivo_seguro}")


def mostrar_alarmes(registro):
    """Mostra os alarmes ativos ou a ausência de alarmes."""
    st.subheader("Alarmes")
    if not registro.alarmes:
        st.success("Nenhum alarme ativo.")
    for alarme in registro.alarmes:
        texto = f"{alarme.codigo}: {alarme.mensagem}"
        (st.error if alarme.severidade == "critico" else st.warning)(texto)


def mostrar_graficos(historico):
    """Mostra um gráfico por grandeza com o histórico da sessão."""
    st.subheader("Histórico da sessão")
    if not historico:
        st.info("Sem histórico registrado.")
        return
    colunas = st.columns(2)
    for coluna, tipo in zip(colunas, ("nivel", "temperatura")):
        coluna.caption(ROTULOS[tipo])
        coluna.line_chart(serie_grandeza(historico, tipo))


def mostrar_tabela_historico(linhas, conteudo_csv, nome_arquivo):
    """Mostra o histórico persistido consultado e o botão de exportação.

    Parametros:
        linhas: linhas preparadas por ExportadorCsv.linhas (as mesmas do CSV).
        conteudo_csv: texto gerado por ExportadorCsv.gerar para essas linhas.
        nome_arquivo: nome sugerido para o download.
    """
    st.caption(f"{len(linhas)} registro(s) consultado(s) no SQLite (deduplicados por sessão/ciclo).")
    if linhas:
        st.dataframe(pd.DataFrame(linhas), hide_index=True)
    st.download_button("Exportar CSV", conteudo_csv, file_name=nome_arquivo, mime="text/csv",
                       disabled=not linhas)
