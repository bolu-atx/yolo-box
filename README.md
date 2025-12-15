# Claude Sandbox

Dockerized development environments for running Claude Code with full permissions in isolated containers.

## Quick Start

```bash
# 1. Build the images (one-time setup)
./build-images.sh

# 2. Authenticate (choose one method)

# Option A: Claude Max/Pro subscription
claude login

# Option B: API key
export ANTHROPIC_API_KEY="sk-ant-..."

# 3. Run Claude on your project
./claude-sandbox typescript ~/my-project
```

## Requirements

- Docker
- Authentication via Claude Max/Pro subscription OR an Anthropic API key

## Usage

```bash
./claude-sandbox <language> <path> [claude args...]
```

**Languages:**
| Language | Aliases | Included Tools |
|----------|---------|----------------|
| TypeScript | `typescript`, `ts` | Node 22, npm, pnpm, yarn, tsc, tsx, jest, vitest, eslint, prettier |
| Python | `python`, `py` | Python 3, pip, pytest, black, ruff, mypy, poetry, uv |
| C++ | `cpp`, `c++` | gcc, g++, clang, cmake, ninja, gdb, gtest, vcpkg |

**Examples:**
```bash
# Interactive mode
./claude-sandbox ts ./my-app

# One-shot command
./claude-sandbox py ./scripts --print "add type hints to all functions"

# Resume a conversation
./claude-sandbox cpp ./engine --resume
```

## Authentication

The sandbox supports two authentication methods:

### Claude Max/Pro (OAuth)

If you have a Claude Max or Pro subscription, authenticate on your host machine:

```bash
claude login
```

This opens a browser for OAuth. Your credentials are stored in `~/.claude/.credentials.json` and automatically mounted into the container.

### API Key

Set the `ANTHROPIC_API_KEY` environment variable:

```bash
export ANTHROPIC_API_KEY="sk-ant-..."
./claude-sandbox ts ./my-project
```

The sandbox auto-detects which method you're using and displays it on startup.

## Environment Variables

| Variable | Required | Description |
|----------|----------|-------------|
| `ANTHROPIC_API_KEY` | No* | Your Anthropic API key |
| `GH_TOKEN` | No | GitHub token for `gh` CLI (PRs, issues, etc.) |
| `CLAUDE_MODEL` | No | Override the default model |
| `CLAUDE_CONFIG_DIR` | No | Override Claude config location (default: `~/.claude`) |

*Required only if not using Claude Max/Pro OAuth

## Extending

### Adding a New Language

1. Create `Dockerfile.<language>` extending the base:

```dockerfile
FROM claude-sandbox-base:latest

# Install your toolchain
RUN apt-get update && apt-get install -y \
    your-compiler \
    your-tools \
    && rm -rf /var/lib/apt/lists/*

# Verify installations
RUN your-compiler --version

ENTRYPOINT ["claude", "--dangerously-skip-permissions"]
```

2. Add the case to `claude-sandbox`:

```bash
# In the case statement, add:
    rust|rs)
        IMAGE="claude-sandbox-rust:latest"
        ;;
```

3. Add the build step to `build-images.sh`:

```bash
echo "==> Building Rust image..."
docker build -t claude-sandbox-rust:latest -f Dockerfile.rust .
```

### Customizing an Existing Image

**Option A: Modify the Dockerfile directly**

Edit `Dockerfile.<language>` and rebuild:
```bash
docker build -t claude-sandbox-typescript:latest -f Dockerfile.typescript .
```

**Option B: Create a derived image**

```dockerfile
FROM claude-sandbox-python:latest

# Add your custom packages
RUN pip3 install --break-system-packages \
    your-favorite-library \
    another-package
```

### Adding Persistent Packages

If you frequently need certain packages, add them to the relevant Dockerfile rather than installing them each session.

### Mounting Additional Volumes

Edit the `docker run` command in `claude-sandbox` to add more mounts:

```bash
exec docker run -it --rm \
    $ENV_ARGS \
    -v "$PROJECT_PATH:/workspace" \
    -v "$HOME/.gitconfig:/root/.gitconfig:ro" \
    -v "$HOME/.ssh:/root/.ssh:ro" \
    -v "$HOME/.npmrc:/root/.npmrc:ro" \           # Add npm config
    -v "$HOME/.pypirc:/root/.pypirc:ro" \         # Add PyPI config
    -v "claude-cache:/root/.claude" \              # Persist Claude state
    $IMAGE \
    "$@"
```

## Gotchas

### SSH Keys with Passphrases

SSH keys mounted into the container won't have access to your host's ssh-agent. If your keys have passphrases, either:

1. Use keys without passphrases for the sandbox
2. Forward ssh-agent (add to docker run): `-v $SSH_AUTH_SOCK:/ssh-agent -e SSH_AUTH_SOCK=/ssh-agent`
3. Use `GH_TOKEN` for GitHub operations instead of SSH

### Git Author Identity

Your `~/.gitconfig` is mounted read-only. If commits fail due to missing identity, ensure your gitconfig has:
```
[user]
    name = Your Name
    email = your@email.com
```

### File Permissions

Files created inside the container are owned by root. On Linux, you may need to `chown` them after:
```bash
sudo chown -R $USER:$USER ./my-project
```

On macOS with Docker Desktop, this is handled automatically.

### Container State is Ephemeral

Each run starts fresh. Installed packages, shell history, and Claude conversation state are lost when the container exits. To persist Claude state between runs:

```bash
# Add this volume to the docker run command:
-v "claude-sandbox-state:/root/.claude"
```

### Network Access

Containers have full network access by default. To restrict:
```bash
# No network
docker run --network none ...

# Limited network
docker run --network bridge ...
```

### Large Projects / Slow Mounts

On macOS, large projects may have slow file I/O due to Docker's filesystem virtualization. Options:
- Use `:cached` mount flag (already default on modern Docker)
- Clone the repo inside the container instead of mounting
- Use a Linux host for better performance

### API Key Security

The API key is passed as an environment variable, which is visible in `docker inspect`. For better security, use Claude Max/Pro OAuth instead, or consider Docker secrets.

### OAuth Token Refresh

Claude Max/Pro OAuth tokens expire periodically. If you get authentication errors, run `claude login` again on your host to refresh.

### gh CLI Authentication

The `gh` CLI needs authentication. Either:
1. Set `GH_TOKEN` environment variable (recommended)
2. Run `gh auth login` inside the container each session
3. Mount your gh config: `-v "$HOME/.config/gh:/root/.config/gh:ro"`

### Claude Conversation Continuity

By default, each container run is a fresh Claude session. To continue conversations:
```bash
./claude-sandbox ts ./project --resume
```

Or persist the Claude state directory (see "Container State is Ephemeral" above).
