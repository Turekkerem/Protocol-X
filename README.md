# Protocol X

```text
  ██████╗ ██████╗  ██████╗ ████████╗ ██████╗  ██████╗ ██████╗ ██╗         ██╗  ██╗
  ██╔══██╗██╔══██╗██╔═══██╗╚══██╔══╝██╔═══██╗██╔════╝██╔═══██╗██║         ╚██╗██╔╝
  ██████╔╝██████╔╝██║   ██║   ██║   ██║   ██║██║     ██║   ██║██║          ╚███╔╝ 
  ██╔═══╝ ██╔══██╗██║   ██║   ██║   ██║   ██║██║     ██║   ██║██║          ██╔██╗ 
  ██║     ██║  ██║╚██████╔╝   ██║   ╚██████╔╝╚██████╗╚██████╔╝███████╗    ██╔╝ ██╗
  ╚═╝     ╚═╝  ╚═╝ ╚═════╝    ╚═╝    ╚═════╝  ╚═════╝ ╚═════╝ ╚══════╝    ╚═╝  ╚═╝
```

<p align="center">
  <strong>The last protocol before silence.</strong><br>
  Windows · C++20 · Security Research
</p>

Protocol X is an experimental Windows security-research project focused on the persistence of filesystem, application, account, and operating-system artifacts. It demonstrates how much state a Windows installation can retain beyond ordinary file deletion.

> [!CAUTION]
> **Protocol X is highly destructive software.** Its current source can overwrite and remove files, alter registry data, clear event records, remove recovery snapshots, modify local account state, and affect Windows services and scheduled tasks.
>
> Do not run it on a daily-use machine, a production endpoint, or any system containing data that matters. Use only a disposable, isolated test environment that you own or are explicitly authorized to administer. Assume that data and account access may be permanently lost.

> [!WARNING]
> The confirmation prompts are not a substitute for authorization, backups, or a tested recovery plan. The `--yes` switch bypasses the interactive confirmation gates. Never treat the absence of a prebuilt executable as a security boundary.

---

## Why this project exists and what is its purpose?

Deleting a file and removing the traces associated with it are two fundamentally different operations.

Modern operating systems and applications maintain a large amount of supporting data for legitimate reasons: performance optimization, user experience, diagnostics, recovery mechanisms, and system management. As a result, a machine may retain information about previous activity long after a user believes the data has been removed.

Protocol X explores this problem from a controlled security research perspective.

It is **not** intended to be a general-purpose privacy cleaner, a certified media sanitization solution, or a replacement for vendor-supported reset procedures and cryptographic erase mechanisms.

The goal of Protocol X is to investigate the automation of forensic artifact removal in Windows environments by examining the various locations where traces of user activity, system state, and historical behavior may exist.

The project focuses on identifying and understanding artifacts that may reveal information about:

- user activity,
- system configuration,
- application usage,
- authentication state,
- previous actions performed on the machine.

Modern operating systems continuously generate traces through:

- application state,
- operating system databases,
- cached information,
- historical records,
- configuration stores,
- authentication-related artifacts,
- user interaction metadata.

The purpose of Protocol X is to demonstrate how fragmented and distributed a user's digital footprint can become, and how traditional deletion methods may leave behind information that can still be useful during forensic analysis.

This project approaches the problem from both red-team and defensive security perspectives:

> Understanding what information remains after cleanup is essential for both attackers and defenders.

By studying these artifacts in controlled environments, security professionals can improve:

- incident response procedures,
- privacy engineering,
- forensic investigation techniques,
- endpoint hardening strategies,
- security awareness.

Protocol X does not focus on a single file, folder, or application. Instead, it explores the broader concept of **digital identity traces** — the collection of artifacts created through everyday computer usage that can reveal information about a machine, its configuration, and its user.


## High-level capabilities

The source is divided into modules that work across several classes of system state:

| Area | Source-level scope |
|---|---|
| Filesystem | Processing of selected user-profile locations, configured extra roots, temporary data, and selected application data. The file-processing path can transform file contents and subsequently change file names, lengths, and existence. |
| Windows activity traces | Explorer history, recent-item data, Jump Lists, thumbnails, caches, and related profile artefacts. |
| Browser profiles | Chromium-family and Firefox profile data, including browser databases, session state, and local profile storage. |
| Credential-related data | Selected developer, remote-access, VPN, and application credential locations. |
| Registry | Selected per-user and machine-wide registry artefacts associated with application use, file access, and system activity. |
| Forensic and diagnostic data | Selected compatibility, execution, search, resource-usage, diagnostic, and event-record stores. Additional locations are included in the deeper processing path. |
| Scheduled tasks and services | Windows task and service coordination is part of the main workflow. The aggressive mode changes the task-preservation policy. |
| Local accounts | The account module can change local account names and password state, and may attempt to move profile directories. |
| Recovery state | The recovery module targets Volume Shadow Copy data. |
| Desktop state | The wallpaper module creates a noise-pattern bitmap and sets it as the desktop wallpaper. |

The exact result depends on Windows version, permissions, running applications, file locks, and the state of the machine. A successful pass through a module does not prove that every artefact was found or removed.

## Interactive confirmation

When interactive confirmation is enabled, the program presents two separate gates:

1. A plain-language warning describing the destructive scope, followed by an explicit confirmation prompt.
2. A randomly generated, case-sensitive eight-character token that must be entered exactly.

The program also checks for an elevated process token and requests UAC elevation when it is not already elevated. These checks reduce accidental execution; they do not make the operation safe.

## Command-line interface: source inventory

The parser in `main.cpp` recognises the options below. This table documents the source interface; it is not a recommendation to execute the program or combine destructive options.

| Option | Meaning in the current source | Important limitation |
|---|---|---|
| `--help`, `-h` | Prints the usage text and exits. | The built-in usage text does not enumerate every switch accepted by the parser. |
| `--dry-run` | Selects the simulation path in modules that check this setting. | **Not fully side-effect-free in this source snapshot.** File processing clears file attributes before the dry-run check, and service stop/start routines are still called. Do not assume it is a safe read-only audit mode. |
| `--scorched` | Enables the more aggressive processing policy in selected modules. | It changes only the modules that explicitly inspect this setting; it is not a single universal scope switch. |
| `--deep` | Enables additional forensic processing and deeper service handling. | It increases the amount of system state involved. |
| `--yes` | Skips both interactive confirmation gates. | Removes the program's principal interactive safety barrier. |
| `--keep-downloads` | Skips Download-folder roots in the primary known-folder file-processing loop. | It is **not** a global exclusion rule for every module or every path. |
| `--passes N` | Sets the configured overwrite-pass count. | Values below `1` are normalised to `1`; the source does not define a practical upper bound. |
| `--plain` | Selects direct random-byte writes instead of the default XOR-based transform. | This changes the transform method, not the overall destructive workflow. |
| `--users a,b,c` | Restricts the account module to the supplied account names. | It does not globally scope the browser, filesystem, registry, or other modules to those accounts. |
| `--dir PATH` | Adds a filesystem root to the extra-roots processing list. | It is separate from the built-in known-folder selection. |
| `--media-only` | Applies the multimedia-extension filter to the primary known-folder file-processing pass. | It does **not** restrict the other modules to multimedia data. |
| `--no-media` | Disables the primary known-folder file-processing module. | Other modules may still process their own files. |
| `--no-browsers` | Disables browser-profile processing. | It does not disable unrelated history or credential modules. |
| `--no-users` | Disables the local-account module. | It does not change the scope of other modules. |
| `--no-shadows` | Disables the shadow-copy module. | It does not preserve other recovery or diagnostic data targeted elsewhere. |
| `--no-wallpaper` | Disables the wallpaper module. | It does not disable the other filesystem modules. |

### Default configuration

The `Config` structure enables most processing modules by default. The main workflow includes filesystem processing, traces, history, browser data, credential-related locations, registry data, forensic data, scheduled tasks, local accounts, wallpaper handling, extra roots, shadow copies, service coordination, and an Explorer restart.

There are no command-line switches in the current parser to independently disable every one of those modules. In particular, the parser does not expose individual `--no-*` switches for history, credentials, registry, forensic processing, scheduled tasks, or service handling.

## Important implementation notes

> [!WARNING]
> The following points are based on the submitted source and should be reviewed before any controlled evaluation. They describe limitations in the current implementation, not guarantees of safe behaviour.

### `--dry-run` is not a complete no-op

In the current source, the file-processing helper clears file attributes before it delegates to the overwrite routine. The main workflow also invokes the service stop/start helpers without guarding those calls with the dry-run setting. As a result, `--dry-run` should not be represented as a guaranteed read-only mode.

### Scope switches are module-specific

`--media-only`, `--keep-downloads`, and `--users` do not impose a universal scope boundary across the whole program. Their effects are limited to the code paths that read those configuration values. Other modules may still process data outside the apparent scope implied by those option names.

### Randomness fallback

The overwrite helper first attempts to use the Windows system-preferred BCrypt random provider. The source then contains fallback paths, ending in `rand()` if the earlier providers fail. That final fallback is not a cryptographic random-number generator, so the implementation should not claim an unconditional CSPRNG guarantee.

### Overwrite is not guaranteed media sanitization

Software-level overwriting cannot guarantee removal of every physical or logical copy on SSDs, storage devices with wear levelling, copy-on-write filesystems, virtual disks, snapshots, synchronised folders, or remote backups. A successful program exit is not proof of forensic unrecoverability.

### Account changes can break access

The account module can rename local accounts, attempt to move profile directories, and set account passwords to an empty value. The source also changes Windows logon-related registry state when the currently logged-in account is renamed. These operations can leave a test installation in an unexpected or inaccessible state.

### Failure is not always fatal

Several modules continue after an individual operation fails. Locked files, inaccessible registry locations, unsupported paths, and operating-system differences can produce partial results. The summary counters and manifest are diagnostic output, not proof that the intended system-wide state was achieved.

## Logging and output

The program creates a `ProtocolX` directory at the root of the system drive and writes:

| File | Purpose |
|---|---|
| `protocolx.log` | Timestamped informational, warning, and error messages. |
| `manifest.tsv` | Tab-separated records describing processed items and selected state changes. |

The console summary reports file and byte totals, registry/task counts, account counts, skipped locked items, errors, and the manifest location. Files scheduled for deletion on reboot may require a restart before the pending operation is completed.

## Source layout

```text
src/
├── browsers.cpp          Browser-profile module
├── creds.cpp             Credential-related data module
├── files.cpp             Filesystem traversal and file-processing orchestration
├── forensic.cpp          Forensic and diagnostic data module
├── history.cpp           Shell and application history module
├── log.cpp               Log and manifest writer
├── main.cpp              Argument parsing, confirmation flow, and orchestration
├── normalize_user.cpp    Local-account and profile handling
├── overwrite_file.cpp    Random-data and file-transform implementation
├── px.hpp                Shared configuration, types, and declarations
├── registry.cpp          Registry artefact module
├── services.cpp          Windows service coordination
├── sh.cpp                Child-process and command-output helpers
├── shadow_copies.cpp     Volume Shadow Copy handling
├── shellui.cpp           Explorer restart helper
├── tasks.cpp             Scheduled-task handling
├── ui.cpp                Console interface and confirmation prompts
└── util.cpp              Windows, account, privilege, and path utilities
```

## Build and distribution

No precompiled executable is included in the repository. Keeping the repository source-only adds friction and discourages casual execution, but it is **not** a security control: anyone with a suitable toolchain can attempt to build source code.

This README intentionally does not provide a build-and-run recipe for a program whose current implementation can destroy files, alter account credentials, and remove recovery or diagnostic state. Any legitimate evaluation should begin with an independent source review, a disposable offline test VM, snapshots taken outside the guest, and a recovery plan verified before the test.

## Research and authorization

Protocol X is suitable only as a subject for controlled code review and explicitly authorized laboratory research. Do not use it to conceal unauthorised activity, interfere with another person's machine, destroy evidence, or remove data from systems outside your administrative authority.

The operator is responsible for obtaining written authorization, validating the exact test scope, and ensuring that all affected data and accounts can be discarded or restored.

## Status

Experimental source snapshot. Behaviour may vary by Windows build, installed software, system configuration, and privilege context.

Protocol X is a research project and does **not** claim to perform certified secure erasure or guarantee a machine completely free of recoverable forensic artifacts.

Users should be aware of several important limitations:

- Execution can be interrupted. If the process is stopped before completion, only completed operations will have taken effect and remaining artifacts may still exist.
- Some directories or files may not be removed successfully due to active handles, permission restrictions, system protection mechanisms, or locked user profiles. In such cases, directory names or paths may still reveal information about previous usage.
- Protocol X creates execution logs and a manifest for research, debugging, and verification purposes. These files are additional artifacts and may need to be handled separately depending on the test scenario.

Future versions may introduce additional workflow options, such as an optional reboot-assisted completion stage (`--reboot`) or configurable logging behavior (`--no-writing-logs`).

Protocol X intentionally remains a security research tool rather than malware. It does not implement hidden persistence, anti-analysis techniques, or mechanisms designed to prevent legitimate interruption. Any future improvements in execution resilience must maintain this distinction.
