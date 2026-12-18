<div align="center">
  <img src="https://raw.githubusercontent.com/Palamecia/mint/master/share/vscode/images/mint-icon.png" alt="Mint Language Logo" width="128" height="128" />
  <h1>Mint Language Support for Visual Studio Code</h1>
  <p>Official syntax highlighting, snippets, and Language Server Protocol (LSP) integration for the <a href="https://github.com/Palamecia/mint">Mint scripting language</a>.</p>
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

---

## 📋 Requirements

To enable full Language Server features (diagnostics, auto-completion, and navigation), you must have **Mint** and its language server (**`minter`**) installed on your system:

1. Clone and build the [Mint repository](https://github.com/Palamecia/mint):
   ```bash
   cmake --preset=vcpkg
   cmake --build build
   sudo cmake --install build # Omit 'sudo' on Windows
   ```
2. Ensure `mint` is available in your system `PATH`, or set `mint.server.path` to the Mint executable. The extension runs the `minter` script through that executable.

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

Generate the extension icons from the repository root before packaging:

```bash
cmake --preset=vcpkg
cmake --build build --target mint_icons
```

Then package the extension:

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
| `mint.server.path` | `string` | `"mint"` | Path to the Mint executable used to launch the `minter` language server script. Changes restart the language server. |
| `mint.trace.server` | `string` | `"off"` | Traces communication between VS Code and the Mint language server (`"off"`, `"messages"`, `"verbose"`). |

---

## 🐛 Known Issues & Contributing

Found a bug in syntax highlighting or an issue with the LSP client? Please [report it](https://github.com/Palamecia/mint/issues) or submit a [pull request](https://github.com/Palamecia/mint/pulls).

---

## 📄 License

This extension is distributed under the **MIT License**. See the [LICENSE](https://github.com/Palamecia/mint/blob/master/LICENSE) file for more details.
