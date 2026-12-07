/*
 * Implementa a escrita atômica por temporário e renomeação.
 */
#include "comunicacao/EscritaAtomica.hpp"

#include <fstream>
#include <system_error>

#include <unistd.h>

#include "erros/ErroControlador.hpp"

void escreverAtomicamente(const std::filesystem::path& destino, const std::string& conteudo) {
    // O pid no nome evita colisão com outra instância gravando o mesmo destino.
    std::filesystem::path temporario = destino;
    temporario += ".tmp-" + std::to_string(::getpid());
    {
        std::ofstream arquivo(temporario, std::ios::binary | std::ios::trunc);
        arquivo << conteudo;
        arquivo.close();
        if (!arquivo) {
            std::error_code ignorado;
            std::filesystem::remove(temporario, ignorado);
            throw ErroControlador("falha ao gravar temporario de " + destino.string(), CategoriaErro::Escrita);
        }
    }
    std::error_code erro;
    std::filesystem::rename(temporario, destino, erro);
    if (erro) {
        std::error_code ignorado;
        std::filesystem::remove(temporario, ignorado);
        throw ErroControlador("falha ao substituir " + destino.string() + ": " + erro.message(),
                              CategoriaErro::Escrita);
    }
}
