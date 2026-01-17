# PrintCapture - Cross-Platform Print Interception System

A production-grade, platform-agnostic print interception and monitoring system built for learning systems programming.

## 🎯 Project Goals

- Deep understanding of OS printing internals (Windows & Linux)
- Master DLL injection and API hooking techniques
- Build clean, extensible, cross-platform architecture
- Production-quality C++17 codebase

## 🏗️ Architecture

```
PrintCapture/
├── core/              # Platform-agnostic interfaces & models
├── platform/          # OS-specific implementations
│   ├── windows/       # Windows (GDI, XPS, Spooler)
│   └── linux/         # Linux (CUPS)
├── apps/              # Executable tools
└── docs/              # Learning materials
```

## 🔧 Technologies

- **Language**: C++17
- **Build**: CMake
- **Windows**: GDI32, Winspool, MinHook/Detours
- **Linux**: CUPS API

## 📚 Learning Path

This project is built incrementally, teaching concepts before implementation:

1. **Phase 1**: Core architecture & interfaces
2. **Phase 2**: DLL injection fundamentals (Windows)
3. **Phase 3**: GDI API hooking
4. **Phase 4**: Winspool interception
5. **Phase 5**: Spooler file monitoring
6. **Phase 6**: CUPS integration (Linux)
7. **Phase 7**: Production hardening

## 🚀 Building

```bash
mkdir build && cd build
cmake ..
make
```

## ⚠️ Legal & Ethics

This is a **learning project** for understanding systems programming.

- Educational purpose only
- Not for unauthorized surveillance
- Respect privacy and security laws
- Use responsibly in controlled environments

## 📖 Documentation

See `docs/` for detailed explanations of:
- Printing architecture (Windows & Linux)
- DLL injection theory
- Hooking techniques
- Design decisions

---

**Status**: 🏗️ Under Active Development (Learning Project)
