/*
 * Representa o estado que o controlador precisa preservar entre execuções:
 * sessão e ciclo da última aquisição processada e o último comando emitido
 * (com seu id, ciclo de emissão e estado de confirmação).
 * Esta classe apenas armazena esses valores, não sendo responsável por
 * gravá-los em arquivo nem por decidir quando são atualizados.
 */
#ifndef ESTADO_CONTROLADOR_HPP
#define ESTADO_CONTROLADOR_HPP

#include <cstdint>
#include <optional>
#include <string>

#include "modelos/ComandoAtuacao.hpp"

class EstadoControlador {
public:
    /** @resumo Estado inicial: sem sessão, ciclo 0 e nenhum comando. */
    EstadoControlador() = default;

    /**
     * @resumo Reconstrói um estado persistido.
     * @parametro sessao Sessão da última aquisição processada.
     * @parametro ultimoCiclo Último ciclo processado (>= 0).
     * @parametro comando Último comando emitido, se houver (da mesma sessão).
     * @excecao ErroControlador (Estado) se o ciclo for negativo ou o comando for de outra sessão.
     */
    EstadoControlador(std::string sessao, std::int64_t ultimoCiclo, std::optional<ComandoAtuacao> comando);

    const std::string& sessao() const noexcept;
    std::int64_t ultimoCiclo() const noexcept;
    const std::optional<ComandoAtuacao>& comando() const noexcept;

    /**
     * @resumo Abandona ciclo e comando da sessão anterior e adota a nova sessão.
     * @parametro sessao Nova sessão da planta.
     */
    void reiniciarSessao(const std::string& sessao);

    /** @parametro ciclo Ciclo recém-processado. */
    void registrarCiclo(std::int64_t ciclo) noexcept;

    /** @parametro comando Comando a guardar como o último emitido (substitui o anterior). */
    void definirComando(const ComandoAtuacao& comando);

private:
    std::string sessao_;
    std::int64_t ultimoCiclo_ = 0;
    std::optional<ComandoAtuacao> comando_;
};

#endif
