NekoCom - Qt Widgets Desktop Serial Assistant
License: GPL-3.0-or-later

Usage:
  ./NekoCom

Shortcuts:
  Ctrl+D        Connect/Disconnect
  Ctrl+Enter    Send
  Ctrl+L        Clear terminal
  Ctrl+F        Search
  Ctrl+P        Toggle send panel
  Ctrl+Shift+E  Export
  F5            Refresh ports
  Ctrl+Up/Down  Command history

Build from source:
  cmake -S . -B build
  cmake --build build -j4
  ./build/NekoCom
