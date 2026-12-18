<div align="center">
  <img src="images/mint-icon.png" alt="Mint Language Logo" width="128" height="128" />
  <h1>Mint Language Support for Visual Studio Code</h1>
  <p>Official syntax highlighting, snippets, and Language Server Protocol (LSP) integration for the <a href="https://github.com">Mint scripting language</a>.</p>
</div>

---

## ✨ Features

* **Rich Syntax Highlighting**: Full TextMate grammar support for `.mn` files, covering keywords (`async`, `await`, `yield`, `switch`, `enum`, `class`, `final`, `const`), string interpolation, ranges (`1..10`), and comments.
* **Language Server Integration (`minter`)**:
  * Real-time syntax and semantic diagnostics.
  * Context-aware auto-completion and symbol resolution.
  * Hover documentation and signature help.
  * Go to Definition and workspace symbol navigation.
* **Smart Editing**: Automatic bracket/quote closing, block indentation rules, and code folding support.
* **File Icon**: Custom Mint icon for `.mn` source files in the VS Code Explorer.

---

## 📋 Requirements

To enable full Language Server features (diagnostics, auto-completion, and navigation), you must have **Mint** and its language server (**`minter`**) installed on your system:

1. Clone and build the [Mint repository](https://github.com):
   ```bash
   cmake --preset=vcpkg
   cmake --build build
   sudo cmake --install build # Omit 'sudo' on Windows
   ```
2. Ensure `mint` and `minter` are available in your system `PATH` (or configure the executable path in your VS Code settings).

---

## 📦 Installation

### From Source (Local Installation)

Copy the extension directory into your VS Code extensions folder:

* **Linux / macOS:**
  ```bash
  cp -r ./share/vscode ~/.vscode/extensions/mint
  ```
* **Windows (PowerShell):**
  ```powershell
  Copy-Item .\share\vscode -Destination ~\.vscode\extensions\mint -Recurse
  ```

Restart Visual Studio Code or run **`Developer: Reload Window`** from the Command Palette (`Ctrl+Shift+P` / `Cmd+Shift+P`).

### Building a `.vsix` Package

If you want to package the extension manually:

```bash
cd share/vscode
npm install
npm run compile
npx @vscode/vsce package
```

Then install the generated `.vsix` file via **`Extensions: Install from VSIX...`** in VS Code.

---

## ⚙️ Extension Settings

This extension contributes the following settings (configurable in `settings.json`):

| Setting | Type | Default | Description |
| :--- | :--- | :--- | :--- |
| `mint.server.path` | `string` | `"minter"` | Path to the `minter` language server executable. |
| `mint.trace.server` | `string` | `"off"` | Traces communication between VS Code and the Mint language server (`"off"`, `"messages"`, `"verbose"`). |

---

## 🐛 Known Issues & Contributing

Found a bug in syntax highlighting or an issue with the LSP client? Please open an issue or submit a pull request on the [Mint GitHub repository](https://github.com).

---

## 📄 License

This extension is distributed under the **MIT License**. See the [LICENSE](https://github.com) file for more details.
