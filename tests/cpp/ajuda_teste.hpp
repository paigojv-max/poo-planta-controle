// Utilitários compartilhados pelos testes autorais C++ (não fazem parte do controlador).
#ifndef AJUDA_TESTE_HPP
#define AJUDA_TESTE_HPP

#include <exception>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <string>

#include "erros/ErroControlador.hpp"

inline void verificar(bool condicao, const std::string& mensagem) {
    if (!condicao) {
        throw std::runtime_error(mensagem);
    }
}

// Exige que `acao` lance ErroControlador da categoria indicada.
inline void esperarErro(const std::function<void()>& acao, CategoriaErro categoria,
                        const std::string& mensagem) {
    try {
        acao();
    } catch (const ErroControlador& erro) {
        verificar(erro.categoria() == categoria, mensagem + " (categoria incorreta: " + erro.what() + ")");
        return;
    }
    throw std::runtime_error(mensagem + " (nenhuma excecao)");
}

// Executa o corpo; imprime a linha OK ou a falha e devolve o código de saída.
inline int executar(const std::string& descricao, const std::function<void()>& corpo) {
    try {
        corpo();
        std::cout << "OK: " << descricao << '\n';
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FALHOU: " << erro.what() << '\n';
        return 1;
    }
}

#endif
