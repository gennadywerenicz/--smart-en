# Embedded projects by Gennady Werenicz — English version

Idea and concept of all projects: **Gennady Werenicz**.
Implementation: Muse, Gennady's personal agent, to his specification and decisions.

Belarusian originals: https://github.com/gennadywerenicz/--smart-be

| Project | What it is |
|---|---|
| [perimeter](perimeter/) | Autonomous offline home protection at parts cost: ESP32-S3 Brain, ESP32-C3 Eyes and Nodes, toggle switches and LEDs instead of an app, internet only for photos to Telegram. |
| [logger](logger/) | Universal passive EV diagnostic logger on Nucleo-G474RE: listen-only CAN by default, diagnostics on command, log to a laptop over USB, RS485/Modbus, bench three-phase hooks. |
| [isolation-indicator](isolation-indicator/) | Permanently installed EV isolation indicator on STM32G031: bus-potential method, five-state scale in words, fail-safe. No galvanic isolation — specialist installation only, see the warning in the project. |

## Status, honestly

Where a project says "not tested on hardware", that is literally true: the code builds, but it has not run on real hardware yet. Read each project's status and safety notes before building anything, especially anything touching high voltage. None of this is a certified safety device.

## Principles

Cheapest workable hardware. Offline and repairable over cloud features. Safety for an ordinary person and honest fail-safe behaviour over a reassuring false green. Universality over one car or one house. Complete programs split by files. No Arduino — HAL and registers.
