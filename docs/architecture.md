# NekoCom Architecture

Split by responsibility, not widget size.

## Modules

### Core (`src/core/`)

| Module | Responsibility |
|--------|---------------|
| `SerialController` | QSerialPort wrapper: open/close, config, DTR/RTS, read/write |
| `SerialConnectionFlow` | Open validation and failure text |
| `SerialWriteFlow` | Write feedback: not-open, failure, accepted |
| `LineStateFlow` | DTR/RTS preset/success/failure text |
| `ConnectionUiState` | UI state from connection status |
| `SessionModel` | Session data and CRUD operations |
| `SessionActionFlow` | Action guards and status text |
| `FileTransferManager` | Chunked file read with pacing |
| `FileSendFlow` | File-send start feedback |
| `TerminalDocument` | RX/TX counters, trimming, export |
| `TerminalActionFlow` | Copy/export/clear/pause feedback |
| `LogWriter` | Timer-batched log file writer |
| `LogSettingsFlow` | Log path/enable feedback |
| `SendPayloadBuilder` | Payload construction and validation |
| `ByteFormat` | HEX formatting and visible text |
| `BoundedTextList` | Dedup/capacity list rules |
| `RecentFileQueue` | Bounded recent file queue |
| `StringUtils` | `latin1()` and `joinLatin1()` helpers |

### UI (`src/ui/`)

| Module | Responsibility |
|--------|---------------|
| `MainWindow` | Top-level composition and flow wiring |
| `SerialToolbar` | Port/baud/connect controls |
| `SessionPanel` | Session list with expand/collapse |
| `TerminalPanel` | Terminal display and toolbar |
| `TerminalRenderer` | HEX/binary/structure rendering |
| `SendPanel` | Command input, macros, file queue |
| `StatusPanel` | Bottom status bar |
| `FileTransferPanel` | Transfer progress display |
| `LogPanel` | Log controls |
| `SettingsDialog` | Theme/font/settings |

### App (`src/app/`)

| Module | Responsibility |
|--------|---------------|
| `AppSettings` | Persistence, normalization, theme stylesheet |
| `SessionStore` | Session load/save with delayed flush |

## Design Rules

- Core modules avoid `Q_OBJECT` and Qt signals when possible
- UI modules receive plain data from core, apply to widgets
- No circular dependencies between layers
- Each module has a corresponding test file in `tests/`

## Tests

24 CTest tests covering all core and UI modules. Each test links only its direct dependencies.
