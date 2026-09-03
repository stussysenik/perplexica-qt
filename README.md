# Perplexica — C++ / Qt + QML

> A privacy-focused AI answering engine that runs entirely on your own
> hardware. Merges internet knowledge with local LLMs (Ollama) and cloud
> providers (OpenAI, Claude, Gemini, Groq). Answers come with cited sources.

This is a from-scratch C++23 rewrite of
[Perplexica](https://github.com/ItzCrazyKns/Perplexica) with a **Qt 6 / QML**
desktop frontend — event-driven and data-oriented, with every prompt and
schema as editable data, not compiled-in magic.

## Why?

The original is a Next.js app. This rewrite keeps the same product
event-driven and data-oriented, with a native Qt/QML UI (no JS runtime,
no Electron) and a lean C++ backend.

## Highlights

- **Event-bus architecture** — agents push to sessions; HTTP/SSE just forwards
- **5 AI providers** — Ollama (local), OpenAI, Anthropic, Gemini, Groq
- **Data-driven prompts** — tune agents without recompiling
- **Transpiler tool** — add a provider or UI component from a JSON schema
- **Qt/QML native UI** — declarative UI, no JS runtime, no Electron

## Quick start

```bash
# 1. Dependencies (Ubuntu/Debian)
sudo apt install build-essential cmake ninja-build \
  libcurl4-openssl-dev libssl-dev libsqlite3-dev \
  qt6-base-dev qt6-declarative-dev qt6-svg-dev qt6-tools-dev \
  libgl1-mesa-dev libxkbcommon-dev libfontconfig1-dev libfreetype6-dev

# 2. Build
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build -j$(nproc)

# 3. Run tests
ctest --test-dir build

# 4. Run (needs SearxNG + Ollama)
docker run -d -p 8080:8080 searxng/searxng
ollama serve & ollama pull llama3.2
./build/packages/server/perplexica_server          # port 3000
./build/packages/frontend/perplexica_ui            # desktop UI
```

## Architecture

See [`docs/architecture.md`](docs/architecture.md) for the full picture —
data flow, module map, and how to add providers/components.

## Project layout

| Path | What |
|------|------|
| `packages/core/` | Shared types, enums, prompt library |
| `packages/libperplexica/` | Models, search, agents, database |
| `packages/server/` | HTTP + SSE API server |
| `packages/frontend/` | Qt/QML desktop UI |
| `tools/transpiler/` | Schema → code generator |
| `prompts/` | Prompt templates (data) |
| `tests/` | Catch2 unit tests |
| `docs/` | Architecture, contributing, API |

## Contributing

See [`docs/CONTRIBUTING.md`](docs/CONTRIBUTING.md).

## License

MIT — same as the original Perplexica.
