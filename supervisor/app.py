"""Ponto de partida da interface; o controlador é responsável pelas decisões."""

import os
import sys
from pathlib import Path

import streamlit as st

# Permite `from supervisor...` sob `streamlit run supervisor/app.py` e AppTest.
sys.path.insert(0, str(Path(__file__).resolve().parents[1]))


def main():
    dados = Path(os.environ.get("POO_DADOS", "dados"))
    st.title("Supervisório da planta didática")
    st.caption(f"Diretório de integração: {dados}")
    st.info("Supervisório incompleto: implemente a leitura da telemetria do controlador.")
    # Próximos incrementos: tabela, histórico, alarmes e diagnóstico de dados antigos.
    # Não use planta.json como atalho: consuma telemetria.json produzida pelo C++.


if __name__ == "__main__":
    main()
