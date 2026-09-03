# Architecture

Perplexica (C++ rewrite with a Qt/QML frontend) is a privacy-focused AI
answering engine. This document describes the architecture so you can
navigate, understand, and contribute to the codebase quickly.

## Design principles

| Principle | What it means here |
|-----------|-------------------|
| **Data > code** | Prompt templates, schemas, and config are data files — not compiled in. |
| **UI = f(state)** | The QML frontend is a pure function of `AppState`. |
| **Event bus decouples agents from HTTP** | Agents push to a `Session`; subscribers forward to clients. |
| **Provider abstraction** | Every AI provider implements one `BaseModel` interface. |
| **30 MB binary budget** | Header-only deps, system libs, no heavy frameworks. |

## Monorepo layout

```
perplexica-slint-c-plus-plus/
├── CMakeLists.txt              # Root build — packages, deps, options
├── prompts/                    # Prompt templates (data, loaded at runtime)
│   ├── search/                 # system, summary, rag
│   ├── media/                  # system
│   └── suggestions/            # system, followup
├── packages/
│   ├── core/                   # Header-only: types, enums, prompts
│   ├── libperplexica/          # Backend library (agents, models, search, db)
│   ├── server/                 # HTTP + SSE server (cpp-httplib)
│   └── frontend/               # Qt/QML desktop UI
├── tools/transpiler/           # Code generator (schema → C++ / QML stubs)
├── tests/                      # Catch2 unit tests
├── docs/                       # Architecture, contributing, API reference
└── .github/workflows/ci.yml   # Build, test, size check
```

## Data flow

```
┌──────────────┐    POST /api/chat     ┌────────────────┐
│   Frontend   │ ─────────────────────> │  ChatController │
│   (Qt/QML)   │ <── SSE stream ─────── │   (server)      │
└──────────────┘                        └───────┬────────┘
                                                │ creates
                                                v
                                        ┌──────────────┐
                                        │   Session     │ <── event bus
                                        │  (SessionMgr) │
                                        └───────┬───────┘
                                                │ subscribes
                                                v
┌──────────┐  search   ┌──────────┐  scrape  ┌──────────┐  LLM   ┌────────┐
│ SearxNG  │ <──────── │ Search   │ <─────── │ Scraper  │ <───── │  LLM   │
│ (meta)   │ ────────> │  Agent   │ ───────> │          │ ─────> │(model) │
└──────────┘  sources  └──────────┘  pages   └──────────┘  tokens └────────┘
```

## Key components

### `packages/core` — shared types
- `types.h` — all enums (Provider, OptimizationMode, SourceKind, BlockType)
  and structs (Message, Block, Source, Chat, ChatRequest, Settings).
- `prompts.h` — `PromptLibrary` loaded from `prompts/` at startup.

### `packages/libperplexica` — backend intelligence

| Module | Path | Responsibility |
|--------|------|----------------|
| Models | `models/registry.h` + `models/providers/` | Provider abstraction + 5 providers |
| Search | `search/searxng.h`, `search/scraper.h` | Meta-search + web scraping |
| Agents | `agents/search_agent.h`, `agents/media_agent.h`, `agents/suggestion_agent.h` | Research orchestration |
| Session | `agents/session.h` | Event bus (decouples agents ↔ HTTP) |
| Database | `db/database.h` | SQLite schema + CRUD (mirrors Drizzle) |

### `packages/server` — HTTP API
- `POST /api/chat` — SSE stream of research blocks
- `GET /api/discover` — trending news
- `GET /api/library[/:id]` — chat history
- `GET|PUT /api/settings` — configuration
- `GET /api/health` — liveness

### `packages/frontend` — Qt/QML UI
- `ui/Theme.qml` (singleton) — design tokens (light/dark)
- `ui/App.qml` — shell that hosts the sidebar + active view
- `ui/Chat.qml`, `ui/Sidebar.qml`, etc. — views
- `src/backendclient.{h,cpp}` — `BackendClient` QObject, the single source of
  truth the QML UI binds to (state + HTTP/SSE transport), exposed as `AppState`.

### `tools/transpiler` — code generator
Generates C++ provider stubs and QML component skeletons from JSON schemas.
This is the "tsc for our stack" — adding a new provider is one command.

## Adding a new AI provider

1. Create `tools/transpiler/schemas/examples/<name>.provider.json`
2. Run: `perplexica_transpile provider <schema.json> packages/libperplexica/`
3. Implement `chat()` and `chatStream()` in the generated `.cpp`
4. Register in `registry.cpp`
5. Add test in `test_models.cpp`

## Adding a new UI component

1. Create `<name>.component.json` describing properties/callbacks
2. Run: `perplexica_transpile component <schema.json> packages/frontend/ui/`
3. Implement the layout in the generated `.qml`

## Build

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)
ctest --test-dir build
```

## Runtime

```bash
# Terminal 1: start SearxNG (Docker)
docker run -d -p 8080:8080 searxng/searxng

# Terminal 2: start Ollama (local LLM)
ollama serve & ollama pull llama3.2

# Terminal 3: start the server
./build/packages/server/perplexica_server

# Terminal 4: start the UI
PERPLEXICA_BACKEND=http://localhost:3000 ./build/packages/frontend/perplexica_ui
```
