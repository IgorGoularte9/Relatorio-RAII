# RAII em C++ e gerenciamento determinístico em Java

Este repositório compara o gerenciamento de arquivos em C++ e Java por meio de um contador de linhas, palavras e caracteres. As duas versões usam os mesmos critérios e os mesmos arquivos de teste.

## Identificação do grupo

- Integrantes: **[Igor Pereira Goularte, Rogerio Barros Granja de Miranda]**

## Organização

- `relatorio-raii-cpp-java.pdf`: estudo conceitual, implementação, testes, comparação, conclusão, referências e código integral nos anexos.
- `relatorio-raii-cpp-java.docx`: versão editável do relatório, com a mesma estrutura e os códigos em anexos.
- `cpp/relatorio_arquivos.cpp`: implementação C++17 usando `std::ifstream` com duração limitada ao escopo da função.
- `java/RelatorioArquivos.java`: implementação Java usando `AutoCloseable` e try-with-resources.
- `testes/`: arquivos comuns às duas implementações e script de reprodução no Windows.

## Critérios de contagem

- A entrada é texto UTF-8 válido. Uma sequência UTF-8 inválida torna aquele arquivo malsucedido.
- LF separa linhas; o CR imediatamente antes de LF ou no fim do arquivo é removido antes da contagem. CR dentro da linha permanece conteúdo. Linha vazia terminada em LF conta. Arquivo vazio tem zero linhas. Um trecho final sem LF conta como linha.
- Palavras são sequências máximas separadas pelos caracteres ASCII U+0009 a U+000D e U+0020. Pontuação permanece junto à palavra.
- Caracteres são pontos de código Unicode no conteúdo das linhas. Separadores LF e o CR final de CRLF não entram na contagem.
- A busca por `#ERRO#` ocorre antes da contagem da linha que contém o marcador. O arquivo é interrompido, seus parciais são descartados e o arquivo não entra nos totais.
- Erros em um arquivo não impedem a tentativa dos próximos. Os totais incluem somente arquivos processados por completo.

## Compilação e execução

Requisitos: compilador C++17 (por exemplo, `g++`) e JDK 8 ou superior. A partir da pasta do repositório:

```powershell
New-Item -ItemType Directory -Force build
g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 cpp/relatorio_arquivos.cpp -o build/relatorio_arquivos.exe
javac -encoding UTF-8 -d build java/RelatorioArquivos.java
```

Execute as duas versões com a mesma lista de arquivos:

```powershell
$arquivos = @(
  'testes/caso_basico.txt',
  'testes/vazio.txt',
  'testes/marcador_erro.txt',
  'testes/depois_do_erro.txt',
  'testes/limite_crlf.txt',
  'testes/utf8_invalido.txt',
  'testes/ausente.txt'
)
& build/relatorio_arquivos.exe @arquivos
java -cp build RelatorioArquivos @arquivos
```

Em sistemas Unix, compile o executável como `build/relatorio_arquivos` e use `./build/relatorio_arquivos` no lugar do `.exe`.

No Windows, o roteiro automatizado compila e executa ambas as implementações com os mesmos casos:

```powershell
.	estesexecutar-testes.ps1
```

## Resultados esperados

As linhas e totais de sucesso esperados são:

```text
Arquivo: caso_basico.txt | linhas=3 | palavras=12 | caracteres=65
Arquivo: vazio.txt | linhas=0 | palavras=0 | caracteres=0
Arquivo: depois_do_erro.txt | linhas=2 | palavras=5 | caracteres=31
Arquivo: limite_crlf.txt | linhas=2 | palavras=5 | caracteres=23
Totais dos arquivos processados com sucesso | linhas=7 | palavras=22 | caracteres=119
```

`marcador_erro.txt`, `utf8_invalido.txt` e `ausente.txt` devem gerar erros, ser excluídos dos totais e não impedir o processamento dos arquivos seguintes.
