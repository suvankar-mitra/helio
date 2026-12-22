# Helio syntax highlighting

This local VS Code extension highlights .hlo files and configures comments,
bracket matching, auto-closing, and indentation.

## Install on macOS or Linux

Run one of the following from the Helio repository root. If
`$HOME/.vscode/extensions/helio` already exists, remove the previous
installation before switching methods.

**Symlink** so changes in the checkout are picked up after a reload.

```sh
target="$HOME/.vscode/extensions/helio"
mkdir -p "$HOME/.vscode/extensions"
[ ! -e "$target" ] && [ ! -L "$target" ] &&
  ln -s "$(pwd -P)/editors/vscode-helio" "$target"
```

**Copy** to keep the installed files independent of the checkout.

```sh
target="$HOME/.vscode/extensions/helio"
mkdir -p "$HOME/.vscode/extensions"
[ ! -e "$target" ] && [ ! -L "$target" ] &&
  cp -R editors/vscode-helio "$target"
```

Open the Command Palette (macOS: `Cmd+Shift+P`, Linux: `Ctrl+Shift+P`)
and run **Developer: Reload Window**. Open a .hlo file and check that
the status bar shows **Helio**.

### If Helio is missing from the language picker

VS Code can discover manually linked or copied extensions in the **Default**
profile while your workspace uses a different profile. Open a window with
**File > New Window with Profile > Default**, open **Extensions**, and search
for `@installed helio`. From Helio's gear menu, choose **Apply Extension to
all Profiles**, then reload the project window. This shares just the Helio
extension across profiles.

The editor highlights and toggles Helio's `//` line comments and
`/* ... */` block comments. Highlighting also covers string interpolation,
`arena` blocks, `owned[T]` and `view[T]` annotations, and `import math;`.
For recoverable errors it highlights `option[T]` and `result[T, E]` types,
`tag` constructors, and variant names and payload bindings in `match` arms.
