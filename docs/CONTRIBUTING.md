# Contributing

Thanks for your interest. This project is designed to be easy to navigate
and contribute to. Here's how.

## Code style

- C++23, strict, no exceptions across module boundaries
- Match the existing style obsessively (naming, indentation, comment density)
- Data > code: if it can be a data file, make it a data file
- Atomic batches: keep diffs under 100 LOC when possible
- No `console.log`-style debug prints — use `perplexica::log`

## Project mental model

```
core (types) ← libperplexica (logic) ← server (HTTP)
                                ↑
                         frontend (Qt/QML UI)
```

- **`core`** is header-only and has zero dependencies beyond nlohmann/json.
  Everything else depends on it.
- **`libperplexica`** is the brain — models, search, agents, database.
  It knows nothing about HTTP or UI.
- **`server`** is a thin HTTP adapter. It translates requests into agent
  calls and streams results back via SSE.
- **`frontend`** is a pure Qt/QML UI. It talks to the server over HTTP/SSE.

## Adding an AI provider

The fastest path uses the transpiler:

```bash
# 1. Describe the provider
cat > my.provider.json <<'EOF'
{
  "name": "Mistral",
  "providerId": "mistral",
  "endpoint": "https://api.mistral.ai/v1",
  "authHeader": "Bearer {key}",
  "envKey": "MISTRAL_API_KEY",
  "streamFormat": "sse",
  "chatPath": "/chat/completions"
}
EOF

# 2. Generate the stub
./build/tools/perplexica_transpile provider my.provider.json packages/libperplexica/

# 3. Implement chat() + chatStream() in the generated .cpp
# 4. Add Provider::Mistral to types.h enum + NLOHMANN_JSON_SERIALIZE_ENUM
# 5. Register in registry.cpp
# 6. Add tests
```

## Adding a UI component

```bash
./build/tools/perplexica_transpile component my.component.json packages/frontend/ui/
# Then implement the layout in the generated .qml
```

## Running tests

```bash
cmake -B build -G Ninja -DPERPLEXICA_BUILD_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure
```

## Commit checklist

- [ ] Build passes (`cmake --build build`)
- [ ] Tests pass (`ctest --test-dir build`)
- [ ] No new warnings
- [ ] Binary stays under 30 MB (`stat -c%s build/packages/server/perplexica_server`)
- [ ] Diffs are minimal and readable
- [ ] New data files (prompts, schemas) documented in `docs/`
