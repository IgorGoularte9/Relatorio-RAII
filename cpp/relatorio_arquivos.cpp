#include <cstddef>
#include <cstdint>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <filesystem>

struct Estatisticas {
    std::uint64_t linhas = 0;
    std::uint64_t palavras = 0;
    std::uint64_t caracteres = 0;
};

struct Resultado {
    bool sucesso;
    Estatisticas dados;
    std::string motivo;
};

bool ehContinuacao(unsigned char byte) {
    return byte >= 0x80 && byte <= 0xBF;
}

std::uint64_t contarPontosUtf8(const std::string& texto, std::uint64_t linha) {
    std::uint64_t quantidade = 0;
    for (std::size_t i = 0; i < texto.size();) {
        const auto primeiro = static_cast<unsigned char>(texto[i]);
        std::size_t largura = 0;

        if (primeiro <= 0x7F) {
            largura = 1;
        } else if (primeiro >= 0xC2 && primeiro <= 0xDF) {
            largura = 2;
        } else if (primeiro >= 0xE0 && primeiro <= 0xEF) {
            largura = 3;
        } else if (primeiro >= 0xF0 && primeiro <= 0xF4) {
            largura = 4;
        } else {
            throw std::runtime_error("UTF-8 invalido na linha " + std::to_string(linha));
        }

        if (i + largura > texto.size()) {
            throw std::runtime_error("UTF-8 incompleto na linha " + std::to_string(linha));
        }

        for (std::size_t deslocamento = 1; deslocamento < largura; ++deslocamento) {
            if (!ehContinuacao(static_cast<unsigned char>(texto[i + deslocamento]))) {
                throw std::runtime_error("UTF-8 invalido na linha " + std::to_string(linha));
            }
        }

        if (largura == 3) {
            const auto segundo = static_cast<unsigned char>(texto[i + 1]);
            if ((primeiro == 0xE0 && segundo < 0xA0) ||
                (primeiro == 0xED && segundo > 0x9F)) {
                throw std::runtime_error("UTF-8 invalido na linha " + std::to_string(linha));
            }
        } else if (largura == 4) {
            const auto segundo = static_cast<unsigned char>(texto[i + 1]);
            if ((primeiro == 0xF0 && segundo < 0x90) ||
                (primeiro == 0xF4 && segundo > 0x8F)) {
                throw std::runtime_error("UTF-8 invalido na linha " + std::to_string(linha));
            }
        }

        ++quantidade;
        i += largura;
    }
    return quantidade;
}

bool ehSeparadorAscii(unsigned char byte) {
    return byte == 0x20 || (byte >= 0x09 && byte <= 0x0D);
}

std::uint64_t contarPalavras(const std::string& texto) {
    std::uint64_t palavras = 0;
    bool dentroDePalavra = false;
    for (unsigned char byte : texto) {
        if (ehSeparadorAscii(byte)) {
            dentroDePalavra = false;
        } else if (!dentroDePalavra) {
            ++palavras;
            dentroDePalavra = true;
        }
    }
    return palavras;
}

Resultado analisarArquivo(const std::string& caminho) {
    // O ifstream adquire o arquivo ao ser inicializado e o fecha ao sair deste escopo.
    std::ifstream arquivo(caminho, std::ios::binary);
    if (!arquivo.is_open()) {
        return {false, {}, "nao foi possivel abrir o arquivo"};
    }
    arquivo.exceptions(std::ios::badbit);

    Estatisticas parciais;
    std::string linha;
    std::uint64_t numeroDaLinha = 0;

    while (std::getline(arquivo, linha)) {
        ++numeroDaLinha;
        if (!linha.empty() && linha.back() == '\r') {
            linha.pop_back(); // Normaliza CRLF para as mesmas contagens de LF.
        }

        if (linha.find("#ERRO#") != std::string::npos) {
            // O retorno encerra o escopo e o destrutor de ifstream fecha o arquivo.
            return {false, {}, "marcador #ERRO# encontrado na linha " + std::to_string(numeroDaLinha)};
        }

        parciais.linhas += 1;
        parciais.palavras += contarPalavras(linha);
        parciais.caracteres += contarPontosUtf8(linha, numeroDaLinha);
    }

    if (!arquivo.eof()) {
        return {false, {}, "falha de leitura antes do fim do arquivo"};
    }
    return {true, parciais, {}};
}

void imprimirSucesso(const std::string& caminho, const Estatisticas& dados) {
    const std::string nome = std::filesystem::path(caminho).filename().string();
    std::cout << "Arquivo: " << nome
              << " | linhas=" << dados.linhas
              << " | palavras=" << dados.palavras
              << " | caracteres=" << dados.caracteres << '\n';
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Uso: relatorio_arquivos <arquivo1> [arquivo2 ...]\n";
        return 1;
    }

    Estatisticas totais;
    for (int indice = 1; indice < argc; ++indice) {
        const std::string caminho = argv[indice];
        try {
            const Resultado resultado = analisarArquivo(caminho);
            if (!resultado.sucesso) {
                std::cerr << "ERRO em " << caminho << ": " << resultado.motivo << '\n';
                continue;
            }
            imprimirSucesso(caminho, resultado.dados);
            totais.linhas += resultado.dados.linhas;
            totais.palavras += resultado.dados.palavras;
            totais.caracteres += resultado.dados.caracteres;
        } catch (const std::exception& erro) {
            // A excecao sai de analisarArquivo depois da destruicao de seus objetos locais.
            std::cerr << "ERRO em " << caminho << ": " << erro.what() << '\n';
        }
    }

    std::cout << "Totais dos arquivos processados com sucesso"
              << " | linhas=" << totais.linhas
              << " | palavras=" << totais.palavras
              << " | caracteres=" << totais.caracteres << '\n';
    return 0;
}
