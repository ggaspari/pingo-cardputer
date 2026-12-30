# Pingo no Cardputer

Digite no teclado do M5Stack Cardputer, aperte **enter** e o próprio ESP32-S3 fala, em português do Brasil ou em inglês. Sem rede, sem cartão e sem PSRAM. A voz é a do [Pingo edge](https://github.com/SemFence/pingo-ptbr-edge), da SemFence, com os mesmos modelos da pasta `web/` de lá.

Um só firmware serve para o Cardputer original e para o ADV: a placa é descoberta ao ligar.

| Digitando, com o `~` à espera da letra | Falando |
|---|---|
| ![Texto na tela com o til em destaque](docs/telas/digitando.png) | ![Frase em cinza e a barra de andamento](docs/telas/falando.png) |
| **Em inglês, voz masculina, 1,2x** | **Ajuda (`fn` + `H`)** |
| ![Frase em inglês sendo falada](docs/telas/ingles.png) | ![Lista de teclas](docs/telas/ajuda.png) |

As telas são geradas pelo código de desenho do firmware (`tools/gera_telas.sh`); não são fotos.

## Gravar

O arquivo é [`dist/pingo-cardputer.bin`](dist/pingo-cardputer.bin). Baixe-o para o PC pelo botão de download do GitHub (enquanto o repositório for privado, é preciso entrar na conta). O mesmo arquivo serve para todos os jeitos abaixo.

### Pelo M5Launcher, usando o PC

O [M5Launcher](https://github.com/bmorcelli/Launcher) fica no Cardputer e guarda vários programas; o Pingo entra como mais um. Passos conferidos no código da versão 3.1/3.2 dele, ainda não numa placa.

**1. Instale o M5Launcher** (pule se já tiver). Isto apaga o que estiver no Cardputer.

1. Desligue o Cardputer, segure **G0**, ligue o cabo USB no PC e solte.
2. No Chrome ou no Edge, abra o [Launcher Flasher](https://bmorcelli.github.io/Launcher/), escolha **M5Stack Cardputer** (vale também para o ADV) e instale pela porta USB.
3. Desligue e ligue de novo.

**2. Mande o Pingo pelo navegador, sem cartão SD**

1. Ligue o Cardputer e aperte **enter** na tela inicial do Launcher para abrir o menu. As setas são `;` `.` `,` `/`, e `` ` `` volta.
2. Entre em **WUI** e escolha a rede:
   - **my Network**: o Cardputer entra no seu Wi-Fi, o mesmo do PC;
   - **AP mode**: ele cria a rede `Launcher`; conecte o PC nela.
3. No PC, abra no navegador o endereço IP que aparece na tela do Cardputer, com `http://` na frente.
4. Entre com usuário `admin` e senha `launcher`, se você não os trocou.
5. Clique em **OTA**, escolha `pingo-cardputer.bin`, espere a análise do arquivo e confirme a instalação.
6. Quando a página mostrar `Instalation Complete, Restart your device!`, desligue e ligue o Cardputer.

**Ou pelo cartão SD** (FAT32, de preferência até 32 GB)

1. No PC, copie `pingo-cardputer.bin` para o cartão e ponha o cartão no Cardputer.
2. No Launcher, abra **SD**, escolha o arquivo e depois **Install**.

**3. Abrir e trocar de programa**

- Ao ligar, espere: o Launcher abre o programa instalado. Se houver vários, aperte o número dele na tela inicial.
- Para voltar ao Launcher, desligue, ligue e aperte **enter** na tela inicial.
- Se faltar espaço, apague um programa antigo pelo menu do Launcher. O Pingo ocupa 1,2 MB.
- Para atualizar, repita o passo 2 com o arquivo novo, de mesmo nome.

### Pelo M5Burner

O M5Burner só grava o que está nos servidores da M5Stack. Para usá-lo com este arquivo seria preciso enviar o `.bin` para lá:

1. entrar com a conta M5Stack e abrir **USER CUSTOM** > **Publish**;
2. preencher nome, versão e aparelho (Cardputer), escolher `pingo-cardputer.bin` e clicar em **Upload**;
3. clicar em **Share** para receber um código; quem o tiver grava com **Share Burn**. O botão **Publish** torna o firmware público.

Estes passos são da [documentação da M5Stack](https://docs.m5stack.com/en/uiflow/m5burner/publish) para o programa de computador, que, segundo um [aviso mostrado nele](https://dev.classmethod.jp/en/articles/web-m5burner/), sai do ar em 1º/1/2027 e dá lugar à versão web. Este firmware ainda não foi enviado para lá. Para um arquivo que já está no PC, o caminho abaixo é mais curto.

### Direto pela USB, sem o Launcher

Apaga o que estiver no Cardputer, inclusive o Launcher.

1. Desligue o Cardputer, segure **G0**, ligue o cabo USB e solte.
2. `esptool.py --chip esp32s3 write_flash 0x0 dist/pingo-cardputer.bin`, ou pelo navegador (Chrome/Edge) em <https://espressif.github.io/esptool-js/>, com o endereço `0x0`.
3. Desligue e ligue de novo.

## Teclas

| Tecla | O que faz |
|---|---|
| `enter`, ou o botão G0 | fala; durante a fala, recomeça |
| `fn` + `` ` `` (esc) | para a fala; parado, apaga tudo |
| `tab` | voz feminina / masculina |
| `fn` + `L` | português / inglês |
| `fn` + `-` `=` | volume, de 0 a 10 |
| `fn` + `[` `]` | velocidade, de 0,5x a 2,0x |
| `fn` + `;` `.` | frases já faladas (as 8 últimas, até desligar) |
| `fn` + `,` `/` | move o cursor |
| `fn` + apagar | apaga uma palavra |
| `fn` + `H` | ajuda na tela |

Depois de falar, a frase fica cinza: a próxima letra começa outra. Voz, idioma, velocidade e volume ficam guardados.

### Acentos

O modelo lê direto das letras: "esta" e "está" soam diferentes, então vale acentuar. Há dois jeitos:

- **Antes da letra**, como no teclado US-internacional: `'` `a` = á, `~` `a` = ã, `^` `e` = ê, `` ` `` `a` = à, `'` `c` = ç. O sinal seguido de espaço (ou repetido) sai sozinho. Só em português; em inglês o `'` é apóstrofo.
- **Depois da letra**, com `alt`: a → á → ã → â → à, c → ç, u → ú → ü.

Números, horas, datas, R$ e % são lidos por extenso. Cabem 240 letras.

## Como funciona

| Onde | O quê |
|---|---|
| núcleo 1 | leitura do texto e vocoder |
| núcleo 0 | decoder (tarefa do próprio motor), teclado, tela e alto-falante |
| `main/app.c`, `teclas.c`, `tela.c` | editor, teclado e tela em C portável |
| `main/hal_cardputer.cpp` | a placa: M5Unified, matriz de teclas do original e TCA8418 do ADV |
| `components/` | os dois idiomas no mesmo firmware (do instalador do Pingo) |
| `third_party/pingo/` | motor e pesos originais, sem alterações; `tools/atualiza_pingo.sh` os renova |

A cada frase, a porta USB mostra uma linha `FALA` com a velocidade (`2.00x` = o dobro do tempo real), o tempo até o primeiro som, a RAM livre e `falhas`: quantas vezes o som ficou sem dados. O certo é `falhas=0`.

## Compilar e testar

Precisa do ESP-IDF 5.5 em `~/esp/esp-idf` ou em `IDF_PATH`.

```bash
tools/compila.sh                # dist/pingo-cardputer.bin
tests/roda.sh                   # editor, acentos, teclado e telas, no PC
tools/gera_telas.sh             # refaz as telas deste README
tools/compila.sh emu && . ~/esp/esp-idf/export.sh && python tools/testa_qemu.py
```

O último roda o programa num ESP32-S3 emulado, com um roteiro de teclas, e compara o áudio com o do motor de PC.

Num Cardputer original, a versão 1.0.0 ligou e desenhou, mas com a tela girada 90°; a 1.0.1 corrige isso. **Teclado, alto-falante e velocidade ainda não foram confirmados na placa**, e o ADV não foi testado.

## Licença

Só para **uso não comercial**. O Pingo edge é da SemFence (Gustavo Toledo): código em [PolyForm Noncommercial 1.0.0](third_party/pingo/LICENSE-CODE.md), pesos em [CC BY-NC 4.0](third_party/pingo/LICENSES/CC-BY-NC-4.0.txt). Este firmware contém os dois, então segue as mesmas condições; uso comercial exige autorização da [SemFence](https://semfence.com).

Required Notice: Copyright 2026 SemFence (https://semfence.com)

Também usa ESP-IDF (Apache-2.0), M5Unified e M5GFX (MIT; M5GFX inclui partes com licenças próprias), o mapa de teclas da biblioteca M5Cardputer (MIT) e a fonte [DejaVu Sans Mono](third_party/pingo/LICENSES/DejaVu-Sans-Mono.txt).
