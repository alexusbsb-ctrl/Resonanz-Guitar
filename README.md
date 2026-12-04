# Resonanz Steel

**Violão de aço de modelagem física (physical modelling) em VST3 — Windows x64.**

Resonanz Steel não usa samples. Cada nota nasce de um modelo de corda em
guia-de-onda digital excitado por um gesto de palheta, e o som irradiado vem de
um modelo modal do corpo. Oito timbres de fábrica recriam vozes de violões
Martin e Taylor — quatro de cada — indo do dreadnought de jacarandá ao pequeno
GS Mini.

O projeto compila **VST3 + Standalone para Windows** via CMake e GitHub Actions,
sem dependências externas além do JUCE (baixado automaticamente no configure).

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
| Linha de atraso | buffer circular + interpolação de Lagrange de 3ª ordem | afinação precisa, sem degraus |
| Filtro de laço | passa-baixas de 1 polo | amortecimento dependente da frequência |
| Dispersão | all-pass de 1ª ordem | inarmonicidade de cordas de aço |
| Decaimento | `loopGain` derivado do T60 pedido | decaimento musical, não arbitrário |
| Compensação de fase | atraso do filtro e do all-pass subtraídos do comprimento | a nota não desafina |
| Excitação | triângulo + suavização + ruído de palheta | posição e dureza mudam o timbre |
| Liberação | multiplicador de decaimento por amostra | note-off abafa como o dedo |

### Corpo (`Source/dsp/GuitarBody.h`)

12 ressonâncias (modo Helmholtz ~102 Hz, pranchas, modos estruturais até
~2,2 kHz), cada uma um band-pass RBJ com Q, ganho e pan próprios. O controle
**Body Size** agora varre uma faixa larga (0,70×–1,30× nas frequências e
0,65×–1,35× nos Qs): é o que separa um GS Mini de um D-28, e não apenas um EQ.

### Ressonância simpática

Uma segunda fileira de 6 cordas passivas é excitada pela ponte. É um caminho
**feed-forward**: a saída nunca volta para as cordas tocadas. Fisicamente é a
reação desprezível da ponte sobre a corda dedilhada e, principalmente,
**incondicionalmente estável** — mesmo com T60 de 20 s. A primeira versão com
realimentação cruzada entre as 6 cordas explodia, porque o Q alto do ressonador
vencia o ganho de acoplamento.

### Espaço (`Source/dsp/Reverb.h`)

Reverb Schroeder/Freeverb (8 combs + 4 all-passes por canal), offset estéreo.

---

## 2. Os oito timbres de fábrica

| # | Preset | Caráter |
|---|---|---|
| 1 | **Martin D-28** | dreadnought de jacarandá: graves profundos, médios recuados, cauda longa |
| 2 | **Martin D-18** | dreadnought de mogno: mais seco e direto, ataque forte, menos "bloom" |
| 3 | **Martin 000-28** | corpo pequeno de jacarandá: equilibrado, Dedilhado, resposta rápida |
| 4 | **Martin OM-28** | escala longa e corpo 000: brilho no ataque, ótimo para fingerstyle |
| 5 | **Taylor 814ce** | Grand Auditorium de jacarandá: moderno, brilhante, estéreo amplo |
| 6 | **Taylor 514ce** | cedar/mogno: quente e escuro, compressão suave, dedilhados macios |
| 7 | **Taylor 314ce** | sapeli/spruce: médios presentes, palhetada pop/rock |
| 8 | **Taylor GS Mini** | corpo pequeno e escala curta: focado, punching, pouco grave |

Os presets mudam **body size, damping, brightness, inharmonicity, posição e
dureza da palheta, sympathetic, drive, width e room** — não são apenas curvas de
EQ. Medições de centroide espectral no render de teste vão de ~423 Hz (514ce) a
~589 Hz (814ce), com proporção de graves entre 24% (GS Mini) e 37% (514ce).

> Martin e Taylor são marcas de seus respectivos proprietários. Os nomes aqui
> descrevem apenas o caráter sonoro homenageado; este projeto não tem qualquer
> vínculo, patrocínio ou licença dessas empresas. Para uso comercial, renomeie
> os presets ou obtenha autorização dos titulares.

---

## 3. Compilar

### Localmente (Windows)

```powershell
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
```

Saída:

* `build\ResonanzSteel_artefacts\Release\VST3\Resonanz Steel.vst3`
* `build\ResonanzSteel_artefacts\Release\Standalone\Resonanz Steel.exe`

Requisitos: CMake ≥ 3.22, Visual Studio 2022 (workload "Desktop development
with C++"). O primeiro configure baixa o JUCE 7.0.12 (~1 min).

### No GitHub

1. Crie o repositório e envie o projeto.
2. **Actions → Build VST3 → Run workflow**.
3. Baixe **Resonanz-Steel-Windows-VST3** em **Artifacts**.

O workflow compila o VST3 e o Standalone, e em seguida roda um teste de
regressão de DSP: renderiza um WAV e falha se a saída não for finita, audível ou
se estiver clipando. Nada de build para macOS/Linux.

### Sem plugin host (só o DSP)

```powershell
cmake -B build -DRESONANZ_BUILD_TOOLS=ON
cmake --build build --config Release
.\build\Release\ResonanzOffline.exe demo.wav
```

Renderiza 8 s (arpejo + acorde) com exatamente o mesmo código de DSP do plugin.

---

## 4. Uso

* **Notas MIDI** escolhem a corda fisicamente coerente (menor traste), conforme
  afinação e capo. A altura vem sempre da nota MIDI.
* **Acordes**: notas do mesmo bloco são ordenadas por altura e distribuídas com
  o **Strum Spread** (palhetada para baixo), inclusive atravessando blocos de
  áudio. Nota isolada não sofre atraso.
* **Sustain (CC64)** segura as cordas; ao soltar, abafa só as teclas soltas.
* **Pitch bend** ±2 semitons em todas as cordas.
* **Mod wheel (CC1)** no máximo abafa as cordas.
* **Program change** carrega os 8 presets.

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
| Body Size | 0–1 | GS Mini → dreadnought |
| Sympathetic | 0–1 | cordas passivas |
| Drive | 0–1 | saturação da prancha/pré-amp |
| Width | 0–1 | abertura estéreo |
| Room | 0–1 | reverb |
| Strum Spread | 0–60 ms | palhetada de acordes |
| Velocity | 0–1 | curva de velocidade |
| Output | -24…+6 dB | ganho |

---

## 5. Estrutura

```
CMakeLists.txt
Source/
  PluginProcessor.{h,cpp}   host, MIDI, vozes, strum, presets
  PluginEditor.{h,cpp}      UI (LnF próprio, cordas animadas, teclado)
  Parameters.h              IDs + layout do APVTS
  dsp/GuitarString.h        corda (waveguide)
  dsp/GuitarBody.h          corpo modal
  dsp/Reverb.h              reverb
tools/offline_render.cpp    renderizador WAV sem JUCE
.github/workflows/build.yml CI Windows + teste de DSP
```

---

## 6. Decisões de engenharia

* **DSP em C++ puro.** `Source/dsp/*` não inclui JUCE, então o modelo compila e
  é testado em qualquer lugar, inclusive no CI.
* **Sem alocação no áudio.** Buffers são alocados em `prepareToPlay`; triggers
  de strum usam array fixo e fila que sobrevive entre blocos.
* **Estabilidade primeiro.** Todo laço tem ganho < 1; a ressonância simpática é
  feed-forward de propósito.
* **Anti-denormal e saturação suave** (`tanh` com ganho unitário para sinais
  pequenos) evitam estalos e clipping.
* **`getTailLengthSeconds = 20`** para o host não cortar o decay.
* **Program change fora da thread de áudio** via `AsyncUpdater`.

---

## 7. Licença e JUCE

Distribuído sob **GPL-3.0-or-later** (veja `LICENSE`), porque o JUCE 7 é
licenciado sob AGPLv3/GPLv3 ou licença comercial. Para publicar um produto
**fechado**, é necessário comprar a licença comercial do JUCE
(https://juce.com/join) e remover a splash screen com
`JUCE_DISPLAY_SPLASH_SCREEN=0` — permitido apenas com licença.

O modelo DSP em `Source/dsp/` não depende do JUCE e pode ser reutilizado sob os
termos da GPL ou de uma licença separada do autor.
