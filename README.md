# Sistema de Controle de Estoque
Projeto desenvolvido em C++ para simular o controle de estoque de uma empresa fictícia, com foco na aplicação de conceitos de Programação Orientada a Objetos.

## Visão geral
O sistema permite gerenciar produtos por meio de um menu no terminal, com operações de cadastro, listagem, remoção e atualização de quantidade. Os dados são persistidos em arquivo texto, permitindo manter o estoque salvo entre execuções.

## Funcionalidades
- cadastro de produto comum
- cadastro de produto perecível
- listagem de produtos
- remoção de produto
- atualização de quantidade em estoque
- cálculo do valor total por produto e do valor total do estoque
- persistência automática em arquivo texto

## Conceitos de POO aplicados
- classes e objetos
- encapsulamento
- herança
- polimorfismo

## Estrutura do projeto
- `main.cpp`: arquivo principal com toda a implementação do sistema
- `estoque.txt`: arquivo gerado automaticamente para persistência dos dados

## Regras de negócio
- o sistema não permite cadastrar produtos com o mesmo nome
- produtos perecíveis armazenam também a data de validade
- os dados são salvos automaticamente após adicionar, remover ou atualizar um produto
- o valor total em estoque é calculado em tempo de execução com base na quantidade e no preço unitário
- caso o arquivo `estoque.txt` não exista, ele será criado automaticamente durante o uso do sistema

## Como compilar
### Windows
```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o controle_estoque.exe
```

### Linux ou MSYS2
```bash
g++ -std=c++17 -Wall -Wextra -pedantic main.cpp -o controle_estoque
```

## Como executar
### Windows
```bash
.\controle_estoque.exe
```

### Linux ou terminal MSYS2
```bash
./controle_estoque
```

## Observações
Este projeto foi desenvolvido com foco em simplicidade, legibilidade e aplicação prática de fundamentos de POO em C++.
