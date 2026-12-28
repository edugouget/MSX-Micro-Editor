# MICRO para MSX2 / MSX-DOS 2 — SCREEN 7 com destaque de sintaxe

Editor de texto de tela cheia para **MSX2 (VDP V9938, 128 KB de VRAM)** rodando
em **MSX-DOS 2** (ou Nextor), inspirado no [micro](https://github.com/micro-editor/micro).
Usa os mesmos atalhos, a barra de status e a barra de comandos (`Ctrl-E`).

O micro original é escrito em Go e não roda num Z80. Este projeto o reimplementa
em C + assembly Z80. Esta versão:

* desenha em **SCREEN 7** (512×212, 16 cores), com **85×26 caracteres** de 6×8 pixels;
* faz **destaque de sintaxe** a partir de arquivos `.SYN`, que ficam num diretório só deles;
* lê e grava arquivos em **UTF-8** (com ou sem BOM), **Windows-1252** (o "ANSI" do
  Bloco de Notas), **UTF-16** (o "Unicode" do Bloco de Notas) e no **conjunto de
  caracteres do MSX**, detectando a codificação sozinho;
* traz a fonte internacional do MSX (`MICRO.FNT`) e glifos extras para as maiúsculas
  acentuadas, então os acentos aparecem mesmo num **Turbo-R japonês**;
* tem **teclas mortas** (acentos como no teclado US-Internacional: `'a` = á, `~a` = ã,
  `'c` = ç), porque o teclado japonês do Turbo-R não acentua;
* usa a **memória mapper** (no mínimo 512 KB) para o texto, a área de transferência,
  o undo, a ajuda e a cópia da tela.

## Telas

**Programa em C** com destaque de sintaxe: comentários, diretivas do
pré-processador, palavras-chave, tipos, números e strings em cores diferentes.

<p align="center"><img src="https://raw.githubusercontent.com/edugouget/MSX-Micro-Editor/main/dist/screenshot-c.png" alt="Programa em C no MICRO" width="768"></p>

**Acentuação em português**: carta gravada no Bloco de Notas do Windows (Windows-1252),
aberta no MICRO, com as maiúsculas acentuadas (Ê Í Ó Ú Â Ô Á) desenhadas pelo
editor. A linha 22 foi digitada no MSX com as teclas mortas
(`'a ~a ^e 'c ~o "u 'E ^O 'A`).

<p align="center"><img src="https://raw.githubusercontent.com/edugouget/MSX-Micro-Editor/main/dist/screenshot-acentos.png" alt="Texto com acentos em português no MICRO" width="768"></p>

*Capturas do emulador openMSX (SCREEN 7, 512×212), geradas por `emu/t27.tcl`.*

## Arquivos

| Caminho | Conteúdo |
|---|---|
| `VERSION`, `.github/workflows/release.yml` | Ao mudar o `VERSION` na `main`, o GitHub Actions publica o release `vVERSION` com `MICRO-VERSION-MSX.zip` (compilados) e o zip do código-fonte; as notas vêm de `docs/RELEASE-NOTES.md` |
| `tools/mkdisk.sh` | Instala o editor numa imagem de disco do MSX-DOS 2 (`tools/mkdisk.sh DISCO.DSK`, requer mtools). A imagem de disco não está no repositório porque contém os arquivos de sistema do MSX-DOS 2 |
| `dist/MICRO.COM` | O executável |
| `dist/MICRO.HLP` | Texto da ajuda (`Ctrl-G` no editor e `HELP MICRO` no DOS) |
| `dist/COMANDOS.HLP` | Manual dos comandos do `Ctrl-E`, em português (`help comandos` no editor) |
| `dist/COMMANDS.HLP` | O mesmo manual em inglês (`help commands`) |
| `docs/COMANDOS.TXT`, `docs/COMMANDS.TXT` | Os manuais em UTF-8, para ler no PC; `tools/txt2hlp.py` gera os `.HLP` a partir deles |
| `dist/MICRO.FNT` | Fonte internacional do MSX (a do C-BIOS, licença BSD) |
| `dist/FONT.TXT` | Aviso de copyright e licença da fonte |
| `dist/screenshot-*.png` | Capturas (C com seleção, BASIC, Assembly, Pascal, charset MSX, ajuda, replace, acentos) |
| `syntax/*.SYN` | Arquivos de sintaxe |
| `src/` | Fontes: `micro.c`, `vdp7.s` (rotinas V9938/SCREEN 7), `vm.s`/`vmc.c` (memória mapper), `asm.s`, `crt0.s`, `extfont.h`, `Makefile` |
| `tools/extglyphs.py` | Gera `extfont.h` (maiúsculas acentuadas) a partir da fonte |
| `emu/` | Ambiente de testes no openMSX (BDOS emulado em Tcl) e os testes |
| `old-text80/` | Fontes da versão anterior (TEXT2 80 colunas) |

Conteúdo do disco depois do `mkdisk.sh`:

```
\MICRO\MICRO.COM          o executável
\MICRO\MICRO.HLP          ajuda (Ctrl-G)
\MICRO\COMANDOS.HLP       manual dos comandos do Ctrl-E (help comandos)
\MICRO\COMMANDS.HLP       o mesmo manual em inglês (help commands)
\MICRO\MICRO.FNT          fonte internacional (opcional: sem ela usa a fonte da ROM)
\MICRO\FONT.TXT           licença da fonte
\MICRO\SYNTAX\*.SYN       arquivos de sintaxe (C, ASM, BAS, PAS, PY, BAT, JS, MD, SYN, REVISTA)
\HELP\MICRO.HLP           a mesma ajuda, para o comando HELP do COMMAND2
\AUTOEXEC.BAT             acrescente %1\MICRO ao PATH (path %1\utils;%1\micro)
```

O `MICRO.COM` foi removido da raiz, onde a versão anterior o tinha colocado.

## Uso

```
A>MICRO              (buffer novo)
A>MICRO PROG.BAS     (abre ou cria o arquivo)
A>HELP MICRO
```

Com `\MICRO` no PATH do `AUTOEXEC.BAT`, `MICRO` funciona a partir de qualquer
diretório. O editor descobre o próprio diretório pela variável `PROGRAM` do
MSX-DOS 2 e procura a ajuda e o diretório `SYNTAX` ali. Se a variável não
existir, usa `\MICRO\`.

### Teclas

| Tecla | Ação | Tecla | Ação |
|---|---|---|---|
| Ctrl-Q | sair (pergunta se salva) | Ctrl-S | salvar |
| Ctrl-O | abrir arquivo | Ctrl-E | barra de comandos |
| Ctrl-F | buscar | Ctrl-N / Ctrl-P | próxima / anterior |
| Ctrl-Z / Ctrl-Y | desfazer / refazer | Ctrl-L | ir para linha |
| Ctrl-C / Ctrl-X / Ctrl-V | copiar / recortar / colar (sem seleção: linha inteira) | Ctrl-K | recortar linha (repetido acumula) |
| Ctrl-D | duplicar linha | Ctrl-A | selecionar tudo |
| Ctrl-R | liga/desliga números de linha | Ctrl-G | ajuda (rolável) |
| SHIFT+setas | selecionar | CTRL+←/→ | palavra |
| CTRL+↑/↓ | página acima/abaixo | HOME | início da linha (1º não branco / coluna 1) |
| SHIFT+HOME | fim da linha | INS | inserir / sobrescrever |
| SELECT | marca de seleção | ESC | limpa seleção |
| GRAPH+tecla | caracteres gráficos do MSX | Ctrl-T | liga/desliga as teclas mortas |

### Comandos (`Ctrl-E`)

O manual completo está em [`docs/COMANDOS.TXT`](docs/COMANDOS.TXT) (português) e
[`docs/COMMANDS.TXT`](docs/COMMANDS.TXT) (inglês), e dentro do editor: `Ctrl-E`,
`help comandos` ou `help commands`. Resumo:

```
save [arquivo]       open arquivo        quit        goto N   (ou só N)       help [comandos|commands]
replace 'busca' 'valor' [-a]     (pergunta y/n/esc/! em cada ocorrência)
replaceall 'busca' 'valor'
set tabsize N            set ruler on|off           set autoindent on|off
set fileformat dos|unix  set filetype NOME|off      set deadkeys on|off
set encoding utf-8|msx|cp1252|utf-16|utf-16be      (cp1252 = ansi = latin1)
```

A barra de status mostra: nome do arquivo, `+` se modificado, (linha,coluna), tipo
de arquivo (`ft:`), formato de linha (dos/unix), codificação, `DK` (teclas mortas
ligadas, seguido do acento pendente) e INS/OVR.

### Acentos pelo teclado (teclas mortas)

O teclado do Turbo-R japonês (e o de muitos MSX) não tem acentos. O MICRO resolve
isso com **teclas mortas**, como o layout US-Internacional do Windows: digite o
acento e depois a letra.

| Digite | Sai | Digite | Sai | Digite | Sai |
|---|---|---|---|---|---|
| `'a` `'e` `'i` `'o` `'u` | á é í ó ú | `` `a `` | à | `^a` `^e` `^o` | â ê ô |
| `~a` `~o` `~n` | ã õ ñ | `"u` | ü | `'c` | ç |
| `'A` `^E` `~O` … | Á Ê Õ … | `'` + espaço | `'` | `''` | `''` |

* Um acento seguido de uma letra que não aceita aquele acento digita os dois.
* ESC ou BS cancelam um acento pendente.
* Na barra de comandos `'` e `"` só são acentos depois de uma letra, para não
  atrapalhar as aspas: `replace 'acao' 'a'c~ao'` digita `replace 'acao' 'ação'`.
* Nos prompts de nome de arquivo e de linha as teclas mortas ficam desligadas.
* `Ctrl-T` liga/desliga; `set deadkeys off` também.

### Variável de ambiente `MICRO`

Opções aplicadas ao iniciar, separadas por `;`, com a mesma sintaxe do comando `set`:

```
SET MICRO=deadkeys off;encoding cp1252;tabsize 4
```

Na variável, `encoding` define a codificação de arquivos novos e de arquivos
ambíguos (por exemplo, `encoding cp1252` faz um texto de 8 bits sem códigos
gráficos do MSX ser lido como Windows).

## Destaque de sintaxe

A sintaxe é escolhida pela extensão do arquivo, a partir dos arquivos `.SYN` do
diretório `\MICRO\SYNTAX` (veja [Formato de um `.SYN`](#formato-de-um-syn) para
criar ou editar um).

Arquivos incluídos:

| Arquivo | Linguagem | Extensões |
|---|---|---|
| `C.SYN` | C / C++ | c h cpp hpp cc cxx |
| `ASM.SYN` | Assembly Z80 | asm s z80 mac gen inc |
| `BAS.SYN` | MSX-BASIC | bas asc |
| `PAS.SYN` | Turbo Pascal | pas pp |
| `PY.SYN` | Python | py |
| `BAT.SYN` | lotes do MSX-DOS | bat |
| `JS.SYN` | JavaScript / JSON | js json |
| `MD.SYN` | Markdown | md |
| `SYN.SYN` | os próprios arquivos `.SYN` | syn |
| `REVISTA.SYN` | páginas da [Revista Digital para MSX](https://github.com/edugouget/MSX-Digital-Magazine) (`MENU.TXT` e artigos): comandos `@`, `;@` comentado, blocos `@CODE`…`@END` | txt |

### Formato de um `.SYN`

Um arquivo de sintaxe é um texto simples, com uma regra por linha no formato
`chave: valor`, guardado em `\MICRO\SYNTAX\NOME.SYN` (nome no padrão 8.3).

* O **primeiro `:`** separa a chave do valor, então o valor pode conter `:`.
* O nome da chave não distingue maiúsculas e minúsculas; espaços em volta são ignorados.
* Linhas que começam com `#` são comentários. Linhas vazias, sem `:` ou com uma
  chave desconhecida são ignoradas sem aviso.
* Uma chave pode se repetir (por exemplo, várias linhas `statement:`).
* Fim de linha CR LF ou LF. Só os primeiros **4 KB** do arquivo são lidos.
* Use **só ASCII** nos marcadores e nas palavras-chave: o texto fica em UTF-8 na
  memória, então uma palavra acentuada gravada no conjunto do MSX nunca casaria.

#### Chaves

| Chave | Limite | O que faz |
|---|---|---|
| `filetype:` | 11 caracteres | nome mostrado no status (`ft:`); sem ele, `text` |
| `detect:` | extensões de até 7 caracteres, separadas por espaço | extensões que usam esta sintaxe (sem distinção de maiúsculas) |
| `ignorecase: yes` | — | palavras-chave e marcadores sem distinção de maiúsculas |
| `comment:` | 2 marcadores, até 5 caracteres cada | comentário até o fim da linha (`//`, `;`, `'`). Um marcador que começa com letra (`REM`) só vale como palavra inteira: `REMARK` não é comentário |
| `block:` | até 5 caracteres por marcador | par abre/fecha de comentário de bloco, pode atravessar linhas (`/* */`) |
| `blockstring:` | até 5 caracteres por marcador | igual ao `block:`, mas na cor de string (`""" """`) |
| `string:` | um caractere por delimitador | cada caractere abre uma string, que fecha no mesmo caractere ou no fim da linha (strings não atravessam linhas) |
| `escape:` | 1 caractere | dentro de uma string, faz o caractere seguinte não fechar a string (`\`) |
| `preproc:` | 1 caractere | linha cujo primeiro caractere não branco é esse fica inteira na cor especial (`#include`) |
| `numberprefix:` | um caractere por prefixo | caracteres que iniciam um número quando seguidos de letra ou dígito (`$FF`, `&H1F`) |
| `wordchars:` | um caractere por item | caracteres extras aceitos em palavras (`$` para `A$`, `.` para `.org`, `@` para `@TITLE`) |
| `statement:` | — | palavras-chave em **amarelo** |
| `type:` | — | palavras-chave em **verde** |
| `constant:` | — | palavras-chave em **magenta** (os números também usam essa cor) |
| `special:` | — | palavras-chave em **laranja** |

`block:` e `blockstring:` somam **no máximo 3 pares**. Comentários aparecem em
verde-acinzentado e strings em azul-claro; as cores são fixas. Caracteres de
controle e caracteres sem glifo no MSX aparecem como `?` em laranja.

#### Como a sintaxe é escolhida

1. Ao abrir um arquivo, o editor tenta `SYNTAX\<EXT>.SYN` (por exemplo, `C.SYN` para `.C`).
2. Se esse arquivo não existir, ou se o `detect:` dele não listar a extensão,
   percorre `SYNTAX\*.SYN` e usa o primeiro cujo `detect:` liste a extensão.
3. `set filetype NOME` carrega `NOME.SYN` sem olhar o `detect:`; `set filetype off` desliga.

O `detect:` precisa conter a extensão **mesmo no arquivo com o nome dela**: um
`XYZ.SYN` sem `xyz` no `detect:` é ignorado. Ao salvar com outro nome, a sintaxe
é escolhida de novo.

#### Cuidados

1. **`ignorecase:` antes das palavras-chave.** As palavras são convertidas para
   minúsculas no momento em que são lidas; com `ignorecase: yes` depois delas, as
   escritas em maiúsculas nunca casam.
2. **Até 1536 bytes de palavras-chave por sintaxe.** Cada palavra ocupa o seu
   tamanho + 4 bytes (cerca de 170 palavras de 5 letras); o excedente e as palavras
   com mais de 31 caracteres são ignorados sem aviso. O maior arquivo incluído,
   `BAS.SYN`, usa 1263 bytes.
3. **Não repita uma palavra em duas classes:** vale a última definição.
4. **O que é uma palavra:** uma letra, `_` ou caractere ≥ 80h, seguida de letras,
   dígitos e `_`, mais o que estiver em `wordchars:`. Por isso o BASIC precisa de
   `wordchars: $` para reconhecer `LEFT$`.
5. **Ordem de prioridade numa linha:** bloco que continua da linha anterior; linha
   de `preproc`; depois, da esquerda para a direita, abertura de bloco, comentário
   de linha, string, número e palavra. Uma linha de `preproc` não abre bloco.
6. **Linhas longas:** só os primeiros 320 bytes de uma linha são coloridos (é o que
   aparece na tela). Comentários de bloco que atravessam várias linhas são
   acompanhados; o estado é guardado a cada 32 linhas.

#### Testar e recarregar

* O `.SYN` pode ser editado no próprio MICRO (ele tem a sua sintaxe, `SYN.SYN`).
* Depois de gravar, volte ao arquivo de teste e use `set filetype NOME`: a sintaxe
  é recarregada sem sair do editor.
* **Arquivo `.SYN` novo ou `detect:` alterado:** na primeira vez que uma extensão
  não acha sintaxe, o editor guarda um índice das linhas `detect:`, que vale até
  sair do MICRO. Depois de criar um arquivo ou mudar um `detect:`, saia e entre
  de novo, ou use `set filetype`.
* `Syntax file not found: ...` quer dizer que não há `NOME.SYN` em `\MICRO\SYNTAX`.

#### Exemplo

```
# Lua
filetype: lua
detect: lua
comment: --
block: --[[ ]]
string: "'
escape: \
statement: if then else elseif end for while do repeat until function local return break in and or not
constant: nil true false
type: print pairs ipairs table string math
```

A ordem das linhas não importa aqui: a abertura de bloco é testada antes do
comentário de linha, então `--[[` abre o bloco e `--` sozinho é comentário. O
`REVISTA.SYN` incluído é outro exemplo comentado, para um formato com comandos
`@`.

## Codificação: UTF-8, Windows, UTF-16 e caracteres do MSX

### Por que os arquivos do Bloco de Notas apareciam errados

O Bloco de Notas do Windows em português grava, conforme a versão e a opção de
"Salvar como", em **ANSI = Windows-1252**, em **UTF-8** ou em **Unicode = UTF-16**.
No Windows-1252, `ç` é o byte E7h e `ã` é E3h, mas no conjunto do MSX E7h e E3h são
outros símbolos (`ç` no MSX é 87h). Em UTF-16 cada letra ocupa 2 bytes, com um zero
no meio. A versão anterior só conhecia UTF-8 e MSX, por isso os acentos saíam
trocados. Além disso, a fonte da ROM de um Turbo-R japonês não tem letras acentuadas
(no lugar ficam kana), então mesmo com a conversão certa a tela não as mostraria.

### Detecção automática

Por dentro, o texto fica sempre em UTF-8. Ao abrir um arquivo:

* com BOM UTF-16 (FF FE ou FE FF): **utf-16** ou **utf-16be**;
* com BOM UTF-8 ou com sequências UTF-8 válidas: **utf-8** (o BOM é preservado ao salvar);
* com bytes 80h–FFh que não formam UTF-8: o editor conta os bytes. Se não há códigos
  gráficos do MSX (01h) e predominam os bytes C0h–FFh (as letras acentuadas do
  Windows-1252/ISO-8859-1), o arquivo é **cp1252**, inclusive “aspas curvas”, — e €;
* senão, é lido como **msx**: cada byte 80h–FFh é convertido pela tabela do
  conjunto internacional do MSX (Ç ü é â … á í ó ú ñ Ñ Ã ã Õ õ, gregos α ß Γ π …,
  símbolos ± ≥ ≤ ÷ ° √ ² ■ …). Os caracteres gráficos `01h`+`40h..5Fh` também são
  convertidos. Bytes sem equivalente Unicode são preservados sem perda (área de uso
  privado U+F7xx);
* um arquivo puramente ASCII usa a codificação padrão (**msx**, ou a da variável `MICRO`).

Ao salvar, a codificação original é mantida (com CR LF ou LF, como estava).
`set encoding` muda a codificação de gravação. Na conversão para msx ou cp1252,
caracteres que não existem no destino são aproximados (ex.: “ ” → ", — → -,
Ê → E no MSX) ou viram `?`, e a mensagem informa quantos foram aproximados. Um
arquivo aberto e salvo sem mudanças volta idêntico, byte a byte, nas cinco
codificações.

### Fonte e glifos extras

* `\MICRO\MICRO.FNT` (2 KB) é a fonte internacional do MSX (a do C-BIOS). Ela
  substitui a fonte da ROM, então um Turbo-R japonês mostra á é ç ã õ etc. Sem o
  arquivo, o editor usa a fonte da ROM.
* O conjunto do MSX não tem várias maiúsculas acentuadas. O MICRO desenha 21 glifos
  extras na VRAM: **Á À Â È Ê Ë Í Ì Î Ï Ó Ò Ô Ú Ù Û Ý ý € Ø ø** (Ã Õ Ç É Ñ Ü já
  existem na fonte).
* Caracteres sem glifo aparecem como `?` laranja (o texto não é alterado).

Na tela, caracteres Unicode que existem na fonte são mostrados com o glifo do MSX.
O teclado digita no charset do MSX, convertido para UTF-8 ao inserir. Busca e
substituição funcionam com acentos em todas as codificações.

A captura no início deste README ("Telas") mostra um arquivo do Bloco de Notas
aberto no MICRO.

## Detalhes técnicos

* **Vídeo (V9938, GRAPHIC 6)**:
  * A fonte vem de `MICRO.FNT` (ou da ROM, por RDSLT). Ela é pré-renderizada em 10 combinações de
    cor (texto, comentário, palavra-chave, tipo, constante, string, especial,
    número de linha, seleção, barra de status) na página 1 da VRAM.
  * Cada caractere é desenhado com um comando **HMMM** do VDP (6×8 pixels = 3 bytes por linha).
  * Sequências de espaços viram um único **HMMV**.
  * Os glifos extras ficam abaixo da área visível da página 0 (linhas 212–255).
  * Uma cópia da tela (segmento do mapper) permite redesenhar só as células que mudaram.
  * Rolagem, inserção e remoção de linhas movem blocos de texto com HMMM e
    redesenham apenas as linhas novas e os números de linha.
  * Paleta própria de 16 cores. Ao sair, a paleta padrão do MSX2, os
    registradores e o modo texto são restaurados.
* **Memória mapper**: o MICRO pede 14 segmentos de 16 KB (224 KB) ao MSX-DOS 2
  (`EXTBIO`, `ALL_SEG`) e os acessa trocando as páginas 1 e 2 (`PUT_P1`/`PUT_P2`):

  | Segmentos | Uso |
  |---|---|
  | 5 | texto (gap buffer de até 65280 bytes) |
  | 3 | área de transferência (32000 bytes) |
  | 3 | histórico de undo (32000 bytes) |
  | 2 | texto da ajuda |
  | 1 | cópia da tela (células e cores) |

  Cada área tem um segmento a mais, então qualquer trecho de até 16 KB é contíguo
  numa janela de 32 KB. As rotinas que acessam o mapper (`vm.s`, `vmc.c`) e os
  buffers de E/S ficam na página 0, que não é trocada; o código em C e os dados
  ficam nas páginas 0–2 e a pilha na página 3. O DOS 2 libera os segmentos ao sair.
  A exigência é de **512 KB ou mais** de mapper no total (por exemplo, o Turbo-R
  com 512 KB, ou um MSX2 com expansão), e de 224 KB livres.
* **Teclado**: lido direto do KEYBUF e da matriz (NEWKEY) da BIOS; as teclas
  mortas são tratadas pelo editor.
* **Arquivos**:
  * funções de handle do MSX-DOS 2: `_OPEN`, `_CREATE`, `_READ`, `_WRITE`,
    `_CLOSE`, `_FFIRST`/`_FNEXT` (busca de sintaxe), `_GENV` (variáveis
    `PROGRAM` e `MICRO`) e `_EXPLAIN`;
  * a conversão de codificação é feita no próprio segmento do texto, em blocos, com
    as rotinas de decodificação/codificação em assembly;
  * CR LF ou LF é detectado e mantido;
  * um `_DEFAB` devolve o controle ao editor se o DOS abortar uma operação de disco.
* **Desempenho** (emulador, MSX2 com Z80 3,58 MHz; num Turbo-R com R800 fica bem mais rápido):

  | Operação | Tempo |
  |---|---|
  | mover o cursor | 25–55 ms |
  | digitar | 50–60 ms |
  | Enter / apagar linha | ≈390 ms |
  | redesenho completo (página, `goto`) | 0,75–1,1 s |
  | primeiro salto para a linha 300 (arquivo C) | 1,5 s (calcula o estado dos comentários de bloco) |
  | salvar 11 KB | 0,44 s |
  | abrir 60 KB em Windows-1252 (1468 linhas) | 9,2 s |
  | salvar esses 60 KB | 3,2 s |

  O modo GRAPHIC 6 deixa o VDP com pouca banda para comandos, e os
  redesenhos completos ficam limitados pelo próprio VDP. As partes críticas
  estão em assembly: layout da linha, varredura de classes de caracteres,
  diferença de células, busca e conversão CR/LF.

## Limitações conhecidas

* Texto de até 65280 bytes (depois da conversão para UTF-8: acentos ocupam 2 bytes).
  Área de transferência de 32000 bytes; o undo guarda 32000 bytes.
* Precisa de MSX-DOS 2 (ou Nextor) e de mapper de 512 KB ou mais.
* Os prompts (busca, comandos) guardam códigos do MSX, então as maiúsculas que só
  existem como glifo extra (Á, Ê, Ó…) viram a letra sem acento ali. No texto elas
  são digitadas e mostradas normalmente.
* Redesenhar a tela inteira leva quase 1 segundo (limite do VDP em SCREEN 7).
* Sem regex na busca, sem abas/divisões e sem mouse. Os `.SYN` usam um formato
  próprio e simples, não os YAML do micro.
* Linhas com mais de 320 bytes são mostradas só até esse ponto (o texto não é perdido).
* Precisa de MSX2 com 128 KB de VRAM.

## Compilar

Requer SDCC 4.2 e mtools:

```
cd src && make          # gera MICRO.COM
```

`dist/MICRO.COM` foi compilado com `--max-allocs-per-node 200000` (≈600 bytes
menor; leva ~10 minutos).

## Testes

O ambiente de testes é `emu/harness7.tcl`:

* roda o `MICRO.COM` real no openMSX (máquina C-BIOS MSX2);
* o suporte a mapper do MSX-DOS 2 (`EXTBIO`, tabela de saltos, `ALL_SEG`) é
  emulado, com o tamanho do mapper configurável (`::mapsegs`);
* o BDOS do MSX-DOS 2 é emulado em Tcl, incluindo diretórios, `_FFIRST`/`_FNEXT`,
  `_GENV` (inclusive a variável `MICRO`) e RDSLT, com os arquivos em `emu/fs/`;
* as teclas são injetadas no KEYBUF;
* o texto da tela é lido da cópia no segmento do mapper;
* `vram7png.py` converte o dump da VRAM em PNG.

| Teste | O que cobre |
|---|---|
| `t2s.tcl` | edição, autoindent, seleção, copiar/colar, undo/redo, busca, duplicar/recortar linha, salvar (CR LF), replace |
| `t8s.tcl` | buffer novo, modo sobrescrever, salvar com nome (detecta a sintaxe), registradores restaurados na saída |
| `t9.tcl` | destaque de C, digitação, comentário de bloco |
| `t12.tcl` | arquivo MSX ida e volta idêntico, `set encoding`, `set filetype`, ajuda rolável, arquivo grande demais |
| `t13.tcl` | 8 cenários (Enter, Ctrl-K, seleção, recortar/colar, undo, backspace, duplicar) comparando o redesenho incremental com o redesenho completo: idênticos |
| `t14.tcl` | UTF-8 ida e volta idêntico, BOM preservado, conversão UTF-8 → MSX |
| `t15.tcl` | capturas de tela |
| `t16.tcl` | Windows-1252, UTF-16LE, UTF-16BE e um arquivo de 60 KB: ida e volta idênticos; arquivo de 70 KB recusado |
| `t17.tcl` | teclas mortas (á à â ã ü ç é õ ñ Ê Í, espaço, acento duplo), Ctrl-T, `replace` com acento na barra de comandos |
| `t18.tcl` | captura com arquivo cp1252 e maiúsculas acentuadas digitadas |
| `t19.tcl` | variável `MICRO` (`deadkeys off;encoding cp1252`) |
| `t20.tcl` | mapper de 256 KB e 320 KB: recusado com mensagem |
| `t21.tcl` | ajuda |
| `t24.tcl`, `t25.tcl`, `t26.tcl` | `help comandos`/`help commands`, exemplos do manual |
| `t27.tcl` | capturas do README (programa em C, carta com acentos) |
| `perf3.tcl`, `perf4.tcl` | tempos |

Exemplo: `emu/t.sh emu/t13.tcl`.
