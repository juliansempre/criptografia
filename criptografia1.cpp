#include <cctype>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>
#include <windows.h>

class CriptografiaUm {
private:
    std::string chave;
    std::string pastaBase = "mensagens_cripto";

    static std::string trim(const std::string& s) {
        size_t ini = 0;
        while (ini < s.size() && std::isspace(static_cast<unsigned char>(s[ini]))) {
            ++ini;
        }
        size_t fim = s.size();
        while (fim > ini && std::isspace(static_cast<unsigned char>(s[fim - 1]))) {
            --fim;
        }
        return s.substr(ini, fim - ini);
    }

    static std::string toLower(const std::string& s) {
        std::string r = s;
        for (char& c : r) {
            c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        }
        return r;
    }

    static bool endsWithTxt(const std::string& nome) {
        std::string baixo = toLower(nome);
        return baixo.size() >= 4 && baixo.substr(baixo.size() - 4) == ".txt";
    }

    static std::string normalizarNomeTxt(const std::string& nome) {
        std::string limpo = trim(nome);
        if (limpo.empty()) {
            return "";
        }
        if (!endsWithTxt(limpo)) {
            limpo += ".txt";
        }
        return limpo;
    }

    std::string caminhoCompleto(const std::string& arquivo) const {
        return pastaBase + "\\" + arquivo;
    }

    void garantirPasta() const {
        CreateDirectoryA(pastaBase.c_str(), NULL);
    }

    static bool arquivoExiste(const std::string& caminho) {
        DWORD attr = GetFileAttributesA(caminho.c_str());
        if (attr == INVALID_FILE_ATTRIBUTES) {
            return false;
        }
        return (attr & FILE_ATTRIBUTE_DIRECTORY) == 0;
    }

    std::vector<std::string> listarArquivosTxt() const {
        garantirPasta();
        std::vector<std::string> arquivos;

        std::string padrao = pastaBase + "\\*.txt";
        WIN32_FIND_DATAA findData;
        HANDLE hFind = FindFirstFileA(padrao.c_str(), &findData);

        if (hFind != INVALID_HANDLE_VALUE) {
            do {
                if (!(findData.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)) {
                    arquivos.push_back(findData.cFileName);
                }
            } while (FindNextFileA(hFind, &findData));
            FindClose(hFind);
        }
        return arquivos;
    }

    std::string xorBytes(const std::string& dados, const std::string& chaveUsada) const {
        if (chaveUsada.empty()) {
            return dados;
        }
        std::string saida = dados;
        for (size_t i = 0; i < dados.size(); ++i) {
            saida[i] = static_cast<char>(static_cast<unsigned char>(dados[i]) ^
                                         static_cast<unsigned char>(chaveUsada[i % chaveUsada.size()]));
        }
        return saida;
    }

    static std::string toHex(const std::string& bytes) {
        std::ostringstream oss;
        oss << std::hex << std::setfill('0');
        for (unsigned char c : bytes) {
            oss << std::setw(2) << static_cast<int>(c);
        }
        return oss.str();
    }

    static bool fromHex(const std::string& hex, std::string& bytesOut) {
        std::string limpo;
        for (char c : hex) {
            if (!std::isspace(static_cast<unsigned char>(c))) {
                if (!std::isxdigit(static_cast<unsigned char>(c))) {
                    return false;
                }
                limpo.push_back(c);
            }
        }
        if (limpo.size() % 2 != 0) {
            return false;
        }

        bytesOut.clear();
        bytesOut.reserve(limpo.size() / 2);
        for (size_t i = 0; i < limpo.size(); i += 2) {
            unsigned int valor = 0;
            std::istringstream iss(limpo.substr(i, 2));
            iss >> std::hex >> valor;
            bytesOut.push_back(static_cast<char>(valor));
        }
        return true;
    }

    static bool lerArquivo(const std::string& caminho, std::string& conteudo) {
        std::ifstream arq(caminho.c_str(), std::ios::binary);
        if (!arq.is_open()) {
            return false;
        }
        std::ostringstream buffer;
        buffer << arq.rdbuf();
        conteudo = buffer.str();
        return true;
    }

    static bool escreverArquivo(const std::string& caminho, const std::string& conteudo) {
        std::ofstream arq(caminho.c_str(), std::ios::binary | std::ios::trunc);
        if (!arq.is_open()) {
            return false;
        }
        arq.write(conteudo.data(), static_cast<std::streamsize>(conteudo.size()));
        return arq.good();
    }

    void opcaoCriptografar() {
        garantirPasta();

        std::string mensagem;
        std::string nomeArquivo;

        std::cout << "Digite a mensagem: ";
        std::getline(std::cin, mensagem);

        std::cout << "Digite a senha: ";
        std::getline(std::cin, chave);
        if (chave.empty()) {
            std::cerr << "Erro: a senha nao pode estar vazia.\n";
            return;
        }

        std::cout << "Nome do arquivo .txt para salvar: ";
        std::getline(std::cin, nomeArquivo);
        std::string arquivoFinal = normalizarNomeTxt(nomeArquivo);
        if (arquivoFinal.empty()) {
            std::cerr << "Erro: nome de arquivo invalido.\n";
            return;
        }

        std::cout << "Criptografando a mensagem...\n";
        std::string cifrado = xorBytes(mensagem, chave);
        std::string hexSaida = toHex(cifrado);

        std::string destino = caminhoCompleto(arquivoFinal);
        if (!escreverArquivo(destino, hexSaida)) {
            std::cerr << "Erro ao salvar o arquivo criptografado.\n";
            return;
        }

        std::cout << "Salvo em: " << destino << "\n";
    }

    void opcaoDescriptografar() {
        std::vector<std::string> arquivos = listarArquivosTxt();

        std::cout << "\nArquivos .txt existentes na pasta (" << pastaBase << "):\n";
        if (arquivos.empty()) {
            std::cout << "  (Nenhum arquivo .txt encontrado)\n";
            return;
        }
        for (size_t i = 0; i < arquivos.size(); ++i) {
            std::cout << "  - " << arquivos[i] << "\n";
        }

        std::string caminhoEscolhido;

        while (true) {
            std::cout << "\nDigite o nome do arquivo: ";
            std::string entrada;
            std::getline(std::cin, entrada);

            if (entrada == "sair") {
                std::cout << "Operacao cancelada.\n";
                return;
            }

            std::string normalizado = normalizarNomeTxt(entrada);
            std::string candidato = caminhoCompleto(normalizado);

            if (!normalizado.empty() && arquivoExiste(candidato)) {
                caminhoEscolhido = candidato;
                break;
            }

            std::cout << "Erro: arquivo nao encontrado ou nome incorreto. Tente novamente (ou digite 'sair').\n";
        }

        std::cout << "Digite a senha: ";
        std::getline(std::cin, chave);
        if (chave.empty()) {
            std::cerr << "Erro: a senha nao pode estar vazia.\n";
            return;
        }

        std::string conteudoHex;
        if (!lerArquivo(caminhoEscolhido, conteudoHex)) {
            std::cerr << "Erro ao ler o arquivo selecionado.\n";
            return;
        }

        std::string bytesCifrados;
        if (!fromHex(conteudoHex, bytesCifrados)) {
            std::cerr << "Erro: o arquivo nao contem dados criptografados em HEX validos.\n";
            return;
        }

        std::cout << "Descriptografando arquivos\n";
        std::string mensagemOriginal = xorBytes(bytesCifrados, chave);

        std::string destinoDecrip = caminhoEscolhido;
        size_t posPonto = destinoDecrip.rfind('.');
        if (posPonto != std::string::npos) {
            destinoDecrip = destinoDecrip.substr(0, posPonto);
        }
        destinoDecrip += "_descriptografado.txt";

        if (!escreverArquivo(destinoDecrip, mensagemOriginal)) {
            std::cerr << "Erro ao salvar o arquivo descriptografado.\n";
            return;
        }

        std::cout << "Novo arquivo salvo em: " << destinoDecrip << "\n";
    }

public:
    void crip() {
        int opcao = 0;

        std::cout << "1 - Criptografar mensagem\n";
        std::cout << "2 - Descriptografar mensagem\n";
        std::cout << "Escolha: ";

        if (!(std::cin >> opcao)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            std::cerr << "Erro: opcao invalida. Tente novamente.\n";
            return;
        }
        std::cin.ignore(10000, '\n');

        if (opcao == 1) {
            opcaoCriptografar();
        } else if (opcao == 2) {
            opcaoDescriptografar();
        } else {
            std::cerr << "Erro: opcao invalida.\n";
        }
    }
};