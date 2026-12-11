# Lista de materiais

Levantamento de 11/12/2026. Os preços mudam com frequência; servem só como referência.

Plano: comprar tudo na China (AliExpress), num pedido de até **US$ 50** dentro do Remessa Conforme. Nesse caso não há Imposto de Importação federal, só o ICMS do estado (17% a 20%). O limite soma produto, frete e seguro. Fora do Remessa Conforme o imposto é de 60% mais ICMS, então confira no checkout se a taxa aparece como incluída. Se passar de US$ 50, divida em dois pedidos.

Estimativa total: **US$ 25 a 40** (estimativa, não preço conferido).

## Componentes

| Item | Qtd. | Função | Busca no AliExpress | Referência no Brasil |
|---|---|---|---|---|
| ESP32-C3 SuperMini | 3 (2 + 1 reserva) | Microcontrolador e rádio, um em cada lado | [busca](https://pt.aliexpress.com/w/wholesale-esp32-c3-supermini.html) | [Mercado Livre](https://lista.mercadolivre.com.br/esp32-c3-super-mini) (cerca de R$ 36,50) · [Ubuy, kit com 3](https://www.ubuy.com.br/pt/product/JOAHG562K-esp32-c3-development-board-esp32-supermini-development-board-esp32-development-board-wifi-bluetooth-3pcs) (R$ 132) |
| Módulo PCM1808 (ADC I2S, 24 bits) | 2 (1 + 1 reserva) | Converte o sinal da guitarra para digital | [busca](https://pt.aliexpress.com/w/wholesale-pcm1808-module.html) | [Mercado Livre](https://lista.mercadolivre.com.br/pcm1808) (quase só anúncios vindos da China) · [Walmart EUA](https://www.walmart.com/ip/PCM1808-Audio-Decoder-Module-24-bit-ADC-Board-for-Audio-Signal-Development/20564312909) (US$ 9,18) |
| Módulo PCM5102A (DAC I2S, GY-PCM5102) | 1 | Converte o áudio de volta para analógico no receptor | [busca](https://pt.aliexpress.com/w/wholesale-pcm5102a-module.html) | [Mercado Livre](https://lista.mercadolivre.com.br/pcm5102a) · Magazine Luiza (cerca de R$ 23,40) |
| TL072CP (DIP-8) | kit com 10 | Buffer de entrada de alta impedância (1 MΩ) | [busca](https://pt.aliexpress.com/w/wholesale-tl072cp.html) | [Mercado Livre](https://lista.mercadolivre.com.br/tl072) (kit com 10 por cerca de R$ 31,99) |
| Jack P10 mono fêmea | 2 | Entrada no transmissor e saída no receptor | [busca](https://pt.aliexpress.com/w/wholesale-6.35mm-mono-jack-female.html) | |
| Bateria LiPo 1S + carregador TP4056 | 2 conjuntos | Alimentação de cada lado | [busca](https://pt.aliexpress.com/w/wholesale-tp4056-lipo-1s.html) | |
| Regulador LDO 3,3 V baixo ruído (HT7333 ou AMS1117) | alguns | 3,3 V limpo para a parte digital e analógica | [busca](https://pt.aliexpress.com/w/wholesale-ht7333.html) | |
| Conversor boost 5 V (MT3608) | 1 | 5 V para o lado analógico do PCM1808 | [busca](https://pt.aliexpress.com/w/wholesale-mt3608.html) | |
| Kit de resistores e capacitores | 1 | Buffer, filtros e desacoplamento | [busca](https://pt.aliexpress.com/w/wholesale-resistor-capacitor-kit.html) | |

## Observações

- Confira se o anúncio do DAC diz **PCM5102A** (a versão atual; o PCM5102 sem "A" não é recomendado para projetos novos).
- O PCM1808 demora a chegar e é difícil de achar no Brasil, por isso a unidade de reserva.
- Alternativa ao PCM1808 sem necessidade de clock mestre: CS5343 (mais difícil de achar em módulo).
- Os links do AliExpress e do Mercado Livre são páginas de busca, não anúncios específicos.
