#include <filesystem>
#include <fstream>

#include "ajuda_teste.hpp"
#include "aquisicao/LeitorPlanta.hpp"

namespace fs = std::filesystem;

namespace {
void escrever(const fs::path& caminho, const std::string& conteudo) {
    std::ofstream(caminho) << conteudo;
}
}  // namespace

int main() {
    const fs::path pasta = fs::temp_directory_path() / "poo_teste_leitor_planta";
    fs::remove_all(pasta);
    fs::create_directories(pasta);
    const int codigo = executar("LeitorPlanta, leitura, arquivo ausente e JSON invalido", [&] {
        const fs::path arquivo = pasta / "planta.json";

        // Comum: documento valido e devolvido sem interpretar os campos.
        escrever(arquivo, R"({"ciclo": 7, "sessao": "x"})");
        const auto json = LeitorPlanta(arquivo).ler();
        verificar(json.at("ciclo") == 7 && json.at("sessao") == "x", "conteudo lido incorretamente");

        // Fronteira: null e [] sao JSON validos (a recusa cabe ao validador).
        escrever(arquivo, "null");
        verificar(LeitorPlanta(arquivo).ler().is_null(), "null deve ser entregue como null");
        escrever(arquivo, "[]");
        verificar(LeitorPlanta(arquivo).ler().is_array(), "[] deve ser entregue como lista");

        // Falhas: ausente, vazio, truncado e lixo apos o documento.
        esperarErro([&] { LeitorPlanta(pasta / "nao_existe.json").ler(); }, CategoriaErro::Ausente, "arquivo ausente");
        for (const char* ruim : {"", "{", "{\"a\": }", "{} lixo"}) {
            escrever(arquivo, ruim);
            esperarErro([&] { LeitorPlanta(arquivo).ler(); }, CategoriaErro::Invalida,
                        std::string("JSON invalido: '") + ruim + "'");
        }
        // Recuperacao: o mesmo leitor volta a funcionar apos o arquivo ser corrigido.
        escrever(arquivo, "{}");
        verificar(LeitorPlanta(arquivo).ler().is_object(), "leitor deve se recuperar de arquivo corrigido");
    });
    fs::remove_all(pasta);
    return codigo;
}
