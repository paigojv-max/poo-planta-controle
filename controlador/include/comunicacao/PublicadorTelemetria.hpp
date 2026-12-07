/*
 * Responsável por publicar os dados de telemetria destinados ao supervisório,
 * convertendo as informações representadas por Telemetria para JSON
 * (ConversorJson) e realizando a escrita por meio de escreverAtomicamente.
 * Não é responsável por coletar, validar ou modificar as informações recebidas.
 */
#ifndef PUBLICADOR_TELEMETRIA_HPP
#define PUBLICADOR_TELEMETRIA_HPP

#include <filesystem>

#include "modelos/Telemetria.hpp"

class PublicadorTelemetria {
public:
    /** @parametro caminho Caminho de telemetria.json. */
    explicit PublicadorTelemetria(std::filesystem::path caminho);

    /**
     * @resumo Publica a telemetria.
     * @parametro telemetria Telemetria a publicar.
     * @excecao ErroControlador (Escrita) se a escrita falhar; o arquivo anterior é preservado.
     */
    void publicar(const Telemetria& telemetria) const;

private:
    std::filesystem::path caminho_;
};

#endif
