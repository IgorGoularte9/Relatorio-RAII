import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.ByteBuffer;
import java.nio.charset.CharacterCodingException;
import java.nio.charset.CodingErrorAction;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public final class RelatorioArquivos {
    private static final class Estatisticas {
        long linhas;
        long palavras;
        long caracteres;

        void somar(Estatisticas outras) {
            linhas += outras.linhas;
            palavras += outras.palavras;
            caracteres += outras.caracteres;
        }
    }

    private static final class Resultado {
        final boolean sucesso;
        final Estatisticas dados;
        final String motivo;

        private Resultado(boolean sucesso, Estatisticas dados, String motivo) {
            this.sucesso = sucesso;
            this.dados = dados;
            this.motivo = motivo;
        }

        static Resultado ok(Estatisticas dados) {
            return new Resultado(true, dados, "");
        }

        static Resultado erro(String motivo) {
            return new Resultado(false, new Estatisticas(), motivo);
        }
    }

    private RelatorioArquivos() { }

    private static String decodificarLinha(byte[] bytes, int tamanho, long numero) {
        try {
            return StandardCharsets.UTF_8.newDecoder()
                    .onMalformedInput(CodingErrorAction.REPORT)
                    .onUnmappableCharacter(CodingErrorAction.REPORT)
                    .decode(ByteBuffer.wrap(bytes, 0, tamanho))
                    .toString();
        } catch (CharacterCodingException erro) {
            throw new IllegalArgumentException("UTF-8 invalido na linha " + numero, erro);
        }
    }

    private static long contarPalavras(String texto) {
        long palavras = 0;
        boolean dentroDePalavra = false;
        for (int i = 0; i < texto.length(); i++) {
            char caractere = texto.charAt(i);
            boolean separador = caractere == ' ' || (caractere >= '\t' && caractere <= '\r');
            if (separador) {
                dentroDePalavra = false;
            } else if (!dentroDePalavra) {
                palavras++;
                dentroDePalavra = true;
            }
        }
        return palavras;
    }

    private static Resultado contabilizarLinha(byte[] bytes, long numero, Estatisticas dados) {
        int tamanho = bytes.length;
        if (tamanho > 0 && bytes[tamanho - 1] == '\r') {
            tamanho--; // Mesmo tratamento de CRLF usado na versao C++.
        }

        String texto = decodificarLinha(bytes, tamanho, numero);
        if (texto.contains("#ERRO#")) {
            return Resultado.erro("marcador #ERRO# encontrado na linha " + numero);
        }

        dados.linhas++;
        dados.palavras += contarPalavras(texto);
        dados.caracteres += texto.codePointCount(0, texto.length());
        return null;
    }

    private static Resultado analisarArquivo(Path caminho) {
        boolean abriu = false;
        Estatisticas dados = new Estatisticas();

        // Files.newInputStream adquire o recurso; o try-with-resources o fecha
        // ao terminar o bloco, inclusive no retorno antecipado ou em excecao.
        try (InputStream entrada = Files.newInputStream(caminho)) {
            abriu = true;
            ByteArrayOutputStream bytesDaLinha = new ByteArrayOutputStream();
            long numeroDaLinha = 0;
            byte[] bloco = new byte[8192];
            int quantidadeLida;

            while ((quantidadeLida = entrada.read(bloco)) != -1) {
                for (int indice = 0; indice < quantidadeLida; indice++) {
                    int byteLido = bloco[indice] & 0xFF;
                    if (byteLido == '\n') {
                        numeroDaLinha++;
                        Resultado interrupcao = contabilizarLinha(
                                bytesDaLinha.toByteArray(), numeroDaLinha, dados);
                        if (interrupcao != null) {
                            return interrupcao;
                        }
                        bytesDaLinha.reset();
                    } else {
                        bytesDaLinha.write(byteLido);
                    }
                }
            }

            // Uma ultima linha sem LF conta; arquivo vazio nao cria uma linha.
            if (bytesDaLinha.size() > 0) {
                numeroDaLinha++;
                Resultado interrupcao = contabilizarLinha(
                        bytesDaLinha.toByteArray(), numeroDaLinha, dados);
                if (interrupcao != null) {
                    return interrupcao;
                }
            }
            return Resultado.ok(dados);
        } catch (IOException erro) {
            String etapa = abriu ? "leitura/fechamento" : "abertura";
            return Resultado.erro("falha de " + etapa + ": " + erro.getMessage());
        } catch (IllegalArgumentException erro) {
            return Resultado.erro(erro.getMessage());
        }
    }

    private static void imprimir(String nome, Estatisticas dados) {
        System.out.println("Arquivo: " + nome
                + " | linhas=" + dados.linhas
                + " | palavras=" + dados.palavras
                + " | caracteres=" + dados.caracteres);
    }

    public static void main(String[] argumentos) {
        if (argumentos.length == 0) {
            System.err.println("Uso: java RelatorioArquivos <arquivo1> [arquivo2 ...]");
            System.exit(1);
        }

        Estatisticas totais = new Estatisticas();
        for (String argumento : argumentos) {
            Path caminho = Paths.get(argumento);
            Resultado resultado = analisarArquivo(caminho);
            if (!resultado.sucesso) {
                System.err.println("ERRO em " + argumento + ": " + resultado.motivo);
                continue;
            }
            imprimir(caminho.getFileName().toString(), resultado.dados);
            totais.somar(resultado.dados);
        }

        System.out.println("Totais dos arquivos processados com sucesso"
                + " | linhas=" + totais.linhas
                + " | palavras=" + totais.palavras
                + " | caracteres=" + totais.caracteres);
    }
}
