# Laboratório de recompilação estática

A rotina de exemplo tem 13 bytes e soma de 1 até n. Para n igual a zero,
o primeiro salto pula o laço. Para 100000, a soma ultrapassa 32 bits e
o teste verifica se o resultado preserva apenas os 32 bits inferiores.

No Windows, abra o terminal de desenvolvedor do Visual Studio com Python 3
e o compilador C instalados. Dentro de lab, execute

```powershell
py -3 recomp.py
cl /O2 /std:c11 generated.c check.c /Fe:check.exe
.\check.exe
```

No macOS Intel, compare também com os bytes originais em demo.s

```sh
python3 recomp.py
clang -O2 -DCOMPARE_NATIVE generated.c check.c demo.s -o check
./check
```

O resultado esperado é `OK: 1026 casos`. O teste usa a fórmula n(n+1)/2
como referência. O arquivo demo.s usa a convenção de chamada do macOS Intel.
No Windows, o compilador escolhe a convenção local para a função C.

## Experimento

Leia generated.c ao lado de DEMO em recomp.py. O salto 75 fa soma -6
ao endereço da próxima instrução (12) e volta para o deslocamento 6.
Troque fa por fc para pular a soma nas repetições e observe o teste falhar.
Restaure fa e gere o C novamente. demo.s permanece como referência.

O tradutor aceita também um arquivo pequeno de instruções brutas com
`python3 recomp.py rotina.bin`, sobrescrevendo generated.c. Só reconhece
as sete formas de instrução da demonstração. Assume EAX e ZF inicialmente
zerados e EDI como argumento. Não valida terminação. Use exemplos próprios.
O teste só se aplica a rotinas com a mesma função matemática.

## Limite atual

O PKG não foi usado para gerar código. Para avaliar uma função do jogo,
é preciso obter um executável legível ou uma listagem de instruções com
endereços e identificar os argumentos e dependências da função. O laboratório
ainda não carrega executáveis, acessa memória emulada nem traduz chamadas externas.

## Análise do pacote local

Na pasta lab, use `python3 inspect_pkg.py ../*.pkg` para repetir a varredura
e `python3 check_entry.py ../*.pkg` para conferir o candidato registrado em
entry.txt. Ambos apenas leem o arquivo. O segundo teste é específico desta versão.
O mapeamento supõe que o segundo registro do contêiner corresponde ao primeiro
segmento ELF, pois os tamanhos coincidem. O prólogo é compatível com uma função
x86-64. Ainda falta confirmar a associação com o nome eboot.bin no índice.

## Legion Go S com SteamOS

O arquivo teste-steamos é um teste de terminal Linux x86-64 independente
do PKG. Compare a rotina da demonstração com o C gerado e a fórmula de
referência. No modo Desktop, abra o Konsole na pasta que contém o binário.

```sh
chmod +x teste-steamos
./teste-steamos
echo $?
```

Sucesso imprime OK: 1026 casos e retorna 0. O código 1 indica divergência
com a fórmula e 2 indica divergência com a rotina em assembly. O teste não
abre janela nem testa gráficos, áudio ou controles.

Para recompilar com Python 3, Clang e LLD, rode `sh build-linux.sh` na pasta
lab. Se ld.lld estiver fora do PATH, defina LLD com o caminho do executável.
O arquivo linux.S adapta o símbolo de demo.s para o Linux x86-64.

## Primeira rotina do pacote

A entrada 0xa9050 do índice corresponde à posição 0x102d80 no arquivo.
Os 12 bytes terminam em RET. MOV zera os 32 bits superiores de RAX e
duas instruções LEA calculam base + 24 × (1 + índice de 32 bits), módulo
2 elevado a 64. Não há leitura do endereço calculado. O uso no jogo é desconhecido.

Para reproduzir no Mac Intel, a partir de lab, com o PKG na pasta superior

```sh
python3 leaf.py ../*.pkg
clang -O2 leaf.c leaf.s leaf_check.c -o check-leaf
./check-leaf
sh build-linux.sh leaf
```

O gerador exige os 12 bytes já revisados. O build usa os arquivos gerados
e precisa de ld.lld no PATH ou da variável LLD. No SteamOS, copie somente
teste-rotina-steamos e rode no Konsole na pasta do arquivo

```sh
chmod +x teste-rotina-steamos
./teste-rotina-steamos
echo $?
```

Resultado esperado — OK: 100064 casos e código 0. São 64 combinações de
limites e 100000 pares pseudoaleatórios determinísticos. Código 1 indica
diferença da fórmula e 2 indica diferença da sequência original.

## Tradução em lote

Em um Mac Intel, na pasta lab, com Clang e ld.lld disponíveis

```sh
python3 batch.py ../*.pkg
clang -O2 batch_check.c batch.c batch.s -o check-batch
./check-batch
sh build-linux.sh batch
```

batch.json relaciona os IDs com os endereços. O analisador usa o próximo
início indexado como limite, admite intervalos de até 32 bytes e aceita
apenas os padrões completos definidos em batch.py. Os originais ficam em
batch.s e as traduções em batch.c. O teste usa uma área local de 256 bytes.
Para cada rotina são usados 256 preenchimentos uniformes, 1024 entradas
pseudoaleatórias e 256 valores dirigidos de -128 a 127 no campo lido.
Para SETcc, apenas AL é comparado. Os demais bits não são definidos pela
instrução. Nenhum teste reproduz o ambiente de memória do jogo.

No SteamOS, abra o Konsole na pasta que contém o novo binário.

```sh
chmod +x teste-lote-steamos
./teste-lote-steamos
echo $?
```

Sucesso imprime OK: lote validado e retorna 0. O retorno 2 indica divergência
e 3 indica que uma condição não produziu os dois valores possíveis.

## Saltos entre funções

Na pasta lab em Mac Intel, use Clang e ld.lld (ou defina LLD).

```sh
python3 chains.py ../*.pkg
clang -O2 chains_check.c chains.c chains.s batch.c batch.s -o check-pairs
./check-pairs
sh build-linux.sh chains
```

O gerador atualiza também o lote anterior. chains.json registra os endereços
virtuais e os bytes de cada origem. A referência assembly realoca o salto
E9 até a rotina do lote e preserva a leitura de ponteiro quando presente.
O teste compara o retorno com a tradução C usando dois blocos de 256 bytes
e 4096 casos por par. Ele não cobre chamadas CALL com retorno ao chamador,
ponteiros inválidos ou o espaço de endereços real do jogo.

No Konsole do SteamOS, na pasta do binário

```sh
chmod +x teste-pares-steamos
./teste-pares-steamos
echo $?
```

A saída esperada é OK: pares validados e código 0. Código 2 indica divergência.

## Chamada direta com retorno

Em Mac Intel, com Clang e LLD, dentro de lab

```sh
python3 calls.py ../*.pkg
clang -O2 calls_check.c calls.c calls.s batch.c batch.s -o check-calls
./check-calls
sh build-linux.sh calls
```

O gerador atualiza o lote e reconhece dois padrões de chamada E8 com
teste de ponteiro nulo e resultado booleano em AL. calls.json lista origens
e destinos. O assembly preserva o salto curto e realoca a chamada. Cada
chamador recebe 4098 casos em memória local, incluindo ponteiro nulo,
campo zero e cada um dos 64 bits isoladamente. O teste verifica tanto o
assembly quanto a tradução contra o valor esperado.

No Konsole, na pasta do binário

```sh
chmod +x teste-chamadas-steamos
./teste-chamadas-steamos
echo $?
```

A saída esperada é OK: chamadas validadas e código 0. Código 2 indica falha
na referência e 3 na tradução. O teste não inicializa o jogo.

## Memória virtual de teste

A partir de lab, com Clang e LLD, usando os arquivos já gerados

```sh
clang -O2 vm.c vm_check.c calls.c batch.c -o check-vm
./check-vm
sh build-linux.sh vm
```

vm.c usa os parâmetros de calls.inc para reproduzir os dois padrões de
chamada em um mapa de até 16 regiões com permissões individuais. Inicialize Memory com
zeros. Os buffers pertencem ao chamador e devem permanecer válidos.
As leituras de 1, 2, 4 ou 8 bytes usam ordem little-endian e precisam
caber numa só região. O teste compara os resultados com as traduções C
que usam ponteiros nativos. Os dados são sintéticos. vm_write permite escrita nas regiões marcadas com VM_W. vm_fetch apenas lê bytes de instruções. Não há execução nem emulação de páginas.

No Konsole, na pasta do binário

```sh
chmod +x teste-memoria-steamos
./teste-memoria-steamos
echo $?
```

Sucesso imprime OK: memoria validada e retorna 0. Em caso de falha,
o código indica a linha do CHECK em vm_check.c nesta versão.

## Carga de teste dos segmentos ELF

Na pasta lab, com Python 3, Clang e o pacote original na pasta superior, rode
`python3 load_check.py ../*.pkg`. O teste recalcula o mapa com elf_map.py,
abre o arquivo apenas para leitura e copia os cinco segmentos para buffers
privados. O deslocamento virtual de 0x100000000 foi escolhido para reservar
o endereço nulo. O carregador aplica as relocações relativas do prefixo DT_RELACOUNT. Os bits ELF X, W e R
controlam vm_fetch, vm_write e vm_read. O teste confere permissões, áreas
zeradas e os dez primeiros bytes da entrada, sem iniciar o jogo. O teste integrado abaixo interpreta apenas rotinas selecionadas.
O binário teste-memoria-steamos cobre apenas os testes sintéticos da VM.

## Pilha virtual e registradores

Na pasta lab, gere novamente as fatias se o pacote estiver disponível.
Os arquivos .inc já gerados permitem compilar sem o pacote.

```sh
python3 stack_data.py ../*.pkg
clang -O2 vm.c stack.c -o check-stack
./check-stack
sh build-linux.sh stack
```

stack.c interpreta um subconjunto de instruções das três origens de
calls.json e seus dois destinos. A pilha de 4096 bytes fica em uma região
sem permissão de execução. O teste limita cada caso a 32 instruções e
compara AL com vm_call. Verifica RSP, RBP, RIP e a profundidade máxima
da pilha. Não cobre outros registradores preservados, outras convenções
de chamada ou a inicialização do jogo.

A suíte Linux é distribuída em Legion-Go-S-testes.zip. Após recompilar
qualquer binário, atualize SHA256SUMS antes de gerar o ZIP novamente.

## Integração do carregador com a pilha

Rode `python3 load_check.py ../*.pkg` na pasta lab. A compilação com
LOADED_TEST usa os segmentos carregados em vez das fatias de stack_data.inc.
Cada uma das três rotinas é interpretada com 4098 entradas sintéticas nas
bases 0x100000000 e 0x400000000. Os saltos são relativos. Cada base usa uma cópia independente. As importações continuam pendentes. Um controle
negativo remove X dos descritores e exige que a interpretação falhe.

arena.h reserva blocos alinhados em uma região temporária de 1024 bytes.
Testes cobrem alinhamento, esgotamento e preservação do estado em caso de
erro. Não há liberação individual. O teste de pilha do ZIP continua usando
as cinco fatias pequenas sem precisar do arquivo PKG.

## Diagnóstico do ponto de entrada

Execute `python3 imports.py ../*.pkg` para gerar imports.json e
`python3 load_check.py ../*.pkg` para testar o trecho inicial. O inventário
usa as posições de sete instruções CALL verificadas nesta versão, cruza os
saltos PLT com as relocações e lê os identificadores dos símbolos. A contagem
de DT_NEEDED indica dependências declaradas. O inventário apenas conta as relocações. O carregador aplica as relativas.

O teste integrado interpreta dez instruções a partir de 0x80 com argumentos
sintéticos nas duas bases. Verifica os registradores, o endereço de retorno
0x99 e o destino 0x5252c20. Confere a instrução FF 25, que consulta o slot 0x72a9aa0
associado a bzQExy189ZI#8#6. Os endereços citados são relativos à base.
O modelo abaixo trata essa importação como _init_env. O teste independente
do SteamOS continua validando a pilha com as rotinas isoladas.

## Relocações relativas

Na pasta lab, rode `python3 imports.py ../*.pkg` para atualizar imports.json.
O campo undefined_rela contabiliza referências a símbolos indefinidos em
DT_RELA, separadamente das entradas de DT_JMPREL. Para testar a carga nas
duas bases, rode `python3 load_check.py ../*.pkg`. O carregador valida o
prefixo inteiro antes de escrever, soma a base ao adendo em memória privada
e relê cada palavra. A implementação é específica deste ELF x86-64, com
destinos alinhados em ordem crescente e adendos não negativos.

Para testar rejeições sem usar o PKG, compile e execute no Mac Intel

```sh
clang -O2 vm.c relative_check.c -o check-relative
./check-relative
```

## Identificação de importações

Execute `python3 imports.py ../*.pkg` para gerar bindings.json e imports.json.
O primeiro agrupa slots PLT e referências RELA pelo identificador completo.
O segundo resume as chamadas iniciais. O resolvedor cruza IDs de biblioteca
e módulo com os metadados locais e testa uma lista limitada de nomes da libc
por igualdade do NID. Um nome nulo indica ausência de correspondência.
Execute `python3 -m unittest test_resolver` para verificar esse comportamento.

O teste load_check.py compara o slot observado pelo interpretador com a
primeira chamada analisada e informa a importação simulada. Identificar o
nome não implementa a função, não altera a tabela nem chama a libc do Mac.

## Inicialização simulada no Mac

Rode `python3 load_check.py ../*.pkg`. O resolvedor fornece os slots de
_init_env, atexit e exit para startup.h. O modelo registra o ponteiro para
os argumentos sintéticos e assume sucesso. Não cria um ambiente real.
Os dois registros de atexit guardam um marcador e o endereço relativo
0x5257dc0. O encerramento é testado em uma cópia do estado, com código 7
e retirada dos registros em ordem inversa. Nenhum callback é executado.

O interpretador segue o desvio de 0x35 para 0x55 e a chamada indireta
em 0x72. Verifica o destino 0x1607b20 na tabela relocada e o retorno
0x74 na pilha. O teste continua até a primeira chamada de semáforo.
O binário de pilha do SteamOS é independente desse modelo.

## Primeiro inicializador

Em load_check.py, o trecho em 0x1607b20 define o byte em 0x79e3930.
A aquisição de __cxa_guard_acquire em 0x79e3938 é simulada para uma
única thread, sem concorrência ou liberação. O teste verifica o retorno
curto quando a marca já existe. No caminho inicial, confere o slot
0x72aa140 e os seis argumentos da chamada identificada pelo NID como
sceKernelCreateSema. A criação é simulada conforme descrito abaixo. O teste não cria recursos
no sistema e não considera a inicialização concluída.

## Semáforos virtuais

O modelo local mantém até 1024 contadores e usa identificadores sequenciais
de 64 bits. Suporta apenas os atributos e opções nulos observados. Não simula
concorrência. A espera sem saldo retorna SEM_WOULD_BLOCK sem suspender a
thread. Espera e sinalização são testadas isoladamente. Apenas criação
está ligada ao fluxo do pacote.

Execute `python3 load_check.py ../*.pkg` para conferir 257 pares de
identificadores, valores iniciais e limites. O teste para ao entrar em
0x1607330, com endereço de retorno 0x1607acb. Para testar sem o pacote

```sh
clang -O2 vm.c sema_check.c -o check-sema
./check-sema
sh build-linux.sh sema
```

O ZIP do Legion inclui o teste isolado como oitavo executável.

## Contador de tempo do processo

Em `LAB_UBSAN=1 python3 load_check.py ../*.pkg`, o compilador também verifica
comportamento indefinido. A rotina em 0x1607330 usa dois retornos simulados
de libkernel. timer_ops.h implementa somente as formas vetoriais observadas
nessa rotina. Sete frequências positivas cobrem valores baixos, altos e
arredondamento. O teste compara os bits do resultado com 1.0 / (double)hz,
confere a diferença de contadores sem sinal, a frequência e o retorno.
O último caso restaura o valor inicial do contador e usa 1 GHz sintético.
O interpretador para na entrada de 0x1605100. Não há relógio em tempo real
nem emulação geral de AVX. Esse teste integrado é local e depende do PKG.

## Laço de calibração

O teste integrado continua em 0x1605100. Com 1 GHz simulado, a rotina
calcula limites de 10000 e 100000 ciclos. No primeiro ensaio, o teste
alterna o bit de modo na RAM privada. No segundo, restaura o byte da imagem.
Cada PAUSE acrescenta 500 ciclos por escolha do teste. A única forma
simulada de sceKernelUsleep aceita 1 microssegundo e acrescenta 1000 ciclos.
Não há espera real. O modo de espera ativa percorre 16 e depois 32 pausas,
enquanto o outro modo faz 16 chamadas em uma rodada. O intervalo final
medido em cada modo é 16000 ciclos sintéticos. A validação para em 0x16051f2,
antes do próximo bloco vetorial. Não cobre o caminho acima do limite superior.

## Demonstração da inicialização no Mac

Abra Iniciar Demo.command na pasta superior. Mantenha o PKG e lab no
lugar. O executável lab/demo-inicio foi compilado para este Mac e usa o
mapa da versão local. Para recompilar use python3 build_demo.py dentro
de lab. Para executar sem o atalho, use ./demo-inicio ../*.pkg.

O atalho grava um relatório de texto na pasta lab. A demonstração lê o
arquivo em modo rb, carrega segmentos em memória privada e interpreta
somente o trecho estudado. Usa uma base, uma frequência virtual de 1 GHz
e o bit de calibração original. Termina em 0x1F5F2FC, sem tela de abertura,
áudio ou menu. Os serviços de sistema e argumentos iniciais são simulados.
Não requer instalar bibliotecas, não baixa conteúdo e não inclui o PKG.

## Demonstração gráfica para macOS

Abra Rayman - Demo.app na pasta do projeto. Mantenha o PKG original ao lado
do aplicativo. A janela carrega as imagens do próprio pacote e confere os
hashes SHA-256. O botão inicia o interpretador incluído no aplicativo.
O diagnóstico vem da saída do processo. Enter ou Espaço inicia de novo,
D alterna o painel, F alterna tela cheia e Esc fecha o painel ou a janela.
O relatório fica em lab/demo-visual-*.txt.

A tela é uma interface própria em AppKit. A execução interpretada termina
em 0x1F5F2FC. Não há renderização pelo motor, vídeo, áudio ou fase jogável.

Para recompilar, execute python3 build_demo.py e sh build_visual.sh em lab.
Para gerar as duas capturas sem abrir a janela principal, execute na raiz
`"./Rayman - Demo.app/Contents/MacOS/VisualBoot" --preview`.

## Bloco recompilado da calibração

O fluxo de carga gera calibration_end.inc com compile_calibration.py.
A tradução é específica das 41 instruções entre 0x16051F2 e 0x160528E,
inclusive. O restante do caminho continua interpretado. Para validar,
rode `LAB_UBSAN=1 python3 load_check.py ../*.pkg`. Cada modo testa
4096 entradas contra uma referência inteira e rejeita divisão por zero.
O bloco grava a máscara em 0x743D828, restaura a pilha e retorna a
0x1607AD0. O interpretador segue até 0x1CF7570. A demo usa o modo
original e não executa os ensaios de variação.

## Oitava etapa da demo

compile_objects.py percorre os destinos diretos e gera objects.inc para
21 blocos com 190 instruções distintas. O fluxo começa em 0x1CF7570,
inicializa quatro registros e preenche duas áreas de 6168 bytes usando
vm_fill como implementação local de memset. A demo para ao entrar em
0x1F5F2FC, antes da primeira instrução desse destino. O tradutor atende
somente aos padrões revisados e não preserva flags sem uso neste trecho.

Para repetir a validação, rode `LAB_UBSAN=1 python3 load_check.py ../*.pkg`.
O teste compara 52480 bytes com um buffer de referência, incluindo lacunas
e margens, e rejeita escritas sem permissão ou fora da região. Os dois modos
de calibração usam cópias independentes da pilha de entrada.

O trecho de 0x1F62CD0 inicializa mais 13 registros separados por 64 bytes.
A rotina 0x1CE6F00 grava um campo de 4 bytes a cada 16 bytes em 2011
iterações. O teste verifica os bytes preservados e o endereço de retorno
na pilha, 56 bytes acima do RSP ao alcançar 0x1F5F2FC. O tradutor ainda
depende dos limites de bloco revisados para esta versão do pacote.

## Avanço local após a demo de 0x1F5F2FC

A versão de terminal dos testes alcança 0x1F5F945. O gerador reconhece
23 blocos com 391 instruções. A sequência de 192 gravações de YMM0
vira um laço após conferir a ordem de todos os deslocamentos. O teste
compara 66816 bytes, incluindo os 1536 campos de 32 bits preenchidos com
3 e os espaços não modificados. O aplicativo instalado permanece na versão
anterior até a próxima compilação da demo.

## Tabela de tamanhos em 0x1F62FB0

O teste de terminal agora alcança 0x205DAC0 com 26 blocos e 433 instruções
na etapa de memória. A validação confere os 13 valores de 1 a 256, as
marcas de comparação e três endereços de retorno. O argumento 0x200410000
é apenas um valor observado em RDI. A função de destino ainda não foi
executada. O aplicativo instalado permanece na versão anterior.

## Consulta da tabela em 0x205DAC0

Execute `LAB_UBSAN=1 python3 load_check.py ../*.pkg`. O teste local
traduz sete blocos adicionais em pool.inc. Com o estado atual da VM,
o contador em 0x7A422E8 vale zero. O trecho grava 2 em 0x7A42468 e
para antes da chamada indireta em 0x205E6EE. O campo 0x7A42460 contém
zero. A VM não executa a chamada e não fornece um retorno fictício.
Três testes isolados cobrem contador positivo, trava ocupada e código
anterior já definido. CMPXCHG é modelado apenas em uma thread.

Uma referência em 0x72ADA10 aponta para 0x205E3E0, que acessa a tabela.
Ainda falta determinar quando essa rotina roda e quem fornece o callback.
Essa verificação pertence ao teste local, sem mudança na demo instalada.

## Rastreamento dos parâmetros do processo

O teste integrado verifica as cinco chamadas ou saltos de 0x205E3E0 para
0x16042B0. As escritas de quatro bytes em registros espaçados de 80 bytes
não preenchem o contador de deslocamento 40 nem o callback de 0x7A42460.
init_trace.h segue os ponteiros relocados em 0x72B1438, 0x6680050 e
0x6680138 até 0x5010. O salto para 0x205DD40 recebe 160 em EDI. A leitura
em 0x205DD63 depende da importação de dados __stack_chk_guard. Esse
rastreamento verifica metadados e instruções sem mudar a ordem de execução.
A associação dessa rotina com a preparação da tabela é uma hipótese.

## Ensaio de pré-inicialização em memória separada

O teste LAB_UBSAN=1 python3 load_check.py ../*.pkg inclui uma sonda
local em preinit.h. A sonda modela a importação de dados e a memória
local da thread com buffers sintéticos. compile_preinit.py traduz as
gravações constantes entre 0x205DD81 e 0x205DEA3 (fim exclusivo).
O primeiro contador recebe 1048576. A tabela de blocos em +24 continua
sem endereço na parada antes de sceKernelGetDirectMemorySize.
O tamanho da memória direta não foi simulado. Nenhuma escrita do ensaio
é transferida ao fluxo principal, que continua parando em 0x205E6EE.

## Modelo isolado de memória direta

Em `LAB_UBSAN=1 python3 load_check.py ../*.pkg`, direct_probe.h confere
os destinos das chamadas e reproduz parte dos cálculos de 0x205DEAB e
das escritas de 0x205CE00. As capacidades de 4, 8 e 12 GiB são entradas
de teste. A VM cria apenas os metadados, respectivamente 14, 15 e 16 MiB.
O endereço 0x6000000000 é virtual. A primeira faixa livre é dividida com
um pedido alinhado de 131137 blocos de 64 KiB. O teste rejeita pedidos
desalinhados e grandes demais, e verifica os dois marcadores da divisão.
Não há mapeamento físico dos blocos, suporte a fragmentação, sincronização
real ou execução completa do inicializador. Cada ensaio descarta a cópia
privada. O fluxo principal permanece separado.
