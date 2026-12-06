"""Painel Streamlit do acompanhamento acadêmico (independente do supervisório).

Lê e grava apenas docs/acompanhamento/ (ou o diretório de POO_ACOMPANHAMENTO).
Os cálculos e a validação vêm de progresso.py; a gravação, de acompanhamento_io.py.
O percentual mede o checklist e NÃO é nota acadêmica.
"""

import os
from pathlib import Path

import streamlit as st

import acompanhamento_io as gravacao
import progresso as pg

NOMES_GRUPO = {"obrigatorio": "Obrigatório", "bonus": "Bônus TCP", "checklist": "Checklist (processo/defesa)"}


def pasta():
    """Diretório com requisitos.json e evidencias.md."""
    return Path(os.environ.get("POO_ACOMPANHAMENTO", pg.PASTA))


def chave_secao(secao):
    """Ordena seções numericamente ('4.2' antes de '4.10')."""
    return tuple(int(parte) for parte in secao.split("."))


def carregar(requisitos, evidencias):
    """Lê os arquivos e aplica as regras de progresso.py.

    Retorno:
        Tupla (itens, avisos, conteudos, repetidos).

    Excecoes:
        ErroDeDados: requisitos.json inválido.
    """
    itens = pg.carregar_itens(requisitos)
    conteudos, repetidos = pg.ler_ancoras(evidencias)
    avisos = pg.aplicar_evidencias(itens, conteudos, repetidos)
    return itens, avisos, conteudos, repetidos


def mostrar_mensagem():
    """Exibe e consome a mensagem deixada pela última gravação."""
    mensagem = st.session_state.pop("mensagem", None)
    if mensagem:
        tipo, texto = mensagem
        (st.success if tipo == "ok" else st.error)(texto)


def aba_visao_geral(itens, avisos):
    """Percentuais, contagem por estado e pendências."""
    colunas = st.columns(2)
    for coluna, grupo, titulo in zip(colunas, pg.PERCENTUAIS, ("Obrigatórios", "Bônus TCP (separado)")):
        resumo = pg.resumir(itens, grupo)
        with coluna:
            st.subheader(titulo)
            st.progress(resumo["percentual"] / 100,
                        text=f"{pg.pct(resumo['percentual'])} · {resumo['contagem']['validado']}/{resumo['total']} validados")
            st.write({pg.ROTULOS[e]: resumo["contagem"][e] for e in pg.ESTADOS})
            st.metric("Pendências", resumo["total"] - resumo["contagem"]["validado"])
    sem = [i for i in itens if i.grupo_percentual is None]
    st.subheader("Checklist de processo/defesa (fora dos percentuais)")
    st.write({pg.ROTULOS[e]: sum(1 for i in sem if i.efetivo == e) for e in pg.ESTADOS})
    if avisos:
        st.warning("Inconsistências de evidência:\n\n" + "\n".join(f"- {a}" for a in avisos))
    st.caption("O percentual mede o checklist e NÃO é nota acadêmica.")


def aba_secoes(itens):
    """Barras de progresso por seção do enunciado."""
    grupo = st.radio("Grupo", pg.GRUPOS, format_func=NOMES_GRUPO.get, horizontal=True)
    alvo = [i for i in itens if i.grupo == grupo]
    if not alvo:
        st.info("Nenhum item neste grupo.")
    for secao in sorted({i.secao for i in alvo}, key=chave_secao):
        da_secao = [i for i in alvo if i.secao == secao]
        validados = sum(1 for i in da_secao if i.efetivo == "validado")
        st.progress(validados / len(da_secao),
                    text=f"Seção {secao}: {validados} concluídos · {len(da_secao) - validados} pendentes (de {len(da_secao)})")


def detalhar(item, conteudos):
    """Mostra critérios, evidências esperadas e a evidência registrada."""
    st.markdown(f"**{item.id}** — {item.titulo}  \nGrupo: {NOMES_GRUPO[item.grupo]} · seção {item.secao} · "
                f"declarado: {pg.ROTULOS[item.declarado]} · efetivo: {pg.ROTULOS[item.efetivo]}")
    if item.problema:
        st.warning(item.problema)
    st.markdown("**Critérios de validação**\n" + "\n".join(f"- {c}" for c in item.criterios))
    st.markdown("**Evidências esperadas**\n" + "\n".join(f"- {e}" for e in item.evidencias_esperadas))
    registrada = conteudos.get(item.id)
    st.markdown("**Evidência registrada**")
    st.text(registrada) if registrada else st.caption("Nenhuma evidência registrada.")


def aba_requisitos(itens, conteudos):
    """Tabela filtrável e detalhe de um requisito."""
    secoes = sorted({i.secao for i in itens}, key=chave_secao)
    col1, col2, col3 = st.columns(3)
    grupos = col1.multiselect("Grupo", pg.GRUPOS, default=pg.GRUPOS, format_func=NOMES_GRUPO.get)
    sel_secoes = col2.multiselect("Seção", secoes, default=secoes)
    estados = col3.multiselect("Estado", pg.ESTADOS, default=pg.ESTADOS, format_func=pg.ROTULOS.get)
    filtrados = [i for i in itens if i.grupo in grupos and i.secao in sel_secoes and i.efetivo in estados]
    st.dataframe([{"ID": i.id, "Título": i.titulo, "Grupo": NOMES_GRUPO[i.grupo], "Seção": i.secao,
                   "Declarado": pg.ROTULOS[i.declarado], "Efetivo": pg.ROTULOS[i.efetivo]} for i in filtrados],
                 hide_index=True)
    if filtrados:
        escolhido = st.selectbox("Detalhar", filtrados, format_func=lambda i: f"{i.id} — {i.titulo}")
        detalhar(escolhido, conteudos)


def aba_gerenciar(itens, conteudos, repetidos, requisitos, evidencias):
    """Alteração de estado e registro de evidência com as validações de gravação."""
    item = st.selectbox("Requisito", itens, format_func=lambda i: f"{i.id} — {i.titulo}", key="gerenciar_item")
    detalhar(item, conteudos)
    hash_req, hash_ev = gravacao.hash_arquivo(requisitos), gravacao.hash_arquivo(evidencias)
    st.divider()
    st.subheader("Estado")
    motivo = gravacao.motivo_sem_evidencia(item, conteudos, repetidos)
    estados = [e for e in pg.ESTADOS if e != "validado" or motivo is None or item.declarado == "validado"]
    if motivo:
        st.info(f"'Validado' indisponível sem evidência válida: {motivo}.")
    novo = st.selectbox("Novo estado", estados, index=estados.index(item.declarado) if item.declarado in estados else 0,
                        format_func=pg.ROTULOS.get, key=f"estado_{item.id}_{hash_req[:8]}")
    if st.button("Salvar estado"):
        try:
            gravou = gravacao.definir_estado(requisitos, evidencias, item.id, novo, hash_req)
            st.session_state["mensagem"] = ("ok", f"{item.id}: estado {'gravado' if gravou else 'já era o escolhido'}.")
        except (gravacao.ErroDeGravacao, pg.ErroDeDados) as erro:
            st.session_state["mensagem"] = ("erro", str(erro))
        st.rerun()
    st.divider()
    st.subheader("Evidência")
    texto = st.text_area("Comando, resultado, arquivos e commits que comprovam os critérios",
                         value=conteudos.get(item.id, ""), height=200, key=f"evidencia_{item.id}_{hash_ev[:8]}")
    if st.button("Salvar evidência"):
        try:
            gravou = gravacao.salvar_evidencia(requisitos, evidencias, item.id, texto, hash_ev)
            st.session_state["mensagem"] = ("ok", f"{item.id}: evidência {'gravada' if gravou else 'sem mudanças'}.")
        except (gravacao.ErroDeGravacao, pg.ErroDeDados) as erro:
            st.session_state["mensagem"] = ("erro", str(erro))
        st.rerun()


def aba_pendencias(itens, avisos):
    """O que falta, separado por grupo."""
    if avisos:
        st.warning("Inconsistências:\n\n" + "\n".join(f"- {a}" for a in avisos))
    for grupo in pg.GRUPOS:
        faltam = [i for i in itens if i.grupo == grupo and i.efetivo != "validado"]
        st.subheader(f"{NOMES_GRUPO[grupo]}: {len(faltam)} pendente(s)")
        for item in faltam:
            with st.expander(f"{item.id} · {pg.ROTULOS[item.efetivo]} · {item.titulo}"):
                if item.problema:
                    st.warning(item.problema)
                st.markdown("**Falta cumprir**\n" + "\n".join(f"- {c}" for c in item.criterios))
                st.markdown("**Falta comprovar**\n" + "\n".join(f"- {e}" for e in item.evidencias_esperadas))


def main():
    """Monta a página."""
    st.set_page_config(page_title="Acompanhamento acadêmico", layout="wide")
    st.title("Acompanhamento acadêmico do projeto")
    st.caption("Somente itens validados, com evidência, contam. Percentual do checklist ≠ nota.")
    requisitos, evidencias = pasta() / "requisitos.json", pasta() / "evidencias.md"
    try:
        itens, avisos, conteudos, repetidos = carregar(requisitos, evidencias)
    except pg.ErroDeDados as erro:
        st.error(f"Dados inválidos: {erro}")
        st.stop()
    mostrar_mensagem()
    abas = st.tabs(["Visão geral", "Por seção", "Requisitos", "Gerenciar", "Pendências"])
    with abas[0]:
        aba_visao_geral(itens, avisos)
    with abas[1]:
        aba_secoes(itens)
    with abas[2]:
        aba_requisitos(itens, conteudos)
    with abas[3]:
        aba_gerenciar(itens, conteudos, repetidos, requisitos, evidencias)
    with abas[4]:
        aba_pendencias(itens, avisos)


if __name__ == "__main__":
    main()
