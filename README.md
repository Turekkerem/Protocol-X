````markdown
# Usage

```bash
protocol_x [OPTIONS]
```

Full usage:

```text
protocol_x [--dry-run] [--scorched] [--deep] [--yes]
           [--keep-downloads] [--passes N] [--plain]
           [--users a,b,c] [--dir PATH]
           [--media-only]
           [--no-media]
           [--no-browsers]
           [--no-users]
           [--no-shadows]
           [--no-wallpaper]
```

---

# Command Line Options

## Execution Modes

| Flag | Description |
|------|-------------|
| `--dry-run` | Simulation mode. Displays planned actions without applying changes. |
| `--scorched` | Enables aggressive cleanup mode. |
| `--deep` | Enables deeper artifact processing. |
| `--yes` | Automatically accepts confirmation gates. Skips interactive safety prompts. |

> [!WARNING]
> `--yes` disables the interactive confirmation layer.
>
> Use only for controlled automation, testing, or lab environments.

---

# File Processing

| Flag | Description |
|------|-------------|
| `--passes N` | Sets overwrite pass count. Minimum value is automatically forced to `1`. |
| `--plain` | Uses raw CSPRNG data instead of the default XOR+CSPRNG stream. |
| `--media-only` | Limits file processing to multimedia files. |
| `--dir PATH` | Adds a custom processing root directory. |

---

# Scope Control

Protocol X modules can be individually disabled.

## Disable Modules

| Flag | Module disabled |
|------|----------------|
| `--no-media` | Image/media processing |
| `--no-browsers` | Browser profile processing |
| `--no-users` | Account processing |
| `--no-shadows` | Shadow copy processing |
| `--no-wallpaper` | Wallpaper replacement |

---

# Account Selection

```bash
--users user1,user2,user3
```

Limits account processing to explicitly selected accounts.

Example:

```bash
protocol_x --users alice,bob
```

Without `--users`:

- all accessible local normal accounts may be processed,
- failures are non-fatal,
- operations are logged.

---

# Default Behaviour

Unless disabled through flags, Protocol X enables:

```
services
media processing
filesystem traces
history cleanup
browser cleanup
credential locations
registry artifacts
forensic artifacts
scheduled task handling
account processing
wallpaper replacement
shadow copy handling
Explorer restart
```

The execution plan is displayed before processing:

Example:

```
plan

transform : xor+cspg passes=1 rename=on truncate=on delete=on

scope     : media=on
            traces=on
            hist=on
            browser=on
            creds=on
            reg=on
            forensic=on
            shadows=on
            users=on

mode      : normal / all accounts
```

---

# Help

Display command information:

```bash
protocol_x --help
```

or:

```bash
protocol_x -h
```
`````