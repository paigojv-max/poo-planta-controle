#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

#include "erros/ErroControlador.hpp"

void verificar(bool condicao, const char* mensagem) {
    if (!condicao) {
        throw std::runtime_error(mensagem);
    }
}

int main() {
    try {
        // Caso comum: mensagem preservada nas duas consultas.
        ErroControlador erro{"planta.json ausente"};
        verificar(erro.mensagem() == "planta.json ausente", "mensagem() perdeu o texto");
        verificar(std::string(erro.what()) == "planta.json ausente", "what() perdeu o texto");

        // Fronteira: mensagem vazia nao e substituida.
        ErroControlador vazio{""};
        verificar(vazio.mensagem().empty(), "mensagem vazia deve ser preservada");
        verificar(std::string(vazio.what()).empty(), "what() vazio deve ser preservado");

        // Polimorfismo: captura como std::exception mantendo o texto.
        bool capturou = false;
        std::string texto;
        try {
            throw ErroControlador{"JSON invalido"};
        } catch (const std::exception& e) {
            capturou = true;
            texto = e.what();
        }
        verificar(capturou, "erro deve ser capturado como std::exception");
        verificar(texto == "JSON invalido", "texto perdido na captura polimorfica");

        // Copia mantem a mensagem e nao altera o original.
        ErroControlador copia{erro};
        verificar(copia.mensagem() == "planta.json ausente", "copia perdeu a mensagem");
        verificar(erro.mensagem() == "planta.json ausente", "original foi alterado pela copia");

        // Categoria: padrao Invalida e categoria explicita preservada.
        verificar(erro.categoria() == CategoriaErro::Invalida, "categoria padrao deve ser Invalida");
        ErroControlador ausente{"planta.json ausente", CategoriaErro::Ausente};
        verificar(ausente.categoria() == CategoriaErro::Ausente, "categoria Ausente perdida");
        verificar(copia.categoria() == CategoriaErro::Invalida, "copia perdeu a categoria");

        std::cout << "OK: ErroControlador, mensagem e captura como std::exception\n";
        return 0;
    } catch (const std::exception& erro) {
        std::cerr << "FALHOU: " << erro.what() << '\n';
        return 1;
    }
}
