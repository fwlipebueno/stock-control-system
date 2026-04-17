#include <algorithm>
#include <clocale>
#include <cctype>
#include <cstddef>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <memory>
#include <sstream>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

namespace {

constexpr const char* EMPRESA_NOME = "TechStock Solutions";
constexpr const char* ARQUIVO_ESTOQUE = "estoque.txt";

std::string trim(const std::string& texto) {
    const auto inicio = texto.find_first_not_of(" \t\r\n");
    if (inicio == std::string::npos) {
        return "";
    }

    const auto fim = texto.find_last_not_of(" \t\r\n");
    return texto.substr(inicio, fim - inicio + 1);
}

std::ostream& exibirMoeda(std::ostream& saida, double valor) {
    return saida << "R$" << std::fixed << std::setprecision(2) << valor;
}

enum class ResultadoOperacao {
    Sucesso,
    Duplicado,
    NaoEncontrado,
    ValorInvalido,
    FalhaAoSalvar
};

template <typename T, typename Regra>
T lerNumero(
    const std::string& mensagem,
    const std::string& mensagemFormatoInvalido,
    Regra regra,
    const std::string& mensagemRegraInvalida
) {
    T valor{};

    while (true) {
        std::cout << mensagem;

        if (std::cin >> valor) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

            if (regra(valor)) {
                return valor;
            }

            std::cout << mensagemRegraInvalida << '\n';
            continue;
        }

        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << mensagemFormatoInvalido << '\n';
    }
}

int lerOpcaoMenu() {
    return lerNumero<int>(
        "Escolha uma opção: ",
        "Entrada inválida. Digite um número inteiro.",
        [](int valor) { return valor >= 1 && valor <= 5; },
        "Opção inválida. Escolha um número entre 1 e 5."
    );
}

int lerQuantidade(const std::string& mensagem) {
    return lerNumero<int>(
        mensagem,
        "Entrada inválida. Digite um número inteiro.",
        [](int valor) { return valor >= 0; },
        "A quantidade deve ser maior ou igual a zero."
    );
}

double lerPreco(const std::string& mensagem) {
    return lerNumero<double>(
        mensagem,
        "Entrada inválida. Digite um número válido.",
        [](double valor) { return valor >= 0.0; },
        "O preço deve ser maior ou igual a zero."
    );
}

std::string lerTexto(const std::string& mensagem) {
    while (true) {
        std::cout << mensagem;

        std::string valor;
        std::getline(std::cin, valor);
        valor = trim(valor);

        if (!valor.empty() && valor.find('|') == std::string::npos) {
            return valor;
        }

        std::cout << "Entrada inválida. Não deixe o campo vazio nem use o caractere |.\n";
    }
}

char lerRespostaSimNao(const std::string& mensagem) {
    while (true) {
        const std::string resposta = lerTexto(mensagem);

        if (resposta.size() == 1) {
            const char valor = static_cast<char>(std::tolower(static_cast<unsigned char>(resposta.front())));
            if (valor == 's' || valor == 'n') {
                return valor;
            }
        }

        std::cout << "Entrada inválida. Digite apenas s ou n.\n";
    }
}

void configurarConsole() {
#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
#endif
    std::setlocale(LC_ALL, "");
}

class Produto {
public:
    Produto(std::string nome, int quantidade, double precoUnitario)
        : nome_(std::move(nome)), quantidade_(quantidade), precoUnitario_(precoUnitario) {}

    virtual ~Produto() = default;

    const std::string& getNome() const noexcept {
        return nome_;
    }

    int getQuantidade() const noexcept {
        return quantidade_;
    }

    double getPrecoUnitario() const noexcept {
        return precoUnitario_;
    }

    double getValorTotal() const noexcept {
        return static_cast<double>(quantidade_) * precoUnitario_;
    }

    bool atualizarQuantidade(int novaQuantidade) noexcept {
        if (novaQuantidade < 0) {
            return false;
        }

        quantidade_ = novaQuantidade;
        return true;
    }

    virtual void exibirInfo() const {
        std::cout << "Produto: " << nome_
                  << " | Quantidade: " << quantidade_
                  << " | Preço unitário: ";
        exibirMoeda(std::cout, precoUnitario_);
        std::cout << " | Valor em estoque: ";
        exibirMoeda(std::cout, getValorTotal());
        exibirDetalhesAdicionais(std::cout);
        std::cout << '\n';
    }

    virtual std::string serializar() const {
        std::ostringstream saida;
        saida << tipoSerializacao() << '|'
              << nome_ << '|'
              << quantidade_ << '|'
              << std::fixed << std::setprecision(2) << precoUnitario_;

        serializarCamposAdicionais(saida);
        return saida.str();
    }

protected:
    virtual const char* tipoSerializacao() const noexcept {
        return "COMUM";
    }

    virtual void exibirDetalhesAdicionais(std::ostream&) const {}

    virtual void serializarCamposAdicionais(std::ostringstream&) const {}

private:
    std::string nome_;
    int quantidade_;
    double precoUnitario_;
};

class ProdutoPerecivel final : public Produto {
public:
    ProdutoPerecivel(std::string nome, int quantidade, double precoUnitario, std::string dataValidade)
        : Produto(std::move(nome), quantidade, precoUnitario), dataValidade_(std::move(dataValidade)) {}

protected:
    const char* tipoSerializacao() const noexcept override {
        return "PERECÍVEL";
    }

    void exibirDetalhesAdicionais(std::ostream& saida) const override {
        saida << " | Validade: " << dataValidade_;
    }

    void serializarCamposAdicionais(std::ostringstream& saida) const override {
        saida << '|' << dataValidade_;
    }

private:
    std::string dataValidade_;
};

class Estoque {
public:
    Estoque() {
        carregar();
    }

    ResultadoOperacao adicionar(std::unique_ptr<Produto> produto) {
        if (!produto || produto->getQuantidade() < 0 || produto->getPrecoUnitario() < 0.0) {
            return ResultadoOperacao::ValorInvalido;
        }

        if (buscarPorNome(produto->getNome()) != produtos_.end()) {
            return ResultadoOperacao::Duplicado;
        }

        produtos_.push_back(std::move(produto));

        if (salvar()) {
            return ResultadoOperacao::Sucesso;
        }

        produtos_.pop_back();
        return ResultadoOperacao::FalhaAoSalvar;
    }

    ResultadoOperacao remover(const std::string& nomeProduto) {
        const auto it = buscarPorNome(nomeProduto);
        if (it == produtos_.end()) {
            return ResultadoOperacao::NaoEncontrado;
        }

        const auto posicao = std::distance(produtos_.begin(), it);
        auto backup = std::move(*it);
        produtos_.erase(it);

        if (salvar()) {
            return ResultadoOperacao::Sucesso;
        }

        produtos_.insert(produtos_.begin() + posicao, std::move(backup));
        return ResultadoOperacao::FalhaAoSalvar;
    }

    ResultadoOperacao atualizarQuantidade(const std::string& nomeProduto, int novaQuantidade) {
        if (novaQuantidade < 0) {
            return ResultadoOperacao::ValorInvalido;
        }

        const auto it = buscarPorNome(nomeProduto);
        if (it == produtos_.end()) {
            return ResultadoOperacao::NaoEncontrado;
        }

        const int quantidadeAnterior = (*it)->getQuantidade();
        (*it)->atualizarQuantidade(novaQuantidade);

        if (salvar()) {
            return ResultadoOperacao::Sucesso;
        }

        (*it)->atualizarQuantidade(quantidadeAnterior);
        return ResultadoOperacao::FalhaAoSalvar;
    }

    void listarProdutos() const {
        std::cout << "\n--- Estoque ---\n";

        if (produtos_.empty()) {
            std::cout << "Nenhum produto cadastrado.\n";
            return;
        }

        double valorTotalEstoque = 0.0;

        for (const auto& produto : produtos_) {
            produto->exibirInfo();
            valorTotalEstoque += produto->getValorTotal();
        }

        std::cout << "Valor total do estoque: ";
        exibirMoeda(std::cout, valorTotalEstoque);
        std::cout << '\n';
    }

private:
    using Iterador = std::vector<std::unique_ptr<Produto>>::iterator;
    using ConstIterador = std::vector<std::unique_ptr<Produto>>::const_iterator;

    Iterador buscarPorNome(const std::string& nomeProduto) {
        return std::find_if(produtos_.begin(), produtos_.end(), [&](const std::unique_ptr<Produto>& produto) {
            return produto->getNome() == nomeProduto;
        });
    }

    ConstIterador buscarPorNome(const std::string& nomeProduto) const {
        return std::find_if(produtos_.begin(), produtos_.end(), [&](const std::unique_ptr<Produto>& produto) {
            return produto->getNome() == nomeProduto;
        });
    }

    static std::unique_ptr<Produto> desserializar(const std::string& linha) {
        std::stringstream entrada(linha);
        std::string tipo;
        std::string nome;
        std::string quantidadeTexto;
        std::string precoUnitarioTexto;
        std::string validade;

        if (!std::getline(entrada, tipo, '|') ||
            !std::getline(entrada, nome, '|') ||
            !std::getline(entrada, quantidadeTexto, '|') ||
            !std::getline(entrada, precoUnitarioTexto, '|')) {
            return nullptr;
        }

        nome = trim(nome);

        try {
            const int quantidade = std::stoi(quantidadeTexto);
            const double precoUnitario = std::stod(precoUnitarioTexto);

            if (nome.empty() || quantidade < 0 || precoUnitario < 0.0) {
                return nullptr;
            }

            if (tipo == "COMUM") {
                return std::make_unique<Produto>(nome, quantidade, precoUnitario);
            }

            if (tipo == "PERECÍVEL" && std::getline(entrada, validade)) {
                validade = trim(validade);
                if (!validade.empty()) {
                    return std::make_unique<ProdutoPerecivel>(nome, quantidade, precoUnitario, validade);
                }
            }
        } catch (const std::exception&) {
        }

        return nullptr;
    }

    bool salvar() const {
        std::ofstream arquivo(ARQUIVO_ESTOQUE);
        if (!arquivo.is_open()) {
            return false;
        }

        for (const auto& produto : produtos_) {
            arquivo << produto->serializar() << '\n';
        }

        return static_cast<bool>(arquivo);
    }

    void carregar() {
        produtos_.clear();

        std::ifstream arquivo(ARQUIVO_ESTOQUE);
        if (!arquivo.is_open()) {
            return;
        }

        std::string linha;
        while (std::getline(arquivo, linha)) {
            if (auto produto = desserializar(linha)) {
                produtos_.push_back(std::move(produto));
            }
        }
    }

    std::vector<std::unique_ptr<Produto>> produtos_;
};

void cadastrarProduto(Estoque& estoque) {
    const std::string nome = lerTexto("Nome do produto: ");
    const int quantidade = lerQuantidade("Quantidade: ");
    const double precoUnitario = lerPreco("Preço unitário: ");
    const char perecivel = lerRespostaSimNao("Produto perecível? (s/n): ");

    std::unique_ptr<Produto> produto;

    if (perecivel == 's') {
        const std::string validade = lerTexto("Data de validade (DD/MM/AAAA): ");
        produto = std::make_unique<ProdutoPerecivel>(nome, quantidade, precoUnitario, validade);
    } else {
        produto = std::make_unique<Produto>(nome, quantidade, precoUnitario);
    }

    switch (estoque.adicionar(std::move(produto))) {
        case ResultadoOperacao::Sucesso:
            std::cout << "Produto cadastrado com sucesso.\n";
            break;
        case ResultadoOperacao::Duplicado:
            std::cout << "Já existe um produto cadastrado com esse nome.\n";
            break;
        case ResultadoOperacao::ValorInvalido:
            std::cout << "Os dados informados para o produto são inválidos.\n";
            break;
        case ResultadoOperacao::FalhaAoSalvar:
            std::cout << "Não foi possível salvar os dados do estoque.\n";
            break;
        case ResultadoOperacao::NaoEncontrado:
            break;
    }
}

void removerProduto(Estoque& estoque) {
    const std::string nome = lerTexto("Nome do produto a remover: ");

    switch (estoque.remover(nome)) {
        case ResultadoOperacao::Sucesso:
            std::cout << "Produto removido com sucesso.\n";
            break;
        case ResultadoOperacao::NaoEncontrado:
            std::cout << "Produto não encontrado.\n";
            break;
        case ResultadoOperacao::FalhaAoSalvar:
            std::cout << "Não foi possível salvar os dados do estoque.\n";
            break;
        case ResultadoOperacao::Duplicado:
        case ResultadoOperacao::ValorInvalido:
            break;
    }
}

void atualizarQuantidadeProduto(Estoque& estoque) {
    const std::string nome = lerTexto("Nome do produto: ");
    const int quantidade = lerQuantidade("Nova quantidade: ");

    switch (estoque.atualizarQuantidade(nome, quantidade)) {
        case ResultadoOperacao::Sucesso:
            std::cout << "Quantidade atualizada com sucesso.\n";
            break;
        case ResultadoOperacao::NaoEncontrado:
            std::cout << "Produto não encontrado.\n";
            break;
        case ResultadoOperacao::ValorInvalido:
            std::cout << "A quantidade informada é inválida.\n";
            break;
        case ResultadoOperacao::FalhaAoSalvar:
            std::cout << "Não foi possível salvar os dados do estoque.\n";
            break;
        case ResultadoOperacao::Duplicado:
            break;
    }
}

void menu() {
    Estoque estoque;

    while (true) {
        std::cout << "\n--- " << EMPRESA_NOME << " ---\n"
                  << "1. Adicionar produto\n"
                  << "2. Listar produtos\n"
                  << "3. Remover produto\n"
                  << "4. Atualizar quantidade\n"
                  << "5. Sair\n";

        switch (lerOpcaoMenu()) {
            case 1:
                cadastrarProduto(estoque);
                break;
            case 2:
                estoque.listarProdutos();
                break;
            case 3:
                removerProduto(estoque);
                break;
            case 4:
                atualizarQuantidadeProduto(estoque);
                break;
            case 5:
                return;
        }
    }
}

}  // namespace

int main() {
    configurarConsole();
    menu();
    return 0;
}
