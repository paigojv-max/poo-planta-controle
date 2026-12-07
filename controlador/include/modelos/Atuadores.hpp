/*
 * Representa os níveis de atuação da bomba e do aquecedor da planta, em
 * percentual. Protege a invariante de que ambos são finitos e estão em
 * [0,100]; não decide potências nem envia comandos à planta.
 */
#ifndef ATUADORES_HPP
#define ATUADORES_HPP

class Atuadores {
public:
    /**
     * @resumo Cria os níveis de atuação.
     * @parametro bomba Percentual da bomba em [0,100].
     * @parametro aquecedor Percentual do aquecedor em [0,100].
     * @excecao ErroControlador (Invalida) se algum valor for NaN, infinito ou fora de [0,100].
     */
    Atuadores(double bomba, double aquecedor);

    /** @retorno Atuadores com ambos em zero (estado seguro). */
    static Atuadores zerados();

    double bomba() const noexcept;
    double aquecedor() const noexcept;

    bool operator==(const Atuadores& outro) const noexcept;
    bool operator!=(const Atuadores& outro) const noexcept;

private:
    double bomba_;
    double aquecedor_;
};

#endif
