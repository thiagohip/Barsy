# AGENTS.md

## Project
- Barsy is a C++17 Qt 6 Widgets Windows desktop app built with CMake: a Brazilian B3 stock screener using Barsi B.E.S.T. criteria plus a portfolio builder.
- Entrypoint: `src/main.cpp` sets up `QApplication` (Fusion style, dark palette, org/app name `Barsy`, INI `QSettings`) and opens `MainWindow`.
- Main window UI lives in `src/gui/MainWindow.h` and `src/gui/MainWindow.cpp`; it hosts the three panels (`StockListPanel` for non-passing stocks, `StockListPanel` for passing stocks, `PortfolioPanel` for the portfolio).
- Include root is `src` (`target_include_directories(Barsy PRIVATE src)`), so use includes like `#include "gui/MainWindow.h"`.
- `CMAKE_AUTOMOC`/`AUTOUIC`/`AUTORCC` are enabled. Add every new source/header to `add_executable(Barsy WIN32 ...)` in `CMakeLists.txt`; classes using signals/slots need `Q_OBJECT`.

## Architecture
- `src/core/StockData.h`: `Stock`, `StockFundamentals`, `StockEvaluation`, `BestSector` enum.
- `src/core/BarsiFilter.*`: B3 `b3Classification` sector mapping (accent-insensitive) + 5-year consistency rules (dividends in every year, ROE >= 10% / 12% banks, net debt/EBITDA <= 3.0x except banks/insurers, average payout <= 100%), price ceiling (`DPA_medio / 0.06`), optional P/VP <= 2.0 (<= 1.5 banks/electric).
- `src/core/MarketDataService.*`: async orchestration via `BrapiClient`; only B.E.S.T. sector symbols get fundamentals; batches of 10; persistent cache at `QStandardPaths::AppDataLocation/analysis_cache.json` (versioned, TTL 7 days, invalidated by calendar year); emits `stocksUpdated`.
- `src/core/EnvConfig.*`: token from `BRAPI_API_KEY`/`API_KEY` env vars or `.env` (cwd, exe dir, exe parent, exe grandparent, cwd parent).
- `src/api/BrapiClient.*`: brapi.dev v2 over `QNetworkAccessManager` (`Qt6::Network`); endpoints: `/api/v2/tickers?type=stock&limit=1000`, `/api/v2/stocks/financial-data?mode=history&period=annual`, `/api/v2/stocks/statistics?mode=history&period=annual`, `/api/v2/stocks/statistics?mode=current`, `/api/v2/stocks/dividends`.
- `src/gui/LogoProvider.*`: async logo download/render cache using `Qt6::Svg` (`QSvgRenderer`).
- `src/gui/StockItemDelegate.*` paints stock cards; `StockListModel.*` exposes roles; `StockListPanel.*` wraps list/empty state; `PortfolioPanel.*` owns portfolio rows, quantity spinboxes and totals (persisted by `MainWindow` via `QSettings` INI at `%APPDATA%/Barsy/Barsy.ini`).
- User clicks a stock row in either list -> adds/increments 1 share in portfolio; quantity spinbox updates totals; remove/clear supported.

## Data / API notes
- brapi v2 requires `Authorization: Bearer <token>` for fundamentals/statistics/dividends; `/api/v2/tickers` works without auth.
- Exclude inactive assets and fractional tickers (regex `\dF$`, e.g. `PETR4F`).
- Sector mapping uses `b3Classification.{sector,subsector,segment}` (Portuguese names, accents stripped): Financeiro/Intermediários Financeiros/Bancos; Utilidade Pública/Energia Elétrica; Utilidade Pública/Água e Saneamento; Financeiro/Previdência e Seguros; Comunicações/Telecomunicações.
- Dividends grouped by `exDate` year (fallback `paymentDate`, `lastDatePrior`), deduplicated by date+label+rate; annual LPA from `earningsPerShare` (fallback `trailingEps`); P/VP from statistics current (`priceToBook`).
- Never hard-code or commit tokens; `.env` is ignored, `.env.example` is tracked. Use `F:\Projects\barsy\.env` as the local source of the brapi token without printing it.

## Build (Windows)
- Requirements: Qt 6 Widgets, Network and Svg modules plus CMake >= 3.16 with a matching C++17 kit (MSVC or MinGW). Qt may not be on `PATH`; pass `-DCMAKE_PREFIX_PATH="C:/Qt/<version>/<kit>"` when configuring.
- Verified local toolchain (not on `PATH` by default): Qt 6.12.1 at `C:\Qt\6.12.1\mingw_64`, MinGW 15.1.0 at `C:\Qt\Tools\mingw1510_64\bin`, CMake 4.5.2 at `C:\Program Files\CMake\bin`, Ninja at `C:\Qt\Tools\Ninja`.
- Working configure/build (single-config MinGW): prepend `C:\Qt\Tools\mingw1510_64\bin;C:\Qt\6.12.1\mingw_64\bin;C:\Program Files\CMake\bin` to `PATH`, then:
  ```sh
  cmake -S . -B build -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/6.12.1/mingw_64" -DCMAKE_BUILD_TYPE=Debug
  cmake --build build -j
  ```
  The binary is `build/Barsy.exe`. With this generator, `cmake --build build --config Debug` is ignored; use `-DCMAKE_BUILD_TYPE` or pass `--config` with a multi-config generator.
- MSVC multi-config alternative: `cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/<version>/msvc2022_64"` then `cmake --build build --config Debug`.
- `windeployqt` runs automatically as a CMake post-build step on Windows, copying Qt DLLs (`Qt6Network`, `Qt6Svg`, TLS plugins etc.), plugins and compiler runtime into the build directory, so the `.exe` can be launched directly from File Explorer.
- `build/` is generated and ignored; prefer a fresh build directory if the CMake cache references another machine/toolchain.
- Stop any running `Barsy.exe` before rebuilding (link fails with permission denied otherwise).

## Conventions
- Keep UI code in C++ Widgets (`.ui` files are optional but supported). Do not introduce QML unless requested.
- User-facing strings use `QStringLiteral` or `tr()`.
- Dark terminal-style UI: stylesheet in `MainWindow.cpp`; custom-painted stock cards in `StockItemDelegate.cpp`.
