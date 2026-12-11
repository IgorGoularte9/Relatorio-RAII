$ErrorActionPreference = 'Stop'
$raiz = Split-Path -Parent $PSScriptRoot
Push-Location $raiz

try {
    New-Item -ItemType Directory -Force -Path 'build' | Out-Null

    $javacPath = $null
    if ($env:JAVA_HOME -and (Test-Path (Join-Path $env:JAVA_HOME 'bin\javac.exe'))) {
        $javacPath = Join-Path $env:JAVA_HOME 'bin\javac.exe'
    } else {
        $jdkRaiz = Join-Path $env:ProgramFiles 'Java'
        if (Test-Path $jdkRaiz) {
            $jdk = Get-ChildItem -Path $jdkRaiz -Directory -Filter 'jdk*' |
                Sort-Object Name -Descending | Select-Object -First 1
            if ($jdk) { $javacPath = Join-Path $jdk.FullName 'bin\javac.exe' }
        }
        if (-not $javacPath) {
            $comando = Get-Command javac -ErrorAction SilentlyContinue
            if ($comando) { $javacPath = $comando.Source }
        }
    }
    if (-not $javacPath) { throw 'JDK não encontrado. Defina JAVA_HOME ou inclua javac no PATH.' }
    $javaPath = Join-Path (Split-Path -Parent $javacPath) 'java.exe'

    & g++ -std=c++17 -Wall -Wextra -Wpedantic -O2 cpp\relatorio_arquivos.cpp -o build\relatorio_arquivos.exe
    if ($LASTEXITCODE -ne 0) { throw 'A compilação C++ falhou.' }
    & $javacPath -encoding UTF-8 -d build java\RelatorioArquivos.java
    if ($LASTEXITCODE -ne 0) { throw 'A compilação Java falhou.' }

    $arquivos = @(
        'testes/caso_basico.txt',
        'testes/vazio.txt',
        'testes/marcador_erro.txt',
        'testes/depois_do_erro.txt',
        'testes/limite_crlf.txt',
        'testes/utf8_invalido.txt',
        'testes/ausente.txt'
    )
    $saidaCpp = @(& build\relatorio_arquivos.exe @arquivos 2>&1 | ForEach-Object { $_.ToString() })
    if ($LASTEXITCODE -ne 0) { throw 'A execução C++ falhou.' }
    $saidaJava = @(& $javaPath -cp build RelatorioArquivos @arquivos 2>&1 | ForEach-Object { $_.ToString() })
    if ($LASTEXITCODE -ne 0) { throw 'A execução Java falhou.' }

    $registrosCpp = @($saidaCpp | Where-Object { $_ -like 'Arquivo: *' -or $_ -like 'Totais dos arquivos*' })
    $registrosJava = @($saidaJava | Where-Object { $_ -like 'Arquivo: *' -or $_ -like 'Totais dos arquivos*' })
    $esperados = @(
        'Arquivo: caso_basico.txt | linhas=3 | palavras=12 | caracteres=65',
        'Arquivo: vazio.txt | linhas=0 | palavras=0 | caracteres=0',
        'Arquivo: depois_do_erro.txt | linhas=2 | palavras=5 | caracteres=31',
        'Arquivo: limite_crlf.txt | linhas=2 | palavras=5 | caracteres=23',
        'Totais dos arquivos processados com sucesso | linhas=7 | palavras=22 | caracteres=119'
    )

    foreach ($registro in $esperados) {
        if ($registrosCpp -notcontains $registro) { throw "Resultado C++ inesperado: $registro" }
        if ($registrosJava -notcontains $registro) { throw "Resultado Java inesperado: $registro" }
    }
    if (($saidaCpp -join "`n") -notmatch '#ERRO#') { throw 'C++ não informou o marcador de erro.' }
    if (($saidaJava -join "`n") -notmatch '#ERRO#') { throw 'Java não informou o marcador de erro.' }
    if (($saidaCpp -join "`n") -notmatch 'utf8_invalido') { throw 'C++ não informou o UTF-8 inválido.' }
    if (($saidaJava -join "`n") -notmatch 'utf8_invalido') { throw 'Java não informou o UTF-8 inválido.' }
    if (($saidaCpp -join "`n") -notmatch 'ausente') { throw 'C++ não informou o arquivo ausente.' }
    if (($saidaJava -join "`n") -notmatch 'ausente') { throw 'Java não informou o arquivo ausente.' }

    'OK: C++ e Java produziram os mesmos registros e totais esperados.'
} finally {
    Pop-Location
}
