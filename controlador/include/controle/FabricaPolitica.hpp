/*
 * Cria a política de controle escolhida pelo nome informado na CLI.
 * Isola o único ponto que conhece as classes concretas, para que o restante
 * do controlador dependa apenas de PoliticaControle.
 */
#ifndef FABRICA_POLITICA_HPP
#define FABRICA_POLITICA_HPP

#include <memory>
#include <string>

#include "configuracao/ConfiguracaoControle.hpp"
#include "controle/PoliticaControle.hpp"

/**
 * @resumo Instancia a política pelo nome.
 * @parametro nome "ligadesliga" ou "proporcional".
 * @parametro configuracao Parâmetros das malhas.
 * @retorno Política pronta para uso.
 * @excecao ErroControlador (Invalida) se o nome for desconhecido.
 */
std::unique_ptr<PoliticaControle> criarPolitica(const std::string& nome, const ConfiguracaoControle& configuracao);

#endif
