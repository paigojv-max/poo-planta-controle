// Diretório temporário removido ao fim do teste e utilitários de arquivo.
#ifndef PASTA_TESTE_HPP
#define PASTA_TESTE_HPP

#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>

#include <unistd.h>

class PastaTeste {
public:
    explicit PastaTeste(const std::string& nome)
        : caminho_(std::filesystem::temp_directory_path() / (nome + "_" + std::to_string(::getpid()))) {
        std::filesystem::remove_all(caminho_);
        std::filesystem::create_directories(caminho_);
    }
    ~PastaTeste() {
        std::error_code ignorado;
        std::filesystem::remove_all(caminho_, ignorado);
    }
    PastaTeste(const PastaTeste&) = delete;
    PastaTeste& operator=(const PastaTeste&) = delete;
    const std::filesystem::path& caminho() const { return caminho_; }
    std::filesystem::path operator/(const std::string& nome) const { return caminho_ / nome; }

private:
    std::filesystem::path caminho_;
};

inline void escreverTexto(const std::filesystem::path& caminho, const std::string& conteudo) {
    std::ofstream(caminho) << conteudo;
}

inline std::string lerTexto(const std::filesystem::path& caminho) {
    std::ifstream arquivo(caminho);
    std::stringstream buffer;
    buffer << arquivo.rdbuf();
    return buffer.str();
}

// Quantidade de entradas no diretório (detecta temporários esquecidos).
inline int contarArquivos(const std::filesystem::path& pasta) {
    int total = 0;
    for ([[maybe_unused]] const auto& entrada : std::filesystem::directory_iterator(pasta)) {
        ++total;
    }
    return total;
}

#endif
