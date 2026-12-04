# Luthier

**Violão acústico de modelagem física (physical modelling) em VST3.**

Luthier não usa samples. Cada nota é sintetizada por um modelo de corda em
guia-de-onda digital (digital waveguide) excitado por um gesto de palheta, e o
som irradiado por um modelo modal do corpo do instrumento. O resultado é um
violão que responde de verdade a dinâmica, posição da palheta e afinação — sem
"velocidade trocando de sample".

O projeto compila VST3 + Standalone para **Windows, macOS (universal) e Linux**
via GitHub Actions, sem nenhuma dependência externa além do JUCE (baixado
automaticamente pelo CMake).

---

## 1. O modelo físico

```
                      ┌────────────── excitação (palheta) ──────────────┐
                      ▼                                                 │
  MIDI ──► corda ─► atraso fracionário ─► filtro de laço ─► dispersão ─► ganho ─┐
                      ▲                                                          │
                      └──────────────────────────────────────────────────────────┘
                                          │
                                          ▼
                          corpo modal (12 ressonâncias)  ──►  saturação  ──►  room
```

### Corda (`Source/dsp/GuitarString.h`)

| Elemento | Implementação | Por quê |
|---|---|---|
| Linha de atraso | buffer circular + interpolação de Lagrange de 3ª ordem | afinação precisa e sem "degraus" |
| Filtro de laço | passa-baixas de 1 polo | amortecimento dependente da frequência (brilho) |
| Dispersão | all-pass de 1ª ordem | inarmonicidade real de cordas de aço/nylon |
| Decaimento | `loopGain` derivado do T60 pedido | decaimento musical, não arbitrário |
| Compensação de fase | atraso de fase do filtro e do all-pass são subtraídos do comprimento | a nota não desafina |
| Excitação | forma triangular + suavização + ruído de palheta | posição da palheta e dureza mudam o timbre |
| Liberação | multiplicador de decaimento por amostra | note-off abafa como o dedo levantando |

### Corpo (`Source/dsp/GuitarBody.h`)

12 ressonâncias (modo Helmholtz ~102 Hz, pranchas, modos estruturais até
~2,2 kHz), cada uma um band-pass RBJ com Q, ganho e posição estéreo próprios.
O controle **Body Size** desloca as frequências e altera os Qs, indo de um
parlour pequeno a um corpo grande de jacarandá.

### Ressonância simpática (`sympatheticStrings`)

Uma segunda fileira de 6 cordas passivas é excitada pelo sinal da ponte. É um
caminho **feed-forward**: a saída delas nunca volta para as cordas tocadas. Isso
é fisicamente plausível (a reação da ponte sobre a corda dedilhada é ínfima) e,
principalmente, **incondicionalmente estável** — mesmo com decaimento de 20 s.
A primeira versão com realimentação cruzada entre as 6 cordas explodia: a
amplificação do ressonador (Q alto) vencia o ganho de acoplamento.

### Espaço (`Source/dsp/Reverb.h`)

Reverb Schroeder/Freeverb (8 combs + 4 all-passes por canal) com offset estéreo.

---

## 2. Compilar

### Localmente

```bash
git clone https://github.com/SEU-USUARIO/luthier.git
cd luthier
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Saída:

* `build/Luthier_artefacts/Release/VST3/Luthier.vst3`
* `build/Luthier_artefacts/Release/Standalone/Luthier` (ou `.app` / `.exe`)

Requisitos: CMake ≥ 3.22 e um compilador C++17. No Linux:

```bash
sudo apt install libasound2-dev libx11-dev libxext-dev libxrandr-dev \
  libxinerama-dev libxcursor-dev libfreetype6-dev libglu1-mesa-dev
```

> O primeiro configure baixa o JUCE 7.0.12 (~1 min).

### No GitHub

1. Crie o repositório e envie o projeto.
2. Vá em **Actions → Build VST3 → Run workflow**.
3. Baixe o artefato do sistema desejado em **Artifacts**.

A matriz compila Linux, macOS universal (x86_64 + arm64) e Windows. Também há
um job que renderiza um WAV de teste e verifica se o DSP produziu áudio finito e
audível — regressão de DSP de graça em cada push.

### Sem plugin host (só o DSP)

```bash
cmake -B build -DLUTHIER_BUILD_TOOLS=ON
cmake --build build --config Release
./build/LuthierOffline demo.wav
```

Renderiza 8 s (arpejo + acorde) usando exatamente o mesmo código de DSP do
plugin. Útil para audição rápida e para depurar sem DAW.

---

## 3. Uso

* **Notas MIDI** escolhem a corda fisicamente coerente (menor traste), conforme
  a afinação e o capo selecionados. A altura vem sempre da nota MIDI.
* **Acordes**: notas do mesmo bloco são ordenadas por altura e distribuídas com
  o **Strum Spread** (palhetada para baixo). Uma nota isolada não sofre atraso.
* **Sustain (CC64)** segura as cordas; ao soltar, só abafa as teclas já soltas.
* **Pitch bend** ±2 semitons em todas as cordas.
* **Mod wheel (CC1)** no máximo abafa as cordas (efeito de abafamento).
* **Program change** carrega os 6 presets de fábrica.

### Parâmetros

| Parâmetro | Faixa | Função |
|---|---|---|
| Tuning | 6 afinações | padrão, Drop D, DADGAD, Open G, Open D, Eb |
| Capo | 0–7 | desloca o mapa de cordas/trastes |
| Pick Position | 0,02–0,48 | ponto de excitação (comb filtering natural) |
| Pick Hardness | 0–1 | dedo macio → palheta dura |
| String Decay | 1,5–20 s | T60 do laço |
| Brightness | 0–1 | amortecimento dos parciais altos |
| Inharmonicity | 0–1 | rigidez da corda (dispersão) |
| Body | 0–1 | mistura seco/corpo |
| Body Size | 0–1 | parlour → dreadnought |
| Sympathetic | 0–1 | cordas passivas |
| Drive | 0–1 | saturação da prancha/pré-amp |
| Width | 0–1 | abertura estéreo |
| Room | 0–1 | reverb |
| Strum Spread | 0–60 ms | palhetada de acordes |
| Velocity | 0–1 | curva de velocidade |
| Output | -24…+6 dB | ganho |

---

## 4. Estrutura

```
CMakeLists.txt
Source/
  PluginProcessor.{h,cpp}   host, MIDI, vozes, mistura
  PluginEditor.{h,cpp}      UI (LnF próprio, cordas animadas, teclado)
  Parameters.h              IDs + layout do APVTS
  dsp/GuitarString.h        corda (waveguide)
  dsp/GuitarBody.h          corpo modal
  dsp/Reverb.h              reverb
tools/offline_render.cpp    renderizador WAV sem JUCE
.github/workflows/build.yml CI (3 SOs + teste de DSP)
```

---

## 5. Decisões de engenharia

* **DSP em C++ puro.** `Source/dsp/*` não inclui JUCE. Isso permite compilar e
  testar o modelo em qualquer lugar (inclusive no job de CI) e manter o
  processador focado em MIDI/vozes.
* **Sem alocação no áudio.** Buffers são alocados em `prepareToPlay`; o
  `processBlock` só faz aritmética. Triggers de strum usam um array fixo.
* **Estabilidade primeiro.** Todo laço de realimentação tem ganho < 1 e filtros
  passivos; a ressonância simpática é feed-forward de propósito.
* **Anti-denormal e saturação suave** (`tanh` com ganho unitário para sinais
  pequenos) evitam estalos e clipping digital.
* **`getTailLengthSeconds = 20`** para o host não cortar o decay.

### Se for evoluir

1. **Acoplamento corpo→corda** com ganho dependente da energia (mais realista,
   exige análise de estabilidade).
2. **Modelo de palheta com atrito** (stick-slip) para ataques muito fortes.
3. **Microfonação dupla** (captador + microfone) com blend.
4. **MPE / note expression** para bends por corda.
5. **Testes de regressão espectrais** comparando FFT do render offline.

---

## 6. Licença e JUCE

Este projeto é distribuído sob **GPL-3.0-or-later** (veja `LICENSE`), porque o
JUCE 7 é licenciado sob AGPLv3/GPLv3 ou licença comercial. Para publicar um
produto **fechado**, é necessário comprar a licença comercial do JUCE
(https://juce.com/join) e remover a splash screen com
`JUCE_DISPLAY_SPLASH_SCREEN=0` — que só é permitido com licença.

O modelo DSP em si (arquivos em `Source/dsp/`) não depende do JUCE e pode ser
reutilizado sob os termos da GPL ou de uma licença separada do autor.

---

Feito com cuidado por quem já passou tempo demais ouvindo uma corda virtual
desafinar.
