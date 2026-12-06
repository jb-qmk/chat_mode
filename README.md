# Chat Mode

**Write first. Send when you're ready.**

A QMK Community Module for multiline input in AI chats, messengers and similar applications.

When switching between text editors, IDEs, AI assistants and messaging applications, muscle memory can become a problem.
Sometimes Enter starts a new line, sometimes it sends the entire message. And Shift+Enter is not always what your
fingers remember.

Have you ever submitted an unfinished AI prompt or sent a message before you were ready?

Chat Mode addresses exactly this problem.

Press Shift+Enter once to start writing a multiline message. From that moment on, Enter inserts a new line, just as it
does in a text editor. When your message is ready, press Ctrl+Enter or hold Enter to submit it.

## Key features

- **Natural multiline typing** — use Enter for newlines without having to remember Shift+Enter throughout the message.
- **Deliberate submission** — press Ctrl+Enter or hold Enter when you are ready to send.
- **Automatic activation** — the first Shift+Enter starts Chat Mode.
- **Easy exit** — leave Chat Mode with Escape or Alt+Enter.
- **Optional idle timeout** — automatically return to normal keyboard behavior after a configurable period of
  inactivity.
- **Persistent enable/disable setting** — turn the module on or off directly from your keyboard.
- **No host-side dependencies** — works entirely in keyboard firmware, without application plugins or companion
  software.

## Installation

Add the module to your QMK firmware repository or External Userspace:

```bash
git submodule add https://github.com/jb-qmk/chat_mode.git modules/jbanaszczyk/chat_mode
```

Enable it in your `keymap.json`:

```json
{
  "modules": [
    "jbanaszczyk/chat_mode"
  ]
}
```

## Controls

| Key         | Action in Chat Mode             |
|-------------|---------------------------------|
| Enter       | Insert newline                  |
| Shift+Enter | Insert newline                  |
| Hold Enter  | Submit Enter and exit chat mode |
| Ctrl+Enter  | Submit Enter and exit chat mode |
| Alt+Enter   | Exit chat mode silently         |
| Escape      | Exit chat mode and send Escape  |

Outside Chat Mode, standard keyboard behavior is preserved, except for activation with `Shift+Enter`.

## Keycodes

| Keycode            | Alias     | Action             |
|--------------------|-----------|--------------------|
| `CHAT_MODE_ON`     | `CHM_ON`  | Enable the module  |
| `CHAT_MODE_OFF`    | `CHM_OFF` | Disable the module |
| `CHAT_MODE_TOGGLE` | `CHM_TOG` | Toggle the module  |

The enabled state is persisted in EEPROM. The active chat session state is transient.

## Configuration

| Option                      | Default              |
|-----------------------------|----------------------|
| `CHAT_MODE_TAPPING_TERM`    | 300 ms               |
| `CHAT_MODE_IDLE_TIMEOUT_MS` | 0 (timeout disabled) |

Use `chat_mode_reset()` to reset the transient state from external code.

The module is entirely firmware-based and requires no host-side integration.

## License

Boost Software License 1.0 (`BSL-1.0`).
