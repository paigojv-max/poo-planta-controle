#include "ajuda_teste.hpp"
#include "configuracao/ArgumentosCli.hpp"

int main() {
    return executar("ArgumentosCli, padroes, opcoes e recusas", [] {
        const ArgumentosCli padrao = analisarArgumentos({});
        verificar(padrao.dados == "dados" && !padrao.umaVez && padrao.politica == "proporcional" &&
                      padrao.intervalo == 1.0 && !padrao.ajuda,
                  "valores padrao");
        const ArgumentosCli todos = analisarArgumentos(
            {"--dados", "/tmp/x", "--uma-vez", "--politica", "ligadesliga", "--intervalo", "0.5", "--ajuda"});
        verificar(todos.dados == "/tmp/x" && todos.umaVez && todos.politica == "ligadesliga" &&
                      todos.intervalo == 0.5 && todos.ajuda,
                  "todas as opcoes");
        // Fronteiras do intervalo: 3600 aceito; 0 e acima recusados.
        verificar(analisarArgumentos({"--intervalo", "3600"}).intervalo == 3600.0, "intervalo maximo");
        for (const char* ruim : {"0", "-1", "3600.1", "abc", "1x", "", "nan", "inf"}) {
            esperarErro([&] { analisarArgumentos({"--intervalo", ruim}); }, CategoriaErro::Invalida,
                        std::string("intervalo invalido: ") + ruim);
        }
        esperarErro([] { analisarArgumentos({"--dados"}); }, CategoriaErro::Invalida, "valor ausente");
        esperarErro([] { analisarArgumentos({"--politica"}); }, CategoriaErro::Invalida, "politica sem valor");
        esperarErro([] { analisarArgumentos({"--rapido"}); }, CategoriaErro::Invalida, "opcao desconhecida");
        verificar(textoAjuda().find("--uma-vez") != std::string::npos, "ajuda menciona --uma-vez");
    });
}
