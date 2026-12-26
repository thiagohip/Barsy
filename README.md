# Barsy

Screener fundamentalista da B3 no estilo **Barsi** (B.E.S.T.) com construtor de carteira, feito em C++17 com Qt 6 (Widgets) e CMake para Windows.

## Funcionalidades

A janela principal é dividida em três painéis:

1. **Não passam Barsi** — todas as ações ativas da B3 (exceto *fractional*, tickers terminados em `F` após dígito, como `PETR4F`) que reprovam em pelo menos um critério. Cada linha mostra logo, nome, ticker, preço unitário e variação de 24h; o *tooltip* lista os motivos da reprovação e os indicadores calculados.
2. **Passam Barsi** — as ações aprovadas em todos os critérios, com a mesma visualização.
3. **Minha carteira** — clique em qualquer ação das listas para adicioná-la à carteira (+1 ação a cada clique). A quantidade é ajustável por *spinbox*, é possível remover ativos individualmente ou limpar tudo; o painel mostra valor total e variação ponderada de 24h. A carteira é salva automaticamente e restaurada ao reabrir o app.

O botão **↻ Atualizar** recarrega a lista de ações (cotações ao vivo) e atualiza os fundamentos com cache vencido. O checkbox opcional **Filtrar P/VP** aplica também o critério de Preço/Valor Patrimonial.

## Critérios Barsi implementados

1. **Setor (classificação oficial da B3 em `b3Classification`)** — aceitos somente:
   - `Financeiro / Intermediários Financeiros / Bancos` (Bancos)
   - `Utilidade Pública / Energia Elétrica` (Energia Elétrica)
   - `Utilidade Pública / Água e Saneamento` (Água e Saneamento)
   - `Financeiro / Previdência e Seguros` (Previdência e Seguros)
   - `Comunicações / Telecomunicações` (Telecomunicações)
   - Qualquer outro setor é reprovado com o motivo “Fora dos setores B.E.S.T.”.
2. **Consistência de 5 anos** (últimos 5 anos-calendário fechados; em 2026, 2021–2025):
   - Proventos (dividendos + JCP) por ação em **todos** os 5 anos (nenhum ano zerado).
   - **ROE ≥ 10%** ao ano (≥ **12%** para bancos).
   - **Dívida líquida / EBITDA ≤ 3,0x** (não se aplica a bancos e seguradoras; é usado o último ano fechado).
   - **Payout médio ≤ 100%** (média dos 5 anos de `provento anual / LPA anual`).
3. **Preço-teto**:
   - `DPA_médio = soma dos proventos por ação dos 5 anos / 5`
   - `Preço-teto = DPA_médio / 0,06`
   - Aprova se `preço atual < preço-teto` (yield projetado ≥ 6%).
4. **Filtro opcional de P/VP** (desligado por padrão):
   - `P/VP ≤ 2,0` (≤ **1,5** para bancos e energia elétrica).

Aproventos são agrupados por ano pela `exDate` (com fallback para `paymentDate`/`lastDatePrior`). O LPA anual vem de `earningsPerShare` (fallback `trailingEps`). Quando algum dado obrigatório está indisponível, a ação é reprovada com o motivo correspondente.

## Dados e configuração da brapi

Os dados vêm da API v2 da [brapi.dev](https://brapi.dev):

| Dado | Endpoint |
| --- | --- |
| Universo, cotações, logos e classificação B3 | `GET /api/v2/tickers?type=stock&limit=1000` |
| ROE e Dívida líquida/EBITDA anuais | `GET /api/v2/stocks/financial-data?mode=history&period=annual` |
| LPA anual | `GET /api/v2/stocks/statistics?mode=history&period=annual` |
| P/VP atual | `GET /api/v2/stocks/statistics?mode=current` |
| Dividendos/JCP | `GET /api/v2/stocks/dividends?startDate=...&endDate=...` |

Somente ações dos setores B.E.S.T. têm fundamentos consultados; as demais vão direto para “Não passam Barsi”. As consultas são feitas em lotes de até 10 tickers.

**Token:** copie `.env.example` para `.env` na raiz do projeto (ou ao lado do executável) e preencha:

```env
BRAPI_API_KEY=seu_token_aqui
```

- O token também pode vir da variável de ambiente `BRAPI_API_KEY` (ou da legada `API_KEY`); variáveis de ambiente têm prioridade sobre o `.env`.
- O `.env` é ignorado pelo Git — nunca versione o token.
- Sem token o app ainda lista as ações (cotação, setor etc.), mas todas ficam sem análise fundamentalista e um aviso é exibido.

**Cache:** os fundamentos são salvos em `%APPDATA%\Barsy\Barsy\analysis_cache.json`, válidos por 7 dias e invalidados na virada do ano-calendário. Isso reduz o consumo de requisições da brapi; o botão **Atualizar** só refaz as consultas de fundamentos vencidas.

**Carteira e preferências:** persistidas via `QSettings` em `%APPDATA%\Barsy\Barsy.ini` (formato INI), seções `[portfolio]` e `[filters]`.

## Estrutura

- `src/main.cpp` — ponto de entrada; estilo Fusion, paleta escura, nome/organização e `QSettings`.
- `src/core/StockData.h` — structs `Stock`, `StockFundamentals`, `StockEvaluation` e enum `BestSector`.
- `src/core/BarsiFilter.*` — classificação de setor e avaliação dos critérios Barsi.
- `src/core/EnvConfig.*` — leitura do token de ambiente/.env.
- `src/core/MarketDataService.*` — orquestração assíncrona das consultas em lotes, cache e emissão das avaliações.
- `src/core/Format.h` — formatação pt-BR (moeda, percentuais, números).
- `src/api/BrapiClient.*` — cliente HTTP da API v2 da brapi com `QNetworkAccessManager`.
- `src/gui/MainWindow.*` — layout de três painéis, barra superior, status/progresso, atalhos e persistência da carteira.
- `src/gui/StockListPanel.*`, `StockListModel.*`, `StockItemDelegate.*` — listas de ações e desenho dos cards.
- `src/gui/PortfolioPanel.*` — painel da carteira (linhas, quantidades, totais).
- `src/gui/LogoProvider.*` — download assíncrono e cache de logos (SVG e raster).
- `CMakeLists.txt` — configuração do build e `windeployqt` automático no Windows.

## Pré-requisitos

- Qt 6 com os módulos **Widgets**, **Network** e **Svg** (kit MSVC ou MinGW)
- CMake 3.16 ou superior
- Compilador C++17 compatível com o kit escolhido (Visual Studio ou MinGW)

## Compilar

Abra o terminal do kit do Qt (ou informe o caminho do Qt em `CMAKE_PREFIX_PATH`).

MinGW (single-config):

```sh
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/mingw_64" -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
```

MSVC (multi-config):

```sh
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/msvc2022_64"
cmake --build build --config Debug
```

Exemplo com o toolchain validado localmente (Qt 6.12.1 + MinGW 15.1.0 + CMake 4.5.2), incluindo os diretórios no `PATH`:

```powershell
$env:PATH = 'C:\Qt\Tools\mingw1510_64\bin;C:\Qt\6.12.1\mingw_64\bin;C:\Program Files\CMake\bin;' + $env:PATH
cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/mingw_64" -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
```

## Executar / distribuir

O CMake já executa `windeployqt` como passo pós-build no Windows, copiando as DLLs do Qt (incluindo `Qt6Network.dll` e `Qt6Svg.dll`), plugins e runtime do compilador para a pasta de build. Basta executar `build\Barsy.exe` (MinGW) ou `build\Debug\Barsy.exe` / `build\Release\Barsy.exe` (MSVC multi-config).

O app procura o `.env` no diretório atual, no diretório do executável, no diretório pai do executável e no avô do executável — então um `.env` na raiz do repositório é encontrado ao rodar `build\Barsy.exe`.

Para redistribuir, copie a pasta de build (incluindo o `.env`, se for usar arquivo) ou rode manualmente:

```sh
windeployqt build/Barsy.exe
```
