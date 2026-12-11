# espnow-guitar-transmitter

Transmissor digital sem fio para guitarra feito com um par de **ESP32-C3**, com foco em **latência baixa** (meta de 5 a 10 ms).

> Status: ideia / planejamento. Ainda não há firmware nem hardware montado.

## Visão geral

O transmissor fica preso na guitarra: digitaliza o sinal, monta pacotes de áudio e envia pelo rádio de 2,4 GHz. O receptor fica junto do amplificador ou da pedaleira: recebe os pacotes, reconstrói o áudio e entrega num jack P10.

```
TRANSMISSOR (na guitarra)
Guitarra -> Buffer de entrada -> ADC I2S -> ESP32-C3
            (TL072, 1 MΩ)        (PCM1808)   (pacotes a 32 kHz)
                                                  |
                                                  |  rádio 2,4 GHz
                                                  |  broadcast, criptografado (AES-CTR)
                                                  v
RECEPTOR (junto ao amplificador)
Amp/pedaleira <- Saída P10 <- DAC I2S <- ESP32-C3
                  (nível de     (PCM5102A)  (buffer de 2 a 3 pacotes)
                   linha)
```

## Decisões tomadas

- **Microcontrolador:** ESP32-C3 nos dois lados (um núcleo só, RISC-V a 160 MHz). Se rádio e áudio disputarem demais o processador, o plano B é o ESP32-S3, que tem dois núcleos.
- **Conversores externos por I2S:** o ADC e o DAC internos do ESP32 são ruins para áudio.
  - ADC: **PCM1808** (24 bits). Precisa de clock mestre (MCLK), que o C3 gera pelo I2S. Alternativa: CS5343.
  - DAC: **PCM5102A**, que gera o próprio clock.
- **Entrada de alta impedância:** buffer com **TL072** (ou JFET) com cerca de 1 MΩ antes do ADC.
- **Taxa de amostragem inicial:** 32 kHz, mono, para dar folga ao C3. Subir para 48 kHz se sobrar processamento.
- **Transporte:** pacotes em **broadcast, sem ACK e sem reenvio**. Um pacote atrasado não serve para áudio, e os reenvios do unicast causam picos de atraso. O receptor descarta pacotes que não venham do MAC do transmissor.
- **Protocolo:** começar com ESP-NOW em broadcast. Opção futura: protocolo próprio com quadros 802.11 brutos (`esp_wifi_80211_tx` + modo promíscuo), com número de sequência próprio e redundância contra perda.
- **Criptografia: mantida.** AES-CTR feito no próprio C3 (AES por hardware), aplicado no broadcast. O custo é de poucos microssegundos por pacote, desprezível perto dos milissegundos do buffer. (A criptografia nativa do ESP-NOW só funciona em unicast, por isso a escolha do AES-CTR próprio.)

## Orçamento de latência (estimativa)

| Etapa | Tempo aproximado |
|---|---|
| Pacote de áudio (ex.: 80 amostras a 32 kHz) | 2,5 ms |
| Buffer de jitter no receptor (2 a 3 pacotes) | 3 a 5 ms |
| Rádio, ADC, DAC e criptografia | < 1 ms |
| **Total** | **cerca de 5 a 10 ms** |

Para comparação, sistemas comerciais (Boss, Line 6) ficam por volta de 2 a 3 ms. Abaixo de uns 10 ms a maioria dos guitarristas não percebe atraso.

## Pontos de atenção

- **Alimentação:** bateria (LiPo 1S) com regulador de 3,3 V de baixo ruído em cada lado. A parte analógica precisa de alimentação filtrada e separada do rádio, senão aparece chiado. O PCM1808 usa 5 V no lado analógico.
- **Clocks diferentes:** os dois ESP32 nunca rodam exatamente na mesma frequência, então o buffer do receptor esvazia ou transborda aos poucos. Solução: reamostragem adaptativa leve, ou descartar/duplicar uma amostra de vez em quando.
- **Perda de pacotes:** não há tempo para retransmitir. Repetir a última amostra ou fazer um fade quando faltar um pacote, para evitar estalos.
- **Interferência em 2,4 GHz:** fixar um canal Wi-Fi pouco usado e não conectar os ESP32 a nenhuma rede.
- **Taxa do rádio:** na taxa padrão do ESP-NOW (1 Mbps), 48 kHz/16 bits fica no limite. Subir a taxa de PHY (`esp_now_set_peer_rate_config` ou `esp_wifi_config_espnow_rate`, conforme a versão do ESP-IDF).

## Materiais

Veja [docs/lista-de-materiais.md](docs/lista-de-materiais.md).
