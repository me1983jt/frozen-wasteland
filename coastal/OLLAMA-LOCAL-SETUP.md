# Ollama, OpenCode and Open WebUI — Linux Mint, for Justin's local AI

Written Dec 31, 2026. Linux Mint 27 x86_64, 64 GB RAM, Intel Kaby Lake integrated graphics and an NVIDIA RTX 3050.
See also [TOOLS-LOCAL-LINUX.md](TOOLS-LOCAL-LINUX.md) and [COMFYUI-ART-GUIDE.md](COMFYUI-ART-GUIDE.md).

## 1. Check the GPU and existing installations

```bash
nvidia-smi --query-gpu=name,memory.total --format=csv
```

Choose settings from the 4 GB, 6 GB or 8 GB tier. Then check what is already installed:

```bash
for c in ollama opencode open-webui docker; do
  printf '%-12s ' "$c"; command -v "$c" || echo MISSING
done
ls -l ~/.local/bin/ollama ~/.opencode/bin/opencode ~/.local/bin/opencode 2>/dev/null
systemctl status ollama --no-pager || true
systemctl --user status ollama --no-pager || true
docker ps -a 2>/dev/null
ss -ltn | grep -E ':(3000|8080|8188|11434)\b' || true
curl -fsS http://127.0.0.1:11434/api/version; echo
free -h
```

If Ollama is running:

```bash
ollama --version
ollama list
ollama ps
```

**Check first. Do not reinstall or upgrade working tools, and do not download a model that is already listed.**
Back up configuration files before editing them. Ask Justin before large optional downloads, especially on mobile data.
Use local models only; do not choose tags ending in `-cloud`.
The RTX 3050 is [supported by Ollama](https://docs.ollama.com/gpu). Keep the existing NVIDIA driver;
Ollama does not need a separate CUDA toolkit just to run. Close ComfyUI and Blender GPU jobs before testing.

## 2. Install missing programs only

- **Ollama:** if it is installed but stopped, start the existing service. For the standard system service: `sudo systemctl start ollama`. Only if Ollama is absent, follow the [official Linux instructions](https://docs.ollama.com/linux): `curl -fsSL https://ollama.com/install.sh | sh`.
- **OpenCode:** only if absent, install from the [official OpenCode installer](https://opencode.ai/docs/): `curl -fsSL https://opencode.ai/install | bash`. Add `~/.opencode/bin` to PATH if needed.
- **Open WebUI:** see section 8.

## 3. GPT-OSS 20B — already installed

**Already installed: check with `ollama list`, don't re-pull.**
Use the existing `gpt-oss:20b`. If it is unexpectedly missing, stop and tell Justin; check whether Ollama
is using a different model directory before downloading anything.

```bash
ollama list
ollama show gpt-oss:20b
ollama show gpt-oss:20b --parameters
curl -fsS http://127.0.0.1:11434/api/show \
  -H 'Content-Type: application/json' \
  -d '{"model":"gpt-oss:20b"}' |
python3 -c 'import json,sys; d=json.load(sys.stdin); print(json.dumps({k:d.get(k) for k in ["capabilities","thinking","parameters"]},indent=2))'
```

GPT-OSS 20B is a 14 GB download, Apache 2.0, text-only, and supports tool calling.
It is a mixture-of-experts model: about 21 billion parameters, with 3.6 billion active for each token.
Its maximum context is 128K. That maximum is a limit, not a recommended runtime setting.

### Verdict

**Recommended as Justin's default OpenCode model on all three VRAM tiers because it is already installed
and is the best starting point here for multi-step agent work.**
It cannot fit entirely on a 4, 6 or 8 GB card. Part of it runs from the 64 GB system RAM.
Because only a small part of the model is active per token, it should generally be more responsive
than the dense Qwen3 14B, but the Kaby Lake-era machine can still make long prompts slow.
This has not been benchmarked on Justin's machine.
On a 4 GB card, if it is too slow, use a smaller model from section 4 for quick edits.
GPT-OSS cannot read images; use a vision model only when inspecting a picture is necessary.

### Context length

| VRAM | Initial context | Increase only after testing | Fallback if slow or out of memory |
|---|---|---|---|
| 4 GB | 8192 | 16384 | 8192 |
| 6 GB | 16384 | 32768 | 8192 |
| 8 GB | 16384 | 32768 or 65536 | 16384, then 8192 |

Ollama's default on GPUs below 24 GiB is 4K, which is too small for an agent.
[Ollama recommends 64K for coding tools](https://docs.ollama.com/integrations/opencode).
The starting values above are a compromise for this smaller GPU. Raise context gradually if OpenCode
forgets instructions or truncates files. Feed it specific files instead of the whole repository.

### GPU offload and benchmark

Close ComfyUI, then run this test. Set `ctx` to the value for the detected VRAM.

```bash
python3 - <<'PY'
import json, urllib.request

base = "http://127.0.0.1:11434"
model = "gpt-oss:20b"
ctx = 16384   # 4 GB: 8192; 6 or 8 GB: 16384

def post(path, data):
    req = urllib.request.Request(base + path, data=json.dumps(data).encode(),
                                 headers={"Content-Type": "application/json"})
    with urllib.request.urlopen(req, timeout=900) as r:
        return json.load(r)

d = post("/api/chat", {
    "model": model,
    "messages": [{"role": "user", "content": "Write a short Python function that reverses a string."}],
    "think": "low",
    "stream": False,
    "keep_alive": "15m",
    "options": {"num_ctx": ctx}
})
print(d["message"]["content"])
for label, count, duration in [
    ("prompt", "prompt_eval_count", "prompt_eval_duration"),
    ("generation", "eval_count", "eval_duration")]:
    if d.get(duration):
        print(f"{label}: {d.get(count, 0) / (d[duration] / 1e9):.1f} tokens/s")
PY

ollama ps
nvidia-smi
```

Read the `PROCESSOR` column of `ollama ps`:

- `100% GPU`: entirely on the GPU. Not expected for GPT-OSS 20B on these cards.
- For example `60%/40% CPU/GPU`: split between CPU and GPU. This is normal for GPT-OSS 20B and Qwen3 14B here.
- `100% CPU`: the GPU is not being used. Investigate before continuing.

Also check the `CONTEXT` column. `nvidia-smi` should show the RTX 3050 using memory.
Leave layer placement automatic. Do not force all layers onto the GPU.
If memory is exhausted, reduce context or close other GPU applications.

GPT-OSS has native MXFP4 weights. Keep the existing model; do not download a different quantization.

### Reasoning effort

GPT-OSS supports three levels. Thinking cannot be turned off for this model.

| Level | Use |
|---|---|
| `low` | Quick explanations, file lookups and small edits |
| `medium` | Normal coding and debugging; default |
| `high` | Difficult problems; slowest and produces more reasoning tokens |

- Native Ollama API: `"think": "medium"` in `/api/chat` or `/api/generate`.
- OpenAI-compatible `/v1/chat/completions`: `"reasoning_effort": "medium"`.
- See [Ollama thinking documentation](https://docs.ollama.com/capabilities/thinking).

Keep the model's default sampling settings. Section 6 makes GPT-OSS the default OpenCode model.

## 4. Optional models by VRAM

```bash
nvidia-smi --query-gpu=name,memory.total --format=csv
ollama list
```

Download nothing unless Justin wants an alternative. All families below are listed on Ollama with
**tools** support, which OpenCode needs. Verify after downloading with `ollama show MODEL`.

| VRAM | Faster optional choice | Other choices |
|---|---|---|
| 4 GB | [`qwen3:4b-instruct`](https://ollama.com/library/qwen3:4b-instruct) — 2.5 GB | [`qwen3.5:4b-q4_K_M`](https://ollama.com/library/qwen3.5/tags) — 3.3 GB, also supports vision; use a small context |
| 6 GB | [`qwen2.5-coder:7b`](https://ollama.com/library/qwen2.5-coder:7b) — 4.7 GB | [`qwen3:8b`](https://ollama.com/library/qwen3:8b) — 5.2 GB; usually needs some CPU offload once context is added |
| 8 GB | [`qwen3:8b`](https://ollama.com/library/qwen3:8b) — 5.2 GB | [`qwen3.5:9b-q4_K_M`](https://ollama.com/library/qwen3.5/tags) — 6.6 GB, also supports vision |

Additional optional models for any tier with 64 GB RAM:
[`gpt-oss:20b`](https://ollama.com/library/gpt-oss:20b) is already installed.
[`qwen3-coder:30b`](https://ollama.com/library/qwen3-coder:30b) is a 19 GB coding model with 256K maximum context.
It needs even more CPU offload here; compare it with GPT-OSS only if GPT-OSS coding results are insufficient.

The model tags listed here use Apache 2.0 weights. Check the individual tag's license before choosing another variant.
Small models are more likely to call tools incorrectly; ask them to make one small change at a time.

Only when Justin approves an additional model, pull the exact tag, for example:

```bash
ollama pull qwen3:8b
```

### What to expect from Qwen3 14B

[`qwen3:14b`](https://ollama.com/library/qwen3:14b) is a 9.3 GB download with a maximum context of 40K.
The file is already larger than the VRAM of every 4/6/8 GB RTX 3050, before adding context memory.

- **8 GB:** a substantial part can stay on the GPU, but several GB plus context still go to system RAM.
- **6 GB:** more of the model runs on the CPU.
- **4 GB:** most of the model runs on the CPU.
- **Speed:** interactive use should feel slow. As a rough, unverified expectation, generation may be only a few tokens per second, particularly on the 4–6 GB cards. Reading a long OpenCode prompt can take much longer than a short chat. Thinking mode adds more generated tokens.
- It can still be useful for patient, single-file coding tasks. Prefer the installed GPT-OSS for agent work, or Qwen3 8B if speed matters more.
- Measure it rather than relying on these estimates: change `model` in the benchmark above to `qwen3:14b`, and change `"think": "low"` to `"think": false` to test without thinking. Unload the previous model first.

## 5. Server settings: context, flash attention and one loaded model

Check the current service configuration first. If the desired settings already exist, leave them alone.

```bash
systemctl cat ollama 2>/dev/null
ls -l /etc/systemd/system/ollama.service.d/ 2>/dev/null
pgrep -af 'ollama serve' || true
```

Use these values. Change **16384** according to the detected card:

```bash
nvidia-smi --query-gpu=name,memory.total --format=csv
```

| VRAM | `OLLAMA_CONTEXT_LENGTH` starting value |
|---|---|
| 4 GB | 8192 |
| 6 GB | 16384 |
| 8 GB | 16384; try 32768 later |

Settings:

- `OLLAMA_CONTEXT_LENGTH`: default context for the server.
- `OLLAMA_FLASH_ATTENTION=1`: enables Flash Attention, reducing memory use as context grows. Ollama already enables it automatically on supported backends.
- `OLLAMA_KV_CACHE_TYPE=q8_0`: quantized context cache, about half the memory of the default `f16`, with usually very little quality loss. Requires Flash Attention. Avoid `q4_0` unless memory is critical.
- `OLLAMA_MAX_LOADED_MODELS=1`: keep at most one model loaded.
- `OLLAMA_NUM_PARALLEL=1`: process one request at a time to limit memory.
- `OLLAMA_KEEP_ALIVE=15m`: keep the model ready for 15 minutes after use. Requests from an application can override this duration.

### Standard system service

Merge these into an existing override if it already sets the same keys; do not erase other settings.
If this separate file already exists, back it up and edit it instead.

```bash
sudo systemctl edit ollama.service
```

Add:

```ini
[Service]
Environment="OLLAMA_CONTEXT_LENGTH=16384"
Environment="OLLAMA_FLASH_ATTENTION=1"
Environment="OLLAMA_KV_CACHE_TYPE=q8_0"
Environment="OLLAMA_MAX_LOADED_MODELS=1"
Environment="OLLAMA_NUM_PARALLEL=1"
Environment="OLLAMA_KEEP_ALIVE=15m"
```

Apply when no inference job is running:

```bash
sudo systemctl daemon-reload
sudo systemctl restart ollama
systemctl show ollama -p Environment
```

For a user service, use `systemctl --user edit ollama.service` and restart the user service.
For Docker or a manually started server, set the same variables on that existing container or process.
Exporting variables in a terminal does not change an already running systemd service.
Keep Ollama bound to localhost unless an existing local connection requires otherwise.

### Optional per-model Modelfile

Use this only if a separate per-model setting is wanted. Creating a derived model from the installed
local model does not require another download. Choose 8192, 16384, 32768 or 65536 to match the test.

```bash
mkdir -p ~/mfw-tools/ollama
cat > ~/mfw-tools/ollama/Modelfile.gpt-oss <<'EOF'
FROM gpt-oss:20b
PARAMETER num_ctx 16384
EOF
ollama create gpt-oss-local:20b -f ~/mfw-tools/ollama/Modelfile.gpt-oss
ollama show gpt-oss-local:20b --parameters
```

Run this only if `gpt-oss-local:20b` and the Modelfile do not already exist.
The new name is only a local derived model; the original remains. If using it, replace every
`gpt-oss:20b` in the OpenCode configuration with `gpt-oss-local:20b`.

Set context on the server or in a Modelfile. The OpenAI-compatible API used by OpenCode does not set
`num_ctx`. Changing the context limit only in OpenCode does **not** increase Ollama's context.
Use the same context in Open WebUI to avoid reloading the model when switching applications.

Before using ComfyUI, free the GPU:

```bash
ollama ps
ollama stop gpt-oss:20b
```

## 6. OpenCode: make GPT-OSS the default

Check the installed version and existing configuration:

```bash
opencode --version
ls -l ~/.config/opencode/opencode.json ~/.config/opencode/opencode.jsonc 2>/dev/null
ls -l ~/Projects/frozen-wasteland/opencode.json ~/Projects/frozen-wasteland/opencode.jsonc ~/Projects/frozen-wasteland/.opencode/opencode.json ~/Projects/frozen-wasteland/.opencode/opencode.jsonc 2>/dev/null
```

Prefer the user's global configuration, outside the game repository.
Back up the existing file and merge settings. Keep existing MCP servers and other settings.
If both *.json* and *.jsonc* exist, check which one the installed version uses.

Choose **one** of the following formats. OpenCode v2 uses `providers`. OpenCode v1 uses `provider`.
Do not upgrade a working OpenCode just to change the format.

### OpenCode v2

Write to `~/.config/opencode/opencode.json`, or merge into the existing file:

```json
{
  "$schema": "https://opencode.ai/config.json",
  "model": "ollama/gpt-oss:20b",
  "share": "disabled",
  "providers": {
    "ollama": {
      "settings": {
        "baseURL": "http://127.0.0.1:11434/v1"
      },
      "models": {
        "gpt-oss:20b": {
          "name": "GPT-OSS 20B (local)",
          "body": {
            "reasoning_effort": "medium"
          },
          "capabilities": {
            "tools": true,
            "input": ["text"],
            "output": ["text"],
            "reasoning": {
              "supported": true,
              "effort": ["low", "medium", "high"]
            }
          },
          "variants": [
            {"id": "low", "body": {"reasoning_effort": "low"}},
            {"id": "medium", "body": {"reasoning_effort": "medium"}},
            {"id": "high", "body": {"reasoning_effort": "high"}}
          ],
          "limit": {
            "context": 16384,
            "output": 2048
          }
        }
      }
    }
  }
}
```

### OpenCode v1

```json
{
  "$schema": "https://opencode.ai/config.json",
  "model": "ollama/gpt-oss:20b",
  "small_model": "ollama/gpt-oss:20b",
  "enabled_providers": ["ollama"],
  "share": "disabled",
  "provider": {
    "ollama": {
      "npm": "@ai-sdk/openai-compatible",
      "name": "Ollama",
      "options": {
        "baseURL": "http://127.0.0.1:11434/v1"
      },
      "models": {
        "gpt-oss:20b": {
          "name": "GPT-OSS 20B (local)",
          "reasoning": true,
          "tool_call": true,
          "limit": {
            "context": 16384,
            "output": 2048
          },
          "options": {
            "reasoningEffort": "medium"
          },
          "variants": {
            "low": {"reasoningEffort": "low"},
            "medium": {"reasoningEffort": "medium"},
            "high": {"reasoningEffort": "high"}
          }
        }
      }
    }
  }
}
```

Set `limit.context` to the same value as Ollama. On 4 GB, use 8192 and an output limit of 1024.
If the server itself needs an API key, check the existing setup; a normal local Ollama server needs no key.

### Verify

```bash
opencode models
cd ~/Projects/frozen-wasteland
opencode
```

The model list should include `ollama/gpt-oss:20b`.
Start a **new** session and check the displayed model. Use `/models` to select GPT-OSS if an old session
still remembers another model. If a different model appears in a new session, inspect project-level
configuration, agent-specific model settings and environment overrides.

Ask: `Read coastal/tools/rpgbot/README.md and explain what frm-workshop.py does. Do not change any files.`
Confirm that OpenCode actually calls its file-reading tool. While it responds, run `ollama ps` in another terminal.
If OpenCode rejects the reasoning option, remove the reasoning and variant entries, retry with the model's
default medium effort, and report the error. Keep permission prompts for file changes enabled.

To try an optional model later, add its exact Ollama tag under the same provider's `models`,
and select it with `/models`. Leave GPT-OSS as the default unless Justin asks to change it.

Official references: [OpenCode providers](https://opencode.ai/docs/providers/),
[OpenCode models](https://opencode.ai/docs/models/),
[Ollama and OpenCode](https://docs.ollama.com/integrations/opencode).

## 7. Troubleshooting

```bash
sudo journalctl -u ollama -n 100 --no-pager
ollama ps
nvidia-smi
```

- **100% CPU:** check that `nvidia-smi` works and look for CUDA or GPU discovery errors in the Ollama log. Check for an inherited `CUDA_VISIBLE_DEVICES` setting that hides the NVIDIA card. Report errors; do not replace the driver automatically.
- **Out of memory:** stop other GPU apps, reduce context, and restart the test.
- **Very slow first response:** check whether the model is loading for the first time or rereading a long conversation. Start a new short session and try lower reasoning effort.
- **Connection refused:** verify the existing Ollama service is listening on `127.0.0.1:11434`.

## 8. Open WebUI

First open [http://localhost:3000](http://localhost:3000). Also check whether an existing Python installation
uses port 8080. If the existing page works, keep that installation.

```bash
curl -s -o /dev/null -w '3000: %{http_code}\n' http://localhost:3000
curl -s -o /dev/null -w '8080: %{http_code}\n' http://localhost:8080
docker ps -a 2>/dev/null
```

If an existing stopped container is named `open-webui`, start it with `docker start open-webui`.

Only if Open WebUI is missing and Docker already works, create it:

```bash
docker run -d -p 127.0.0.1:3000:8080 \
  --add-host=host.docker.internal:host-gateway \
  -e OLLAMA_BASE_URL=http://host.docker.internal:11434 \
  -v open-webui:/app/backend/data \
  --name open-webui --restart always \
  ghcr.io/open-webui/open-webui:main
```

Use the standard image: the existing Ollama service performs inference on the NVIDIA GPU.
Do not use the bundled Ollama image, which would create a second Ollama installation.
If Docker is absent, ask Justin before installing it; the [official quick start](https://docs.openwebui.com/getting-started/quick-start/)
also documents a Python installation.

Open [http://localhost:3000](http://localhost:3000). Let Justin create the first administrator account.
In the admin connections settings (**Settings > Connections**), keep the Ollama connection at
`http://host.docker.internal:11434` for standard Docker, or `http://127.0.0.1:11434` for Python.
Select the existing **gpt-oss:20b**. Do not download it again from the model selector.

If Docker's Open WebUI cannot reach Ollama, check the connection URL and logs (`docker logs --tail 100 open-webui`).
Ollama's default loopback binding can prevent a bridged container from reaching the host.
Do not delete the existing container or its data volume to troubleshoot; report the error first.
One option for a new installation is Docker host networking, which needs a separate port configuration;
consult the official documentation before changing an existing container.

In Open WebUI's model or chat advanced settings, leave context unset to inherit the server setting,
or set `num_ctx` to the same value used by OpenCode.
