/*
 * Define a interface para obter o instante atual em UTC.
 * Permite substituir a hora real por valores controlados nos testes, sem
 * depender do relógio do sistema.
 * Não implementa a obtenção da hora nem calcula a idade das aquisições.
 */
#ifndef RELOGIO_HPP
#define RELOGIO_HPP

#include <cstdint>

class Relogio {
public:
    virtual ~Relogio();

    /**
     * @resumo Informa o instante atual.
     * @retorno Segundos desde 1970-01-01T00:00:00Z (UTC).
     */
    virtual std::int64_t agoraEpoch() const = 0;
};

#endif
