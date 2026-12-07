#include "ajuda_teste.hpp"
#include "comunicacao/EscritaAtomica.hpp"
#include "pasta_teste.hpp"

int main() {
    return executar("EscritaAtomica, publicacao completa, substituicao e falha", [] {
        PastaTeste pasta("poo_escrita_atomica");
        const auto destino = pasta / "saida.json";

        // Comum: cria o arquivo com o conteudo exato e sem temporarios.
        escreverAtomicamente(destino, "{\"a\": 1}\n");
        verificar(lerTexto(destino) == "{\"a\": 1}\n", "conteudo publicado incorreto");
        verificar(contarArquivos(pasta.caminho()) == 1, "nao deve sobrar temporario");
        // Substituicao: documento novo inteiro, inclusive menor que o anterior.
        escreverAtomicamente(destino, "{}");
        verificar(lerTexto(destino) == "{}", "substituicao deve trocar o documento inteiro");
        // Fronteira: conteudo vazio.
        escreverAtomicamente(destino, "");
        verificar(lerTexto(destino).empty(), "conteudo vazio publicado");

        // Falha 1: diretorio inexistente -> erro de escrita, nada criado.
        esperarErro([&] { escreverAtomicamente(pasta / "nao_existe/x.json", "{}"); }, CategoriaErro::Escrita,
                    "diretorio inexistente");
        // Falha 2: destino e um diretorio nao vazio -> rename falha, temporario removido, destino preservado.
        const auto ocupado = pasta / "ocupado";
        std::filesystem::create_directories(ocupado / "dentro");
        esperarErro([&] { escreverAtomicamente(ocupado, "{}"); }, CategoriaErro::Escrita, "destino e diretorio");
        verificar(std::filesystem::is_directory(ocupado / "dentro"), "destino anterior deve ser preservado");
        verificar(contarArquivos(pasta.caminho()) == 2, "temporario deve ser removido apos falha");
    });
}
